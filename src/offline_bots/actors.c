#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "offline_bots.h"

/* ============================================================================
 * Nametag Slot 0 Reservation & Safe Helpers
 * ============================================================================ */
void bots_reserve_nametag_slot0(void) {
    /* 0x004D32D0[0] = 1 reserves slot 0 so valid live nametags are strictly 1..63
     * and 0 unambiguously means "no nametag / pool exhausted". */
    *(uint8_t *)0x004D32D0 = 1;
}

void bots_free_actor_nametag(int actor_idx) {
    uint8_t *a = actor_ptr(actor_idx);
    if (!a) return;
    int16_t slot = *(int16_t *)(a + ACT_OFF_NAMETAG);
    if (slot > 0 && slot < 64) {
        engine_free_nametag((int)slot);
    }
    *(int16_t *)(a + ACT_OFF_NAMETAG) = 0;
}

int16_t bots_set_nametag(int actor_idx, const char *text, int color_slot) {
    uint8_t *a = actor_ptr(actor_idx);
    if (!a || !text) return 0;
    bots_free_actor_nametag(actor_idx);
    unsigned idx = (unsigned)color_slot % 5u;
    int8_t color_byte = ((const int8_t *)0x0049BFB0)[idx];
    int16_t slot = engine_make_nametag(text, (int)color_byte);
    *(int16_t *)(a + ACT_OFF_NAMETAG) = slot;
    return slot;
}

static int8_t g_actor_to_bot[MAX_ACTORS];

/* ============================================================================
 * Native Player Roster (0x0072d288) & Actor Spawning (0x007f5870)
 * ============================================================================ */
void bots_clear_roster(void) {
    memset(g_actor_to_bot, -1, sizeof(g_actor_to_bot));
    uint8_t *base = (uint8_t *)VA_LIVE_ROSTER;
    for (int s = 1; s <= MAX_BOTS + 2; s++) {
        uint8_t *e = base + s * PLAYER_ENTRY_STRIDE;
        memset(e, 0, PLAYER_ENTRY_STRIDE);
        *(int16_t *)(e + PE_OFF_ID) = -1;
    }
    *(int32_t *)VA_MAX_PLAYER_IDX = 0;
}

void bots_sync_roster_slot(int idx) {
    if (idx < 0 || idx >= g_num_bots) return;
    BotSlot *b = &g_bots[idx];
    uint8_t *e = (uint8_t *)VA_LIVE_ROSTER + b->roster_slot * PLAYER_ENTRY_STRIDE;

    /* Current arena ID required by ReporterCam switcher @ 0x00447984 (20 entries, stride 168) */
    int32_t cur_arena_idx = *(int32_t *)0x004D418C;
    int16_t cur_arena_id = (cur_arena_idx >= 0 && cur_arena_idx < 20)
                         ? *(int16_t *)(0x0072B5B8 + cur_arena_idx * 168)
                         : 0;
    int16_t pid = (int16_t)bot_player_id(b);

    *(int16_t *)(e + PE_OFF_ID)     = pid;
    memset(e + PE_OFF_NAME, 0, 20);
    strncpy((char *)(e + PE_OFF_NAME), b->name, 19);
    *(int16_t *)(e + PE_OFF_DEATHS) = (int16_t)b->deaths;
    *(int16_t *)(e + PE_OFF_KILLS)  = (int16_t)b->kills;
    *(int16_t *)(e + PE_OFF_SCORE)  = (int16_t)b->score;
    *(int16_t *)(e + PE_OFF_ARENA)  = cur_arena_id;
    *(int16_t *)(e + PE_OFF_TEAM)   = (int16_t)(!bots_is_team_mode() ? 0 : (int)((unsigned)b->team_id % 5u));
    *(int16_t *)(e + PE_OFF_ROLE)   = (int16_t)b->role;
    int16_t cam_pid = 0;
    if (b->role == 2) {
        if (b->film_target_pid == -1) {
            uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
            cam_pid = pctx ? (int16_t)(*(uint32_t *)(pctx + 0x1C)) : pid;
        } else if (b->film_target_pid > 0) {
            cam_pid = (int16_t)b->film_target_pid;
        } else {
            cam_pid = pid;
        }
    }
    *(int16_t *)(e + PE_OFF_ACTOR)  = cam_pid;
    *(char *)(e + PE_OFF_SQUAD)     = '\0';

    int32_t cur_max = *(int32_t *)VA_MAX_PLAYER_IDX;
    if (b->roster_slot > cur_max) {
        *(int32_t *)VA_MAX_PLAYER_IDX = b->roster_slot;
    }
}

void bots_pick_droppoint(int team_id, int *out_x, int *out_y) {
    int32_t *dx = (int32_t *)VA_DROPPOINTS_X;
    int32_t *dy = (int32_t *)VA_DROPPOINTS_Y;
    int32_t n_drops = *(int32_t *)VA_NUM_DROPPOINTS;
    if (n_drops <= 0 || n_drops > MAX_DROPPOINTS) n_drops = MAX_DROPPOINTS;
    int valid[MAX_DROPPOINTS];
    int n = 0;
    for (int i = 0; i < n_drops; i++) {
        if (dx[i] > 0 && dy[i] > 0 && dx[i] < NAV_SIZE && dy[i] < NAV_SIZE) {
            valid[n++] = i;
        }
    }
    if (n == 0) {
        *out_x = 3200;
        *out_y = 3200;
        return;
    }

    int cand[MAX_DROPPOINTS];
    int n_cand = 0;
    if (bots_is_team_mode() && (team_id == 1 || team_id == 2) && n >= 4) {
        int min_x = 999, max_x = -1, min_y = 999, max_y = -1;
        for (int k = 0; k < n; k++) {
            int i = valid[k];
            if (dx[i] < min_x) min_x = dx[i];
            if (dx[i] > max_x) max_x = dx[i];
            if (dy[i] < min_y) min_y = dy[i];
            if (dy[i] > max_y) max_y = dy[i];
        }
        int use_x = (max_x - min_x) >= (max_y - min_y);
        int mid = use_x ? (min_x + max_x) / 2 : (min_y + max_y) / 2;
        for (int k = 0; k < n; k++) {
            int i = valid[k];
            int coord = use_x ? dx[i] : dy[i];
            if ((team_id == 1 && coord <= mid) || (team_id == 2 && coord >= mid)) {
                cand[n_cand++] = i;
            }
        }
    }
    if (n_cand == 0) {
        for (int k = 0; k < n; k++) cand[k] = valid[k];
        n_cand = n;
    }

    uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
    int px = pctx ? *(int32_t *)(pctx + 0x20) : -99999;
    int py = pctx ? *(int32_t *)(pctx + 0x24) : -99999;
    int pteam = pctx ? *(int32_t *)(pctx + 0xD4) : 0;

    int min_enemy_d2[MAX_DROPPOINTS];
    int safe_open[MAX_DROPPOINTS], n_safe_open = 0;
    int safe[MAX_DROPPOINTS];
    int n_safe = 0;
    int best_idx = cand[0];
    int best_d2 = -1;

    for (int k = 0; k < n_cand; k++) {
        int i = cand[k];
        int cx = (dx[i] << 6) + 32;
        int cy = (dy[i] << 6) + 32;

        int md2 = 0x7FFFFFFF;
        int ally_occ = 0;
        if (pctx && (!bots_is_team_mode() || team_id != pteam)) {
            int ex = cx - px, ey = cy - py;
            int d2 = ex * ex + ey * ey;
            if (d2 < md2) md2 = d2;
        }
        for (int j = 0; j < g_num_bots; j++) {
            uint8_t *a = g_bots[j].active ? actor_ptr(g_bots[j].actor_idx) : NULL;
            if (!a) continue;
            int ex = cx - (uint16_t)(*(int16_t *)(a + ACT_OFF_X_INT));
            int ey = cy - (uint16_t)(*(int16_t *)(a + ACT_OFF_Y_INT));
            int d2 = ex * ex + ey * ey;
            if (d2 < 96 * 96) ally_occ = 1;
            if (bots_is_team_mode() && g_bots[j].team_id == team_id) continue;
            if (d2 < md2) md2 = d2;
        }

        min_enemy_d2[k] = md2;
        if (md2 > best_d2) {
            best_d2 = md2;
            best_idx = i;
        }
        if (md2 >= 320 * 320) {
            safe[n_safe++] = i;
            if (!ally_occ) safe_open[n_safe_open++] = i;
        }
    }

    int pick;
    if (n_safe_open > 0) {
        pick = safe_open[rand() % n_safe_open];
    } else if (n_safe > 0) {
        pick = safe[rand() % n_safe];
    } else {
        int second_idx = best_idx, second_d2 = -1;
        for (int k = 0; k < n_cand; k++) {
            if (cand[k] != best_idx && min_enemy_d2[k] > second_d2) {
                second_d2 = min_enemy_d2[k];
                second_idx = cand[k];
            }
        }
        pick = ((rand() & 1) && second_d2 >= 0) ? second_idx : best_idx;
    }

    *out_x = (dx[pick] << 6) + 16 + (rand() % 32);
    *out_y = (dy[pick] << 6) + 16 + (rand() % 32);
}

int bots_spawn_slot(int idx, int drop_hint) {
    (void)drop_hint;
    if (idx < 0 || idx >= g_num_bots) return 0;
    BotSlot *b = &g_bots[idx];

    int sx = 0, sy = 0;
    bots_pick_droppoint(b->team_id, &sx, &sy);

    int actor = engine_alloc_actor(2);
    uint8_t *a = actor_ptr(actor);
    if (!a) {
        bots_log("WARNING: alloc_actor failed for bot %s (got %d)", b->name, actor);
        return 0;
    }

    *(int16_t *)(a + ACT_OFF_X_INT) = (int16_t)sx;
    *(int16_t *)(a + ACT_OFF_Y_INT) = (int16_t)sy;
    *(int32_t *)(a + ACT_OFF_X_FP)  = sx << 16;
    *(int32_t *)(a + ACT_OFF_Y_FP)  = sy << 16;
    *(int32_t *)(a + ACT_OFF_UID)   = bot_player_id(b);

    engine_init_monster(actor, b->monster_template);
    *(int32_t *)(a + ACT_OFF_UID) = bot_player_id(b);

    if (b->max_hits > 0) {
        *(int16_t *)(a + ACT_OFF_MAX_HITS) = (int16_t)b->max_hits;
        *(int16_t *)(a + ACT_OFF_CUR_HITS) = (int16_t)b->max_hits;
    }
    if (b->max_velocity > 0) {
        *(int16_t *)(a + ACT_OFF_MAX_VEL) = (int16_t)b->max_velocity;
    }
    if (b->image_id > 0) {
        *(int16_t *)(a + ACT_OFF_IMAGE) = (int16_t)b->image_id;
    }
    *(int16_t *)(a + ACT_OFF_SPELL) = (int16_t)b->primary_spell;
    *(int16_t *)(a + ACT_OFF_TEAM)  = (int16_t)b->team_id;

    int color_slot = bots_is_team_mode() ? (int)((unsigned)b->team_id % 5u) : (b->role == 2 ? 0 : 2);
    int8_t color_byte = ((const int8_t *)0x0049BFB0)[(unsigned)color_slot % 5u];
    *(int16_t *)(a + ACT_OFF_NAMETAG) = engine_make_nametag(b->name, (int)color_byte);

    engine_reg_actor(actor);

    b->actor_idx = actor;
    b->breath_charges = 6;
    b->next_breath_ms = 0;
    b->next_swap_ms = 0;
    b->spawn_protect_until_ms = bots_now_ms() + 1500;
    b->last_x = (int16_t)sx;
    b->last_y = (int16_t)sy;
    b->next_stuck_ms = 0;
    b->stuck_strikes = 0;
    if (b->role != 3 || g_cfg.mode != MODE_EFNY) {
        b->fish_mask = 0;
    }
    if (b->role == 3 && b->growth_stage > 0 && b->growth_stage <= 2) {
        int16_t boosted_hp = (int16_t)(*(int16_t *)(a + ACT_OFF_MAX_HITS) + 50 * b->growth_stage);
        *(int16_t *)(a + ACT_OFF_MAX_HITS) = boosted_hp;
        *(int16_t *)(a + ACT_OFF_CUR_HITS) = boosted_hp;
        *(int16_t *)(a + ACT_OFF_MAX_VEL)  = (int16_t)(*(int16_t *)(a + ACT_OFF_MAX_VEL) + 10 * b->growth_stage);
        bots_scale_actor(actor, b->growth_stage, 0, 1);
    }
    b->prev_hp = *(int16_t *)(a + ACT_OFF_CUR_HITS);
    g_actor_to_bot[actor] = (int8_t)idx;
    nav_clear_bot_los(idx);
    brain_on_bot_spawn(idx, bots_now_ms());
    return actor;
}

int bots_find_by_actor(int actor_idx) {
    if (actor_idx <= 0 || actor_idx >= MAX_ACTORS) return -1;
    int s = (int)g_actor_to_bot[actor_idx];
    if (s >= 0 && s < g_num_bots && g_bots[s].active && g_bots[s].actor_idx == actor_idx) {
        return s;
    }
    return -1;
}

void bots_clear_actor_lut(int actor_idx) {
    if (actor_idx > 0 && actor_idx < MAX_ACTORS) {
        g_actor_to_bot[actor_idx] = -1;
    }
}

static void despawn_single_managed_actor(int aidx) {
    uint8_t *a = actor_ptr(aidx);
    if (!a) return;
    if (*(int16_t *)(a + ACT_OFF_ACTIVE) == 0) return;
    if (*(int16_t *)(a + ACT_OFF_TYPE) != 2) return;
    if (*(int32_t *)(a + ACT_OFF_UID) < BOT_ID_BASE) return;

    *(int16_t *)(a + ACT_OFF_CUR_HITS)  = 0;
    *(int16_t *)(a + ACT_OFF_ATTACKER)  = 0;
    *(int16_t *)(a + ACT_OFF_IS_FILMED) = 0;
    bots_free_actor_nametag(aidx);
    bots_remove_actor(aidx);
}

void bots_despawn_managed_actor(int aidx) {
    bots_clear_actor_lut(aidx);
    int32_t saved_mg[64];
    memcpy(saved_mg, (const void *)VA_MONGEN_COUNTS, sizeof(saved_mg));
    despawn_single_managed_actor(aidx);
    memcpy((void *)VA_MONGEN_COUNTS, saved_mg, sizeof(saved_mg));
}

void bots_despawn_all(void) {
    *(int32_t *)0x0076C9E0 = 0;
    *(int32_t *)0x0076C9E4 = 0;
    /* Save VA_MONGEN_COUNTS[1..63] around managed-bot eng_remove_actor calls so
     * native mongen counters are never undercounted or decremented below 0. */
    int32_t saved_mg[64];
    memcpy(saved_mg, (const void *)VA_MONGEN_COUNTS, sizeof(saved_mg));

    for (int i = 0; i < g_num_bots; i++) {
        int aidx = g_bots[i].actor_idx;
        if (aidx > 0 && aidx < MAX_ACTORS) {
            despawn_single_managed_actor(aidx);
        }
        g_bots[i].actor_idx = 0;
    }

    int32_t limit = *(int32_t *)VA_TOTAL_ACTORS;
    if (limit < 0) limit = 0;
    if (limit > MAX_ACTORS) limit = MAX_ACTORS;
    for (int aidx = 1; aidx < limit; aidx++) {
        despawn_single_managed_actor(aidx);
    }

    memcpy((void *)VA_MONGEN_COUNTS, saved_mg, sizeof(saved_mg));
    memset(g_actor_to_bot, -1, sizeof(g_actor_to_bot));

    g_num_bots = 0;
    *(int32_t *)0x006F748C = 0;
    *(int32_t *)0x006F7490 = 0;
    *(int32_t *)0x006F74E8 = 0;
    *(int32_t *)0x006F7498 = 0;
    *(int32_t *)0x0076C9E0 = 0;
}

void bots_dump_debug_state(uint32_t now_ms) {
    int32_t total_actors = *(int32_t *)0x00741AFC;
    bots_log("=== F8 DEBUG DUMP (t=%u ms, total_actors=%d, film_actor=%d) ===",
             now_ms, total_actors, *(int32_t *)0x006F748C);
    for (int i = 0; i < g_num_bots; i++) {
        BotSlot *b = &g_bots[i];
        uint8_t *a = b->active ? actor_ptr(b->actor_idx) : NULL;
        if (!a) {
            bots_log("  [%02d] %-14s DEAD (respawn_at=%u)", i, b->name, b->respawn_at_ms);
            continue;
        }
        int bx = (uint16_t)(*(int16_t *)(a + ACT_OFF_X_INT));
        int by = (uint16_t)(*(int16_t *)(a + ACT_OFF_Y_INT));
        int bz = *(int16_t *)(a + ACT_OFF_Z_INT);
        int tx = bx >> 6;
        int ty = by >> 6;
        uint8_t tflag = (tx >= 0 && tx < 128 && ty >= 0 && ty < 128)
                      ? ((const uint8_t *)0x0095A640)[(tx << 7) + ty] : 0xFF;
        int fz = bots_floor_z(bx, by, bz);
        int cz = bots_ceil_z(bx, by);
        int hp = *(int16_t *)(a + ACT_OFF_CUR_HITS);
        int tgt = *(int16_t *)(a + ACT_OFF_ATTACKER);
        bots_log("  [%02d] %-14s a=%d r=%d t=%d hp=%d pos=(%d,%d,%d) tile=(%d,%d) flag=0x%02x fz=%d cz=%d tgt=%d",
                 i, b->name, b->actor_idx, b->role, b->team_id, hp, bx, by, bz, tx, ty, tflag, fz, cz, tgt);
    }
    bots_hud_msg("Debug dump written to offline_bots.log");
}
