#include "offline_bots.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int g_blue_kills   = 0; /* Team 1 (Local Player + Blue bots) */
static int g_yellow_kills = 0; /* Team 2 (Yellow bots) */
static int g_local_team   = 1; /* 1=Blue (combat), 0=Neutral (Reporter) */
static uint32_t g_next_film_ms = 0;
static uint32_t g_next_hud_sync_ms = 0;

static void tdm_sync_arena_hud(void) {
    uint8_t *arena = *(uint8_t **)VA_ARENA_STATE_PTR;
    if (!arena) return;
    engine_arena_write_begin();
    arena[0x03] = 1; /* Native Team Kill mode -> Blue Kills / Yellow Kills HUD */
    *(uint32_t *)(arena + 0x7C) = 0; /* Standard Blue vs Yellow labels */
    *(uint16_t *)(arena + 0x48) = (uint16_t)(g_cfg.kill_limit > 0 ? g_cfg.kill_limit : 25);
    *(uint16_t *)(arena + 0x4A) = (uint16_t)g_blue_kills;
    *(uint16_t *)(arena + 0x4C) = (uint16_t)g_yellow_kills;
    engine_arena_write_end();
}

static void tdm_build_roster(void) {
    int target_combat = g_cfg.bot_count;
    if (target_combat < 2) target_combat = 2;
    int rep_cnt = g_cfg.reporter_count;
    if (rep_cnt < 0) rep_cnt = 0;
    if (target_combat + rep_cnt > MAX_BOTS) {
        target_combat = MAX_BOTS - rep_cnt;
    }
    /* Guarantee exact even teams (N vs N including the local player) */
    if (g_local_team != 0) {
        if ((target_combat & 1) == 0) {
            if (target_combat + rep_cnt < MAX_BOTS) target_combat++;
            else if (target_combat > 1) target_combat--;
        }
    } else {
        if ((target_combat & 1) != 0) {
            if (target_combat + rep_cnt < MAX_BOTS) target_combat++;
            else if (target_combat > 2) target_combat--;
        }
    }

    int w_sol = g_cfg.weight_soldier > 0 ? g_cfg.weight_soldier : 0;
    int w_sci = g_cfg.weight_scientist > 0 ? g_cfg.weight_scientist : 0;
    int w_god = g_cfg.weight_godzilla > 0 ? g_cfg.weight_godzilla : 0;
    int w_sum = w_sol + w_sci + w_god;
    if (w_sum <= 0) { w_sol = 3; w_sci = 3; w_god = 2; w_sum = 8; }

    int role_pool[4][MAX_POOL];
    int role_cnt[4] = {0, 0, 0, 0};
    for (int i = 0; i < g_cfg.pool_count; i++) {
        int r = g_cfg.pool[i].role;
        if (r >= 0 && r < 4 && role_cnt[r] < MAX_POOL) {
            role_pool[r][role_cnt[r]++] = i;
        }
    }

    int role_cursor[4] = {0, 0, 0, 0};
    g_num_bots = 0;

    /* Balance teams: if local player is Team 1 (Blue), give Team 2 (Yellow) the extra bot on odd counts;
     * if local player is Team 0 (Reporter), split combat bots evenly between Blue and Yellow. */
    int yellow_target = (g_local_team == 1) ? (target_combat + 1) / 2 : target_combat / 2;
    int blue_assigned = 0, yellow_assigned = 0;

    for (int i = 0; i < target_combat; i++) {
        int m = i % w_sum;
        int role = (m < w_sol) ? 0 : (m < w_sol + w_sci ? 1 : 3);

        BotSlot *b = &g_bots[g_num_bots];
        memset(b, 0, sizeof(*b));
        b->active = 1;
        b->roster_slot = g_num_bots + 1;
        b->role = role;
        b->breath_charges = 6;

        /* Alternate Yellow (2) and Blue (1) so teams stay balanced */
        if (yellow_assigned < yellow_target && (yellow_assigned <= blue_assigned)) {
            b->team_id = 2; /* Yellow Team (Enemy) */
            yellow_assigned++;
        } else {
            b->team_id = 1; /* Blue Team (Allied with player) */
            blue_assigned++;
        }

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
            b->secondary_spell = (role == 0) ? 35 : (role == 1 ? 24 : 16);
            b->image_id = (role == 0) ? 1 : (role == 1 ? 11 : 16);
            b->max_hits = (role == 3) ? 125 : 95;
            b->max_velocity = (role == 3) ? 132 : 108;
            b->skill = SKILL_REGULAR;
            b->trait = TRAIT_BALANCED;
        }

        b->monster_template = (role == 3) ? 1 : (role == 1 ? 4 : 2);
        g_num_bots++;
    }

    /* Append passive roaming Reporter bots (role=2, team=0, Camera #14, -100 kill penalty) */
    for (int r = 0; r < rep_cnt && g_num_bots < MAX_BOTS; r++) {
        BotSlot *b = &g_bots[g_num_bots];
        memset(b, 0, sizeof(*b));
        b->active = 1;
        b->roster_slot = g_num_bots + 1;
        b->role = 2;             /* Reporter */
        b->team_id = 0;          /* Neutral / No Team */
        b->monster_template = 5; /* MONSTER.DAT [monster05] News Reporter (passive, roam) */

        if (role_cnt[2] > 0) {
            int p_idx = role_pool[2][role_cursor[2] % role_cnt[2]];
            const BotTemplate *t = &g_cfg.pool[p_idx];
            if (role_cursor[2] < role_cnt[2]) {
                strncpy(b->name, t->name, sizeof(b->name) - 1);
            } else {
                snprintf(b->name, sizeof(b->name), "Reporter-%u", (unsigned)(r + 1) & 0x3Fu);
            }
            role_cursor[2]++;
            b->primary_spell = 14; /* Camera */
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

    bots_log("TDM roster built: Blue=%d%s, Yellow=%d, Reporters=%d (local_team=%d, kill_limit=%d)",
             blue_assigned, (g_local_team == 1) ? "(+You)" : "", yellow_assigned, rep_cnt, g_local_team, g_cfg.kill_limit);
}

static void tdm_on_match_start(void) {
    bots_clear_roster();
    g_blue_kills = 0;
    g_yellow_kills = 0;
    g_next_film_ms = 0;
    g_next_hud_sync_ms = 0;

    /* Put combat players on Team 1 (Blue), or Team 0 (Neutral) if playing as Reporter (role==2) */
    uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
    uint8_t *ch   = *(uint8_t **)VA_CHAR_PTR;
    int is_rep = (ch && *(int32_t *)(ch + 0x7C) == 2);
    g_local_team = is_rep ? 0 : 1;
    if (pctx) {
        *(int32_t *)(pctx + 0xD4) = g_local_team;
        uint8_t *slot0 = (uint8_t *)VA_LIVE_ROSTER;
        *(int16_t *)(slot0 + PE_OFF_TEAM) = (int16_t)g_local_team;
    }

    tdm_build_roster();
    tdm_sync_arena_hud();

    for (int i = 0; i < g_num_bots; i++) {
        bots_sync_roster_slot(i);
        bots_spawn_slot(i, i);
        bots_sync_roster_slot(i);
    }

    if (g_cfg.kill_feed) {
        char msg[112];
        snprintf(msg, sizeof(msg), "Team Deathmatch (Blue vs Yellow): First to %d kills! Don't shoot Reporters (-100)!",
                 g_cfg.kill_limit);
        bots_hud_msg(msg);
    }
}

static void tdm_on_tick(uint32_t now_ms) {
    /* Throttle arena HUD sync to 1 Hz (avoids 60 Hz checksum lock/unlock thrash) */
    if (g_next_hud_sync_ms == 0) {
        g_next_hud_sync_ms = now_ms + 1000u;
    } else if ((int32_t)(now_ms - g_next_hud_sync_ms) >= 0) {
        g_next_hud_sync_ms = now_ms + 1000u;
        tdm_sync_arena_hud();
    }

    int do_film_pts = 0;
    if (g_next_film_ms == 0) {
        g_next_film_ms = now_ms + 12000;
    } else if ((int32_t)(now_ms - g_next_film_ms) >= 0) {
        g_next_film_ms = now_ms + 12000;
        do_film_pts = 1;
    }

    mode_tick_respawns(now_ms);
    if (do_film_pts) {
        for (int i = 0; i < g_num_bots; i++) {
            BotSlot *b = &g_bots[i];
            if (b->active && b->actor_idx > 0 && b->role == 2 && b->film_target_pid != 0) {
                /* Living Reporter bots actively filming a target earn +15 points every 12s */
                b->score += 15;
                bots_sync_roster_slot(i);
            }
        }
    }
}

static void tdm_check_limit(void) {
    tdm_sync_arena_hud();
    if (g_cfg.kill_limit > 0 && (g_blue_kills >= g_cfg.kill_limit || g_yellow_kills >= g_cfg.kill_limit)) {
        bots_trigger_match_end();
    }
}

static void tdm_on_actor_death(int victim_actor, int killer_id) {
    int v_idx = bots_find_by_actor(victim_actor);
    if (v_idx < 0) return;

    BotSlot *v = &g_bots[v_idx];
    if (v->actor_idx <= 0) return;
    v->deaths++;
    v->actor_idx = 0;
    v->respawn_at_ms = bots_now_ms() + (uint32_t)g_cfg.respawn_delay_ms;
    bots_sync_roster_slot(v_idx);

    char msg[112];
    if (killer_id == -1) {
        if (v->role == 2) {
            /* Killed a Reporter: -100 penalty, does NOT count as a team kill */
            bots_award_player_kill(-100, 0);
            if (g_cfg.kill_feed) {
                snprintf(msg, sizeof(msg), "PENALTY: You killed Reporter %s! (-100 pts)", v->name);
                bots_hud_msg(msg);
            }
        } else if (g_local_team == 1 && v->team_id == 1) {
            /* Friendly fire on Blue teammate */
            bots_award_player_kill(-50, 0);
            if (g_cfg.kill_feed) {
                snprintf(msg, sizeof(msg), "FRIENDLY FIRE: You killed teammate %s! (-50 pts)", v->name);
                bots_hud_msg(msg);
            }
        } else if (g_local_team == 1) {
            /* Valid enemy (Yellow) kill */
            bots_award_player_kill(50, 1);
            g_blue_kills++;
            if (g_cfg.kill_feed) {
                snprintf(msg, sizeof(msg), "You killed %s! (Blue %d - Yellow %d)",
                         v->name, g_blue_kills, g_yellow_kills);
                bots_hud_msg(msg);
            }
            tdm_check_limit();
        } else {
            /* Local neutral Reporter killed a combat bot: no team kill awarded */
            bots_award_player_kill(50, 1);
        }
    } else if (killer_id > 0) {
        int k_idx = bots_find_by_actor(killer_id);
        if (k_idx >= 0 && k_idx != v_idx) {
            BotSlot *k = &g_bots[k_idx];
            if (v->role == 2) {
                k->score -= 100;
                if (k->score < 0) k->score = 0;
                bots_sync_roster_slot(k_idx);
                if (g_cfg.kill_feed) {
                    snprintf(msg, sizeof(msg), "PENALTY: %s killed Reporter %s! (-100 pts)", k->name, v->name);
                    bots_hud_msg(msg);
                }
            } else if (k->team_id != v->team_id) {
                k->kills++;
                k->score += 50;
                bots_sync_roster_slot(k_idx);
                if (k->team_id == 1) g_blue_kills++;
                else if (k->team_id == 2) g_yellow_kills++;
                if (g_cfg.kill_feed) {
                    snprintf(msg, sizeof(msg), "%s killed %s! (Blue %d - Yellow %d)",
                             k->name, v->name, g_blue_kills, g_yellow_kills);
                    bots_hud_msg(msg);
                }
                chatter_on_kill(k_idx, v->name, bots_now_ms());
                tdm_check_limit();
            }
        }
    }
}

static void tdm_on_player_death(int killer_actor) {
    if (killer_actor <= 0) {
        if (g_cfg.kill_feed) bots_hud_msg("You died!");
        return;
    }
    int k_idx = bots_find_by_actor(killer_actor);
    if (k_idx < 0) return;

    BotSlot *k = &g_bots[k_idx];
    if (g_local_team == 0) {
        /* Local player is a neutral Reporter: penalize killer, do NOT award team kill */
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
    if (k->team_id == 2) {
        k->kills++;
        k->score += 50;
        g_yellow_kills++;
        bots_sync_roster_slot(k_idx);
        if (g_cfg.kill_feed) {
            char msg[112];
            snprintf(msg, sizeof(msg), "%s killed you! (Blue %d - Yellow %d)",
                     k->name, g_blue_kills, g_yellow_kills);
            bots_hud_msg(msg);
        }
        chatter_on_kill(k_idx, "you", bots_now_ms());
        tdm_check_limit();
    } else if (k->team_id == 1 && g_cfg.kill_feed) {
        char msg[112];
        snprintf(msg, sizeof(msg), "FRIENDLY FIRE: Teammate %s killed you!", k->name);
        bots_hud_msg(msg);
    }
}

static void tdm_on_match_end(void) {
    for (int i = 0; i < g_num_bots; i++) {
        bots_sync_roster_slot(i);
    }

    /* Copy live roster -> summary roster so all bots & Reporters appear on Summary Screen */
    mode_copy_live_to_summary_roster();

    uint8_t *arena = *(uint8_t **)VA_ARENA_STATE_PTR;
    if (arena) {
        /* 0 = Draw, 3 = Team 1 (Blue) wins, 4 = Team 2 (Yellow) wins */
        if (g_blue_kills == g_yellow_kills) {
            engine_arena_write_begin();
            *(uint32_t *)(arena + 0x88) = 0u;
            engine_arena_write_end();
            bots_log("TDM Result: Draw (%d-%d)", g_blue_kills, g_yellow_kills);
        } else if (g_blue_kills > g_yellow_kills) {
            engine_arena_write_begin();
            *(uint32_t *)(arena + 0x88) = 3u;
            engine_arena_write_end();
            if (g_local_team == 1) {
                int my_score = bots_get_local_player_score();
                if (g_cfg.winner_xp_bonus_pct > 0 && my_score > 0) {
                    int bonus = (my_score * g_cfg.winner_xp_bonus_pct) / 100;
                    if (bonus > 0) {
                        bots_award_player_bonus_xp(bonus);
                        bots_log("TDM Winner: Blue Team (%d-%d) -> +%d bonus XP", g_blue_kills, g_yellow_kills, bonus);
                    }
                }
            } else {
                bots_log("TDM Winner: Blue Team (%d-%d) (local Reporter, no team bonus)", g_blue_kills, g_yellow_kills);
            }
        } else {
            engine_arena_write_begin();
            *(uint32_t *)(arena + 0x88) = 4u;
            engine_arena_write_end();
            bots_log("TDM Winner: Yellow Team (%d-%d)", g_yellow_kills, g_blue_kills);
        }
    }
}

static int tdm_allow_mongen(void) {
    return 0; /* Suppress generic WORLD.DAT [mongenNN] spawns in TDM */
}

const GameModeVTable g_mode_tdm = {
    "tdm",
    tdm_on_match_start,
    tdm_on_tick,
    tdm_on_actor_death,
    tdm_on_player_death,
    tdm_on_match_end,
    tdm_allow_mongen
};
