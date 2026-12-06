#include "offline_bots.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static void ffa_build_roster(void) {
    /* Pick g_cfg.bot_count bots from g_cfg.pool using class weights (excluding reporters in FFA) */
    int target = g_cfg.bot_count;
    if (target < 1) target = 1;
    if (target > MAX_BOTS) target = MAX_BOTS;

    int w_sol = g_cfg.weight_soldier > 0 ? g_cfg.weight_soldier : 0;
    int w_sci = g_cfg.weight_scientist > 0 ? g_cfg.weight_scientist : 0;
    int w_god = g_cfg.weight_godzilla > 0 ? g_cfg.weight_godzilla : 0;
    int w_sum = w_sol + w_sci + w_god;
    if (w_sum <= 0) { w_sol = 3; w_sci = 3; w_god = 2; w_sum = 8; }

    /* Collect pool indices per role */
    int role_pool[4][MAX_POOL];
    int role_cnt[4] = {0, 0, 0, 0};
    for (int i = 0; i < g_cfg.pool_count; i++) {
        int r = g_cfg.pool[i].role;
        if (r >= 0 && r < 4 && role_cnt[r] < MAX_POOL) {
            role_pool[r][role_cnt[r]++] = i;
        }
    }

    int role_cursor[4] = {0, 0, 0, 0};
    int used_total = 0;
    g_num_bots = 0;

    for (int i = 0; i < target; i++) {
        /* Weighted round-robin across roles 0 (Soldier), 1 (Scientist), 3 (BabyG) */
        int m = i % w_sum;
        int role = (m < w_sol) ? 0 : (m < w_sol + w_sci ? 1 : 3);

        BotSlot *b = &g_bots[g_num_bots];
        memset(b, 0, sizeof(*b));
        b->active = 1;
        b->roster_slot = g_num_bots + 1; /* 1-based in 0x0072d288 */
        b->role = role;
        b->team_id = g_num_bots + 1;     /* Distinct FFA team ID so everyone fights everyone */
        b->breath_charges = 6;

        if (role_cnt[role] > 0) {
            int p_idx = role_pool[role][role_cursor[role] % role_cnt[role]];
            const BotTemplate *t = &g_cfg.pool[p_idx];
            if (role_cursor[role] < role_cnt[role]) {
                strncpy(b->name, t->name, sizeof(b->name) - 1);
            } else {
                const char *pfx = (role == 0) ? "Trooper" : (role == 1 ? "LabTech" : "Hatchling");
                snprintf(b->name, sizeof(b->name), "%s-%u", pfx, (unsigned)(g_num_bots + 1) & 0x3Fu);
            }
            role_cursor[role]++;
            b->primary_spell = t->primary_spell;
            b->secondary_spell = t->secondary_spell;
            b->image_id = t->image_id;
            b->max_hits = t->max_hits;
            b->max_velocity = t->max_velocity;
            b->skill = t->skill;
            b->trait = t->trait;
        } else {
            const char *pfx = (role == 0) ? "Trooper" : (role == 1 ? "LabTech" : "Hatchling");
            snprintf(b->name, sizeof(b->name), "%s-%u", pfx, (unsigned)(g_num_bots + 1) & 0x3Fu);
            b->primary_spell = (role == 0) ? 1 : (role == 1 ? 23 : 3);
            b->secondary_spell = (role == 0) ? 18 : (role == 1 ? 24 : 16);
            b->image_id = (role == 0) ? 1 : (role == 1 ? 11 : 16);
            b->max_hits = (role == 3) ? 125 : 95;
            b->max_velocity = (role == 3) ? 132 : 108;
            b->skill = SKILL_REGULAR;
            b->trait = TRAIT_BALANCED;
        }

        /* Map role to base MONSTER.DAT template (1=BabyG, 2=Soldier, 4=Scientist) */
        b->monster_template = (role == 3) ? 1 : (role == 1 ? 4 : 2);
        g_num_bots++;
        used_total++;
    }
    bots_log("FFA roster built: %d bots (kill_limit=%d)", used_total, g_cfg.kill_limit);
}

static void ffa_on_match_start(void) {
    bots_clear_roster();
    ffa_build_roster();

    /* Reset local team to 0 so stale TDM/EFNY team IDs never break FFA melee collision */
    uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
    if (pctx) {
        *(int32_t *)(pctx + 0xD4) = 0;
        *(int16_t *)((uint8_t *)VA_LIVE_ROSTER + PE_OFF_TEAM) = 0;
    }

    /* Set arena game_type = 0 (Free-for-All) so HUD shows Leader & Summary shows FFA winner */
    /* Copy live roster -> summary roster (stock EXE skips this in offline mode @ 0x0044b95a) */
    mode_copy_live_to_summary_roster();

    uint8_t *arena = *(uint8_t **)VA_ARENA_STATE_PTR;
    if (arena) {
        engine_arena_write_begin();
        arena[0x03] = 0;
        *(uint16_t *)(arena + 0x44) = 0;
        engine_arena_write_end();
    }

    for (int i = 0; i < g_num_bots; i++) {
        bots_sync_roster_slot(i);
        bots_spawn_slot(i, i);
        bots_sync_roster_slot(i);
    }

    if (g_cfg.kill_feed) {
        char msg[96];
        snprintf(msg, sizeof(msg), "Free-for-All: %d Bots - First to %d kills wins!", g_num_bots, g_cfg.kill_limit);
        bots_hud_msg(msg);
    }
}

static void ffa_on_tick(uint32_t now_ms) {
    mode_tick_respawns(now_ms);
}

static void ffa_on_actor_death(int victim_actor, int killer_id) {
    int v_idx = bots_find_by_actor(victim_actor);
    if (v_idx < 0) return;

    BotSlot *v = &g_bots[v_idx];
    if (v->actor_idx <= 0) return; /* guard against duplicate death triggers */
    v->deaths++;
    v->actor_idx = 0;
    v->respawn_at_ms = bots_now_ms() + (uint32_t)g_cfg.respawn_delay_ms;
    bots_sync_roster_slot(v_idx);

    char msg[96];
    if (killer_id == -1) {
        /* Local player killed this bot */
        int pts = (v->role == 2) ? -100 : 50;
        bots_award_player_kill(pts, (v->role == 2) ? 0 : 1);
        if (g_cfg.kill_feed) {
            snprintf(msg, sizeof(msg), "You killed %s!", v->name);
            bots_hud_msg(msg);
        }
        if (g_cfg.kill_limit > 0 && bots_get_local_player_kills() >= g_cfg.kill_limit) {
            bots_trigger_match_end();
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
            if (g_cfg.kill_feed) {
                snprintf(msg, sizeof(msg), "%s killed %s!", k->name, v->name);
                bots_hud_msg(msg);
            }
            chatter_on_kill(k_idx, v->name, bots_now_ms());
            if (g_cfg.kill_limit > 0 && k->kills >= g_cfg.kill_limit) {
                bots_trigger_match_end();
            }
        }
    }
}

static void ffa_on_player_death(int killer_actor) {
    if (killer_actor <= 0) {
        if (g_cfg.kill_feed) bots_hud_msg("You died!");
        return;
    }
    int k_idx = bots_find_by_actor(killer_actor);
    if (k_idx < 0) return;

    BotSlot *k = &g_bots[k_idx];
    uint8_t *ch = *(uint8_t **)VA_CHAR_PTR;
    if (ch && *(int32_t *)(ch + 0x7C) == 2) {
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
    k->kills++;
    k->score += 50;
    bots_sync_roster_slot(k_idx);

    if (g_cfg.kill_feed) {
        char msg[96];
        snprintf(msg, sizeof(msg), "%s killed you!", k->name);
        bots_hud_msg(msg);
    }
    chatter_on_kill(k_idx, "you", bots_now_ms());
    if (g_cfg.kill_limit > 0 && k->kills >= g_cfg.kill_limit) {
        bots_trigger_match_end();
    }
}

static void ffa_on_match_end(void) {
    /* Determine winner across local player and all bots:
     * Reporters compete by filming score (tiebreak kills); combat roles by kills (tiebreak score). */
    uint8_t *ch = *(uint8_t **)VA_CHAR_PTR;
    int score_first = (ch && *(int32_t *)(ch + 0x7C) == 2);
    int best_kills = bots_get_local_player_kills();
    int best_score = bots_get_local_player_score();
    int winner_slot = 0; /* 0 = local player */

    for (int i = 0; i < g_num_bots; i++) {
        bots_sync_roster_slot(i);
        int better = 0;
        if (score_first) {
            better = (g_bots[i].score > best_score ||
                      (g_bots[i].score == best_score && g_bots[i].kills > best_kills));
        } else {
            better = (g_bots[i].kills > best_kills ||
                      (g_bots[i].kills == best_kills && g_bots[i].score > best_score));
        }
        if (better) {
            best_kills = g_bots[i].kills;
            best_score = g_bots[i].score;
            winner_slot = g_bots[i].roster_slot;
        }
    }

    /* Copy live roster -> summary roster (stock EXE skips this in offline mode @ 0x0044b95a) */
    mode_copy_live_to_summary_roster();

    uint8_t *arena = *(uint8_t **)VA_ARENA_STATE_PTR;
    uint8_t *pctx  = *(uint8_t **)VA_PLAYER_CTX_PTR;
    if (arena && pctx) {
        if (winner_slot == 0) {
            uint16_t local_id = (uint16_t)(*(uint32_t *)(pctx + 0x1C));
            engine_arena_write_begin();
            *(uint16_t *)(arena + 0x44) = local_id;
            engine_arena_write_end();
            if (g_cfg.winner_xp_bonus_pct > 0 && best_score > 0) {
                int bonus = (best_score * g_cfg.winner_xp_bonus_pct) / 100;
                if (bonus > 0) {
                    bots_award_player_bonus_xp(bonus);
                    bots_log("FFA Winner: Local Player (%d kills) -> +%d bonus XP", best_kills, bonus);
                }
            }
        } else {
            engine_arena_write_begin();
            *(uint16_t *)(arena + 0x44) = (uint16_t)bot_player_id(&g_bots[winner_slot - 1]);
            engine_arena_write_end();
            bots_log("FFA Winner: %s (%d kills)", g_bots[winner_slot - 1].name, best_kills);
        }
    }
}

static int ffa_allow_mongen(void) {
    return 0; /* Suppress generic WORLD.DAT [mongenNN] spawns in FFA */
}

const GameModeVTable g_mode_ffa = {
    "ffa",
    ffa_on_match_start,
    ffa_on_tick,
    ffa_on_actor_death,
    ffa_on_player_death,
    ffa_on_match_end,
    ffa_allow_mongen
};

/* Classic mode: leaves WORLD.DAT [mongenNN] generic spawns untouched, with clean Summary Screen */
static void classic_on_start(void) {
    bots_clear_roster();
    uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
    if (pctx) *(int32_t *)(pctx + 0xD4) = 0;
    *(int16_t *)((uint8_t *)VA_LIVE_ROSTER + PE_OFF_TEAM) = 0;
}
static void classic_on_end(void)   { mode_copy_live_to_summary_roster(); }
static void classic_tick(uint32_t now_ms) { (void)now_ms; }
static void classic_death(int a, int b) { (void)a; (void)b; }
static void classic_pdeath(int a) { (void)a; }
static int  classic_allow_mongen(void) { return 1; }

const GameModeVTable g_mode_classic = {
    "classic",
    classic_on_start,
    classic_tick,
    classic_death,
    classic_pdeath,
    classic_on_end,
    classic_allow_mongen
};
