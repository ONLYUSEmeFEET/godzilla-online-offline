#include "offline_bots.h"
#include <stdlib.h>

/* ============================================================================
 * Phase 2B: Utility Goal Evaluator, EFNY Objective-First Foraging,
 * Range-Matched Combat, Anti-Clump Flank Roaming & Smart Reporter
 * ============================================================================ */

static int g_bfs_cursor = 0;

const char *brain_state_short(BotState s) {
    switch (s) {
        case STATE_ROAM:    return "ROAM";
        case STATE_HUNT:    return "HUNT";
        case STATE_ENGAGE:  return "ENGAGE";
        case STATE_RETREAT: return "RETRT";
        case STATE_REGROUP: return "REGP";
        case STATE_FILM:    return "FILM";
        case STATE_FORAGE:  return "FORAG";
        default:            return "IDLE";
    }
}

const char *brain_state_name(BotState s) {
    switch (s) {
        case STATE_ROAM:    return "ROAM";
        case STATE_HUNT:    return "HUNT";
        case STATE_ENGAGE:  return "ENGAGE";
        case STATE_RETREAT: return "RETREAT";
        case STATE_REGROUP: return "REGROUP";
        case STATE_FILM:    return "FILM";
        case STATE_FORAGE:  return "FORAGE";
        default:            return "UNKNOWN";
    }
}

static void set_state(BotSlot *b, BotState ns, uint32_t now_ms) {
    if (b->state != ns) {
        BotState old_s = b->state;
        b->state = ns;
        b->state_dwell_until_ms = now_ms + 600u;
        debug_log_state(b, old_s, ns, now_ms);
    }
}

static int isqrt32(int v) {
    if (v <= 0) return 0;
    uint32_t x = (uint32_t)v;
    uint32_t r = 0;
    uint32_t bit = 1u << 30;
    while (bit > x) bit >>= 2;
    while (bit != 0) {
        if (x >= r + bit) {
            x -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return (int)r;
}

static int spell_score_for_dist(int spell_id, int dist) {
    int max_r = combat_weapon_range(spell_id);
    if (dist > max_r + 24) return 5; /* Penalize out-of-range weapons */
    switch (spell_id) {
        case 1:  return (dist >= 120) ? 90 : 60;
        case 2:  return (dist >= 220) ? 100 : (dist >= 150 ? 70 : 15);
        case 4:  return (dist >= 180) ? 95 : (dist >= 120 ? 65 : 20);
        case 18: return (dist <= 160) ? 100 : (dist <= 220 ? 60 : 10);
        case 23: return (dist >= 100 && dist <= 256) ? 95 : 55;
        case 24: return (dist <= 64) ? 100 : 15;
        case 25: return (dist >= 150) ? 95 : 55;
        case 26: return (dist <= 200) ? 95 : 10;
        case 35: return (dist <= 170) ? 100 : (dist <= 340 ? 75 : 20);
        case 43: return (dist >= 240) ? 100 : (dist >= 140 ? 70 : 30);
        default: return (dist >= 110 && dist <= 340) ? 75 : 50;
    }
}

static int retreat_hp_pct(BotTrait trait) {
    if (trait == TRAIT_CAUTIOUS) return 50;
    if (trait == TRAIT_RECKLESS) return 10;
    return 30;
}

void brain_reset(void) {
    g_bfs_cursor = 0;
    for (int i = 0; i < MAX_BOTS; i++) {
        g_bots[i].state = (g_bots[i].role == 2) ? STATE_FILM : STATE_ROAM;
        g_bots[i].last_logged_state = g_bots[i].state;
        g_bots[i].target_actor = 0;
        g_bots[i].last_seen_x = 0;
        g_bots[i].last_seen_y = 0;
        g_bots[i].last_seen_ms = 0;
        g_bots[i].first_spotted_ms = 0;
        g_bots[i].spotted_target = 0;
        g_bots[i].goal_tx = -1;
        g_bots[i].goal_ty = -1;
        g_bots[i].goal_until_ms = 0;
        g_bots[i].strafe_dir = (rand() & 1) ? 1 : -1;
        g_bots[i].strafe_until_ms = 0;
        g_bots[i].last_combat_ms = 0;
        g_bots[i].next_regen_ms = 0;
        g_bots[i].film_target_pid = 0;
        g_bots[i].film_lock_until_ms = 0;
        g_bots[i].next_chatter_ms = 0;
        g_bots[i].next_tag_ms = 0;
        g_bots[i].tag_showing_state = -1;
        g_bots[i].next_fire_ms = 0;
        g_bots[i].los_lost_ms = 0;
        g_bots[i].retreat_until_ms = 0;
        g_bots[i].steer_x = 0;
        g_bots[i].steer_y = 0;
        g_bots[i].steer_src_tx = -1;
        g_bots[i].steer_src_ty = -1;
        g_bots[i].steer_goal_tx = -1;
        g_bots[i].steer_goal_ty = -1;
        g_bots[i].next_steer_ms = 0;
        g_bots[i].state_dwell_until_ms = 0;
        g_bots[i].gunfire_ignore_until_ms = 0;
        g_bots[i].retreat_cooldown_until_ms = 0;
        g_bots[i].unstuck_until_ms = 0;
        g_bots[i].unstuck_angle = 0;
        g_bots[i].next_door_ms = 0;
        g_bots[i].blacklist_tx = -1;
        g_bots[i].blacklist_ty = -1;
        g_bots[i].blacklist_until_ms = 0;
        g_bots[i].claimed_fish_idx = -1;
        g_bots[i].slow_until_ms = 0;
        g_bots[i].slow_pct = 0;
        g_bots[i].blind_until_ms = 0;
        g_bots[i].dot_next_ms = 0;
        g_bots[i].dot_dmg = 0;
        g_bots[i].dot_owner_actor = 0;
        g_bots[i].dot_owner_slot = -1;
        g_bots[i].stun_until_ms = 0;
        g_bots[i].lunge_until_ms = 0;
        g_bots[i].medkits_left = 2;
        g_bots[i].medkit_cd_until_ms = 0;
        g_bots[i].mine_cd_until_ms = 0;
    }
}

static void clear_bot_cc(BotSlot *b) {
    b->slow_until_ms = 0;
    b->slow_pct = 0;
    b->blind_until_ms = 0;
    b->dot_next_ms = 0;
    b->dot_dmg = 0;
    b->dot_owner_actor = 0;
    b->dot_owner_slot = -1;
    b->stun_until_ms = 0;
    b->lunge_until_ms = 0;
}

void brain_on_bot_spawn(int idx, uint32_t now_ms) {
    if (idx < 0 || idx >= g_num_bots) return;
    BotSlot *b = &g_bots[idx];
    b->state = (b->role == 2) ? STATE_FILM : STATE_ROAM;
    b->last_logged_state = b->state;
    b->target_actor = 0;
    b->last_seen_ms = 0;
    b->first_spotted_ms = 0;
    b->spotted_target = 0;
    b->goal_tx = -1;
    b->goal_ty = -1;
    b->goal_until_ms = 0;
    b->strafe_dir = (rand() & 1) ? 1 : -1;
    b->strafe_until_ms = now_ms + 800u + (uint32_t)(rand() % 1000);
    b->last_combat_ms = 0; /* 0 = out of combat so newly spawned EFNY BabyGs forage immediately */
    b->next_regen_ms = now_ms + 500u;
    b->film_target_pid = 0;
    b->film_lock_until_ms = 0;
    b->tag_showing_state = -1;
    b->next_tag_ms = 0;
    b->next_fire_ms = now_ms + 300u;
    b->los_lost_ms = 0;
    b->retreat_until_ms = 0;
    b->steer_x = 0;
    b->steer_y = 0;
    b->steer_src_tx = -1;
    b->steer_src_ty = -1;
    b->steer_goal_tx = -1;
    b->steer_goal_ty = -1;
    b->next_steer_ms = 0;
    b->state_dwell_until_ms = 0;
    b->gunfire_ignore_until_ms = 0;
    b->retreat_cooldown_until_ms = 0;
    b->unstuck_until_ms = 0;
    b->unstuck_angle = 0;
    b->next_door_ms = 0;
    b->blacklist_tx = -1;
    b->blacklist_ty = -1;
    b->blacklist_until_ms = 0;
    b->claimed_fish_idx = -1;
    clear_bot_cc(b);
    b->medkits_left = (b->role == 0) ? 1 : 0;
    b->medkit_cd_until_ms = 0;
    b->mine_cd_until_ms = now_ms + 15000u;
    b->spawn_protect_until_ms = now_ms + 1500u;
}

void brain_on_bot_death(int idx) {
    if (idx < 0 || idx >= g_num_bots) return;
    BotSlot *b = &g_bots[idx];
    int dead_pid = bot_player_id(b);
    b->target_actor = 0;
    b->spotted_target = 0;
    b->first_spotted_ms = 0;
    b->last_seen_ms = 0;
    b->film_target_pid = 0;
    b->tag_showing_state = -1;
    b->claimed_fish_idx = -1;
    clear_bot_cc(b);
    nav_clear_bot_los(idx);

    for (int i = 0; i < g_num_bots; i++) {
        if (g_bots[i].active && g_bots[i].role == 2 && g_bots[i].film_target_pid == dead_pid) {
            g_bots[i].film_target_pid = 0;
            g_bots[i].film_lock_until_ms = 0;
            bots_sync_roster_slot(i);
        }
    }
}

/* Range-matched class weapon selection driven by SPELL.BIN true ranges */
static void update_class_weapon(BotSlot *b, uint8_t *a, int dist2, uint32_t now_ms) {
    int dist = isqrt32(dist2);
    if (b->role == 3) {
        if (b->breath_charges < 6) {
            if (b->next_breath_ms == 0) {
                b->next_breath_ms = now_ms + 10000u;
            } else if ((int32_t)(now_ms - b->next_breath_ms) >= 0) {
                b->breath_charges++;
                b->next_breath_ms = (b->breath_charges < 6) ? (now_ms + 10000u) : 0;
            }
        }
        int spell;
        if (b->breath_charges > 0 && dist >= 100 && dist <= 295) {
            spell = 3;  /* Breath Burst (SPELL.BIN range=312) */
        } else if (dist >= 52 && dist <= 106) {
            spell = 16; /* Lunge (SPELL.BIN range=112) */
        } else {
            static const int melee_seq[2] = { 15, 34 }; /* Bite (48u), Tail (48u) */
            if (b->next_swap_ms == 0 || (int32_t)(now_ms - b->next_swap_ms) >= 0) {
                b->melee_cycle = (b->melee_cycle + 1) & 1;
                b->next_swap_ms = now_ms + 1200u;
            }
            spell = melee_seq[b->melee_cycle];
        }
        *(int16_t *)(a + ACT_OFF_SPELL) = (int16_t)spell;
        return;
    }

    if ((b->role == 0 || b->role == 1) && b->secondary_spell > 0) {
        int p_score = spell_score_for_dist(b->primary_spell, dist);
        int s_score = spell_score_for_dist(b->secondary_spell, dist);
        int want = (s_score > p_score) ? b->secondary_spell : b->primary_spell;
        *(int16_t *)(a + ACT_OFF_SPELL) = (int16_t)want;
    }
}

static int get_target_pos(int target_actor, int *out_x, int *out_y) {
    if (target_actor == -1) {
        uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
        if (!pctx || *(int32_t *)(pctx + 0xDC) != 0) return 0;
        *out_x = *(int32_t *)(pctx + 0x20);
        *out_y = *(int32_t *)(pctx + 0x24);
        return 1;
    }
    if (target_actor > 0 && target_actor < MAX_ACTORS) {
        uint8_t *ta = actor_ptr(target_actor);
        if (!ta || *(int16_t *)(ta + ACT_OFF_ACTIVE) == 0 || *(int16_t *)(ta + ACT_OFF_CUR_HITS) <= 0) {
            return 0;
        }
        *out_x = (uint16_t)(*(int16_t *)(ta + ACT_OFF_X_INT));
        *out_y = (uint16_t)(*(int16_t *)(ta + ACT_OFF_Y_INT));
        return 1;
    }
    return 0;
}

static int has_live_los_to_target(int bot_actor, int target_actor) {
    if (target_actor == -1) return nav_bot_sees_local(bot_actor);
    if (target_actor > 0)   return nav_bot_sees_bot(bot_actor, target_actor);
    return 0;
}

static uint32_t fire_cooldown_ms(int spell_id) {
    switch (spell_id) {
        case 1:  return 850;  /* Machine Gun: balanced burst cadence (was 500ms laser) */
        case 35: return 1350; /* Shotgun */
        case 23: return 1400; /* Air Taser (3s stun) */
        case 26: return 1300; /* Pepper Spray */
        case 2:  return 2800; /* Rocket Launcher (~106 avg native dmg) */
        case 4:  return 2200; /* Grenade Launcher */
        case 3:  return 1800; /* Breath Burst */
        case 15: case 16: case 24: case 34: return 900; /* Melee */
        default: return 1400;
    }
}

/* Smart Reporter tick: evaluates BOTH combat bots AND local player (-1 sentinel),
 * 3s hysteresis lock, and unified locomotion (so Reporters yield doorways smoothly). */
static void tick_reporter(int idx, BotSlot *b, uint8_t *a, uint32_t now_ms) {
    set_state(b, STATE_FILM, now_ms);
    *(int16_t *)(a + ACT_OFF_ATTACKER) = 0;

    int bx = (uint16_t)(*(int16_t *)(a + ACT_OFF_X_INT));
    int by = (uint16_t)(*(int16_t *)(a + ACT_OFF_Y_INT));
    int bz = *(int16_t *)(a + ACT_OFF_Z_INT);
    int max_vel = *(int16_t *)(a + ACT_OFF_MAX_VEL);
    if (max_vel <= 0) max_vel = 95;

    if (b->unstuck_until_ms != 0 && (int32_t)(now_ms - b->unstuck_until_ms) < 0) {
        *(int16_t *)(a + ACT_OFF_ANGLE) = b->unstuck_angle;
        *(int16_t *)(a + ACT_OFF_CUR_VEL) = (int16_t)max_vel;
        return;
    }

    if (b->last_seen_ms != 0 && (int32_t)(now_ms - b->last_seen_ms) < 2500) {
        int dx = bx - b->last_seen_x;
        int dy = by - b->last_seen_y;
        int16_t away = bots_angle_to(b->last_seen_x, b->last_seen_y, bx + dx, by + dy);
        *(int16_t *)(a + ACT_OFF_ANGLE) = away;
        *(int16_t *)(a + ACT_OFF_CUR_VEL) = loco_probe_whisker(bx, by, bz, away) ? (int16_t)max_vel : 0;
        return;
    }

    /* Check if current locked film target is still alive during 3s hysteresis window */
    int locked = (b->film_target_pid != 0 && b->film_lock_until_ms != 0 &&
                  (int32_t)(now_ms - b->film_lock_until_ms) < 0);
    int best_pid = 0;
    int best_actor = 0; /* -1 = local player, >0 = bot actor_idx */
    int best_score = 0x7FFFFFFF;
    int best_tx = 0, best_ty = 0;

    uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
    uint8_t *ch   = *(uint8_t **)VA_CHAR_PTR;
    int local_alive = (pctx && *(int32_t *)(pctx + 0xDC) == 0);
    int local_is_rep = (ch && *(int32_t *)(ch + 0x7C) == 2);

    if (locked) {
        if (b->film_target_pid == -1 && local_alive && !local_is_rep) {
            best_pid = -1;
            best_actor = -1;
            best_tx = *(int32_t *)(pctx + 0x20);
            best_ty = *(int32_t *)(pctx + 0x24);
        } else if (b->film_target_pid > 0) {
            for (int j = 0; j < g_num_bots; j++) {
                BotSlot *c = &g_bots[j];
                if (!c->active || c->role == 2 || c->actor_idx <= 0) continue;
                if (bot_player_id(c) != b->film_target_pid) continue;
                uint8_t *ca = actor_ptr(c->actor_idx);
                if (ca && *(int16_t *)(ca + ACT_OFF_ACTIVE) != 0 && *(int16_t *)(ca + ACT_OFF_CUR_HITS) > 0) {
                    best_pid = b->film_target_pid;
                    best_actor = c->actor_idx;
                    best_tx = (uint16_t)(*(int16_t *)(ca + ACT_OFF_X_INT));
                    best_ty = (uint16_t)(*(int16_t *)(ca + ACT_OFF_Y_INT));
                }
                break;
            }
        }
    }

    if (best_pid == 0) {
        if (local_alive && !local_is_rep) {
            int px = *(int32_t *)(pctx + 0x20);
            int py = *(int32_t *)(pctx + 0x24);
            int dx = px - bx, dy = py - by;
            int d2 = dx * dx + dy * dy;
            int sc = d2 / 2; /* Slightly favor filming the local player */
            if (sc < best_score) {
                best_score = sc;
                best_pid = -1;
                best_actor = -1;
                best_tx = px;
                best_ty = py;
            }
        }
        for (int j = 0; j < g_num_bots; j++) {
            if (j == idx) continue;
            BotSlot *c = &g_bots[j];
            if (!c->active || c->role == 2 || c->actor_idx <= 0 || c->actor_idx >= MAX_ACTORS) continue;
            uint8_t *ca = actor_ptr(c->actor_idx);
            if (!ca || *(int16_t *)(ca + ACT_OFF_ACTIVE) == 0 || *(int16_t *)(ca + ACT_OFF_CUR_HITS) <= 0) continue;

            int cx = (uint16_t)(*(int16_t *)(ca + ACT_OFF_X_INT));
            int cy = (uint16_t)(*(int16_t *)(ca + ACT_OFF_Y_INT));
            int dx = cx - bx, dy = cy - by;
            int d2 = dx * dx + dy * dy;
            int score = (c->state == STATE_ENGAGE) ? (d2 / 4) : d2;
            if (score < best_score) {
                best_score = score;
                best_pid = bot_player_id(c);
                best_actor = c->actor_idx;
                best_tx = cx;
                best_ty = cy;
            }
        }
    }

    if (best_pid != 0) {
        if (b->film_target_pid != best_pid) {
            b->film_target_pid = best_pid;
            b->film_lock_until_ms = now_ms + 3000u;
            bots_sync_roster_slot(idx);
            chatter_on_callout(idx, 2, now_ms);
        }

        int dx = best_tx - bx, dy = best_ty - by;
        int d2 = dx * dx + dy * dy;
        int sees = (best_actor == -1) ? nav_bot_sees_local(b->actor_idx)
                                      : nav_bot_sees_bot(b->actor_idx, best_actor);

        if (sees && d2 >= 220 * 220 && d2 <= 420 * 420 && nav_tile_type(bx >> 6, by >> 6) != NAV_DOOR) {
            *(int16_t *)(a + ACT_OFF_ANGLE) = bots_angle_to(bx, by, best_tx, best_ty);
            *(int16_t *)(a + ACT_OFF_CUR_VEL) = 0;
        } else if (d2 < 220 * 220) {
            int16_t back = bots_angle_to(best_tx, best_ty, bx, by);
            if (loco_probe_whisker(bx, by, bz, back)) {
                *(int16_t *)(a + ACT_OFF_ANGLE) = back;
                *(int16_t *)(a + ACT_OFF_CUR_VEL) = (int16_t)((max_vel * 3) / 4);
            } else {
                *(int16_t *)(a + ACT_OFF_ANGLE) = bots_angle_to(bx, by, best_tx, best_ty);
                *(int16_t *)(a + ACT_OFF_CUR_VEL) = 0;
            }
        } else {
            loco_steer_to_goal(idx, b, a, bx, by, best_tx >> 6, best_ty >> 6, max_vel, now_ms);
        }
    } else {
        if (b->film_target_pid != 0) {
            b->film_target_pid = 0;
            b->film_lock_until_ms = 0;
            bots_sync_roster_slot(idx);
        }
        if (b->goal_tx < 0 || (int32_t)(now_ms - b->goal_until_ms) >= 0) {
            if (nav_pick_random_walkable(&b->goal_tx, &b->goal_ty)) {
                b->goal_until_ms = now_ms + 8000u;
            }
        }
        loco_steer_to_goal(idx, b, a, bx, by, b->goal_tx, b->goal_ty, max_vel, now_ms);
    }
}

void brain_tick(uint32_t now_ms) {
    if (g_num_bots <= 0) return;

    /* Round-robin iteration order so NAV_MAX_BFS_PER_FRAME is shared fairly across all bots */
    if (g_bfs_cursor >= g_num_bots) g_bfs_cursor = 0;
    int start_idx = g_bfs_cursor;
    g_bfs_cursor = (g_bfs_cursor + 1) % g_num_bots;

    const int32_t *sin_tbl = (const int32_t *)VA_SIN_TABLE;
    const int32_t *cos_tbl = (const int32_t *)VA_COS_TABLE;

    for (int step = 0; step < g_num_bots; step++) {
        int i = (start_idx + step) % g_num_bots;
        BotSlot *b = &g_bots[i];
        if (!b->active || b->actor_idx <= 0 || b->actor_idx >= MAX_ACTORS) continue;

        uint8_t *a = actor_ptr(b->actor_idx);
        if (!a || *(int16_t *)(a + ACT_OFF_ACTIVE) == 0 ||
            *(int16_t *)(a + ACT_OFF_TYPE) != 2 ||
            *(int16_t *)(a + ACT_OFF_CUR_HITS) <= 0) {
            continue;
        }

        /* Smart Reporters (apply passive regen before continue so bot_regen=retail heals Reporters!) */
        if (b->role == 2) {
            int cur_hp = *(int16_t *)(a + ACT_OFF_CUR_HITS);
            int max_hp = *(int16_t *)(a + ACT_OFF_MAX_HITS);
            if (max_hp <= 0) max_hp = 70;
            if ((g_cfg.bot_regen == BOT_REGEN_ALL || g_cfg.bot_regen == BOT_REGEN_RETAIL) &&
                cur_hp > 0 && cur_hp < max_hp &&
                (b->last_combat_ms == 0 || (int32_t)(now_ms - b->last_combat_ms) >= 4000) &&
                (int32_t)(now_ms - b->next_regen_ms) >= 0) {
                int add = max_hp / 100;
                if (add < 1) add = 1;
                cur_hp += add;
                if (cur_hp > max_hp) cur_hp = max_hp;
                *(int16_t *)(a + ACT_OFF_CUR_HITS) = (int16_t)cur_hp;
                b->prev_hp = (int16_t)cur_hp;
                b->next_regen_ms = now_ms + 500u;
            }
            tick_reporter(i, b, a, now_ms);
            loco_tick_doors_and_stuck(i, b, a, now_ms);
            continue;
        }

        int bx = (uint16_t)(*(int16_t *)(a + ACT_OFF_X_INT));
        int by = (uint16_t)(*(int16_t *)(a + ACT_OFF_Y_INT));
        int bz = *(int16_t *)(a + ACT_OFF_Z_INT);
        int cur_hp = *(int16_t *)(a + ACT_OFF_CUR_HITS);
        int max_hp = *(int16_t *)(a + ACT_OFF_MAX_HITS);
        if (max_hp <= 0) max_hp = 100;
        int max_vel = *(int16_t *)(a + ACT_OFF_MAX_VEL);
        if (max_vel <= 0) max_vel = 105;

        /* Detect hits from verified attacker (no false hit_att == 0 -> -1 blame) */
        if (cur_hp < b->prev_hp) {
            int16_t hit_att = *(int16_t *)(a + ACT_OFF_ATTACKER);
            if (hit_att != 0) {
                perception_on_damage(b->actor_idx, (int)hit_att, bx, by, now_ms);
            } else {
                b->last_combat_ms = now_ms;
            }
        }
        b->prev_hp = (int16_t)cur_hp;

        /* Out-of-combat bot_regen: OFF(0)=none, ALL(1)=everyone, RETAIL(2)=Scientists & Reporters only */
        int allow_hp_regen = (g_cfg.bot_regen == BOT_REGEN_ALL) ||
                             (g_cfg.bot_regen == BOT_REGEN_RETAIL && (b->role == 1 || b->role == 2));
        if (allow_hp_regen && cur_hp > 0 && cur_hp < max_hp &&
            (b->last_combat_ms == 0 || (int32_t)(now_ms - b->last_combat_ms) >= 4000) &&
            (int32_t)(now_ms - b->next_regen_ms) >= 0) {
            int add = max_hp / 100;
            if (add < 1) add = 1;
            cur_hp += add;
            if (cur_hp > max_hp) cur_hp = max_hp;
            *(int16_t *)(a + ACT_OFF_CUR_HITS) = (int16_t)cur_hp;
            b->prev_hp = (int16_t)cur_hp;
            b->next_regen_ms = now_ms + 500u;
        }

        /* Soldier #20 Medkit: usable whenever HP < 50% (including Reckless Soldiers!) */
        if (b->role == 0 && b->medkits_left > 0 && cur_hp > 0 && cur_hp * 2 < max_hp &&
            (b->medkit_cd_until_ms == 0 || (int32_t)(now_ms - b->medkit_cd_until_ms) >= 0)) {
            b->medkits_left--;
            b->medkit_cd_until_ms = now_ms + 8000u;
            cur_hp += 50;
            if (cur_hp > max_hp) cur_hp = max_hp;
            *(int16_t *)(a + ACT_OFF_CUR_HITS) = (int16_t)cur_hp;
            b->prev_hp = (int16_t)cur_hp;
            bots_play_spatial_sfx(bx, by, SFX_MEDKIT, 512);
        }

        /* Soldier #17 Proximity Mine: occasionally place at choke/doorways while patrolling */
        if (b->role == 0 && b->state == STATE_ROAM && !lms_is_staging(now_ms) &&
            (b->mine_cd_until_ms == 0 || (int32_t)(now_ms - b->mine_cd_until_ms) >= 0) &&
            nav_tile_type(bx >> 6, by >> 6) == NAV_WALKABLE) {
            combat_place_mine(i, now_ms);
        }

        /* Check live target visibility & immediately clear dead targets */
        int tx = 0, ty = 0;
        int has_target = (b->target_actor != 0) && get_target_pos(b->target_actor, &tx, &ty);
        if (b->target_actor != 0 && !has_target) {
            b->target_actor = 0;
            b->spotted_target = 0;
            b->first_spotted_ms = 0;
            b->last_seen_ms = 0;
            b->los_lost_ms = 0;
        }
        int sees_target = has_target && has_live_los_to_target(b->actor_idx, b->target_actor);
        int target_d2 = has_target ? ((tx - bx) * (tx - bx) + (ty - by) * (ty - by)) : 0x7FFFFFFF;
        int hp_pct = (cur_hp * 100) / max_hp;
        int ret_thresh = retreat_hp_pct(b->trait);
        /* EFNY Baby Godzillas prioritize surviving to grow & escape over brawling */
        if (g_cfg.mode == MODE_EFNY && b->role == 3 && ret_thresh < 55) {
            ret_thresh = 55;
        }

        if (sees_target) {
            b->los_lost_ms = 0;
        } else if (b->state == STATE_ENGAGE && has_target && b->los_lost_ms == 0) {
            b->los_lost_ms = now_ms;
        }
        int engage_grace = (b->state == STATE_ENGAGE && has_target &&
                            b->los_lost_ms != 0 && (int32_t)(now_ms - b->los_lost_ms) < 1200);
        int dwell_active = (b->state_dwell_until_ms != 0 && (int32_t)(now_ms - b->state_dwell_until_ms) < 0);
        int retreat_ready = (b->retreat_cooldown_until_ms == 0 || (int32_t)(now_ms - b->retreat_cooldown_until_ms) >= 0);

        /* EFNY Baby Godzilla Objective-First Utility Check & EggStatica Carrier Priority */
        int is_efny_zilla = (g_cfg.mode == MODE_EFNY && b->role == 3);
        int is_egg_carrier = eggs_bot_is_carrying(i);
        int recent_hit = (b->last_combat_ms != 0 && (int32_t)(now_ms - b->last_combat_ms) < 2500);
        int want_engage = (sees_target || engage_grace) && !is_egg_carrier;
        if (is_efny_zilla && want_engage) {
            /* Engage Humans only inside 180u close self-defense range; never abandon
             * fish foraging to chase distant ranged Soldiers/Scientists. */
            if (target_d2 > 180 * 180) {
                want_engage = 0;
            }
        }

        /* Goal / State transitions */
        if (b->state == STATE_RETREAT) {
            /* Unconditional timeout exit prevents permanent cornered-retreat trap */
            int timed_out = (b->retreat_until_ms != 0 && (int32_t)(now_ms - b->retreat_until_ms) >= 0);
            int recovered = (!sees_target && hp_pct >= ret_thresh + 20);
            if (timed_out || recovered) {
                b->retreat_cooldown_until_ms = now_ms + 6000u;
                b->goal_tx = -1;
                set_state(b, is_efny_zilla ? STATE_FORAGE : STATE_ROAM, now_ms);
            }
        } else if (retreat_ready && hp_pct < ret_thresh && (sees_target || recent_hit)) {
            set_state(b, STATE_RETREAT, now_ms);
            b->goal_tx = -1;
            b->retreat_until_ms = now_ms + 5000u;
        } else if (want_engage) {
            set_state(b, STATE_ENGAGE, now_ms);
        } else {
            int must_leave = (b->state == STATE_ENGAGE && !has_target) ||
                             (b->state == STATE_HUNT && b->last_seen_ms == 0);
            if (!dwell_active || must_leave) {
                if (is_efny_zilla) {
                    int ftx = -1, fty = -1, fidx = -1;
                    if (efny_find_needed_fish_ex(i, b, bx, by, now_ms, &ftx, &fty, &fidx)) {
                        b->goal_tx = ftx;
                        b->goal_ty = fty;
                        b->claimed_fish_idx = (int8_t)fidx;
                        b->goal_until_ms = now_ms + 3000u;
                        set_state(b, STATE_FORAGE, now_ms);
                    } else if (b->last_seen_ms != 0 && (int32_t)(now_ms - b->last_seen_ms) < 6000) {
                        set_state(b, STATE_HUNT, now_ms);
                    } else {
                        set_state(b, STATE_ROAM, now_ms);
                    }
                } else if (b->last_seen_ms != 0 && (int32_t)(now_ms - b->last_seen_ms) < 8000) {
                    set_state(b, STATE_HUNT, now_ms);
                } else {
                    set_state(b, STATE_ROAM, now_ms);
                }
            }
        }

        /* Apply CC (Stun/Slow) and BabyG Lunge boost uniformly before all movement paths */
        if (b->stun_until_ms != 0 && (int32_t)(now_ms - b->stun_until_ms) < 0) {
            *(int16_t *)(a + ACT_OFF_CUR_VEL) = 0;
            loco_tick_doors_and_stuck(i, b, a, now_ms);
            continue;
        }
        if (b->slow_until_ms != 0 && (int32_t)(now_ms - b->slow_until_ms) < 0 && b->slow_pct > 0) {
            int pct = b->slow_pct > 85 ? 85 : b->slow_pct;
            max_vel = (max_vel * (100 - pct)) / 100;
            if (max_vel < 18) max_vel = 18;
        }
        if (b->lunge_until_ms != 0 && (int32_t)(now_ms - b->lunge_until_ms) < 0) {
            max_vel = (max_vel * 22) / 10;
            if (max_vel > 320) max_vel = 320;
        }

        /* Execute current goal via unified locomotion */
        if (b->unstuck_until_ms != 0 && (int32_t)(now_ms - b->unstuck_until_ms) < 0) {
            *(int16_t *)(a + ACT_OFF_ANGLE) = b->unstuck_angle;
            *(int16_t *)(a + ACT_OFF_CUR_VEL) = (int16_t)max_vel;
        } else if (b->state == STATE_ENGAGE && has_target) {
            *(int16_t *)(a + ACT_OFF_ATTACKER) = (int16_t)b->target_actor;
            update_class_weapon(b, a, target_d2, now_ms);

            if ((int32_t)(now_ms - b->strafe_until_ms) >= 0) {
                b->strafe_dir = -b->strafe_dir;
                b->strafe_until_ms = now_ms + 1200u + (uint32_t)(rand() % 1000);
            }

            int sp_now = *(int16_t *)(a + ACT_OFF_SPELL);
            int pref_min, pref_max;
            if (b->role == 3) {
                if (sp_now == 3) { pref_min = 110; pref_max = 260; }
                else if (sp_now == 16) { pref_min = 48; pref_max = 96; }
                else { pref_min = 24; pref_max = 42; } /* Close right into 48u Bite/Tail range! */
            } else if (b->role == 1) {
                pref_min = 100; pref_max = 235;
            } else {
                pref_min = 140; pref_max = (sp_now == 35) ? 290 : 360;
            }

            int16_t face_ang = bots_angle_to(bx, by, tx, ty);
            if (target_d2 > pref_max * pref_max || !sees_target) {
                /* Use unified NavGrid + Boids + 5-whisker steering to close/round corners (zero vel=0 freeze!) */
                loco_steer_to_goal(i, b, a, bx, by, tx >> 6, ty >> 6, max_vel, now_ms);
            } else if (target_d2 < pref_min * pref_min && b->role != 3) {
                int16_t back = (int16_t)((face_ang + 2048 + b->strafe_dir * 256) & 4095);
                if (loco_probe_whisker(bx, by, bz, back)) {
                    *(int16_t *)(a + ACT_OFF_ANGLE) = back;
                    *(int16_t *)(a + ACT_OFF_CUR_VEL) = (int16_t)(max_vel / 2);
                } else {
                    *(int16_t *)(a + ACT_OFF_ANGLE) = face_ang;
                    *(int16_t *)(a + ACT_OFF_CUR_VEL) = 0;
                }
            } else {
                int16_t weave = (int16_t)((face_ang + b->strafe_dir * 384) & 4095);
                if (loco_probe_whisker(bx, by, bz, weave)) {
                    *(int16_t *)(a + ACT_OFF_ANGLE) = weave;
                    *(int16_t *)(a + ACT_OFF_CUR_VEL) = (int16_t)(max_vel / 2);
                } else {
                    b->strafe_dir = -b->strafe_dir;
                    *(int16_t *)(a + ACT_OFF_ANGLE) = face_ang;
                    *(int16_t *)(a + ACT_OFF_CUR_VEL) = 0;
                }
            }

            /* Fire when live LOS holds & not in 0x0A safe zone */
            if (sees_target && (int32_t)(now_ms - b->next_fire_ms) >= 0) {
                int btx = bx >> 6, bty = by >> 6;
                int safe_zone = (btx >= 0 && btx < NAV_SIZE && bty >= 0 && bty < NAV_SIZE &&
                                 ((const uint8_t *)VA_TILE_FLAGS)[(btx << 7) + bty] == 0x0A);
                if (!safe_zone) {
                    int16_t saved_ang = *(int16_t *)(a + ACT_OFF_ANGLE);
                    *(int16_t *)(a + ACT_OFF_ANGLE) = face_ang;
                    int fired = (b->target_actor == -1) ? combat_fire_at_player(b->actor_idx)
                                                        : combat_fire_at_bot(b->actor_idx);
                    *(int16_t *)(a + ACT_OFF_ANGLE) = saved_ang;
                    if (fired) {
                        int sp = *(int16_t *)(a + ACT_OFF_SPELL);
                        b->next_fire_ms = now_ms + fire_cooldown_ms(sp) + (uint32_t)(rand() % 350);
                    }
                }
            }
        } else if (b->state == STATE_FORAGE) {
            *(int16_t *)(a + ACT_OFF_ATTACKER) = 0;
            int arrived = (b->goal_tx >= 0 && (bx >> 6) == b->goal_tx && (by >> 6) == b->goal_ty);
            if (b->goal_tx < 0 || arrived || (int32_t)(now_ms - b->goal_until_ms) >= 0) {
                int ftx = -1, fty = -1, fidx = -1;
                if (efny_find_needed_fish_ex(i, b, bx, by, now_ms, &ftx, &fty, &fidx)) {
                    b->goal_tx = ftx;
                    b->goal_ty = fty;
                    b->claimed_fish_idx = (int8_t)fidx;
                    b->goal_until_ms = now_ms + 3000u;
                } else {
                    set_state(b, STATE_ROAM, now_ms);
                }
            }
            if (b->goal_tx >= 0) {
                loco_steer_to_goal(i, b, a, bx, by, b->goal_tx, b->goal_ty, max_vel, now_ms);
            }
        } else if (b->state == STATE_RETREAT) {
            *(int16_t *)(a + ACT_OFF_ATTACKER) = 0;
            if (b->goal_tx < 0 || (int32_t)(now_ms - b->goal_until_ms) >= 0) {
                int picked = 0;
                if (is_efny_zilla && efny_find_heal_fish(bx, by, &b->goal_tx, &b->goal_ty)) {
                    b->goal_until_ms = now_ms + 3500u;
                    picked = 1;
                }
                if (!picked) {
                    int threat_x = has_target ? tx : b->last_seen_x;
                    int threat_y = has_target ? ty : b->last_seen_y;
                    int tdx = threat_x - bx, tdy = threat_y - by;
                    int best_rx = -1, best_ry = -1, best_score = -0x7FFFFFFF;
                    for (int tries = 0; tries < 8; tries++) {
                        int rtx, rty;
                        if (!nav_pick_random_walkable(&rtx, &rty)) break;
                        int wx = (rtx << 6) + 32, wy = (rty << 6) + 32;
                        int rdx = wx - bx, rdy = wy - by;
                        int ex = wx - threat_x, ey = wy - threat_y;
                        /* Prefer tiles far from threat AND in the opposite direction (dot < 0) */
                        int dot = (rdx * tdx + rdy * tdy) >> 8;
                        int sc = ((ex * ex + ey * ey) >> 8) - dot;
                        if (sc > best_score) {
                            best_score = sc;
                            best_rx = rtx;
                            best_ry = rty;
                        }
                    }
                    if (best_rx >= 0) {
                        b->goal_tx = best_rx;
                        b->goal_ty = best_ry;
                        b->goal_until_ms = now_ms + 4000u;
                    }
                }
            }
            loco_steer_to_goal(i, b, a, bx, by, b->goal_tx, b->goal_ty, max_vel, now_ms);
        } else if (b->state == STATE_HUNT) {
            *(int16_t *)(a + ACT_OFF_ATTACKER) = 0;
            int gx = b->last_seen_x >> 6;
            int gy = b->last_seen_y >> 6;
            loco_steer_to_goal(i, b, a, bx, by, gx, gy, max_vel, now_ms);
            if ((bx >> 6) == gx && (by >> 6) == gy) {
                b->last_seen_ms = 0;
                b->target_actor = 0;
                b->gunfire_ignore_until_ms = now_ms + 3000u;
            }
        } else {
            /* STATE_ROAM: Per-bot flank sectors around enemies (eliminates shared push_x/push_y clumping) */
            *(int16_t *)(a + ACT_OFF_ATTACKER) = 0;
            int arrived = (b->goal_tx >= 0 && (bx >> 6) == b->goal_tx && (by >> 6) == b->goal_ty);
            if (b->goal_tx < 0 || arrived || (int32_t)(now_ms - b->goal_until_ms) >= 0) {
                int picked = 0;
                if (g_cfg.mode == MODE_EGGS && eggs_get_bot_objective(i, b, bx, by, &b->goal_tx, &b->goal_ty)) {
                    b->goal_until_ms = now_ms + 3000u;
                    picked = 1;
                }
                int cand_x[MAX_BOTS + 1], cand_y[MAX_BOTS + 1], n_cand = 0;
                if (!picked) {
                for (int j = 0; j < g_num_bots; j++) {
                    if (j == i) continue;
                    BotSlot *e = &g_bots[j];
                    if (!e->active || e->role == 2 || e->actor_idx <= 0 || e->actor_idx >= MAX_ACTORS) continue;
                    if (bots_is_team_mode() && (e->team_id == 0 || e->team_id == b->team_id)) continue;
                    uint8_t *ea = actor_ptr(e->actor_idx);
                    if (!ea || *(int16_t *)(ea + ACT_OFF_ACTIVE) == 0 || *(int16_t *)(ea + ACT_OFF_CUR_HITS) <= 0) continue;
                    cand_x[n_cand] = (uint16_t)(*(int16_t *)(ea + ACT_OFF_X_INT));
                    cand_y[n_cand] = (uint16_t)(*(int16_t *)(ea + ACT_OFF_Y_INT));
                    n_cand++;
                }
                uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
                uint8_t *ch   = *(uint8_t **)VA_CHAR_PTR;
                if (pctx && *(int32_t *)(pctx + 0xDC) == 0 && !(ch && *(int32_t *)(ch + 0x7C) == 2)) {
                    int pteam = *(int32_t *)(pctx + 0xD4);
                    if (!bots_is_team_mode() || pteam != b->team_id) {
                        cand_x[n_cand] = *(int32_t *)(pctx + 0x20);
                        cand_y[n_cand] = *(int32_t *)(pctx + 0x24);
                        n_cand++;
                    }
                }
                if (n_cand > 0 && (rand() % 100) < 85) {
                    int pick = (b->roster_slot + (rand() % n_cand)) % n_cand;
                    /* Offset each bot into its own 90-deg flank sector (280u radius) so teammates spread out */
                    int flank_ang = ((b->roster_slot & 3) * 1024 + (rand() & 511)) & 4095;
                    int fx = cand_x[pick] - ((sin_tbl[flank_ang] * 280) >> 16);
                    int fy = cand_y[pick] + ((cos_tbl[flank_ang] * 280) >> 16);
                    int gtx = fx >> 6;
                    int gty = fy >> 6;
                    if (gtx < 1) gtx = 1;
                    if (gtx >= NAV_SIZE - 1) gtx = NAV_SIZE - 2;
                    if (gty < 1) gty = 1;
                    if (gty >= NAV_SIZE - 1) gty = NAV_SIZE - 2;
                    b->goal_tx = gtx;
                    b->goal_ty = gty;
                    b->goal_until_ms = now_ms + 6500u;
                    picked = 1;
                }
                }
                if (!picked && nav_pick_random_walkable(&b->goal_tx, &b->goal_ty)) {
                    b->goal_until_ms = now_ms + 7000u;
                }
            }
            loco_steer_to_goal(i, b, a, bx, by, b->goal_tx, b->goal_ty, max_vel, now_ms);
        }

        loco_tick_doors_and_stuck(i, b, a, now_ms);
    }
}
