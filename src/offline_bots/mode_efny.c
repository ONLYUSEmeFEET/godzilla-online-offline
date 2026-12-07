#include "offline_bots.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ============================================================================
 * Escape From New York (MODE_EFNY) + Godzilla Growth Mechanic
 *   Team 1 (Blue)   = Humans (Soldiers + Scientists) -> win at kill_limit Godzilla kills
 *   Team 2 (Yellow) = Baby Godzillas -> eat 4 fish colors to grow (Stages 1->2->3) & Escape!
 *                     Win at escape_limit freed Godzillas.
 *   Team 0 (Neutral)= Passive Reporters (-100 penalty for killing)
 * ============================================================================ */

/* 12 DLL grow fish (3 sets of 4 colors) + 4 DLL heal fish so larger EFNY lobbies scale fairly */
#define EFNY_MAX_FISH     16
#define ITEM_HEAL_FISH    0xD2 /* 210: Grey heal fish (+50 HP) */
#define ITEM_GROW_FISH_0  0xDD /* 221..224: 4 colored grow/escape fish */

typedef struct {
    int      actor_idx;       /* 0 = waiting to respawn */
    int      item_type;       /* 0xD2 or 0xDD..0xE0 */
    int      wx;
    int      wy;
    uint32_t respawn_at_ms;
    uint32_t expires_at_ms;   /* Relocate untouched fish after 45s so none can soft-lock */
    int      claimed_by_slot; /* Bot slot reserving this fish (-1 = unclaimed) */
} FishSpot;

static FishSpot g_fish[EFNY_MAX_FISH];
static int      g_fish_inited = 0;
static int      g_human_kills = 0;   /* Team 1 kills on Baby Godzillas */
static int      g_escaped_cnt = 0;   /* Team 2 Godzillas escaped NYC */
static int      g_efny_ended  = 0;
static int      g_local_team  = 1;   /* 1=Humans, 2=Godzillas, 0=Reporter */
static int32_t  g_local_base_max_hp = 0;
static int      g_local_last_stage  = 0; /* Tracks live local stage so death drops 1 rank (3->2, 2->1) */
static int      g_local_respawn_stage = -1; /* >=0 when waiting for local player respawn to restore stage */
static int      g_local_was_dead    = 0;
static uint32_t g_next_hud_sync_ms  = 0;
static uint32_t g_next_film_ms      = 0;

static int efny_escape_target(void) {
    return g_cfg.escape_limit > 0 ? g_cfg.escape_limit : 5;
}

static int efny_kill_target(void) {
    /* Retail EFNY HUD (0x00440C00) renders "Godzillas Killed: X / (3 * escape_limit)".
     * In Enhanced profile, allow optional efny_human_kill_limit override when > 0. */
    if (g_cfg.profile == PROFILE_ENHANCED && g_cfg.efny_human_kill_limit > 0) {
        return g_cfg.efny_human_kill_limit;
    }
    return efny_escape_target() * 3;
}

static void efny_clear_fish_tracking(void) {
    memset(g_fish, 0, sizeof(g_fish));
    for (int i = 0; i < EFNY_MAX_FISH; i++) g_fish[i].claimed_by_slot = -1;
    g_fish_inited = 0;
}

void efny_despawn_fish(int remove_actors) {
    if (remove_actors) {
        for (int i = 0; i < EFNY_MAX_FISH; i++) {
            int aidx = g_fish[i].actor_idx;
            if (aidx > 0 && aidx < MAX_ACTORS) {
                uint8_t *a = (uint8_t *)VA_ACTORS_BASE + aidx * ACTOR_STRIDE;
                if (*(int16_t *)(a + ACT_OFF_ACTIVE) != 0 && *(int16_t *)(a + ACT_OFF_TYPE) == 0) {
                    bots_remove_actor(aidx);
                }
            }
        }
    }
    efny_clear_fish_tracking();
}

static void efny_init_fish_pool(uint32_t now_ms) {
    static const int types[EFNY_MAX_FISH] = {
        ITEM_GROW_FISH_0 + 0, ITEM_GROW_FISH_0 + 1, ITEM_GROW_FISH_0 + 2, ITEM_GROW_FISH_0 + 3,
        ITEM_GROW_FISH_0 + 0, ITEM_GROW_FISH_0 + 1, ITEM_GROW_FISH_0 + 2, ITEM_GROW_FISH_0 + 3,
        ITEM_GROW_FISH_0 + 0, ITEM_GROW_FISH_0 + 1, ITEM_GROW_FISH_0 + 2, ITEM_GROW_FISH_0 + 3,
        ITEM_HEAL_FISH, ITEM_HEAL_FISH, ITEM_HEAL_FISH, ITEM_HEAL_FISH
    };
    memset(g_fish, 0, sizeof(g_fish));
    for (int i = 0; i < EFNY_MAX_FISH; i++) {
        g_fish[i].item_type = types[i];
        g_fish[i].claimed_by_slot = -1;
        /* Retail 4s initial item spawn delay, staggered */
        g_fish[i].respawn_at_ms = now_ms + 3000u + (uint32_t)(i * 120);
    }
    g_fish_inited = 1;
}

static int is_open_fish_tile(int tx, int ty) {
    /* Require tile reachable without crossing any door (never inside locked team bases),
     * free of collidable static props (type==0, width>7), and all 4 cardinal neighbors open NAV_WALKABLE. */
    return nav_is_open_no_door(tx, ty) &&
           !nav_has_prop(tx, ty) &&
           nav_tile_type(tx + 1, ty) == NAV_WALKABLE &&
           nav_tile_type(tx - 1, ty) == NAV_WALKABLE &&
           nav_tile_type(tx, ty + 1) == NAV_WALKABLE &&
           nav_tile_type(tx, ty - 1) == NAV_WALKABLE;
}

static int efny_pick_fish_spot(int slot_idx, int *out_x, int *out_y) {
    int best_x = 0, best_y = 0, best_min_d2 = -1;
    int32_t *dpx = (int32_t *)VA_DROPPOINTS_X;
    int32_t *dpy = (int32_t *)VA_DROPPOINTS_Y;
    int32_t n_drops = *(int32_t *)VA_NUM_DROPPOINTS;
    if (n_drops <= 0 || n_drops > MAX_DROPPOINTS) n_drops = MAX_DROPPOINTS;

    for (int tries = 0; tries < 24; tries++) {
        int tx = 0, ty = 0;
        if (tries < 16 && n_drops > 0) {
            /* Prefer open tiles near droppoints (always main playable areas, never locked rooms) */
            int di = rand() % n_drops;
            if (dpx[di] <= 0 || dpy[di] <= 0 || dpx[di] >= NAV_SIZE || dpy[di] >= NAV_SIZE) continue;
            tx = dpx[di] + (rand() % 9) - 4;
            ty = dpy[di] + (rand() % 9) - 4;
        } else {
            if (!nav_pick_random_walkable(&tx, &ty)) break;
        }
        if (!is_open_fish_tile(tx, ty)) continue;

        int wx = (tx << 6) + 32;
        int wy = (ty << 6) + 32;
        int min_d2 = 0x7FFFFFFF;
        for (int j = 0; j < EFNY_MAX_FISH; j++) {
            if (j == slot_idx || g_fish[j].actor_idx <= 0) continue;
            int dx = wx - g_fish[j].wx;
            int dy = wy - g_fish[j].wy;
            int d2 = dx * dx + dy * dy;
            if (d2 < min_d2) min_d2 = d2;
        }
        if (min_d2 >= 256 * 256) {
            *out_x = wx;
            *out_y = wy;
            return 1;
        }
        if (min_d2 > best_min_d2) {
            best_min_d2 = min_d2;
            best_x = wx;
            best_y = wy;
        }
    }
    if (best_min_d2 >= 0) {
        *out_x = best_x;
        *out_y = best_y;
        return 1;
    }
    return 0;
}

static void efny_sync_hud_counters(void) {
    uint8_t *arena = *(uint8_t **)VA_ARENA_STATE_PTR;
    if (!arena) return;
    int esc_lim = efny_escape_target();
    engine_arena_write_begin();
    *(uint16_t *)(arena + 0x48) = (uint16_t)esc_lim;       /* Freed target (HUD Kill target = 3 * esc_lim) */
    *(uint16_t *)(arena + 0x4A) = (uint16_t)g_human_kills; /* Top-left HUD: "Godzillas Killed: %d/%d" */
    *(uint16_t *)(arena + 0x4C) = (uint16_t)g_escaped_cnt; /* Top-left HUD: "Godzillas Freed: %d/%d" */
    engine_arena_write_end();
}

static void efny_check_win(void) {
    efny_sync_hud_counters();
    if (g_efny_ended) return;
    int esc_lim = efny_escape_target();
    int kill_lim = efny_kill_target();
    if (g_escaped_cnt >= esc_lim) {
        g_efny_ended = 1;
        char msg[112];
        snprintf(msg, sizeof(msg), "GODZILLAS WIN! %d/%d Baby Godzillas Escaped NYC!",
                 g_escaped_cnt, esc_lim);
        bots_hud_msg(msg);
        bots_trigger_match_end();
    } else if (g_human_kills >= kill_lim) {
        g_efny_ended = 1;
        char msg[112];
        snprintf(msg, sizeof(msg), "HUMANS WIN! Stopped the Godzilla outbreak (%d/%d kills)!",
                 g_human_kills, kill_lim);
        bots_hud_msg(msg);
        bots_trigger_match_end();
    }
}

/* Called by Hook #17 (0x004483A4) when local Baby Godzilla completes Stage 3 fish set in EFNY */
void efny_on_local_escape(void) {
    if (g_efny_ended) return;
    g_escaped_cnt++;
    g_local_last_stage = 0;
    g_local_respawn_stage = -1;
    bots_award_player_kill(150, 0);
    bots_reset_local_growth(g_local_base_max_hp, 0);

    int esc_lim = efny_escape_target();
    char msg[112];
    snprintf(msg, sizeof(msg), "You Escaped NYC! (%d/%d Godzillas freed, +150 pts)",
             g_escaped_cnt, esc_lim);
    bots_hud_msg(msg);
    bots_log("EFNY: Local player escaped (%d/%d)", g_escaped_cnt, esc_lim);
    efny_check_win();
}

void efny_release_bot_fish_claim(int bot_idx) {
    for (int i = 0; i < EFNY_MAX_FISH; i++) {
        if (g_fish[i].claimed_by_slot == bot_idx) {
            g_fish[i].claimed_by_slot = -1;
        }
    }
}

static int is_dll_tracked_fish(int aidx) {
    for (int i = 0; i < EFNY_MAX_FISH; i++) {
        if (g_fish[i].actor_idx == aidx) return 1;
    }
    return 0;
}

/* Exported for brain.c: find best reachable needed fish (both DLL-managed AND native mongen 221..224) */
int efny_find_needed_fish_ex(int bot_idx, const BotSlot *b, int bx, int by, uint32_t now_ms,
                             int *out_tx, int *out_ty, int *out_fish_idx) {
    if (g_cfg.mode != MODE_EFNY || !b || b->role != 3 || !g_fish_inited) return 0;
    if (bot_idx < 0 || bot_idx >= g_num_bots) return 0;

    int hp_pct = 100;
    if (b->actor_idx > 0 && b->actor_idx < MAX_ACTORS) {
        uint8_t *a = actor_ptr(b->actor_idx);
        if (a) {
            int cur = *(int16_t *)(a + ACT_OFF_CUR_HITS);
            int mx  = *(int16_t *)(a + ACT_OFF_MAX_HITS);
            if (mx > 0) hp_pct = (cur * 100) / mx;
        }
    }

    int bl_active = (b->blacklist_tx >= 0 && b->blacklist_ty >= 0 &&
                     b->blacklist_until_ms != 0 && (int32_t)(now_ms - b->blacklist_until_ms) < 0);

    int best_score = 0x7FFFFFFF;
    int best_x = -1, best_y = -1, best_f = -1;
    int found = 0;
    for (int i = 0; i < EFNY_MAX_FISH; i++) {
        if (g_fish[i].actor_idx <= 0) continue;
        int fx = g_fish[i].wx >> 6;
        int fy = g_fish[i].wy >> 6;
        if (!nav_is_walkable(fx, fy)) continue;
        if (bl_active && fx == b->blacklist_tx && fy == b->blacklist_ty) continue;

        int it = g_fish[i].item_type;
        int needed = 0;
        if (it >= ITEM_GROW_FISH_0 && it < ITEM_GROW_FISH_0 + 4) {
            uint8_t bit = (uint8_t)(1u << (it - ITEM_GROW_FISH_0));
            if (!(b->fish_mask & bit)) needed = 1;
        } else if (it == ITEM_HEAL_FISH && hp_pct < 65) {
            needed = 1;
        }
        if (!needed) continue;

        int dx = g_fish[i].wx - bx;
        int dy = g_fish[i].wy - by;
        int d2 = dx * dx + dy * dy;
        if (it == ITEM_HEAL_FISH && hp_pct < 45) d2 /= 2;

        int c = g_fish[i].claimed_by_slot;
        if (c >= 0 && c < g_num_bots && c != bot_idx && g_bots[c].active && g_bots[c].actor_idx > 0) {
            if (d2 < 0x1FFFFFFF) d2 *= 4;
        }
        if (d2 < best_score) {
            best_score = d2;
            best_x = fx;
            best_y = fy;
            best_f = i;
            found = 1;
        }
    }

    /* Also scan native mongen-spawned Grow Fish (221..224) and Heal Fish (210) not in g_fish[] */
    int32_t total_a = *(int32_t *)VA_TOTAL_ACTORS;
    if (total_a > MAX_ACTORS) total_a = MAX_ACTORS;
    for (int aidx = 1; aidx < total_a; aidx++) {
        uint8_t *fa = actor_ptr(aidx);
        if (!fa || *(int16_t *)(fa + ACT_OFF_ACTIVE) == 0 || *(int16_t *)(fa + ACT_OFF_TYPE) != 0) continue;
        int it = *(int16_t *)(fa + ACT_OFF_MTYPE);
        int needed = 0;
        if (it >= ITEM_GROW_FISH_0 && it < ITEM_GROW_FISH_0 + 4) {
            uint8_t bit = (uint8_t)(1u << (it - ITEM_GROW_FISH_0));
            if (!(b->fish_mask & bit)) needed = 1;
        } else if (it == ITEM_HEAL_FISH && hp_pct < 65) {
            needed = 1;
        }
        if (!needed || is_dll_tracked_fish(aidx)) continue;

        int fwx = (uint16_t)(*(int16_t *)(fa + ACT_OFF_X_INT));
        int fwy = (uint16_t)(*(int16_t *)(fa + ACT_OFF_Y_INT));
        int fx = fwx >> 6, fy = fwy >> 6;
        if (!nav_is_walkable(fx, fy)) continue;
        if (bl_active && fx == b->blacklist_tx && fy == b->blacklist_ty) continue;

        int dx = fwx - bx, dy = fwy - by;
        int d2 = dx * dx + dy * dy;
        if (it == ITEM_HEAL_FISH && hp_pct < 45) d2 /= 2;
        if (d2 < best_score) {
            best_score = d2;
            best_x = fx;
            best_y = fy;
            best_f = -1; /* Native mongen fish: keep out_fish_idx = -1 */
            found = 1;
        }
    }

    if (found) {
        efny_release_bot_fish_claim(bot_idx);
        if (best_f >= 0) {
            g_fish[best_f].claimed_by_slot = bot_idx;
        }
        if (out_tx) *out_tx = best_x;
        if (out_ty) *out_ty = best_y;
        if (out_fish_idx) *out_fish_idx = best_f;
        return 1;
    }
    return 0;
}

int efny_find_heal_fish(int bx, int by, int *out_tx, int *out_ty) {
    if (g_cfg.mode != MODE_EFNY || !g_fish_inited) return 0;
    int best_d2 = 0x7FFFFFFF;
    int best_x = -1, best_y = -1;
    for (int i = 0; i < EFNY_MAX_FISH; i++) {
        if (g_fish[i].actor_idx <= 0 || g_fish[i].item_type != ITEM_HEAL_FISH) continue;
        int fx = g_fish[i].wx >> 6;
        int fy = g_fish[i].wy >> 6;
        if (!nav_is_walkable(fx, fy)) continue;
        int dx = g_fish[i].wx - bx;
        int dy = g_fish[i].wy - by;
        int d2 = dx * dx + dy * dy;
        if (d2 < best_d2) {
            best_d2 = d2;
            best_x = fx;
            best_y = fy;
        }
    }
    if (best_x >= 0) {
        if (out_tx) *out_tx = best_x;
        if (out_ty) *out_ty = best_y;
        return 1;
    }
    return 0;
}

static void efny_build_roster(void) {
    memset(g_bots, 0, sizeof(g_bots));
    g_num_bots = 0;

    int soldier_pool[MAX_POOL],   n_soldier   = 0;
    int scientist_pool[MAX_POOL], n_scientist = 0;
    int zilla_pool[MAX_POOL],     n_zilla     = 0;
    int rep_pool[MAX_POOL],       n_rep       = 0;

    for (int i = 0; i < g_cfg.pool_count; i++) {
        int r = g_cfg.pool[i].role;
        if (r == 0)      soldier_pool[n_soldier++]     = i;
        else if (r == 1) scientist_pool[n_scientist++] = i;
        else if (r == 3) zilla_pool[n_zilla++]         = i;
        else if (r == 2) rep_pool[n_rep++]             = i;
    }

    int w_sol = g_cfg.weight_soldier > 0 ? g_cfg.weight_soldier : 0;
    int w_sci = g_cfg.weight_scientist > 0 ? g_cfg.weight_scientist : 0;
    int w_hum = w_sol + w_sci;
    if (w_hum <= 0) { w_sol = 3; w_sci = 3; w_hum = 6; }
    int sol_cursor = 0, sci_cursor = 0;

    int target_combat = g_cfg.bot_count;
    if (target_combat < 2) target_combat = 2;
    int rep_cnt = g_cfg.reporter_count;
    if (rep_cnt < 0) rep_cnt = 0;
    if (rep_cnt > MAX_BOTS - 2) rep_cnt = MAX_BOTS - 2;
    if (target_combat + rep_cnt > MAX_BOTS) {
        target_combat = MAX_BOTS - rep_cnt;
    }

    /* Guarantee exact even teams: Humans (Team 1) vs Baby Godzillas (Team 2), including local player */
    int target_humans, target_zillas;
    if (g_local_team == 1 || g_local_team == 2) {
        if ((target_combat & 1) == 0) {
            if (target_combat + rep_cnt < MAX_BOTS) target_combat++;
            else if (target_combat > 1) target_combat--;
        }
        int per_team = (target_combat + 1) / 2;
        target_humans = (g_local_team == 1) ? (per_team - 1) : per_team;
        target_zillas = target_combat - target_humans;
    } else {
        if ((target_combat & 1) != 0) {
            if (target_combat + rep_cnt < MAX_BOTS) target_combat++;
            else if (target_combat > 2) target_combat--;
        }
        target_humans = target_combat / 2;
        target_zillas = target_combat - target_humans;
    }

    /* Spawn Human bots (Team 1 - Blue), proportionally sampling Soldiers & Scientists */
    for (int i = 0; i < target_humans && g_num_bots < MAX_BOTS; i++) {
        BotSlot *b = &g_bots[g_num_bots];
        b->active = 1;
        b->roster_slot = g_num_bots + 1;
        b->team_id = 1;
        /* Proportional interleave so even small teams (e.g. target_humans=3 with 3:3 weights) get both roles */
        int want_sci = (sci_cursor * w_sol < sol_cursor * w_sci) || (w_sol == 0);
        if (!want_sci) {
            if (n_soldier > 0) {
                const BotTemplate *t = &g_cfg.pool[soldier_pool[sol_cursor % n_soldier]];
                if (sol_cursor < n_soldier) {
                    strncpy(b->name, t->name, sizeof(b->name) - 1);
                } else {
                    snprintf(b->name, sizeof(b->name), "Soldier-%02u", (unsigned)(sol_cursor + 1) & 0x3Fu);
                }
                sol_cursor++;
                b->role = 0;
                b->primary_spell = t->primary_spell;
                b->secondary_spell = t->secondary_spell;
                b->image_id = t->image_id;
                b->max_hits = t->max_hits;
                b->max_velocity = t->max_velocity;
                b->skill = t->skill;
                b->trait = t->trait;
            } else {
                snprintf(b->name, sizeof(b->name), "Soldier-%02u", (unsigned)(sol_cursor + 1) & 0x3Fu);
                sol_cursor++;
                b->role = 0;
                b->primary_spell = 1;
                b->secondary_spell = 35;
                b->image_id = 1 + (i % 5);
                b->max_hits = 100;
                b->max_velocity = 108;
                b->skill = SKILL_REGULAR;
                b->trait = TRAIT_BALANCED;
            }
        } else {
            if (n_scientist > 0) {
                const BotTemplate *t = &g_cfg.pool[scientist_pool[sci_cursor % n_scientist]];
                if (sci_cursor < n_scientist) {
                    strncpy(b->name, t->name, sizeof(b->name) - 1);
                } else {
                    snprintf(b->name, sizeof(b->name), "LabTech-%02u", (unsigned)(sci_cursor + 1) & 0x3Fu);
                }
                sci_cursor++;
                b->role = 1;
                b->primary_spell = t->primary_spell;
                b->secondary_spell = t->secondary_spell;
                b->image_id = t->image_id;
                b->max_hits = t->max_hits;
                b->max_velocity = t->max_velocity;
                b->skill = t->skill;
                b->trait = t->trait;
            } else {
                snprintf(b->name, sizeof(b->name), "LabTech-%02u", (unsigned)(sci_cursor + 1) & 0x3Fu);
                sci_cursor++;
                b->role = 1;
                b->primary_spell = 23;
                b->secondary_spell = 24;
                b->image_id = 11 + (i % 5);
                b->max_hits = 95;
                b->max_velocity = 108;
                b->skill = SKILL_REGULAR;
                b->trait = TRAIT_BALANCED;
            }
        }
        b->monster_template = (b->role == 0) ? 2 : 4; /* [monster02] Soldier, [monster04] Field Scientist */
        g_num_bots++;
    }

    /* Spawn Baby Godzilla bots (Team 2 - Yellow) */
    for (int i = 0; i < target_zillas && g_num_bots < MAX_BOTS; i++) {
        BotSlot *b = &g_bots[g_num_bots];
        b->active = 1;
        b->roster_slot = g_num_bots + 1;
        b->team_id = 2;
        b->role = 3;
        b->monster_template = 1; /* [monster01] Baby Godzilla (image16 -> voxel 5) */
        if (n_zilla > 0) {
            const BotTemplate *t = &g_cfg.pool[zilla_pool[i % n_zilla]];
            if (i < n_zilla) {
                strncpy(b->name, t->name, sizeof(b->name) - 1);
            } else {
                snprintf(b->name, sizeof(b->name), "Godzilla-%02u", (unsigned)(i + 1) & 0x3Fu);
            }
            b->primary_spell = t->primary_spell > 0 ? t->primary_spell : 3;
            b->secondary_spell = t->secondary_spell > 0 ? t->secondary_spell : 16;
            b->image_id = 16;
            b->max_hits = t->max_hits > 0 ? t->max_hits : 130;
            b->max_velocity = t->max_velocity > 0 ? t->max_velocity : 132;
            b->skill = t->skill;
            b->trait = t->trait;
        } else {
            snprintf(b->name, sizeof(b->name), "Godzilla-%02u", (unsigned)(i + 1) & 0x3Fu);
            b->primary_spell = 3;
            b->secondary_spell = 16;
            b->image_id = 16;
            b->max_hits = 130;
            b->max_velocity = 132;
            b->skill = SKILL_REGULAR;
            b->trait = TRAIT_RECKLESS;
        }
        g_num_bots++;
    }

    /* Neutral passive Reporters (Team 0) */
    for (int r = 0; r < rep_cnt && g_num_bots < MAX_BOTS; r++) {
        BotSlot *b = &g_bots[g_num_bots];
        b->active = 1;
        b->roster_slot = g_num_bots + 1;
        b->role = 2;
        b->team_id = 0;
        b->monster_template = 5;
        if (n_rep > 0) {
            const BotTemplate *t = &g_cfg.pool[rep_pool[r % n_rep]];
            if (r < n_rep) {
                strncpy(b->name, t->name, sizeof(b->name) - 1);
            } else {
                snprintf(b->name, sizeof(b->name), "Reporter-%u", (unsigned)(r + 1) & 0x3Fu);
            }
            b->primary_spell = 14;
            b->secondary_spell = 0;
            b->image_id = t->image_id > 0 ? t->image_id : 6;
            b->max_hits = t->max_hits > 0 ? t->max_hits : 70;
            b->max_velocity = t->max_velocity > 0 ? t->max_velocity : 105;
            b->skill = t->skill;
            b->trait = t->trait;
        } else {
            snprintf(b->name, sizeof(b->name), "Reporter-%u", (unsigned)(r + 1) & 0x3Fu);
            b->primary_spell = 14;
            b->secondary_spell = 0;
            b->image_id = 6 + (r % 5);
            b->max_hits = 70;
            b->max_velocity = 105;
            b->skill = SKILL_REGULAR;
            b->trait = TRAIT_CAUTIOUS;
        }
        g_num_bots++;
    }

    bots_log("EFNY roster built: Humans=%d (Soldiers=%d, Scientists=%d), Godzillas=%d, Reporters=%d (local_team=%d, escape_target=%d, kill_target=%d)",
             target_humans, sol_cursor, sci_cursor, target_zillas, rep_cnt, g_local_team, efny_escape_target(), efny_kill_target());
}

static void efny_on_match_start(void) {
    bots_clear_roster();
    efny_clear_fish_tracking();
    g_human_kills = 0;
    g_escaped_cnt = 0;
    g_efny_ended  = 0;
    g_next_hud_sync_ms = 0;
    g_next_film_ms = 0;

    uint8_t *pctx  = *(uint8_t **)VA_PLAYER_CTX_PTR;
    uint8_t *ch    = *(uint8_t **)VA_CHAR_PTR;
    uint8_t *arena = *(uint8_t **)VA_ARENA_STATE_PTR;

    int local_role = ch ? *(int32_t *)(ch + 0x7C) : 0;
    if (local_role == 3)      g_local_team = 2; /* Baby Godzilla -> Team 2 (Yellow) */
    else if (local_role == 2) g_local_team = 0; /* Reporter -> Team 0 (Neutral) */
    else                      g_local_team = 1; /* Soldier/Scientist -> Team 1 (Blue) */

    if (pctx) {
        *(int32_t *)(pctx + 0xD4) = g_local_team;
        uint8_t *slot0 = (uint8_t *)VA_LIVE_ROSTER;
        *(int16_t *)(slot0 + PE_OFF_TEAM) = (int16_t)g_local_team;
    }

    /* Snapshot base max HP (guarding against abnormal previous-match exit while grown) */
    g_local_base_max_hp = ch ? *(int32_t *)(ch + 0x58) : 0;
    if (local_role == 3) {
        uint8_t *sc = *(uint8_t **)VA_SCORE_PTR;
        if (sc) {
            int cur_st = (int)(*(uint16_t *)(sc + 0x2C));
            if (cur_st > 2) cur_st = 2;
            if (cur_st > 0 && g_local_base_max_hp > cur_st * 5000) {
                g_local_base_max_hp -= cur_st * 5000;
            }
        }
    }
    g_local_last_stage = 0;
    g_local_respawn_stage = -1;
    g_local_was_dead = 0;
    bots_reset_local_growth(g_local_base_max_hp, 0);

    /* Configure native arena state for Escape From New York (game_type = 3) */
    if (arena) {
        engine_arena_write_begin();
        *(uint8_t *)(arena + 0x03) = 3;
        efny_sync_hud_counters();
        engine_arena_write_end();
    }

    efny_build_roster();
    for (int i = 0; i < g_num_bots; i++) {
        bots_sync_roster_slot(i);
        bots_spawn_slot(i, i);
        bots_sync_roster_slot(i);
    }

    efny_init_fish_pool(bots_now_ms());

    char msg[112];
    if (g_local_team == 2) {
        snprintf(msg, sizeof(msg), "ESCAPE FROM NYC: Eat all 4 colored fish to grow to Stage 3 & Escape! (%d freed wins)",
                 efny_escape_target());
    } else if (g_local_team == 1) {
        snprintf(msg, sizeof(msg), "ESCAPE FROM NYC: Stop Baby Godzillas from growing & escaping! (%d kills wins)",
                 efny_kill_target());
    } else {
        snprintf(msg, sizeof(msg), "ESCAPE FROM NYC: Film growing Baby Godzillas for broadcast ratings!");
    }
    bots_hud_msg(msg);
}

static void efny_bot_eat_fish_item(int bot_idx, BotSlot *b, uint8_t *a, int fish_idx, int native_actor, int it, uint32_t now_ms) {
    if (it == ITEM_HEAL_FISH) {
        int16_t cur = *(int16_t *)(a + ACT_OFF_CUR_HITS);
        int16_t mx  = *(int16_t *)(a + ACT_OFF_MAX_HITS);
        if (cur >= mx) return;
        cur = (int16_t)(cur + 50);
        if (cur > mx) cur = mx;
        *(int16_t *)(a + ACT_OFF_CUR_HITS) = cur;
        b->prev_hp = cur;
    } else if (it >= ITEM_GROW_FISH_0 && it < ITEM_GROW_FISH_0 + 4) {
        uint8_t bit = (uint8_t)(1u << (it - ITEM_GROW_FISH_0));
        if (b->fish_mask & bit) return;
        b->fish_mask |= bit;
        /* Small +20 HP foraging recovery so evasive Baby Godzillas can survive to grow */
        int16_t cur = *(int16_t *)(a + ACT_OFF_CUR_HITS);
        int16_t mx  = *(int16_t *)(a + ACT_OFF_MAX_HITS);
        if (cur > 0 && cur < mx) {
            cur = (int16_t)(cur + 20);
            if (cur > mx) cur = mx;
            *(int16_t *)(a + ACT_OFF_CUR_HITS) = cur;
            b->prev_hp = cur;
        }
    } else {
        return;
    }

    int bx = (uint16_t)(*(int16_t *)(a + ACT_OFF_X_INT));
    int by = (uint16_t)(*(int16_t *)(a + ACT_OFF_Y_INT));
    bots_play_spatial_sfx(bx, by, SFX_GZ_EAT, 512);
    telemetry_on_fish_eaten();
    if (it >= ITEM_GROW_FISH_0 && it < ITEM_GROW_FISH_0 + 4) {
        reporter_on_event(b->actor_idx, 15, "Baby Godzilla ate a Grow Fish!");
    }

    if (fish_idx >= 0) {
        bots_remove_actor(g_fish[fish_idx].actor_idx);
        g_fish[fish_idx].actor_idx = 0;
        g_fish[fish_idx].claimed_by_slot = -1;
        g_fish[fish_idx].respawn_at_ms = now_ms + 4000u + (uint32_t)(rand() % 3000);
    } else if (native_actor > 0) {
        bots_remove_actor(native_actor);
    }
    b->goal_tx = -1;
    b->claimed_fish_idx = -1;

    if (b->fish_mask == 0x0F) {
        b->fish_mask = 0;
        if (b->growth_stage < 2) {
            b->growth_stage++;
            int16_t new_max = (int16_t)(*(int16_t *)(a + ACT_OFF_MAX_HITS) + 50);
            *(int16_t *)(a + ACT_OFF_MAX_HITS) = new_max;
            *(int16_t *)(a + ACT_OFF_CUR_HITS) = new_max;
            b->prev_hp = new_max;
            *(int16_t *)(a + ACT_OFF_MAX_VEL) = (int16_t)(*(int16_t *)(a + ACT_OFF_MAX_VEL) + 10);
            b->breath_charges = 6;
            bots_scale_actor(b->actor_idx, b->growth_stage, 1, 0);
            reporter_on_event(b->actor_idx, 35, "Baby Godzilla grew larger!");

            b->score += 50;
            telemetry_on_stage_grown();
            bots_sync_roster_slot(bot_idx);
            char msg[112];
            snprintf(msg, sizeof(msg), "%s grew to a Stage %d Baby Godzilla!", b->name, b->growth_stage + 1);
            bots_hud_msg(msg);
            bots_log("EFNY: %s grew to Stage %d (actor=%d, max_hp=%d)",
                     b->name, b->growth_stage + 1, b->actor_idx, (int)new_max);
        } else {
            g_escaped_cnt++;
            telemetry_on_escape();
            bots_play_spatial_sfx(bx, by, SFX_GZ_ROAR, 1024);
            reporter_on_event(b->actor_idx, 60, "Godzilla escaped NYC on camera!");
            b->score += 150;
            int esc_lim = efny_escape_target();
            char msg[112];
            snprintf(msg, sizeof(msg), "%s has Escaped NYC! (%d/%d freed)", b->name, g_escaped_cnt, esc_lim);
            bots_hud_msg(msg);
            bots_log("EFNY: %s escaped NYC (%d/%d)", b->name, g_escaped_cnt, esc_lim);

            int old_actor = b->actor_idx;
            b->actor_idx = 0;
            b->growth_stage = 0;
            b->fish_mask = 0;
            b->respawn_at_ms = now_ms + (uint32_t)g_cfg.respawn_delay_ms;
            efny_release_bot_fish_claim(bot_idx);
            brain_on_bot_death(bot_idx);
            bots_despawn_managed_actor(old_actor);
            bots_sync_roster_slot(bot_idx);
            efny_check_win();
        }
    }
}

static void efny_on_tick(uint32_t now_ms) {
    /* Keep EFNY HUD counters synced at 1 Hz so arena+0x48/4A/4C never drift */
    if (g_next_hud_sync_ms == 0) {
        g_next_hud_sync_ms = now_ms + 1000u;
    } else if ((int32_t)(now_ms - g_next_hud_sync_ms) >= 0) {
        g_next_hud_sync_ms = now_ms + 1000u;
        efny_sync_hud_counters();
    }

    /* Living Reporter bots earn +15 filming points every 12s on the leaderboard */
    int do_film_pts = 0;
    if (g_next_film_ms == 0) {
        g_next_film_ms = now_ms + 12000u;
    } else if ((int32_t)(now_ms - g_next_film_ms) >= 0) {
        g_next_film_ms = now_ms + 12000u;
        do_film_pts = 1;
    }

    /* 0. Track local Baby Godzilla growth stage & restore (stage - 1) on respawn after death */
    if (g_local_team == 2) {
        uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
        uint8_t *sc   = *(uint8_t **)VA_SCORE_PTR;
        if (pctx && sc) {
            int dead_flag = *(int32_t *)(pctx + 0xDC);
            if (dead_flag == 0) {
                if (g_local_was_dead && g_local_respawn_stage > 0) {
                    bots_set_local_growth_stage(g_local_respawn_stage, g_local_base_max_hp);
                    char msg[96];
                    snprintf(msg, sizeof(msg), "Respawned as Stage %d Baby Godzilla! (Max HP: %d)",
                             g_local_respawn_stage + 1, (int)((g_local_base_max_hp + g_local_respawn_stage * 5000) / 100));
                    bots_hud_msg(msg);
                    g_local_last_stage = g_local_respawn_stage;
                    g_local_respawn_stage = -1;
                } else {
                    int cur_st = (int)(*(uint16_t *)(sc + 0x2C));
                    if (cur_st > g_local_last_stage && cur_st <= 2) {
                        char msg[96];
                        snprintf(msg, sizeof(msg), "Stage %d Baby Godzilla! (Max HP: %d, +%d Speed)",
                                 cur_st + 1, (int)((g_local_base_max_hp + cur_st * 5000) / 100), cur_st * 10);
                        bots_hud_msg(msg);
                    }
                    g_local_last_stage = cur_st;
                }
                g_local_was_dead = 0;
            } else {
                g_local_was_dead = 1;
            }
        }
    }

    /* 1. Maintain fish pool: detect pickups by local player and spawn due fish */
    if (g_fish_inited) {
        for (int i = 0; i < EFNY_MAX_FISH; i++) {
            int aidx = g_fish[i].actor_idx;
            if (aidx > 0 && aidx < MAX_ACTORS) {
                uint8_t *fa = (uint8_t *)VA_ACTORS_BASE + aidx * ACTOR_STRIDE;
                if (*(int16_t *)(fa + ACT_OFF_ACTIVE) == 0 ||
                    *(int16_t *)(fa + ACT_OFF_TYPE) != 0 ||
                    *(int16_t *)(fa + ACT_OFF_MTYPE) != g_fish[i].item_type) {
                    /* Picked up by local player or removed */
                    g_fish[i].actor_idx = 0;
                    g_fish[i].claimed_by_slot = -1;
                    g_fish[i].respawn_at_ms = now_ms + 4000u + (uint32_t)(rand() % 3000);
                } else if (g_fish[i].expires_at_ms != 0 && (int32_t)(now_ms - g_fish[i].expires_at_ms) >= 0) {
                    /* Never relocate a fish while local player is within 600u (no disappearing in front of player) */
                    int near_p = 0;
                    uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
                    if (pctx) {
                        int pdx = g_fish[i].wx - *(int32_t *)(pctx + 0x20);
                        int pdy = g_fish[i].wy - *(int32_t *)(pctx + 0x24);
                        if (pdx * pdx + pdy * pdy < 600 * 600) near_p = 1;
                    }
                    if (near_p) {
                        g_fish[i].expires_at_ms = now_ms + 30000u;
                    } else {
                        telemetry_on_fish_timeout();
                        bots_remove_actor(aidx);
                        g_fish[i].actor_idx = 0;
                        g_fish[i].claimed_by_slot = -1;
                        g_fish[i].respawn_at_ms = now_ms + 1000u;
                    }
                }
            } else if ((int32_t)(now_ms - g_fish[i].respawn_at_ms) >= 0) {
                int wx = 0, wy = 0;
                if (efny_pick_fish_spot(i, &wx, &wy)) {
                    int na = bots_spawn_item(g_fish[i].item_type, wx, wy);
                    if (na > 0) {
                        g_fish[i].actor_idx = na;
                        g_fish[i].wx = wx;
                        g_fish[i].wy = wy;
                        g_fish[i].claimed_by_slot = -1;
                        g_fish[i].expires_at_ms = now_ms + 45000u;
                    } else {
                        g_fish[i].respawn_at_ms = now_ms + 3000u;
                    }
                } else {
                    g_fish[i].respawn_at_ms = now_ms + 3000u;
                }
            }
        }
    }

    /* 2. Handle bot respawns and Baby Godzilla bot fish consumption */
    for (int i = 0; i < g_num_bots; i++) {
        BotSlot *b = &g_bots[i];
        if (!b->active) continue;

        if (b->actor_idx <= 0) {
            if (b->respawn_at_ms != 0 && (int32_t)(now_ms - b->respawn_at_ms) >= 0) {
                b->respawn_at_ms = 0;
                bots_spawn_slot(i, i + (int)(now_ms & 7));
                bots_sync_roster_slot(i);
            }
            continue;
        }

        if (b->role == 3 && g_fish_inited && b->actor_idx < MAX_ACTORS) {
            uint8_t *a = (uint8_t *)VA_ACTORS_BASE + b->actor_idx * ACTOR_STRIDE;
            if (*(int16_t *)(a + ACT_OFF_ACTIVE) != 0 && *(int16_t *)(a + ACT_OFF_CUR_HITS) > 0) {
                int bx = (uint16_t)(*(int16_t *)(a + ACT_OFF_X_INT));
                int by = (uint16_t)(*(int16_t *)(a + ACT_OFF_Y_INT));
                for (int f = 0; f < EFNY_MAX_FISH; f++) {
                    if (g_fish[f].actor_idx <= 0) continue;
                    int dx = bx - g_fish[f].wx;
                    int dy = by - g_fish[f].wy;
                    if (dx * dx + dy * dy <= 56 * 56) {
                        efny_bot_eat_fish_item(i, b, a, f, 0, g_fish[f].item_type, now_ms);
                        if (b->actor_idx <= 0) break; /* Escaped! */
                    }
                }
                if (b->actor_idx > 0) {
                    int32_t total_a = *(int32_t *)VA_TOTAL_ACTORS;
                    if (total_a > MAX_ACTORS) total_a = MAX_ACTORS;
                    for (int aidx = 1; aidx < total_a; aidx++) {
                        uint8_t *fa = actor_ptr(aidx);
                        if (!fa || *(int16_t *)(fa + ACT_OFF_ACTIVE) == 0 || *(int16_t *)(fa + ACT_OFF_TYPE) != 0) continue;
                        int it = *(int16_t *)(fa + ACT_OFF_MTYPE);
                        if (it != ITEM_HEAL_FISH && (it < ITEM_GROW_FISH_0 || it >= ITEM_GROW_FISH_0 + 4)) continue;
                        if (is_dll_tracked_fish(aidx)) continue;
                        int dx = bx - (uint16_t)(*(int16_t *)(fa + ACT_OFF_X_INT));
                        int dy = by - (uint16_t)(*(int16_t *)(fa + ACT_OFF_Y_INT));
                        if (dx * dx + dy * dy <= 56 * 56) {
                            efny_bot_eat_fish_item(i, b, a, -1, aidx, it, now_ms);
                            if (b->actor_idx <= 0) break;
                        }
                    }
                }
            }
        }

        if (do_film_pts && b->role == 2 && b->film_target_pid != 0) {
            b->score += 15;
            bots_sync_roster_slot(i);
        }
    }
}

static void efny_on_actor_death(int victim_actor, int killer_id) {
    int v_idx = bots_find_by_actor(victim_actor);
    if (v_idx < 0) return;

    BotSlot *v = &g_bots[v_idx];
    if (v->actor_idx <= 0) return; /* guard against duplicate death triggers */
    v->deaths++;
    v->actor_idx = 0;
    /* Drop 1 growth stage on death (Stage 3 -> Stage 2, Stage 2 -> Stage 1).
     * Stage 1 bots retain their partial fish_mask so large-lobby foraging can actually complete. */
    if (v->growth_stage > 0) {
        v->growth_stage--;
        v->fish_mask = 0;
    }
    v->claimed_fish_idx = -1;
    efny_release_bot_fish_claim(v_idx);
    v->respawn_at_ms = bots_now_ms() + (uint32_t)g_cfg.respawn_delay_ms;
    bots_sync_roster_slot(v_idx);

    char msg[112];
    if (killer_id == -1) {
        if (v->role == 2) {
            bots_award_player_kill(-100, 0);
            if (g_cfg.kill_feed) {
                snprintf(msg, sizeof(msg), "PENALTY: You killed Reporter %s! (-100 pts)", v->name);
                bots_hud_msg(msg);
            }
        } else if (v->team_id == g_local_team) {
            bots_award_player_kill(-50, 0);
            if (g_cfg.kill_feed) {
                snprintf(msg, sizeof(msg), "FRIENDLY FIRE: You killed teammate %s! (-50 pts)", v->name);
                bots_hud_msg(msg);
            }
        } else {
            bots_award_player_kill(50, 1);
            if (g_local_team == 1 && v->team_id == 2) {
                g_human_kills++;
            }
            if (g_cfg.kill_feed) {
                snprintf(msg, sizeof(msg), "You killed %s! (Escaped %d/%d | Kills %d/%d)",
                         v->name, g_escaped_cnt, efny_escape_target(), g_human_kills, efny_kill_target());
                bots_hud_msg(msg);
            }
            efny_check_win();
        }
    } else if (killer_id > 0) {
        int k_idx = bots_find_by_actor(killer_id);
        if (k_idx >= 0 && k_idx != v_idx) {
            BotSlot *k = &g_bots[k_idx];
            if (v->role == 2) {
                k->score -= 100;
                if (k->score < 0) k->score = 0;
                bots_sync_roster_slot(k_idx);
            } else if (k->team_id != v->team_id) {
                k->kills++;
                k->score += 50;
                bots_sync_roster_slot(k_idx);
                if (k->team_id == 1 && v->team_id == 2) {
                    g_human_kills++;
                }
                if (g_cfg.kill_feed) {
                    snprintf(msg, sizeof(msg), "%s killed %s! (Escaped %d/%d | Kills %d/%d)",
                             k->name, v->name, g_escaped_cnt, efny_escape_target(),
                             g_human_kills, efny_kill_target());
                    bots_hud_msg(msg);
                }
                chatter_on_kill(k_idx, v->name, bots_now_ms());
                efny_check_win();
            }
        }
    }
}

static void efny_on_player_death(int killer_actor) {
    /* Drop 1 growth stage on death (Stage 3 -> Stage 2, Stage 2 -> Stage 1); restored on respawn in efny_on_tick */
    if (g_local_team == 2 && g_local_last_stage > 0) {
        g_local_respawn_stage = g_local_last_stage - 1;
    } else {
        g_local_respawn_stage = -1;
    }
    g_local_was_dead = 1;

    if (killer_actor <= 0) {
        if (g_cfg.kill_feed) bots_hud_msg("You died!");
        return;
    }
    int k_idx = bots_find_by_actor(killer_actor);
    if (k_idx < 0) return;

    BotSlot *k = &g_bots[k_idx];
    if (g_local_team == 0) {
        /* Local player is a neutral Reporter: penalize killer, do NOT award kill */
        k->score -= 100;
        if (k->score < 0) k->score = 0;
        bots_sync_roster_slot(k_idx);
        if (g_cfg.kill_feed) {
            char msg[112];
            snprintf(msg, sizeof(msg), "PENALTY: %s killed Reporter (you)! (-100 pts)", k->name);
            bots_hud_msg(msg);
        }
        return;
    }
    if (k->team_id != g_local_team && k->team_id != 0) {
        k->kills++;
        k->score += 50;
        bots_sync_roster_slot(k_idx);
        if (k->team_id == 1 && g_local_team == 2) {
            g_human_kills++;
        }
        if (g_cfg.kill_feed) {
            char msg[112];
            snprintf(msg, sizeof(msg), "%s killed you! (Escaped %d/%d | Kills %d/%d)",
                     k->name, g_escaped_cnt, efny_escape_target(), g_human_kills, efny_kill_target());
            bots_hud_msg(msg);
        }
        chatter_on_kill(k_idx, "you", bots_now_ms());
        efny_check_win();
    }
}

static void efny_on_match_end(void) {
    for (int i = 0; i < g_num_bots; i++) {
        bots_sync_roster_slot(i);
    }

    /* Copy live roster -> summary roster */
    mode_copy_live_to_summary_roster();

    /* Remove all spawned fish actors (hook_match_end_call immediately runs bots_despawn_all() for all bots) */
    efny_despawn_fish(1);
    for (int i = 0; i < g_num_bots; i++) {
        g_bots[i].growth_stage = 0;
    }

    /* Restore local player base max HP & growth stage if match ended while grown */
    bots_reset_local_growth(g_local_base_max_hp, 1);

    int esc_lim = efny_escape_target();
    int kill_lim = efny_kill_target();
    int zilla_prog = g_escaped_cnt * kill_lim;
    int human_prog = g_human_kills * esc_lim;
    int godzilla_won = (g_escaped_cnt >= esc_lim) || (g_human_kills < kill_lim && zilla_prog > human_prog);
    int humans_won   = !godzilla_won && ((g_human_kills >= kill_lim) || (human_prog > zilla_prog));
    int is_draw      = (!godzilla_won && !humans_won);
    int winning_team = godzilla_won ? 2 : (humans_won ? 1 : 0);

    uint8_t *arena = *(uint8_t **)VA_ARENA_STATE_PTR;
    if (arena) {
        /* 0 = Draw, 3 = Team 1 (Humans/Blue) wins, 4 = Team 2 (Godzillas/Yellow) wins */
        engine_arena_write_begin();
        *(uint32_t *)(arena + 0x88) = is_draw ? 0u : (godzilla_won ? 4u : 3u);
        engine_arena_write_end();
    }

    if (!is_draw && g_local_team == winning_team) {
        int my_score = bots_get_local_player_score();
        if (g_cfg.winner_xp_bonus_pct > 0 && my_score > 0) {
            int bonus = (my_score * g_cfg.winner_xp_bonus_pct) / 100;
            if (bonus > 0) {
                bots_award_player_bonus_xp(bonus);
                bots_log("EFNY Winner: %s (escaped=%d/%d, kills=%d/%d) -> +%d bonus XP",
                         godzilla_won ? "Godzillas" : "Humans", g_escaped_cnt, esc_lim,
                         g_human_kills, kill_lim, bonus);
            }
        }
    } else if (is_draw) {
        bots_log("EFNY Result: Draw (escaped=%d/%d, kills=%d/%d)",
                 g_escaped_cnt, esc_lim, g_human_kills, kill_lim);
    } else {
        bots_log("EFNY Winner: %s (escaped=%d/%d, kills=%d/%d)",
                 godzilla_won ? "Godzillas" : "Humans", g_escaped_cnt, esc_lim,
                 g_human_kills, kill_lim);
    }
}

int efny_get_escaped_count(void) {
    return g_escaped_cnt;
}

static int efny_allow_mongen(void) {
    return 0; /* Suppress stock WORLD.DAT [mongenNN] spawns in EFNY */
}

const GameModeVTable g_mode_efny = {
    "efny",
    efny_on_match_start,
    efny_on_tick,
    efny_on_actor_death,
    efny_on_player_death,
    efny_on_match_end,
    efny_allow_mongen
};
