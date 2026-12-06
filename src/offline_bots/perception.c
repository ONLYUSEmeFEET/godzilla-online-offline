#include "offline_bots.h"
#include <string.h>

static uint32_t g_perc_tick = 0;

static uint32_t memory_duration_ms(BotSkill skill) {
    if (skill == SKILL_ELITE)  return 10000;
    if (skill == SKILL_ROOKIE) return 6000;
    return 8000;
}

static uint32_t reaction_delay_ms(BotSkill skill) {
    uint32_t base = 350;
    if (skill == SKILL_ROOKIE) base = 600;
    else if (skill == SKILL_ELITE) base = 180;

    switch (g_cfg.difficulty) {
        case DIFF_EASY:    return (base * 140) / 100;
        case DIFF_HARD:    return (base * 75)  / 100;
        case DIFF_VETERAN: return (base * 55)  / 100;
        default:           return base;
    }
}

void perception_reset(void) {
    g_perc_tick = 0;
}

int perception_reaction_ready(const BotSlot *b, int target_actor, uint32_t now_ms) {
    if (!b || target_actor == 0) return 0;
    if (b->spotted_target != target_actor || b->first_spotted_ms == 0) return 0;
    uint32_t delay = reaction_delay_ms(b->skill);
    return (int32_t)(now_ms - b->first_spotted_ms) >= (int32_t)delay;
}

static int in_120_cone(int sx, int sy, int16_t ang, int tx, int ty) {
    double dx = (double)(tx - sx);
    double dy = (double)(ty - sy);
    double d2 = dx * dx + dy * dy;
    if (d2 <= 64.0 * 64.0) return 1; /* Point-blank peripheral awareness */

    int a = ((int)ang) & 0xFFF;
    const int32_t *cos_tbl = (const int32_t *)VA_COS_TABLE;
    const int32_t *sin_tbl = (const int32_t *)VA_SIN_TABLE;
    double fx = -(double)sin_tbl[a] / 65536.0;
    double fy =  (double)cos_tbl[a] / 65536.0;
    double dot = dx * fx + dy * fy;
    if (dot <= 0.0) return 0;
    /* cos(60 deg) = 0.5 -> cos^2 = 0.25 */
    return (dot * dot) >= (0.25 * d2);
}

void perception_tick(uint32_t now_ms) {
    if (g_num_bots <= 0) return;
    g_perc_tick++;

    uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
    uint8_t *ch   = *(uint8_t **)VA_CHAR_PTR;
    int local_alive = (pctx && *(int32_t *)(pctx + 0xDC) == 0);
    int local_is_rep = (ch && *(int32_t *)(ch + 0x7C) == 2);
    int local_team = pctx ? *(int32_t *)(pctx + 0xD4) : 0;
    int px = pctx ? *(int32_t *)(pctx + 0x20) : 0;
    int py = pctx ? *(int32_t *)(pctx + 0x24) : 0;

    /* Staggered ~10 Hz think: process 1/6th of bots per frame */
    int bucket = (int)(g_perc_tick % 6);

    for (int i = bucket; i < g_num_bots; i += 6) {
        BotSlot *b = &g_bots[i];
        if (!b->active || b->actor_idx <= 0 || b->actor_idx >= MAX_ACTORS) continue;
        if (b->role == 2) continue; /* Reporters don't hunt enemies */

        uint8_t *a = (uint8_t *)VA_ACTORS_BASE + b->actor_idx * ACTOR_STRIDE;
        if (*(int16_t *)(a + ACT_OFF_ACTIVE) == 0 ||
            *(int16_t *)(a + ACT_OFF_TYPE) != 2 ||
            *(int16_t *)(a + ACT_OFF_CUR_HITS) <= 0) {
            continue;
        }

        int bx = (uint16_t)(*(int16_t *)(a + ACT_OFF_X_INT));
        int by = (uint16_t)(*(int16_t *)(a + ACT_OFF_Y_INT));
        int16_t bang = *(int16_t *)(a + ACT_OFF_ANGLE);
        int16_t bteam = *(int16_t *)(a + ACT_OFF_TEAM);
        if (bteam == 0) continue;

        int best_target = 0;
        int best_tx = 0, best_ty = 0;
        int best_d2 = 1200 * 1200 + 1;
        int cur_visible = 0;
        int cur_tx = 0, cur_ty = 0;
        int cur_d2 = 0x7FFFFFFF;

        /* 1. Check local player (skip if dead, Reporter, or TDM teammate) */
        if (local_alive && !local_is_rep &&
            !(bots_is_team_mode() && bteam == local_team)) {
            int dx = px - bx, dy = py - by;
            int d2 = dx * dx + dy * dy;
            if (d2 <= 1200 * 1200 &&
                nav_bot_sees_local(b->actor_idx) &&
                (b->target_actor == -1 || in_120_cone(bx, by, bang, px, py))) {
                if (b->target_actor == -1) {
                    cur_visible = 1;
                    cur_tx = px; cur_ty = py; cur_d2 = d2;
                }
                if (d2 < best_d2) {
                    best_d2 = d2;
                    best_target = -1;
                    best_tx = px;
                    best_ty = py;
                }
            }
        }

        /* 2. Check other live combat bots */
        for (int j = 0; j < g_num_bots; j++) {
            if (j == i) continue;
            BotSlot *t = &g_bots[j];
            if (!t->active || t->actor_idx <= 0 || t->actor_idx >= MAX_ACTORS) continue;
            if (t->role == 2) continue; /* Never target Reporters */

            uint8_t *ta = actor_ptr(t->actor_idx);
            if (!ta || *(int16_t *)(ta + ACT_OFF_ACTIVE) == 0 ||
                *(int16_t *)(ta + ACT_OFF_TYPE) != 2 ||
                *(int16_t *)(ta + ACT_OFF_CUR_HITS) <= 0) continue;

            int16_t tteam = *(int16_t *)(ta + ACT_OFF_TEAM);
            if (tteam == 0 || tteam == bteam) continue;

            int tx = (uint16_t)(*(int16_t *)(ta + ACT_OFF_X_INT));
            int ty = (uint16_t)(*(int16_t *)(ta + ACT_OFF_Y_INT));
            int dx = tx - bx, dy = ty - by;
            int d2 = dx * dx + dy * dy;
            if (d2 <= 1200 * 1200 &&
                nav_bot_sees_bot(b->actor_idx, t->actor_idx) &&
                (b->target_actor == t->actor_idx || in_120_cone(bx, by, bang, tx, ty))) {
                if (b->target_actor == t->actor_idx) {
                    cur_visible = 1;
                    cur_tx = tx; cur_ty = ty; cur_d2 = d2;
                }
                if (d2 < best_d2) {
                    best_d2 = d2;
                    best_target = t->actor_idx;
                    best_tx = tx;
                    best_ty = ty;
                }
            }
        }

        /* 0.65x target hysteresis: keep current live visible target unless new target is <65% distance */
        if (cur_visible && best_target != b->target_actor) {
            if ((int64_t)best_d2 * 100LL >= (int64_t)cur_d2 * 42LL) {
                best_target = b->target_actor;
                best_tx = cur_tx;
                best_ty = cur_ty;
            }
        }

        if (best_target != 0) {
            /* Always sync spotted_target; preserve existing first_spotted_ms mid-firefight */
            b->spotted_target = best_target;
            if (b->first_spotted_ms == 0) {
                b->first_spotted_ms = now_ms;
            }
            b->target_actor = best_target;
            b->last_seen_x  = best_tx;
            b->last_seen_y  = best_ty;
            b->last_seen_ms = now_ms;
        } else {
            /* Clear memory if target died or expired */
            int drop = 0;
            if (b->target_actor == -1 && (!local_alive || local_is_rep)) {
                drop = 1;
            } else if (b->target_actor > 0) {
                if (b->target_actor >= MAX_ACTORS) {
                    drop = 1;
                } else {
                    uint8_t *ta = (uint8_t *)VA_ACTORS_BASE + b->target_actor * ACTOR_STRIDE;
                    if (*(int16_t *)(ta + ACT_OFF_ACTIVE) == 0 ||
                        *(int16_t *)(ta + ACT_OFF_CUR_HITS) <= 0) {
                        drop = 1;
                    }
                }
            }
            if (!drop && b->last_seen_ms > 0) {
                uint32_t mem = memory_duration_ms(b->skill);
                if ((int32_t)(now_ms - b->last_seen_ms) > (int32_t)mem) {
                    drop = 1;
                }
            }
            if (drop) {
                b->target_actor = 0;
                b->spotted_target = 0;
                b->first_spotted_ms = 0;
                b->last_seen_ms = 0;
            }
        }
    }
}

void perception_on_gunfire(int shooter_actor, int sx, int sy, uint32_t now_ms) {
    if (g_num_bots <= 0) return;

    int shooter_team = 0;
    if (shooter_actor == -1) {
        uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
        uint8_t *ch   = *(uint8_t **)VA_CHAR_PTR;
        if (!pctx || *(int32_t *)(pctx + 0xDC) != 0) return;
        if (ch && *(int32_t *)(ch + 0x7C) == 2) return;
        shooter_team = *(int32_t *)(pctx + 0xD4);
    } else if (shooter_actor > 0 && shooter_actor < MAX_ACTORS) {
        uint8_t *sa = (uint8_t *)VA_ACTORS_BASE + shooter_actor * ACTOR_STRIDE;
        shooter_team = *(int16_t *)(sa + ACT_OFF_TEAM);
    } else {
        return;
    }

    for (int i = 0; i < g_num_bots; i++) {
        BotSlot *b = &g_bots[i];
        if (!b->active || b->actor_idx <= 0 || b->actor_idx >= MAX_ACTORS) continue;
        if (b->actor_idx == shooter_actor) continue;

        uint8_t *a = (uint8_t *)VA_ACTORS_BASE + b->actor_idx * ACTOR_STRIDE;
        if (*(int16_t *)(a + ACT_OFF_ACTIVE) == 0 || *(int16_t *)(a + ACT_OFF_CUR_HITS) <= 0) continue;

        int bx = (uint16_t)(*(int16_t *)(a + ACT_OFF_X_INT));
        int by = (uint16_t)(*(int16_t *)(a + ACT_OFF_Y_INT));
        int dx = sx - bx, dy = sy - by;
        int d2 = dx * dx + dy * dy;

        /* Smart Reporters back off if gunfire lands within 150 units */
        if (b->role == 2) {
            if (d2 <= 150 * 150) {
                b->last_seen_x  = sx;
                b->last_seen_y  = sy;
                b->last_seen_ms = now_ms;
            }
            continue;
        }

        /* Combat bots: hear enemy gunfire within 600 units when idle/roaming (skip foraging EFNY BabyGs) */
        if (bots_is_team_mode() && b->team_id == shooter_team) continue;
        if (g_cfg.mode == MODE_EFNY && b->role == 3 && b->state == STATE_FORAGE) continue;
        if (b->gunfire_ignore_until_ms != 0 && (int32_t)(now_ms - b->gunfire_ignore_until_ms) < 0) continue;
        if (d2 <= 600 * 600 && (b->state == STATE_ROAM || b->state == STATE_REGROUP)) {
            b->last_seen_x  = sx;
            b->last_seen_y  = sy;
            b->last_seen_ms = now_ms;
            if (b->target_actor == 0) {
                b->target_actor = shooter_actor;
                b->spotted_target = shooter_actor;
                if (b->first_spotted_ms == 0) b->first_spotted_ms = now_ms;
            }
        }
    }
}

void perception_on_damage(int victim_actor, int attacker_actor, int vx, int vy, uint32_t now_ms) {
    if (g_num_bots <= 0) return;

    /* Alert the victim immediately to who hit them */
    int v_idx = bots_find_by_actor(victim_actor);
    int valid_att = 0;
    if (v_idx >= 0) {
        BotSlot *v = &g_bots[v_idx];
        v->last_combat_ms = now_ms;
        if (v->role != 2 && attacker_actor != 0 && attacker_actor != victim_actor) {
            int ax = vx, ay = vy;
            if (attacker_actor == -1) {
                uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
                uint8_t *ch   = *(uint8_t **)VA_CHAR_PTR;
                if (pctx && *(int32_t *)(pctx + 0xDC) == 0 &&
                    !(ch && *(int32_t *)(ch + 0x7C) == 2) &&
                    !(bots_is_team_mode() && v->team_id == *(int32_t *)(pctx + 0xD4))) {
                    ax = *(int32_t *)(pctx + 0x20);
                    ay = *(int32_t *)(pctx + 0x24);
                    valid_att = 1;
                }
            } else if (attacker_actor > 0 && attacker_actor < MAX_ACTORS) {
                uint8_t *aa = actor_ptr(attacker_actor);
                if (aa && *(int16_t *)(aa + ACT_OFF_ACTIVE) != 0 &&
                    *(int16_t *)(aa + ACT_OFF_TYPE) == 2 &&
                    *(int16_t *)(aa + ACT_OFF_CUR_HITS) > 0) {
                    int16_t att_team = *(int16_t *)(aa + ACT_OFF_TEAM);
                    if (att_team != 0 && !(bots_is_team_mode() && att_team == v->team_id)) {
                        ax = (uint16_t)(*(int16_t *)(aa + ACT_OFF_X_INT));
                        ay = (uint16_t)(*(int16_t *)(aa + ACT_OFF_Y_INT));
                        valid_att = 1;
                    }
                }
            }
            if (valid_att) {
                v->target_actor = attacker_actor;
                v->last_seen_x  = ax;
                v->last_seen_y  = ay;
                v->last_seen_ms = now_ms;
                v->spotted_target = attacker_actor;
                if (v->first_spotted_ms == 0) {
                    v->first_spotted_ms = now_ms;
                }
            }
        }
    }

    /* B5 Team Assist: teammates within 800 units switch to Hunt toward the attacker */
    if (!valid_att || !bots_is_team_mode() || v_idx < 0) return;
    int v_team = g_bots[v_idx].team_id;
    if (v_team == 0) return;

    int called_backup = 0;
    for (int i = 0; i < g_num_bots; i++) {
        if (i == v_idx) continue;
        BotSlot *ally = &g_bots[i];
        if (!ally->active || ally->actor_idx <= 0 || ally->actor_idx >= MAX_ACTORS) continue;
        if (ally->role == 2 || ally->team_id != v_team) continue;
        if (ally->state == STATE_ENGAGE || ally->state == STATE_RETREAT) continue;

        uint8_t *aa = (uint8_t *)VA_ACTORS_BASE + ally->actor_idx * ACTOR_STRIDE;
        if (*(int16_t *)(aa + ACT_OFF_ACTIVE) == 0 || *(int16_t *)(aa + ACT_OFF_CUR_HITS) <= 0) continue;

        int ax = (uint16_t)(*(int16_t *)(aa + ACT_OFF_X_INT));
        int ay = (uint16_t)(*(int16_t *)(aa + ACT_OFF_Y_INT));
        int dx = vx - ax, dy = vy - ay;
        if (dx * dx + dy * dy <= 800 * 800) {
            ally->last_seen_x  = vx;
            ally->last_seen_y  = vy;
            ally->last_seen_ms = now_ms;
            if (ally->target_actor == 0 && attacker_actor != 0) {
                ally->target_actor = attacker_actor;
                ally->spotted_target = attacker_actor;
                if (ally->first_spotted_ms == 0) ally->first_spotted_ms = now_ms;
            }
            if (!called_backup) {
                chatter_on_callout(v_idx, 0, now_ms);
                called_backup = 1;
            }
        }
    }
}
