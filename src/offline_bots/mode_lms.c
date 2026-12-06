#include "offline_bots.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ============================================================================
 * Native Mode #4: Last Man Standing (MODE_LMS)
 *   - Uses native arena+0x03 = 4, arena+0x48 = lms_lives, and ticks arena+0x3C
 *     at 1 Hz up to 121 (0x79) so retail arena_check_action_allowed (0x004488B0)
 *     enforces the offline staging countdown (default 10s) and unlocks weapons!
 *   - Tracks lives per bot & local player (default 3); eliminated bots get
 *     PE_OFF_IS_DEAD = 1 (red scoreboard name) and do not respawn.
 * ============================================================================ */

static int      g_lms_bot_lives[MAX_BOTS];
static int      g_lms_local_lives     = 3;
static uint32_t g_lms_start_ms        = 0;
static uint32_t g_lms_staging_until_ms = 0;
static uint32_t g_lms_next_sec_ms     = 0;
static int      g_lms_ended           = 0;

int lms_is_staging(uint32_t now_ms) {
    if (g_cfg.mode != MODE_LMS || g_lms_staging_until_ms == 0) return 0;
    return ((int32_t)(now_ms - g_lms_staging_until_ms) < 0) ? 1 : 0;
}

static int lms_count_survivors(int *out_last_bot_idx) {
    int alive = (g_lms_local_lives > 0) ? 1 : 0;
    int last_bot = -1;
    for (int i = 0; i < g_num_bots; i++) {
        if (g_bots[i].active && g_lms_bot_lives[i] > 0) {
            alive++;
            last_bot = i;
        }
    }
    if (out_last_bot_idx) *out_last_bot_idx = last_bot;
    return alive;
}

static void lms_build_roster(void) {
    int target = g_cfg.bot_count;
    if (target < 1) target = 1;
    if (target > MAX_BOTS) target = MAX_BOTS;

    g_num_bots = 0;
    int allowed[3] = { 0, 1, 3 };
    mode_append_weighted_bots(target, 0, allowed, 3);
    for (int i = 0; i < g_num_bots; i++) {
        g_bots[i].team_id = i + 1; /* Distinct FFA team IDs so everyone fights everyone */
        g_lms_bot_lives[i] = (g_cfg.lms_lives > 0) ? g_cfg.lms_lives : 3;
    }
    bots_log("LMS roster built: %d bots (lives=%d, grace=%ds)",
             g_num_bots, g_cfg.lms_lives, g_cfg.lms_grace_s);
}

static void lms_on_match_start(void) {
    bots_clear_roster();
    g_lms_ended = 0;
    g_lms_local_lives = (g_cfg.lms_lives > 0) ? g_cfg.lms_lives : 3;
    lms_build_roster();

    uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
    if (pctx) {
        *(int32_t *)(pctx + 0xD4) = 0;
    }
    uint8_t *slot0 = (uint8_t *)VA_LIVE_ROSTER;
    if (slot0) {
        *(int16_t *)(slot0 + PE_OFF_TEAM)    = 0;
        *(int16_t *)(slot0 + PE_OFF_IS_DEAD) = 0;
    }

    uint32_t now_ms = bots_now_ms();
    g_lms_start_ms = now_ms;
    g_lms_next_sec_ms = now_ms + 1000u;
    int grace = g_cfg.lms_grace_s;
    if (grace < 0) grace = 0;
    if (grace > 120) grace = 120;
    g_lms_staging_until_ms = (grace > 0) ? (now_ms + (uint32_t)grace * 1000u) : 0;

    uint8_t *arena = *(uint8_t **)VA_ARENA_STATE_PTR;
    if (arena) {
        engine_arena_write_begin();
        arena[0x03] = 4; /* Last Man Standing */
        *(uint16_t *)(arena + 0x44) = 0;
        *(uint16_t *)(arena + 0x48) = (uint16_t)g_lms_local_lives;
        *(uint32_t *)(arena + 0x3C) = (grace > 0) ? (uint32_t)(120 - grace) : 121u;
        engine_arena_write_end();
    }

    for (int i = 0; i < g_num_bots; i++) {
        uint8_t *e = (uint8_t *)VA_LIVE_ROSTER + g_bots[i].roster_slot * PLAYER_ENTRY_STRIDE;
        *(int16_t *)(e + PE_OFF_IS_DEAD) = 0;
        bots_sync_roster_slot(i);
        bots_spawn_slot(i, i);
        bots_sync_roster_slot(i);
    }

    if (g_cfg.kill_feed) {
        char msg[112];
        snprintf(msg, sizeof(msg), "Last Man Standing: %d lives each! Combat starts in %ds!",
                 g_lms_local_lives, grace);
        bots_hud_msg(msg);
    }
}

static void lms_on_tick(uint32_t now_ms) {
    /* Advance native arena+0x3C at 1 Hz during staging up to 121 (0x79) to unlock weapons */
    if (g_lms_staging_until_ms != 0) {
        if ((int32_t)(now_ms - g_lms_staging_until_ms) >= 0) {
            g_lms_staging_until_ms = 0;
            uint8_t *arena = *(uint8_t **)VA_ARENA_STATE_PTR;
            if (arena) {
                engine_arena_write_begin();
                *(uint32_t *)(arena + 0x3C) = 121u;
                engine_arena_write_end();
            }
            bots_hud_msg("FIGHT! Weapons unlocked - Last Man Standing!");
        } else if ((int32_t)(now_ms - g_lms_next_sec_ms) >= 0) {
            g_lms_next_sec_ms = now_ms + 1000u;
            int rem_s = (int)((g_lms_staging_until_ms - now_ms + 999u) / 1000u);
            if (rem_s < 1) rem_s = 1;
            if (rem_s > 120) rem_s = 120;
            uint8_t *arena = *(uint8_t **)VA_ARENA_STATE_PTR;
            if (arena) {
                engine_arena_write_begin();
                *(uint32_t *)(arena + 0x3C) = (uint32_t)(120 - rem_s);
                engine_arena_write_end();
            }
        }
    }

    /* Only respawn bots that still have lives remaining */
    for (int i = 0; i < g_num_bots; i++) {
        BotSlot *b = &g_bots[i];
        if (!b->active || g_lms_bot_lives[i] <= 0 || b->actor_idx > 0) continue;
        if (b->respawn_at_ms != 0 && (int32_t)(now_ms - b->respawn_at_ms) >= 0) {
            b->respawn_at_ms = 0;
            bots_spawn_slot(i, i + (int)(now_ms & 7));
            bots_sync_roster_slot(i);
        }
    }
}

static void lms_on_actor_death(int victim_actor, int killer_id) {
    int v_idx = bots_find_by_actor(victim_actor);
    if (v_idx < 0) return;
    BotSlot *v = &g_bots[v_idx];
    if (v->actor_idx <= 0) return;

    v->deaths++;
    v->actor_idx = 0;
    if (g_lms_bot_lives[v_idx] > 0) g_lms_bot_lives[v_idx]--;

    if (killer_id == -1) {
        bots_award_player_kill(50, 1);
    } else if (killer_id > 0) {
        int k_idx = bots_find_by_actor(killer_id);
        if (k_idx >= 0 && k_idx != v_idx) {
            g_bots[k_idx].kills++;
            g_bots[k_idx].score += 50;
            bots_sync_roster_slot(k_idx);
        }
    }

    if (g_lms_bot_lives[v_idx] <= 0) {
        v->active = 0;
        v->respawn_at_ms = 0;
        uint8_t *e = (uint8_t *)VA_LIVE_ROSTER + v->roster_slot * PLAYER_ENTRY_STRIDE;
        *(int16_t *)(e + PE_OFF_IS_DEAD) = 1;
        bots_sync_roster_slot(v_idx);
        int rem = lms_count_survivors(NULL);
        char msg[112];
        snprintf(msg, sizeof(msg), "%s has been ELIMINATED! (%d remaining)", v->name, rem);
        bots_hud_msg(msg);
        if (!g_lms_ended && rem <= 1) {
            g_lms_ended = 1;
            bots_trigger_match_end();
        }
    } else {
        v->respawn_at_ms = bots_now_ms() + (uint32_t)g_cfg.respawn_delay_ms;
        bots_sync_roster_slot(v_idx);
    }
}

static void lms_on_player_death(int killer_actor) {
    if (killer_actor > 0) {
        int k_idx = bots_find_by_actor(killer_actor);
        if (k_idx >= 0) {
            g_bots[k_idx].kills++;
            g_bots[k_idx].score += 50;
            bots_sync_roster_slot(k_idx);
        }
    }
    if (g_lms_local_lives > 0) g_lms_local_lives--;
    if (g_lms_local_lives <= 0) {
        uint8_t *slot0 = (uint8_t *)VA_LIVE_ROSTER;
        if (slot0) *(int16_t *)(slot0 + PE_OFF_IS_DEAD) = 1;
        bots_hud_msg("You have been ELIMINATED! Match Over.");
        if (!g_lms_ended) {
            g_lms_ended = 1;
            bots_trigger_match_end();
        }
    } else {
        char msg[96];
        snprintf(msg, sizeof(msg), "You have %d %s remaining!",
                 g_lms_local_lives, g_lms_local_lives == 1 ? "life" : "lives");
        bots_hud_msg(msg);
    }
}

static void lms_on_match_end(void) {
    g_lms_staging_until_ms = 0;
    for (int i = 0; i < g_num_bots; i++) bots_sync_roster_slot(i);
    mode_copy_live_to_summary_roster();

    int last_bot = -1;
    lms_count_survivors(&last_bot);
    int local_won = (g_lms_local_lives > 0 && last_bot < 0);

    uint8_t *arena = *(uint8_t **)VA_ARENA_STATE_PTR;
    uint8_t *pctx  = *(uint8_t **)VA_PLAYER_CTX_PTR;
    if (arena && pctx) {
        engine_arena_write_begin();
        if (local_won) {
            *(uint16_t *)(arena + 0x44) = (uint16_t)(*(uint32_t *)(pctx + 0x1C));
        } else if (last_bot >= 0) {
            *(uint16_t *)(arena + 0x44) = (uint16_t)bot_player_id(&g_bots[last_bot]);
        }
        engine_arena_write_end();
    }
    if (local_won && g_cfg.winner_xp_bonus_pct > 0) {
        int sc = bots_get_local_player_score();
        int bonus = (sc * g_cfg.winner_xp_bonus_pct) / 100;
        if (bonus > 0) bots_award_player_bonus_xp(bonus);
        bots_log("LMS Winner: Local Player (%d lives left)", g_lms_local_lives);
    } else if (last_bot >= 0) {
        bots_log("LMS Winner: %s (%d lives left)", g_bots[last_bot].name, g_lms_bot_lives[last_bot]);
    }
}

static int lms_allow_mongen(void) { return 0; }

const GameModeVTable g_mode_lms = {
    "lms",
    lms_on_match_start,
    lms_on_tick,
    lms_on_actor_death,
    lms_on_player_death,
    lms_on_match_end,
    lms_allow_mongen
};
