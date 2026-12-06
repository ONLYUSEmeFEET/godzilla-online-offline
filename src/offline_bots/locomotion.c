#include "offline_bots.h"
#include <stdlib.h>

/* ============================================================================
 * Phase 2B: Unified Locomotion, Boids Local Separation, 5-Whisker Wall/THIN
 * Feelers, 100ms Cached Door Opener, Fixed Z-Clamp & 600ms 3-Tier Stuck
 * ============================================================================ */

/* Probe 24u and 48u along engine angle `ang` (forward = (-sin, +cos)),
 * verifying walkable tile, step-height compatibility, and solid THIN clearance. */
int loco_probe_whisker(int bx, int by, int bz, int16_t ang) {
    int idx = ((int)ang) & 4095;
    int32_t s = ((const int32_t *)VA_SIN_TABLE)[idx];
    int32_t c = ((const int32_t *)VA_COS_TABLE)[idx];

    int p1x = bx - ((s * 24) >> 16);
    int p1y = by + ((c * 24) >> 16);
    int p2x = bx - ((s * 48) >> 16);
    int p2y = by + ((c * 48) >> 16);

    int stx = bx >> 6, sty = by >> 6;
    int t1x = p1x >> 6, t1y = p1y >> 6;
    int t2x = p2x >> 6, t2y = p2y >> 6;

    if (!nav_is_walkable(t1x, t1y) || !nav_is_walkable(t2x, t2y)) return 0;
    if ((t1x != stx || t1y != sty) && !nav_can_step_tile(stx, sty, t1x, t1y)) return 0;
    if ((t2x != t1x || t2y != t1y) && !nav_can_step_tile(t1x, t1y, t2x, t2y)) return 0;
    if (nav_thin_segment_hit(bx, by, bz + 32, p2x, p2y, bz + 32, NULL)) return 0;
    return 1;
}

/* Compute Boids local separation force away from nearby live bots (88u radius,
 * stronger weight inside 56u, deterministic tiebreaker on d2==0 + doorway right-hand bias). */
static void compute_boids_separation(int bot_idx, int bx, int by, int *out_sx, int *out_sy) {
    int sx = 0, sy = 0;
    int n = g_num_bots;
    if (n > MAX_BOTS) n = MAX_BOTS;

    for (int j = 0; j < n; j++) {
        if (j == bot_idx) continue;
        BotSlot *o = &g_bots[j];
        if (!o->active || o->actor_idx <= 0 || o->actor_idx >= MAX_ACTORS) continue;
        uint8_t *oa = actor_ptr(o->actor_idx);
        if (!oa || *(int16_t *)(oa + ACT_OFF_ACTIVE) == 0 || *(int16_t *)(oa + ACT_OFF_CUR_HITS) <= 0) continue;

        int ox = (uint16_t)(*(int16_t *)(oa + ACT_OFF_X_INT));
        int oy = (uint16_t)(*(int16_t *)(oa + ACT_OFF_Y_INT));
        int dx = bx - ox;
        int dy = by - oy;
        int d2 = dx * dx + dy * dy;
        if (d2 >= 88 * 88) continue;

        if (d2 == 0) {
            /* Deterministic tiebreaker prevents divide-by-zero when two bots overlap identically */
            sx += (bot_idx < j) ? -56 : 56;
            sy += ((bot_idx & 1) == 0) ? 40 : -40;
            continue;
        }

        int weight = (d2 < 56 * 56) ? 4200 : 2400;
        /* Push away + slight right-hand tangent bias to resolve head-on 1-tile corridor passes */
        sx += (dx * weight) / (d2 + 64) + (dy * 180) / (d2 + 128);
        sy += (dy * weight) / (d2 + 64) - (dx * 180) / (d2 + 128);
    }

    if (sx > 96) sx = 96;
    if (sx < -96) sx = -96;
    if (sy > 96) sy = 96;
    if (sy < -96) sy = -96;
    *out_sx = sx;
    *out_sy = sy;
}

/* Unified steering: NavGrid cached flow-field + Boids separation + 5-whisker wall/THIN feelers. */
void loco_steer_to_goal(int bot_idx, BotSlot *b, uint8_t *a, int bx, int by, int gtx, int gty, int max_vel, uint32_t now_ms) {
    /* Phase 3A: Stun (Slot 21), Slow (Slot 11) & BabyG Lunge (250ms +2.2x burst) */
    if (b->stun_until_ms != 0 && (int32_t)(now_ms - b->stun_until_ms) < 0) {
        *(int16_t *)(a + ACT_OFF_CUR_VEL) = 0;
        return;
    }
    if (b->slow_until_ms != 0 && (int32_t)(now_ms - b->slow_until_ms) < 0 && b->slow_pct > 0) {
        int pct = b->slow_pct;
        if (pct > 85) pct = 85;
        max_vel = (max_vel * (100 - pct)) / 100;
        if (max_vel < 18) max_vel = 18;
    }
    if (b->lunge_until_ms != 0 && (int32_t)(now_ms - b->lunge_until_ms) < 0) {
        max_vel = (max_vel * 22) / 10;
        if (max_vel > 320) max_vel = 320;
    }

    int btx = bx >> 6;
    int bty = by >> 6;
    int bz  = *(int16_t *)(a + ACT_OFF_Z_INT);
    int wx = 0, wy = 0;
    int have_wp = 0;

    if (gtx >= 0 &&
        b->steer_x > 0 && b->steer_y > 0 &&
        b->steer_src_tx == btx && b->steer_src_ty == bty &&
        b->steer_goal_tx == gtx && b->steer_goal_ty == gty &&
        b->next_steer_ms != 0 && (int32_t)(now_ms - b->next_steer_ms) < 0) {
        wx = b->steer_x;
        wy = b->steer_y;
        have_wp = 1;
    } else if (gtx >= 0 && nav_steer_toward(bx, by, gtx, gty, &wx, &wy)) {
        b->steer_x = wx;
        b->steer_y = wy;
        b->steer_src_tx = btx;
        b->steer_src_ty = bty;
        b->steer_goal_tx = gtx;
        b->steer_goal_ty = gty;
        b->next_steer_ms = now_ms + 250u;
        have_wp = 1;
    } else if (b->steer_x > 0 && b->steer_y > 0) {
        int ddx = b->steer_x - bx, ddy = b->steer_y - by;
        if (ddx * ddx + ddy * ddy > 16 * 16 && nav_is_walkable(b->steer_x >> 6, b->steer_y >> 6)) {
            wx = b->steer_x;
            wy = b->steer_y;
            have_wp = 1;
        } else {
            b->steer_x = 0;
            b->steer_y = 0;
        }
    }

    if (!have_wp) {
        *(int16_t *)(a + ACT_OFF_CUR_VEL) = 0;
        return;
    }

    /* Blend Boids local separation (attenuated slightly on NAV_DOOR tiles so doorways stay crisp) */
    int sep_x = 0, sep_y = 0;
    compute_boids_separation(bot_idx, bx, by, &sep_x, &sep_y);
    if (nav_tile_type(btx, bty) == NAV_DOOR) {
        sep_x /= 3;
        sep_y /= 3;
    }

    int tx = wx + sep_x;
    int ty = wy + sep_y;
    int16_t desired_ang = bots_angle_to(bx, by, tx, ty);

    /* 5-whisker wall/THIN/step feelers: 0, +30, -30, +60, -60 deg (sign ordered by strafe_dir) */
    int sgn = (b->strafe_dir >= 0) ? 1 : -1;
    const int offsets[5] = { 0, sgn * 341, -sgn * 341, sgn * 682, -sgn * 682 };
    int16_t chosen_ang = desired_ang;
    int found_clear = 0;
    for (int k = 0; k < 5; k++) {
        int16_t cand = (int16_t)(((int)desired_ang + offsets[k]) & 4095);
        if (loco_probe_whisker(bx, by, bz, cand)) {
            chosen_ang = cand;
            found_clear = 1;
            break;
        }
    }

    *(int16_t *)(a + ACT_OFF_ANGLE) = chosen_ang;
    /* Keep moving at reduced speed on tight doorway turns rather than deadlocking at vel=0 */
    *(int16_t *)(a + ACT_OFF_CUR_VEL) = (int16_t)(found_clear ? max_vel : (max_vel * 2) / 3);
}

/* Deterministic 100ms door opener, 2nd-floor-safe Z-clamp, and 600ms 3-tier stuck recovery. */
void loco_tick_doors_and_stuck(int bot_idx, BotSlot *b, uint8_t *a, uint32_t now_ms) {
    (void)bot_idx;
    if (!b || !a) return;
    if (*(int16_t *)(a + ACT_OFF_TYPE) != 2 || *(int16_t *)(a + ACT_OFF_CUR_HITS) <= 0) return;

    int bx = (uint16_t)(*(int16_t *)(a + ACT_OFF_X_INT));
    int by = (uint16_t)(*(int16_t *)(a + ACT_OFF_Y_INT));
    int bz = *(int16_t *)(a + ACT_OFF_Z_INT);

    /* 1. Fixed Z-clamp: respect 2nd-story upper_floor (0x0095E640) with -32u tolerance & zero z_vel */
    int tx = bx >> 6;
    int ty = by >> 6;
    int upper_f = 1024;
    if (tx >= 0 && tx < NAV_SIZE && ty >= 0 && ty < NAV_SIZE) {
        upper_f = (int)((const int16_t *)0x0095E640)[(tx << 7) + ty];
    }
    if (bz < upper_f - 32) {
        int fz = bots_floor_z(bx, by, bz);
        if (bz > fz + 8 || bz < fz - 64) {
            *(int16_t *)(a + ACT_OFF_Z_INT) = (int16_t)fz;
            *(int32_t *)(a + ACT_OFF_Z_FP)  = fz << 16;
            *(int16_t *)(a + ACT_OFF_Z_VEL) = 0;
        }
    }

    /* 2. Deterministic 100ms cached door opener (runs in ALL states, including STATE_ENGAGE) */
    if (b->next_door_ms == 0 || (int32_t)(now_ms - b->next_door_ms) >= 0) {
        b->next_door_ms = now_ms + 100u;
        nav_open_nearby_doors_cached(bx, by);
    }

    /* 3. Fast 600ms 3-tier stuck recovery */
    if (b->next_stuck_ms == 0) {
        b->last_x = *(int16_t *)(a + ACT_OFF_X_INT);
        b->last_y = *(int16_t *)(a + ACT_OFF_Y_INT);
        b->next_stuck_ms = now_ms + 600u;
        b->stuck_strikes = 0;
        return;
    }
    if ((int32_t)(now_ms - b->next_stuck_ms) < 0) return;

    int16_t cx = *(int16_t *)(a + ACT_OFF_X_INT);
    int16_t cy = *(int16_t *)(a + ACT_OFF_Y_INT);
    int dx = (int)cx - (int)b->last_x;
    int dy = (int)cy - (int)b->last_y;
    int wants_move = (b->state != STATE_ENGAGE && b->state != STATE_FILM) ||
                     (*(int16_t *)(a + ACT_OFF_CUR_VEL) > 0);

    if (dx * dx + dy * dy < 16 * 16 && wants_move) {
        b->stuck_strikes++;
        int near_player = 0;
        uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
        if (pctx) {
            int pdx = (int)(uint16_t)cx - *(int32_t *)(pctx + 0x20);
            int pdy = (int)(uint16_t)cy - *(int32_t *)(pctx + 0x24);
            if (pdx * pdx + pdy * pdy < 600 * 600) near_player = 1;
        }

        if (b->stuck_strikes >= 6 && !near_player) {
            /* Tier 3: off-screen droppoint teleport rescue */
            telemetry_on_stuck(3);
            int sx = 0, sy = 0;
            bots_pick_droppoint(b->team_id, &sx, &sy);
            *(int16_t *)(a + ACT_OFF_X_INT) = (int16_t)sx;
            *(int16_t *)(a + ACT_OFF_Y_INT) = (int16_t)sy;
            *(int32_t *)(a + ACT_OFF_X_FP)  = sx << 16;
            *(int32_t *)(a + ACT_OFF_Y_FP)  = sy << 16;
            int sfz = bots_floor_z(sx, sy, -1000);
            *(int16_t *)(a + ACT_OFF_Z_INT) = (int16_t)sfz;
            *(int32_t *)(a + ACT_OFF_Z_FP)  = sfz << 16;
            *(int16_t *)(a + ACT_OFF_Z_VEL) = 0;
            b->stuck_strikes = 0;
            b->goal_tx = -1;
            b->goal_ty = -1;
            b->steer_x = 0;
            b->steer_y = 0;
            b->unstuck_until_ms = 0;
            cx = (int16_t)sx;
            cy = (int16_t)sy;
        } else {
            if (b->stuck_strikes >= 3) {
                /* Tier 2 (strikes 3..5, or >=6 near player): blacklist current goal tile for 10s + replan */
                telemetry_on_stuck(2);
                if (b->goal_tx >= 0 && b->goal_ty >= 0) {
                    b->blacklist_tx = (int16_t)b->goal_tx;
                    b->blacklist_ty = (int16_t)b->goal_ty;
                    b->blacklist_until_ms = now_ms + 10000u;
                }
                b->goal_tx = -1;
                b->goal_ty = -1;
                b->steer_x = 0;
                b->steer_y = 0;
            } else {
                telemetry_on_stuck(1);
            }

            /* Tier 1 nudge: pick a nav_can_step_tile-verified cardinal neighbor */
            int btx = ((uint16_t)cx) >> 6;
            int bty = ((uint16_t)cy) >> 6;
            static const int u4x[4] = { 1, -1, 0, 0 };
            static const int u4y[4] = { 0, 0, 1, -1 };
            int cand_tx[4], cand_ty[4], nc = 0;
            for (int k = 0; k < 4; k++) {
                int ntx = btx + u4x[k], nty = bty + u4y[k];
                if (nav_can_step_tile(btx, bty, ntx, nty)) {
                    cand_tx[nc] = ntx;
                    cand_ty[nc] = nty;
                    nc++;
                }
            }
            if (nc > 0) {
                int pick = rand() % nc;
                int wx = (cand_tx[pick] << 6) + 32;
                int wy = (cand_ty[pick] << 6) + 32;
                b->unstuck_angle = bots_angle_to((uint16_t)cx, (uint16_t)cy, wx, wy);
            } else {
                b->unstuck_angle = (int16_t)((*(int16_t *)(a + ACT_OFF_ANGLE) + 1024 + (rand() & 1023)) & 4095);
            }
            b->unstuck_until_ms = now_ms + 650u;
            b->strafe_dir = -b->strafe_dir;
            *(int16_t *)(a + ACT_OFF_ANGLE) = b->unstuck_angle;
        }
    } else if (dx * dx + dy * dy >= 16 * 16) {
        b->stuck_strikes = 0;
    }

    b->last_x = cx;
    b->last_y = cy;
    b->next_stuck_ms = now_ms + 600u;
}
