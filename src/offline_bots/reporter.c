#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include "offline_bots.h"

static uint32_t g_rep_tick_ms = 0;
static uint32_t g_rep_los_check_ms = 0;
static uint32_t g_rep_los_lost_ms = 0;
static int      g_rep_viewer_spike = 0;
static uint32_t g_rep_spike_decay_ms = 0;

void reporter_reset(void) {
    g_rep_tick_ms = 0;
    g_rep_los_check_ms = 0;
    g_rep_los_lost_ms = 0;
    g_rep_viewer_spike = 0;
    g_rep_spike_decay_ms = 0;
    *(int32_t *)0x0076C9E0 = 0;
    *(int32_t *)0x0076C9E4 = 0;
}

void reporter_on_event(int actor_idx, int bonus_pts, const char *label) {
    uint8_t *ch = *(uint8_t **)VA_CHAR_PTR;
    if (!ch || *(int32_t *)(ch + 0x7C) != 2) return;
    int32_t film_actor = *(int32_t *)0x006F748C;
    if (film_actor <= 0 || film_actor != actor_idx) return;
    if (bonus_pts > 0) {
        engine_award_score(bonus_pts);
    }
    g_rep_viewer_spike += 5;
    if (g_rep_viewer_spike > 12) g_rep_viewer_spike = 12;
    g_rep_spike_decay_ms = bots_now_ms() + 6000;
    if (g_cfg.kill_feed && label && label[0]) {
        char msg[112];
        snprintf(msg, sizeof(msg), "GREAT SHOT! %s (+%d pts)", label, bonus_pts);
        bots_hud_msg(msg);
    }
}

void reporter_on_kill(int victim_actor, int killer_actor) {
    uint8_t *ch = *(uint8_t **)VA_CHAR_PTR;
    if (!ch || *(int32_t *)(ch + 0x7C) != 2) return;
    int32_t film_actor = *(int32_t *)0x006F748C;
    if (film_actor <= 0) return;
    if (film_actor == victim_actor || film_actor == killer_actor) {
        engine_award_score(25);
        g_rep_viewer_spike += 5;
        if (g_rep_viewer_spike > 12) g_rep_viewer_spike = 12;
        g_rep_spike_decay_ms = bots_now_ms() + 6000;
        if (g_cfg.kill_feed) {
            bots_hud_msg("GREAT SHOT! Live combat kill filmed! (+25 pts)");
        }
    }
}

int bots_is_live_bot_c(int actor_idx) {
    uint8_t *a = actor_ptr(actor_idx);
    if (!a) return 0;
    if (bots_find_by_actor(actor_idx) < 0) return 0;
    return (*(int16_t *)(a + ACT_OFF_ACTIVE) != 0 &&
            *(int16_t *)(a + ACT_OFF_TYPE) == 2 &&
            *(int16_t *)(a + ACT_OFF_CUR_HITS) > 0) ? 1 : 0;
}

void reporter_tick(uint32_t now_ms) {
    uint8_t *pctx_tick = *(uint8_t **)VA_PLAYER_CTX_PTR;
    int32_t p_actor_tick = pctx_tick ? *(int32_t *)(pctx_tick + 0xCA4) : -1;
    int32_t film_actor = *(int32_t *)0x006F748C;
    if (film_actor > 0) {
        int alive = 0;
        if (pctx_tick && film_actor == p_actor_tick && *(int32_t *)(pctx_tick + 0xDC) == 0) {
            alive = 1;
        } else {
            uint8_t *fa = actor_ptr(film_actor);
            if (fa) {
                int16_t act  = *(int16_t *)(fa + ACT_OFF_ACTIVE);
                int16_t type = *(int16_t *)(fa + ACT_OFF_TYPE);
                int16_t hits = *(int16_t *)(fa + ACT_OFF_CUR_HITS);
                if (act != 0) {
                    if (type == 4) {
                        alive = 1;
                    } else if (type == 2 && hits > 0) {
                        alive = (g_cfg.mode == MODE_CLASSIC) || (bots_find_by_actor(film_actor) >= 0);
                    }
                }
            }
        }
        if (!alive) {
            uint8_t *fa = actor_ptr(film_actor);
            if (fa) {
                *(int16_t *)(fa + ACT_OFF_IS_FILMED) = 0;
            }
            *(int32_t *)0x006F748C = 0;
            film_actor = 0;
        }
    }

    uint8_t *ch = *(uint8_t **)VA_CHAR_PTR;
    if (ch && *(int32_t *)(ch + 0x7C) == 2) {
        *(int32_t *)0x006F74E8 = 0;
        if (g_rep_viewer_spike > 0 && (int32_t)(now_ms - g_rep_spike_decay_ms) >= 0) {
            g_rep_viewer_spike--;
            g_rep_spike_decay_ms = now_ms + 2500;
        }
        /* 1 Hz LOS wall-camp re-validation for local Reporter (passable-aware nav_has_los) */
        if (film_actor > 0 && pctx_tick && film_actor != p_actor_tick) {
            if (g_rep_los_check_ms == 0 || (int32_t)(now_ms - g_rep_los_check_ms) >= 0) {
                g_rep_los_check_ms = now_ms + 1000;
                uint8_t *fa = actor_ptr(film_actor);
                int has_vis = 0;
                if (fa) {
                    int px = *(int32_t *)(pctx_tick + 0x20);
                    int py = *(int32_t *)(pctx_tick + 0x24);
                    int pz_feet = *(int32_t *)(pctx_tick + 0x30) - *(int32_t *)(pctx_tick + 0x64);
                    int bx = (uint16_t)(*(int16_t *)(fa + ACT_OFF_X_INT));
                    int by = (uint16_t)(*(int16_t *)(fa + ACT_OFF_Y_INT));
                    int bz = *(int16_t *)(fa + ACT_OFF_Z_INT);
                    int dx = bx - px, dy = by - py;
                    if (dx * dx + dy * dy <= 512 * 512 &&
                        nav_has_los(px, py, pz_feet, bx, by, bz)) {
                        has_vis = 1;
                    }
                }
                if (has_vis) {
                    g_rep_los_lost_ms = 0;
                } else {
                    if (g_rep_los_lost_ms == 0) {
                        g_rep_los_lost_ms = now_ms;
                    } else if ((int32_t)(now_ms - g_rep_los_lost_ms) >= 2000) {
                        if (fa) *(int16_t *)(fa + ACT_OFF_IS_FILMED) = 0;
                        *(int32_t *)0x006F748C = 0;
                        film_actor = 0;
                        g_rep_los_lost_ms = 0;
                        bots_hud_msg("Lost Camera Target");
                    }
                }
            }
        } else {
            g_rep_los_lost_ms = 0;
        }

        if (film_actor > 0) {
            /* Dynamic Green Room Viewers (1..25); retail 0x0044B791 accumulates into 0x0076C9E4 every 60s */
            int viewers = 3;
            int bidx = bots_find_by_actor(film_actor);
            if (bidx >= 0) {
                const BotSlot *fb = &g_bots[bidx];
                if (fb->role == 3 && fb->growth_stage >= 1) {
                    viewers = 16;
                } else if (fb->last_combat_ms != 0 && (int32_t)(now_ms - fb->last_combat_ms) < 4000) {
                    viewers = 10;
                } else if (fb->state == STATE_ENGAGE) {
                    viewers = 10;
                }
            }
            viewers += g_rep_viewer_spike;
            if (viewers < 1) viewers = 1;
            if (viewers > 25) viewers = 25;
            *(int32_t *)0x0076C9E0 = viewers;

            if (g_rep_tick_ms == 0) {
                g_rep_tick_ms = now_ms + 4000;
            } else if ((int32_t)(now_ms - g_rep_tick_ms) >= 0) {
                g_rep_tick_ms = now_ms + 4000;
                engine_award_score(5);
            }
        } else {
            *(int32_t *)0x0076C9E0 = 0;
            g_rep_tick_ms = 0;
        }
    }
}

int __cdecl hook_reporter_acquire_target(void) {
    if (!bots_is_offline_mode() || !g_in_match) {
        return engine_acquire_target();
    }

    uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
    if (!pctx) {
        *(int32_t *)0x006F748C = 0;
        *(int32_t *)0x006F7498 = 1;
        return 0;
    }

    int p_actor = *(int32_t *)(pctx + 0xCA4);
    int best = 0;

    int max_dist = 0x200;
    int hit_type = 0;
    int ray_hit = engine_look_raycast(pctx, &max_dist, &hit_type, 0, 0, 0);
    if (hit_type == 2 && ray_hit != p_actor) {
        uint8_t *ha = actor_ptr(ray_hit);
        if (ha && *(int16_t *)(ha + ACT_OFF_ACTIVE) != 0) {
            int16_t htype = *(int16_t *)(ha + ACT_OFF_TYPE);
            int16_t hhits = *(int16_t *)(ha + ACT_OFF_CUR_HITS);
            if (htype == 4 ||
                bots_is_live_bot_c(ray_hit) ||
                (g_cfg.mode == MODE_CLASSIC && htype == 2 && hhits > 0)) {
                best = ray_hit;
            }
        }
    }

    if (best == 0) {
        int px = *(int32_t *)(pctx + 0x20);
        int py = *(int32_t *)(pctx + 0x24);
        int pz_eye = *(int32_t *)(pctx + 0x30);
        int pz_feet = pz_eye - *(int32_t *)(pctx + 0x64);
        int ang = *(int32_t *)(pctx + 0x38) & 0xFFF;
        const int32_t *cos_tbl = (const int32_t *)0x0049FEB8;
        const int32_t *sin_tbl = (const int32_t *)0x004A3EB8;
        double fx = -(double)sin_tbl[ang] / 65536.0;
        double fy =  (double)cos_tbl[ang] / 65536.0;

        double best_cos2 = 0.82138; /* cos^2(25 deg) */
        double best_d2   = 1e18;

        int is_classic = (g_cfg.mode == MODE_CLASSIC);
        int count = is_classic ? *(int32_t *)0x00741AFC : g_num_bots;
        if (is_classic && count > MAX_ACTORS) count = MAX_ACTORS;
        int start = is_classic ? 1 : 0;

        for (int i = start; i < count; i++) {
            int aidx;
            if (is_classic) {
                aidx = i;
            } else {
                if (!g_bots[i].active) continue;
                aidx = g_bots[i].actor_idx;
            }
            if (aidx == p_actor) continue;
            uint8_t *a = actor_ptr(aidx);
            if (!a) continue;
            if (*(int16_t *)(a + ACT_OFF_ACTIVE) == 0) continue;
            if (*(int16_t *)(a + ACT_OFF_TYPE) != 2) continue;
            if (*(int16_t *)(a + ACT_OFF_CUR_HITS) <= 0) continue;

            int bx = (uint16_t)(*(int16_t *)(a + ACT_OFF_X_INT));
            int by = (uint16_t)(*(int16_t *)(a + ACT_OFF_Y_INT));
            int bz = *(int16_t *)(a + ACT_OFF_Z_INT);
            int bh = (uint16_t)(*(int16_t *)(a + ACT_OFF_HEIGHT));

            int adx = bx - px; if (adx < 0) adx = -adx;
            int ady = by - py; if (ady < 0) ady = -ady;
            if (adx > 512 || ady > 512) continue;

            double dx = (double)(bx - px);
            double dy = (double)(by - py);
            double d2 = dx * dx + dy * dy;
            double cos2;
            if (d2 <= 1.0) {
                cos2 = 1.0;
            } else {
                double dot = dx * fx + dy * fy;
                if (dot <= 0.0) continue;
                cos2 = (dot * dot) / d2;
                if (cos2 < 0.82138) continue;
            }

            if (!nav_has_los(px, py, pz_feet, bx, by, bz)) continue;
            if (bots_thin_los(px, py, pz_eye, bx, by, bz + (bh >> 1)) != 0) continue;

            if (cos2 > best_cos2 + 1e-6 || (cos2 >= best_cos2 - 1e-6 && d2 < best_d2)) {
                best_cos2 = cos2;
                best_d2   = d2;
                best      = aidx;
            }
        }
    }

    int32_t old_actor = *(int32_t *)0x006F748C;
    if (best > 0) {
        uint8_t *old_a = (old_actor != best) ? actor_ptr(old_actor) : NULL;
        if (old_a) *(int16_t *)(old_a + ACT_OFF_IS_FILMED) = 0;
        *(int32_t *)0x006F748C = best;
        uint8_t *best_a = actor_ptr(best);
        if (best_a) *(int16_t *)(best_a + ACT_OFF_IS_FILMED) = 1;
        *(int32_t *)0x006F7498 = 1;
    } else {
        uint8_t *old_a = actor_ptr(old_actor);
        if (old_a) *(int16_t *)(old_a + ACT_OFF_IS_FILMED) = 0;
        *(int32_t *)0x006F748C = 0;
        *(int32_t *)0x006F7498 = 1;
    }

    if (g_cfg.debug) {
        static uint32_t s_last_acq_log = 0;
        uint32_t now = bots_now_ms();
        if ((int32_t)(now - s_last_acq_log) >= 500) {
            s_last_acq_log = now;
            bots_log("ReporterAcquire: ray=(hit=%d,type=%d) -> best=%d", ray_hit, hit_type, best);
        }
    }
    return best;
}
