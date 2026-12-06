#include "offline_bots.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ============================================================================
 * Native Mode #2: EggStatica (MODE_EGGS)
 *   - 10 Eggs parsed from <GRID>/WORLD.DAT [egg01..10], spawned via native
 *     engine_alloc_actor(5) + engine_init_egg(0x00432DD0) + engine_reg_actor()
 *   - Team 1 (Blue) vs Team 2 (Yellow) + optional passive Team-0 Reporter bots
 *   - Homebases detected from VA_TILE_FLAGS (0x0095A640: 1=Blue, 2=Yellow)
 *   - Syncs arena+0x4A (Blue), arena+0x48 (Neutral), arena+0x4C (Yellow)
 *   - 15s hold countdown when one team controls all 10 eggs
 * ============================================================================ */

#define MAX_EGGS            10
#define EGG_OVERHEAD_SPRITE 33 /* [image33] eggover.pcx */

typedef enum {
    EGG_LOOSE        = 0,
    EGG_CARRIED_BOT  = 1,
    EGG_CARRIED_LOC  = 2,
    EGG_BASE_BLUE    = 3,
    EGG_BASE_YELLOW  = 4,
} EggState;

typedef struct {
    int      active;
    int      actor_idx;
    EggState state;
    int      carrier_slot; /* bot index if EGG_CARRIED_BOT, else -1 */
    int      wx;
    int      wy;
    int      spawn_tx;
    int      spawn_ty;
} EggSlot;

static EggSlot  g_eggs[MAX_EGGS];
static int      g_num_eggs      = 0;
static int      g_blue_hb_tx    = 64;
static int      g_blue_hb_ty    = 64;
static int      g_yellow_hb_tx  = 64;
static int      g_yellow_hb_ty  = 64;
static int      g_local_team    = 1;
static int      g_hold_team     = 0;
static uint32_t g_hold_end_ms   = 0;
static int      g_hold_last_s   = -1;
static int      g_eggs_ended    = 0;

static void clear_local_egg_flags(void) {
    uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
    if (pctx) *(int32_t *)(pctx + 0xD8) = 0;
    uint8_t *slot0 = (uint8_t *)VA_LIVE_ROSTER;
    if (slot0) *(int16_t *)(slot0 + PE_OFF_CARRY_EGG) = 0;
}

static void set_bot_egg_visual(int bot_idx, int carrying) {
    if (bot_idx < 0 || bot_idx >= g_num_bots) return;
    BotSlot *b = &g_bots[bot_idx];
    uint8_t *e = (uint8_t *)VA_LIVE_ROSTER + b->roster_slot * PLAYER_ENTRY_STRIDE;
    *(int16_t *)(e + PE_OFF_CARRY_EGG) = (int16_t)(carrying ? 1 : 0);
    if (b->actor_idx > 0 && b->actor_idx < MAX_ACTORS) {
        uint8_t *a = actor_ptr(b->actor_idx);
        if (a) *(int16_t *)(a + ACT_OFF_OVERHEAD) = (int16_t)(carrying ? EGG_OVERHEAD_SPRITE : 0);
    }
}

static void safe_remove_egg_actor(int aidx) {
    uint8_t *a = actor_ptr(aidx);
    if (a && *(int16_t *)(a + ACT_OFF_ACTIVE) != 0 && *(int16_t *)(a + ACT_OFF_TYPE) == 5) {
        bots_remove_actor(aidx);
    }
}

static int spawn_egg_actor_at(int egg_idx, int wx, int wy) {
    int aidx = engine_alloc_actor(5);
    uint8_t *a = actor_ptr(aidx);
    if (!a) return 0;

    int wz = bots_floor_z(wx, wy, 64);
    *(int16_t *)(a + ACT_OFF_X_INT) = (int16_t)wx;
    *(int16_t *)(a + ACT_OFF_Y_INT) = (int16_t)wy;
    *(int16_t *)(a + ACT_OFF_Z_INT) = (int16_t)wz;
    *(int32_t *)(a + ACT_OFF_X_FP)  = wx << 16;
    *(int32_t *)(a + ACT_OFF_Y_FP)  = wy << 16;
    *(int32_t *)(a + ACT_OFF_Z_FP)  = wz << 16;
    engine_init_egg(aidx, (int16_t)(egg_idx + 1));
    *(int32_t *)(a + 0x158) = 1000;
    engine_reg_actor(aidx);
    if (*(int16_t *)(a + ACT_OFF_ACTIVE) == 0) {
        return 0;
    }
    return aidx;
}

static void eggs_sync_hud(int *out_blue, int *out_yellow) {
    int blue = 0, yellow = 0;
    for (int i = 0; i < g_num_eggs; i++) {
        if (!g_eggs[i].active) continue;
        if (g_eggs[i].state == EGG_BASE_BLUE) blue++;
        else if (g_eggs[i].state == EGG_BASE_YELLOW) yellow++;
    }
    int neutral = g_num_eggs - blue - yellow;
    if (neutral < 0) neutral = 0;

    uint8_t *arena = *(uint8_t **)VA_ARENA_STATE_PTR;
    if (arena) {
        engine_arena_write_begin();
        *(uint16_t *)(arena + 0x4A) = (uint16_t)blue;
        *(uint16_t *)(arena + 0x48) = (uint16_t)neutral;
        *(uint16_t *)(arena + 0x4C) = (uint16_t)yellow;
        engine_arena_write_end();
    }
    if (out_blue) *out_blue = blue;
    if (out_yellow) *out_yellow = yellow;
}

void eggs_despawn_all(int remove_actors) {
    clear_local_egg_flags();
    for (int i = 0; i < g_num_bots; i++) {
        set_bot_egg_visual(i, 0);
    }
    if (remove_actors) {
        for (int i = 0; i < MAX_EGGS; i++) {
            if (g_eggs[i].actor_idx > 0) {
                safe_remove_egg_actor(g_eggs[i].actor_idx);
            }
        }
    }
    memset(g_eggs, 0, sizeof(g_eggs));
    for (int i = 0; i < MAX_EGGS; i++) g_eggs[i].carrier_slot = -1;
    g_num_eggs = 0;
    g_hold_team = 0;
    g_hold_end_ms = 0;
    g_hold_last_s = -1;
}

static void find_homebases(void) {
    const uint8_t *tflags = (const uint8_t *)VA_TILE_FLAGS;
    int bx_sum = 0, by_sum = 0, b_cnt = 0;
    int yx_sum = 0, yy_sum = 0, y_cnt = 0;
    for (int tx = 0; tx < NAV_SIZE; tx++) {
        for (int ty = 0; ty < NAV_SIZE; ty++) {
            uint8_t f = tflags[(tx << 7) + ty];
            if (f == 1 && nav_is_walkable(tx, ty)) {
                bx_sum += tx; by_sum += ty; b_cnt++;
            } else if (f == 2 && nav_is_walkable(tx, ty)) {
                yx_sum += tx; yy_sum += ty; y_cnt++;
            }
        }
    }
    if (b_cnt > 0) {
        g_blue_hb_tx = bx_sum / b_cnt;
        g_blue_hb_ty = by_sum / b_cnt;
    } else {
        int wx = 4096, wy = 4096;
        bots_pick_droppoint(1, &wx, &wy);
        g_blue_hb_tx = wx >> 6;
        g_blue_hb_ty = wy >> 6;
    }
    if (y_cnt > 0) {
        g_yellow_hb_tx = yx_sum / y_cnt;
        g_yellow_hb_ty = yy_sum / y_cnt;
    } else {
        int wx = 4096, wy = 4096;
        bots_pick_droppoint(2, &wx, &wy);
        g_yellow_hb_tx = wx >> 6;
        g_yellow_hb_ty = wy >> 6;
    }
}

static void parse_and_spawn_eggs(void) {
    const char *grid = (const char *)VA_GRID_NAME;
    char path[128];
    snprintf(path, sizeof(path), "%s\\WORLD.DAT", (grid && grid[0]) ? grid : "GRID01");

    FILE *f = fopen(path, "r");
    int cur_egg = -1;
    int ex[MAX_EGGS], ey[MAX_EGGS];
    int has_x[MAX_EGGS], has_y[MAX_EGGS];
    memset(has_x, 0, sizeof(has_x));
    memset(has_y, 0, sizeof(has_y));

    if (f) {
        char line[256];
        while (fgets(line, sizeof(line), f)) {
            char *p = line;
            while (*p == ' ' || *p == '\t') p++;
            if (*p == '[') {
                if (_strnicmp(p, "[egg", 4) == 0 && p[4] >= '0' && p[4] <= '9') {
                    int n = atoi(p + 4);
                    cur_egg = (n >= 1 && n <= MAX_EGGS) ? (n - 1) : -1;
                } else {
                    cur_egg = -1;
                }
            } else if (cur_egg >= 0) {
                char *eq = strchr(p, '=');
                if (eq) {
                    *eq = '\0';
                    if (_strnicmp(p, "eggx", 4) == 0) { ex[cur_egg] = atoi(eq + 1); has_x[cur_egg] = 1; }
                    else if (_strnicmp(p, "eggy", 4) == 0) { ey[cur_egg] = atoi(eq + 1); has_y[cur_egg] = 1; }
                }
            }
        }
        fclose(f);
    }

    g_num_eggs = 0;
    for (int i = 0; i < MAX_EGGS; i++) {
        int tx = has_x[i] ? ex[i] : -1;
        int ty = has_y[i] ? ey[i] : -1;
        if (tx < 1 || tx >= NAV_SIZE - 1 || ty < 1 || ty >= NAV_SIZE - 1 || !nav_is_walkable(tx, ty)) {
            if (!nav_pick_random_walkable(&tx, &ty)) continue;
        }
        int wx = (tx << 6) + 32;
        int wy = (ty << 6) + 32;
        int aidx = spawn_egg_actor_at(i, wx, wy);
        if (aidx > 0) {
            EggSlot *eg = &g_eggs[g_num_eggs++];
            eg->active       = 1;
            eg->actor_idx    = aidx;
            eg->state        = EGG_LOOSE;
            eg->carrier_slot = -1;
            eg->wx           = wx;
            eg->wy           = wy;
            eg->spawn_tx     = tx;
            eg->spawn_ty     = ty;
        }
    }
    bots_log("EggStatica: spawned %d eggs (Blue HB=%d,%d, Yellow HB=%d,%d)",
             g_num_eggs, g_blue_hb_tx, g_blue_hb_ty, g_yellow_hb_tx, g_yellow_hb_ty);
}

int eggs_bot_is_carrying(int bot_idx) {
    if (g_cfg.mode != MODE_EGGS || bot_idx < 0 || bot_idx >= g_num_bots) return 0;
    for (int i = 0; i < g_num_eggs; i++) {
        if (g_eggs[i].active && g_eggs[i].state == EGG_CARRIED_BOT && g_eggs[i].carrier_slot == bot_idx) {
            return 1;
        }
    }
    return 0;
}

static int bot_carrying_egg(int bot_idx) {
    for (int i = 0; i < g_num_eggs; i++) {
        if (g_eggs[i].active && g_eggs[i].state == EGG_CARRIED_BOT && g_eggs[i].carrier_slot == bot_idx) {
            return i;
        }
    }
    return -1;
}

static int local_carrying_egg(void) {
    for (int i = 0; i < g_num_eggs; i++) {
        if (g_eggs[i].active && g_eggs[i].state == EGG_CARRIED_LOC) return i;
    }
    return -1;
}

static int is_in_team_homebase(int team, int wx, int wy) {
    int tx = wx >> 6, ty = wy >> 6;
    if (tx >= 0 && tx < NAV_SIZE && ty >= 0 && ty < NAV_SIZE) {
        if (((const uint8_t *)VA_TILE_FLAGS)[(tx << 7) + ty] == (uint8_t)team) return 1;
    }
    int hb_wx = ((team == 1 ? g_blue_hb_tx : g_yellow_hb_tx) << 6) + 32;
    int hb_wy = ((team == 1 ? g_blue_hb_ty : g_yellow_hb_ty) << 6) + 32;
    int dx = wx - hb_wx, dy = wy - hb_wy;
    return (dx * dx + dy * dy <= 96 * 96);
}

int eggs_get_bot_objective(int bot_idx, const BotSlot *b, int bx, int by, int *out_tx, int *out_ty) {
    if (g_cfg.mode != MODE_EGGS || !b || b->role == 2 || g_num_eggs <= 0) return 0;

    /* 1. If carrying an egg -> return straight to own homebase! */
    if (bot_carrying_egg(bot_idx) >= 0) {
        if (out_tx) *out_tx = (b->team_id == 1) ? g_blue_hb_tx : g_yellow_hb_tx;
        if (out_ty) *out_ty = (b->team_id == 1) ? g_blue_hb_ty : g_yellow_hb_ty;
        return 1;
    }

    /* 2. At most 1 Base Defender per team (only once team holds >= 1 egg), never stack teammates in base */
    int first_team_slot = -1;
    int team_eggs = 0;
    EggState own_base = (b->team_id == 1) ? EGG_BASE_BLUE : EGG_BASE_YELLOW;
    for (int j = 0; j < g_num_bots; j++) {
        if (g_bots[j].active && g_bots[j].role != 2 && g_bots[j].team_id == b->team_id) {
            first_team_slot = j;
            break;
        }
    }
    for (int i = 0; i < g_num_eggs; i++) {
        if (g_eggs[i].active && g_eggs[i].state == own_base) team_eggs++;
    }
    if (bot_idx == first_team_slot && team_eggs > 0) {
        if (out_tx) *out_tx = (b->team_id == 1) ? g_blue_hb_tx : g_yellow_hb_tx;
        if (out_ty) *out_ty = (b->team_id == 1) ? g_blue_hb_ty : g_yellow_hb_ty;
        return 1;
    }

    /* 3. Egg Runner: seek nearest loose or enemy-base egg */
    EggState enemy_base = (b->team_id == 1) ? EGG_BASE_YELLOW : EGG_BASE_BLUE;
    int best_d2 = 0x7FFFFFFF;
    int best_tx = -1, best_ty = -1;
    for (int i = 0; i < g_num_eggs; i++) {
        EggSlot *eg = &g_eggs[i];
        if (!eg->active) continue;
        if (eg->state != EGG_LOOSE && eg->state != enemy_base) continue;
        int dx = eg->wx - bx, dy = eg->wy - by;
        int d2 = dx * dx + dy * dy;
        if (d2 < best_d2) {
            best_d2 = d2;
            best_tx = eg->wx >> 6;
            best_ty = eg->wy >> 6;
        }
    }
    if (best_tx >= 0) {
        if (out_tx) *out_tx = best_tx;
        if (out_ty) *out_ty = best_ty;
        return 1;
    }
    return 0;
}

static void eggs_build_roster(void) {
    uint8_t *ch = *(uint8_t **)VA_CHAR_PTR;
    int local_role = ch ? *(int32_t *)(ch + 0x7C) : 0;
    g_local_team = (local_role == 2) ? 0 : 1;

    int combat_bots = g_cfg.bot_count;
    if (combat_bots < 2) combat_bots = 2;
    int n_rep = g_cfg.reporter_count;
    if (n_rep < 0) n_rep = 0;
    if (n_rep > MAX_BOTS - 2) n_rep = MAX_BOTS - 2;
    if (combat_bots + n_rep > MAX_BOTS) {
        combat_bots = MAX_BOTS - n_rep;
    }
    /* Guarantee exact even teams (N vs N including the local player) */
    if (g_local_team != 0) {
        if ((combat_bots & 1) == 0) {
            if (combat_bots + n_rep < MAX_BOTS) combat_bots++;
            else if (combat_bots > 1) combat_bots--;
        }
    } else {
        if ((combat_bots & 1) != 0) {
            if (combat_bots + n_rep < MAX_BOTS) combat_bots++;
            else if (combat_bots > 2) combat_bots--;
        }
    }

    int blue_need   = (g_local_team == 1) ? ((combat_bots - 1) / 2) : (combat_bots / 2);
    int yellow_need = combat_bots - blue_need;

    g_num_bots = 0;
    int allowed[3] = { 0, 1, 3 };
    mode_append_weighted_bots(blue_need, 1, allowed, 3);
    mode_append_weighted_bots(yellow_need, 2, allowed, 3);
    mode_append_reporters(n_rep);
}

static void eggs_on_match_start(void) {
    eggs_despawn_all(0);
    bots_clear_roster();
    g_eggs_ended = 0;
    eggs_build_roster();

    uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
    if (pctx) {
        *(int32_t *)(pctx + 0xD4) = g_local_team;
        *(int32_t *)(pctx + 0xD8) = 0;
    }
    uint8_t *slot0 = (uint8_t *)VA_LIVE_ROSTER;
    if (slot0) {
        *(int16_t *)(slot0 + PE_OFF_TEAM)      = (int16_t)g_local_team;
        *(int16_t *)(slot0 + PE_OFF_CARRY_EGG) = 0;
    }

    find_homebases();
    parse_and_spawn_eggs();

    uint8_t *arena = *(uint8_t **)VA_ARENA_STATE_PTR;
    if (arena) {
        engine_arena_write_begin();
        arena[0x03] = 2; /* EggStatica */
        *(uint16_t *)(arena + 0x44) = 0;
        engine_arena_write_end();
    }
    eggs_sync_hud(NULL, NULL);

    for (int i = 0; i < g_num_bots; i++) {
        bots_sync_roster_slot(i);
        bots_spawn_slot(i, i);
        bots_sync_roster_slot(i);
    }

    if (g_cfg.kill_feed) {
        char msg[112];
        snprintf(msg, sizeof(msg), "EggStatica: Capture all %d eggs & hold 15s to win!", g_num_eggs);
        bots_hud_msg(msg);
    }
}

static void eggs_on_tick(uint32_t now_ms) {
    mode_tick_respawns(now_ms);
    if (g_eggs_ended || g_num_eggs <= 0) return;

    uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
    uint8_t *ch   = *(uint8_t **)VA_CHAR_PTR;
    int local_alive = (pctx && ch && *(int32_t *)(pctx + 0xDC) == 0 && *(int32_t *)(ch + 0x7C) != 2 && g_local_team != 0);
    int px = local_alive ? *(int32_t *)(pctx + 0x20) : 0;
    int py = local_alive ? *(int32_t *)(pctx + 0x24) : 0;
    int changed = 0;

    /* 1. Local player pickup & delivery */
    if (local_alive) {
        int loc_egg = local_carrying_egg();
        if (loc_egg >= 0) {
            if (is_in_team_homebase(g_local_team, px, py)) {
                EggSlot *eg = &g_eggs[loc_egg];
                eg->state = (g_local_team == 1) ? EGG_BASE_BLUE : EGG_BASE_YELLOW;
                eg->wx = px;
                eg->wy = py;
                eg->actor_idx = spawn_egg_actor_at(loc_egg, px, py);
                clear_local_egg_flags();
                engine_award_score(50);
                bots_play_spatial_sfx(px, py, SFX_PICKUP, 512);
                bots_hud_msg("You delivered an Egg to Base! (+50 pts)");
                changed = 1;
            }
        } else {
            EggState enemy_base = (g_local_team == 1) ? EGG_BASE_YELLOW : EGG_BASE_BLUE;
            for (int i = 0; i < g_num_eggs; i++) {
                EggSlot *eg = &g_eggs[i];
                if (!eg->active || (eg->state != EGG_LOOSE && eg->state != enemy_base)) continue;
                int dx = px - eg->wx, dy = py - eg->wy;
                if (dx * dx + dy * dy <= 56 * 56) {
                    safe_remove_egg_actor(eg->actor_idx);
                    eg->actor_idx = 0;
                    eg->state = EGG_CARRIED_LOC;
                    eg->carrier_slot = -1;
                    *(int32_t *)(pctx + 0xD8) = 1;
                    *(int16_t *)((uint8_t *)VA_LIVE_ROSTER + PE_OFF_CARRY_EGG) = 1;
                    bots_play_spatial_sfx(px, py, SFX_PICKUP, 512);
                    bots_hud_msg("Picked up an Egg! Return to your team base!");
                    changed = 1;
                    break;
                }
            }
        }
    }

    /* 2. Bot pickup & delivery */
    for (int i = 0; i < g_num_bots; i++) {
        BotSlot *b = &g_bots[i];
        if (!b->active || b->role == 2 || b->actor_idx <= 0) continue;
        uint8_t *a = actor_ptr(b->actor_idx);
        if (!a || *(int16_t *)(a + ACT_OFF_ACTIVE) == 0 || *(int16_t *)(a + ACT_OFF_CUR_HITS) <= 0) continue;
        int bx = (uint16_t)(*(int16_t *)(a + ACT_OFF_X_INT));
        int by = (uint16_t)(*(int16_t *)(a + ACT_OFF_Y_INT));

        int ce = bot_carrying_egg(i);
        if (ce >= 0) {
            if (is_in_team_homebase(b->team_id, bx, by)) {
                EggSlot *eg = &g_eggs[ce];
                eg->state = (b->team_id == 1) ? EGG_BASE_BLUE : EGG_BASE_YELLOW;
                eg->carrier_slot = -1;
                eg->wx = bx;
                eg->wy = by;
                eg->actor_idx = spawn_egg_actor_at(ce, bx, by);
                set_bot_egg_visual(i, 0);
                b->goal_tx = -1; /* Immediately leave base to fetch the next egg */
                b->goal_until_ms = 0;
                b->score += 50;
                bots_sync_roster_slot(i);
                bots_play_spatial_sfx(bx, by, SFX_PICKUP, 512);
                if (g_cfg.kill_feed) {
                    char msg[96];
                    snprintf(msg, sizeof(msg), "%s delivered an Egg to %s Base!",
                             b->name, b->team_id == 1 ? "Blue" : "Yellow");
                    bots_hud_msg(msg);
                }
                changed = 1;
            }
        } else {
            EggState enemy_base = (b->team_id == 1) ? EGG_BASE_YELLOW : EGG_BASE_BLUE;
            for (int e = 0; e < g_num_eggs; e++) {
                EggSlot *eg = &g_eggs[e];
                if (!eg->active || (eg->state != EGG_LOOSE && eg->state != enemy_base)) continue;
                int dx = bx - eg->wx, dy = by - eg->wy;
                if (dx * dx + dy * dy <= 56 * 56) {
                    safe_remove_egg_actor(eg->actor_idx);
                    eg->actor_idx = 0;
                    eg->state = EGG_CARRIED_BOT;
                    eg->carrier_slot = i;
                    set_bot_egg_visual(i, 1);
                    bots_play_spatial_sfx(bx, by, SFX_PICKUP, 512);
                    changed = 1;
                    break;
                }
            }
        }
    }

    /* 3. Sync HUD & 15s all-eggs hold countdown */
    int blue = 0, yellow = 0;
    if (changed) {
        eggs_sync_hud(&blue, &yellow);
    } else {
        for (int i = 0; i < g_num_eggs; i++) {
            if (!g_eggs[i].active) continue;
            if (g_eggs[i].state == EGG_BASE_BLUE) blue++;
            else if (g_eggs[i].state == EGG_BASE_YELLOW) yellow++;
        }
    }

    int leader = (blue >= g_num_eggs) ? 1 : (yellow >= g_num_eggs ? 2 : 0);
    if (leader != g_hold_team) {
        g_hold_team = leader;
        g_hold_last_s = -1;
        if (leader != 0) {
            g_hold_end_ms = now_ms + 15000u;
            char msg[112];
            snprintf(msg, sizeof(msg), "%s Team has ALL %d Eggs! Hold 15s to win!",
                     leader == 1 ? "Blue" : "Yellow", g_num_eggs);
            bots_hud_msg(msg);
        } else {
            g_hold_end_ms = 0;
        }
    } else if (leader != 0) {
        int rem_ms = (int)(g_hold_end_ms - now_ms);
        if (rem_ms <= 0) {
            g_eggs_ended = 1;
            bots_trigger_match_end();
        } else {
            int rem_s = (rem_ms + 999) / 1000;
            if ((rem_s == 10 || rem_s == 5) && rem_s != g_hold_last_s) {
                g_hold_last_s = rem_s;
                char msg[96];
                snprintf(msg, sizeof(msg), "%s Team wins in %d seconds!",
                         leader == 1 ? "Blue" : "Yellow", rem_s);
                bots_hud_msg(msg);
            }
        }
    }
}

static void eggs_on_actor_death(int victim_actor, int killer_id) {
    int v_idx = bots_find_by_actor(victim_actor);
    if (v_idx < 0) return;
    BotSlot *v = &g_bots[v_idx];
    if (v->actor_idx <= 0) return;

    /* Drop carried egg at death coordinates */
    int ce = bot_carrying_egg(v_idx);
    if (ce >= 0) {
        uint8_t *va = actor_ptr(victim_actor);
        int dx = va ? (uint16_t)(*(int16_t *)(va + ACT_OFF_X_INT)) : ((g_eggs[ce].spawn_tx << 6) + 32);
        int dy = va ? (uint16_t)(*(int16_t *)(va + ACT_OFF_Y_INT)) : ((g_eggs[ce].spawn_ty << 6) + 32);
        g_eggs[ce].state = EGG_LOOSE;
        g_eggs[ce].carrier_slot = -1;
        g_eggs[ce].wx = dx;
        g_eggs[ce].wy = dy;
        g_eggs[ce].actor_idx = spawn_egg_actor_at(ce, dx, dy);
        set_bot_egg_visual(v_idx, 0);
        eggs_sync_hud(NULL, NULL);
    }

    v->deaths++;
    v->actor_idx = 0;
    v->respawn_at_ms = bots_now_ms() + (uint32_t)g_cfg.respawn_delay_ms;
    bots_sync_roster_slot(v_idx);

    if (killer_id == -1) {
        if (v->role == 2) {
            bots_award_player_kill(-100, 0);
        } else if (g_local_team != 0 && v->team_id != g_local_team) {
            bots_award_player_kill(50, 1);
        }
    } else if (killer_id > 0) {
        int k_idx = bots_find_by_actor(killer_id);
        if (k_idx >= 0 && k_idx != v_idx) {
            BotSlot *k = &g_bots[k_idx];
            if (v->role == 2) {
                k->score -= 100;
                if (k->score < 0) k->score = 0;
            } else {
                k->kills++;
                k->score += 50;
            }
            bots_sync_roster_slot(k_idx);
        }
    }
}

static void eggs_on_player_death(int killer_actor) {
    int loc_egg = local_carrying_egg();
    if (loc_egg >= 0) {
        uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
        int dx = pctx ? *(int32_t *)(pctx + 0x20) : ((g_eggs[loc_egg].spawn_tx << 6) + 32);
        int dy = pctx ? *(int32_t *)(pctx + 0x24) : ((g_eggs[loc_egg].spawn_ty << 6) + 32);
        g_eggs[loc_egg].state = EGG_LOOSE;
        g_eggs[loc_egg].carrier_slot = -1;
        g_eggs[loc_egg].wx = dx;
        g_eggs[loc_egg].wy = dy;
        g_eggs[loc_egg].actor_idx = spawn_egg_actor_at(loc_egg, dx, dy);
        clear_local_egg_flags();
        eggs_sync_hud(NULL, NULL);
        bots_hud_msg("You dropped the Egg!");
    }
    if (killer_actor > 0) {
        int k_idx = bots_find_by_actor(killer_actor);
        if (k_idx >= 0) {
            if (g_local_team == 0) {
                g_bots[k_idx].score -= 100;
                if (g_bots[k_idx].score < 0) g_bots[k_idx].score = 0;
            } else {
                g_bots[k_idx].kills++;
                g_bots[k_idx].score += 50;
            }
            bots_sync_roster_slot(k_idx);
        }
    }
}

static void eggs_on_match_end(void) {
    int blue = 0, yellow = 0;
    eggs_sync_hud(&blue, &yellow);
    int win_team = (blue > yellow) ? 1 : (yellow > blue ? 2 : 0);

    for (int i = 0; i < g_num_bots; i++) bots_sync_roster_slot(i);
    mode_copy_live_to_summary_roster();

    uint8_t *arena = *(uint8_t **)VA_ARENA_STATE_PTR;
    if (arena) {
        uint32_t banner_code = (win_team == 1) ? 3u : (win_team == 2 ? 4u : 0u);
        engine_arena_write_begin();
        *(uint32_t *)(arena + 0x88) = banner_code;
        engine_arena_write_end();
    }
    int local_won = (win_team != 0 && win_team == g_local_team);
    if (local_won && g_cfg.winner_xp_bonus_pct > 0) {
        int sc = bots_get_local_player_score();
        int bonus = (sc * g_cfg.winner_xp_bonus_pct) / 100;
        if (bonus > 0) bots_award_player_bonus_xp(bonus);
    }
    bots_log("EggStatica End: Blue=%d Yellow=%d Winner=%s",
             blue, yellow, win_team == 1 ? "Blue" : (win_team == 2 ? "Yellow" : "Draw"));
    eggs_despawn_all(1);
}

static int eggs_allow_mongen(void) { return 0; }

const GameModeVTable g_mode_eggs = {
    "eggs",
    eggs_on_match_start,
    eggs_on_tick,
    eggs_on_actor_death,
    eggs_on_player_death,
    eggs_on_match_end,
    eggs_allow_mongen
};
