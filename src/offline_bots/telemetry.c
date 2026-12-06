#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "offline_bots.h"

/* ============================================================================
 * Phase 2A: Always-On Lightweight Match Telemetry (Zero-Allocation)
 * Emits structured TELEMETRY_SUMMARY lines every 60s and on match_end for
 * automated pass/fail verification via tests/qa_audit_log.py.
 * ============================================================================ */

typedef struct {
    uint32_t shots;
    uint32_t bolt_hits;
    uint32_t quad64_hits;
    uint32_t kills;
    uint32_t deaths;
} RoleTelemetry;

static RoleTelemetry g_role_tel[4]; /* 0=Soldier, 1=Scientist, 2=Reporter, 3=BabyG */
static uint32_t g_tel_clump_ticks   = 0;
static uint32_t g_tel_bot_ticks     = 0;
static uint32_t g_tel_vel0_ticks    = 0;
static uint32_t g_tel_stuck_t1      = 0;
static uint32_t g_tel_stuck_t2      = 0;
static uint32_t g_tel_stuck_tp      = 0;
static uint32_t g_tel_door_opens    = 0;
static uint32_t g_tel_bfs_misses    = 0;
static uint32_t g_tel_fish_eaten    = 0;
static uint32_t g_tel_stages_grown  = 0;
static uint32_t g_tel_escapes       = 0;
static uint32_t g_tel_fish_timeouts = 0;

static uint64_t g_tel_ai_us_sum     = 0;
static uint32_t g_tel_ai_us_max     = 0;
static uint32_t g_tel_ai_ticks      = 0;
static uint32_t g_tel_start_ms      = 0;
static uint32_t g_tel_next_flush_ms = 0;
static uint32_t g_tel_sample_tick   = 0;

void telemetry_reset(void) {
    memset(g_role_tel, 0, sizeof(g_role_tel));
    g_tel_clump_ticks   = 0;
    g_tel_bot_ticks     = 0;
    g_tel_vel0_ticks    = 0;
    g_tel_stuck_t1      = 0;
    g_tel_stuck_t2      = 0;
    g_tel_stuck_tp      = 0;
    g_tel_door_opens    = 0;
    g_tel_bfs_misses    = 0;
    g_tel_fish_eaten    = 0;
    g_tel_stages_grown  = 0;
    g_tel_escapes       = 0;
    g_tel_fish_timeouts = 0;
    g_tel_ai_us_sum     = 0;
    g_tel_ai_us_max     = 0;
    g_tel_ai_ticks      = 0;
    g_tel_start_ms      = bots_now_ms();
    g_tel_next_flush_ms = g_tel_start_ms + 60000u;
    g_tel_sample_tick   = 0;
}

void telemetry_on_shot(int role) {
    if (role >= 0 && role < 4) g_role_tel[role].shots++;
}

void telemetry_on_bolt_hit(int shooter_actor, int tx, int ty) {
    if (g_cfg.mode == MODE_CLASSIC) return;
    int slot = bots_find_by_actor(shooter_actor);
    if (slot < 0 || slot >= g_num_bots) return;
    int role = g_bots[slot].role;
    if (role < 0 || role >= 4) return;
    g_role_tel[role].bolt_hits++;
    if (tx >= 64 || ty >= 64) {
        g_role_tel[role].quad64_hits++;
    }
}

void telemetry_on_kill(int role) {
    if (role >= 0 && role < 4) g_role_tel[role].kills++;
}

void telemetry_on_death(int role) {
    if (role >= 0 && role < 4) g_role_tel[role].deaths++;
}

void telemetry_on_stuck(int tier) {
    if (tier == 1) g_tel_stuck_t1++;
    else if (tier == 2) g_tel_stuck_t2++;
    else if (tier == 3) g_tel_stuck_tp++;
}

void telemetry_on_door_open(void)    { g_tel_door_opens++; }
void telemetry_on_bfs_miss(void)     { g_tel_bfs_misses++; }
void telemetry_on_fish_eaten(void)   { g_tel_fish_eaten++; }
void telemetry_on_stage_grown(void)  { g_tel_stages_grown++; }
void telemetry_on_escape(void)       { g_tel_escapes++; }
void telemetry_on_fish_timeout(void) { g_tel_fish_timeouts++; }

void telemetry_record_ai_tick_us(uint32_t us) {
    g_tel_ai_us_sum += (uint64_t)us;
    if (us > g_tel_ai_us_max) g_tel_ai_us_max = us;
    g_tel_ai_ticks++;
}

void telemetry_tick(uint32_t now_ms) {
    if (g_cfg.mode == MODE_CLASSIC || g_num_bots <= 0) return;

    /* Sample clumping & vel==0 stalls at ~6 Hz (every 10th frame) for near-zero overhead */
    g_tel_sample_tick++;
    if ((g_tel_sample_tick % 10u) == 0u) {
        int bx[MAX_BOTS], by[MAX_BOTS], bteam[MAX_BOTS], balive[MAX_BOTS];
        int n = g_num_bots;
        if (n > MAX_BOTS) n = MAX_BOTS;
        for (int i = 0; i < n; i++) {
            balive[i] = 0;
            BotSlot *b = &g_bots[i];
            if (!b->active || b->actor_idx <= 0 || b->actor_idx >= MAX_ACTORS) continue;
            uint8_t *a = actor_ptr(b->actor_idx);
            if (!a || *(int16_t *)(a + ACT_OFF_ACTIVE) == 0 || *(int16_t *)(a + ACT_OFF_CUR_HITS) <= 0) continue;
            balive[i] = 1;
            bx[i] = (uint16_t)(*(int16_t *)(a + ACT_OFF_X_INT));
            by[i] = (uint16_t)(*(int16_t *)(a + ACT_OFF_Y_INT));
            bteam[i] = b->team_id;
            g_tel_bot_ticks++;
            if (*(int16_t *)(a + ACT_OFF_CUR_VEL) == 0 && b->state != STATE_ENGAGE && b->state != STATE_FILM) {
                g_tel_vel0_ticks++;
            }
        }
        for (int i = 0; i < n; i++) {
            if (!balive[i] || g_bots[i].role == 2) continue;
            int near_allies = 0;
            for (int j = 0; j < n; j++) {
                if (j == i || !balive[j] || g_bots[j].role == 2) continue;
                if (bots_is_team_mode() && bteam[j] != bteam[i]) continue;
                int dx = bx[j] - bx[i], dy = by[j] - by[i];
                if (dx * dx + dy * dy <= 72 * 72) near_allies++;
            }
            if (near_allies >= 2) g_tel_clump_ticks++;
        }
    }

    if (g_tel_next_flush_ms != 0 && (int32_t)(now_ms - g_tel_next_flush_ms) >= 0) {
        g_tel_next_flush_ms = now_ms + 60000u;
        telemetry_flush("interval");
    }
}

void telemetry_flush(const char *reason) {
    if (g_cfg.mode == MODE_CLASSIC) return;
    uint32_t now_ms = bots_now_ms();
    uint32_t elapsed_s = (now_ms >= g_tel_start_ms) ? ((now_ms - g_tel_start_ms) / 1000u) : 0u;
    uint32_t clump_pct = (g_tel_bot_ticks > 0) ? ((g_tel_clump_ticks * 100u) / g_tel_bot_ticks) : 0u;
    uint32_t vel0_pct  = (g_tel_bot_ticks > 0) ? ((g_tel_vel0_ticks * 100u) / g_tel_bot_ticks) : 0u;
    uint32_t ai_mean   = (g_tel_ai_ticks > 0) ? (uint32_t)(g_tel_ai_us_sum / (uint64_t)g_tel_ai_ticks) : 0u;
    uint32_t total_q64 = g_role_tel[0].quad64_hits + g_role_tel[1].quad64_hits + g_role_tel[3].quad64_hits;

    bots_log("TELEMETRY_SUMMARY reason=%s mode=%s grid=%s elapsed_s=%u actors=%d "
             "sol=%u/%u/%u sci=%u/%u/%u zilla=%u/%u/%u q64_hits=%u "
             "clump_pct=%u vel0_pct=%u stuck=%u/%u/%u doors=%u bfs_miss=%u "
             "efny_fish=%u/%u/%u/%u ai_us=%u/%u",
             reason ? reason : "?",
             g_mode ? g_mode->name : "?",
             (const char *)VA_GRID_NAME,
             (unsigned)elapsed_s,
             (int)*(int32_t *)VA_TOTAL_ACTORS,
             (unsigned)g_role_tel[0].shots, (unsigned)g_role_tel[0].bolt_hits, (unsigned)g_role_tel[0].kills,
             (unsigned)g_role_tel[1].shots, (unsigned)g_role_tel[1].bolt_hits, (unsigned)g_role_tel[1].kills,
             (unsigned)g_role_tel[3].shots, (unsigned)g_role_tel[3].bolt_hits, (unsigned)g_role_tel[3].kills,
             (unsigned)total_q64,
             (unsigned)clump_pct, (unsigned)vel0_pct,
             (unsigned)g_tel_stuck_t1, (unsigned)g_tel_stuck_t2, (unsigned)g_tel_stuck_tp,
             (unsigned)g_tel_door_opens, (unsigned)g_tel_bfs_misses,
             (unsigned)g_tel_fish_eaten, (unsigned)g_tel_stages_grown,
             (unsigned)g_tel_escapes, (unsigned)g_tel_fish_timeouts,
             (unsigned)ai_mean, (unsigned)g_tel_ai_us_max);
}
