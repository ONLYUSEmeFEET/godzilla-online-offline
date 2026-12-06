#include "offline_bots.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ============================================================================
 * Phase 2A: Pure-C Passable-Aware 3D THIN Segment Intersection (int64_t safe)
 * Skips th->passable != 0 (th+0xF4, fixing GRID04's 20 & GRID00's 6 decorative
 * passable THINs), handles THIN #0 cleanly, and interpolates 3D z_hit.
 * ============================================================================ */
int nav_thin_segment_hit(int x1, int y1, int z1, int x2, int y2, int z2, int *out_thin_idx) {
    int num_thins = *(int32_t *)VA_THIN_COUNT;
    if (num_thins <= 0) return 0;
    if (num_thins > 512) num_thins = 512;

    uint8_t *thin_base = (uint8_t *)VA_THIN_BASE;
    int64_t rdx = (int64_t)x2 - (int64_t)x1;
    int64_t rdy = (int64_t)y2 - (int64_t)y1;
    int64_t rdz = (int64_t)z2 - (int64_t)z1;
    int min_rx = x1 < x2 ? x1 : x2;
    int max_rx = x1 > x2 ? x1 : x2;
    int min_ry = y1 < y2 ? y1 : y2;
    int max_ry = y1 > y2 ? y1 : y2;

    for (int i = 0; i < num_thins; i++) {
        uint8_t *th = thin_base + i * 0x114;
        if (*(int32_t *)(th - 4) != 1) continue;    /* active == 1 */
        if (*(int32_t *)(th + 0xF4) != 0) continue; /* passable == 0 (solid only) */

        int tx1 = *(int32_t *)(th + 0x00);
        int ty1 = *(int32_t *)(th + 0x04);
        int tx2 = *(int32_t *)(th + 0x08);
        int ty2 = *(int32_t *)(th + 0x0C);

        /* Fast AABB rejection */
        int min_tx = tx1 < tx2 ? tx1 : tx2;
        int max_tx = tx1 > tx2 ? tx1 : tx2;
        if (max_rx < min_tx || min_rx > max_tx) continue;
        int min_ty = ty1 < ty2 ? ty1 : ty2;
        int max_ty = ty1 > ty2 ? ty1 : ty2;
        if (max_ry < min_ty || min_ry > max_ty) continue;

        int64_t sdx = (int64_t)tx2 - (int64_t)tx1;
        int64_t sdy = (int64_t)ty2 - (int64_t)ty1;
        int64_t denom = rdx * sdy - rdy * sdx;
        if (denom == 0) continue; /* Parallel or collinear */

        int64_t qpx = (int64_t)tx1 - (int64_t)x1;
        int64_t qpy = (int64_t)ty1 - (int64_t)y1;
        int64_t t_num = qpx * sdy - qpy * sdx;
        int64_t u_num = qpx * rdy - qpy * rdx;

        if (denom > 0) {
            if (t_num < 0 || t_num > denom || u_num < 0 || u_num > denom) continue;
        } else {
            if (t_num > 0 || t_num < denom || u_num > 0 || u_num < denom) continue;
        }

        int64_t z_hit = (int64_t)z1 + (rdz * t_num) / denom;
        int32_t z_base = *(int32_t *)(th + 0x60);
        int32_t height = *(int32_t *)(th + 0x58);
        if (z_hit >= (int64_t)z_base && z_hit <= (int64_t)z_base + (int64_t)height) {
            if (out_thin_idx) *out_thin_idx = i;
            return 1;
        }
    }
    return 0;
}

/* ============================================================================
 * Phase A: Incremental Line-of-Sight Cache (scaled rows/frame: max(1, N/10))
 * ============================================================================ */
static uint8_t g_los_cache[MAX_BOTS][MAX_BOTS + 1];
static int     g_los_row = 0;

int nav_has_los(int x1, int y1, int z1, int x2, int y2, int z2) {
    /* Passable-aware 3D THIN check BEFORE early return so bots <64u apart across a door cannot shoot through it */
    if (nav_thin_segment_hit(x1, y1, z1 + 32, x2, y2, z2 + 32, NULL)) {
        return 0;
    }

    int dx = x2 - x1;
    int dy = y2 - y1;
    int adx = dx < 0 ? -dx : dx;
    int ady = dy < 0 ? -dy : dy;
    int steps = (adx > ady ? adx : ady) / 32;
    if (steps < 2) return 1;
    if (steps > 24) steps = 24;

    const uint8_t *solid  = (const uint8_t *)VA_SOLID_GRID;
    const uint8_t *tflags = (const uint8_t *)VA_TILE_FLAGS;

    for (int i = 1; i < steps; i++) {
        int px = x1 + (dx * i) / steps;
        int py = y1 + (dy * i) / steps;
        int pz = z1 + ((z2 - z1) * i) / steps;
        int tx = px >> 6;
        int ty = py >> 6;
        if (tx < 0 || tx >= NAV_SIZE || ty < 0 || ty >= NAV_SIZE) return 0;
        int tidx = (tx << 7) + ty;
        if (solid[tidx] == 1 || tflags[tidx] == 0xFA || tflags[tidx] == 0xFB) {
            return 0;
        }
        int eye_z = pz + 32;
        int fz = bots_floor_z(px, py, pz);
        int cz = bots_ceil_z(px, py);
        if (fz >= cz || fz > eye_z + 12 || cz < eye_z) {
            return 0;
        }
    }
    return 1;
}

void nav_reset_los(void) {
    memset(g_los_cache, 0, sizeof(g_los_cache));
    g_los_row = 0;
}

void nav_clear_bot_los(int slot) {
    if (slot < 0 || slot >= MAX_BOTS) return;
    memset(g_los_cache[slot], 0, MAX_BOTS + 1);
    for (int k = 0; k < MAX_BOTS; k++) {
        g_los_cache[k][slot] = 0;
    }
}

void nav_tick_los(void) {
    if (g_num_bots <= 0) return;
    int rows = g_num_bots / 10;
    if (rows < 1) rows = 1;

    uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
    int local_alive = (pctx && *(int32_t *)(pctx + 0xDC) == 0);
    int px = local_alive ? *(int32_t *)(pctx + 0x20) : 0;
    int py = local_alive ? *(int32_t *)(pctx + 0x24) : 0;
    int pz = local_alive ? (*(int32_t *)(pctx + 0x30) - *(int32_t *)(pctx + 0x64)) : 0;

    for (int r = 0; r < rows; r++) {
        if (g_los_row >= g_num_bots) g_los_row = 0;
        int i = g_los_row++;
        BotSlot *bi = &g_bots[i];
        if (!bi->active || bi->actor_idx <= 0 || bi->actor_idx >= MAX_ACTORS) {
            nav_clear_bot_los(i);
            continue;
        }

        uint8_t *ai = actor_ptr(bi->actor_idx);
        if (!ai || *(int16_t *)(ai + ACT_OFF_ACTIVE) == 0 ||
            *(int16_t *)(ai + ACT_OFF_TYPE) != 2 ||
            *(int16_t *)(ai + ACT_OFF_CUR_HITS) <= 0) {
            nav_clear_bot_los(i);
            continue;
        }

        int ix = (uint16_t)(*(int16_t *)(ai + ACT_OFF_X_INT));
        int iy = (uint16_t)(*(int16_t *)(ai + ACT_OFF_Y_INT));
        int iz = *(int16_t *)(ai + ACT_OFF_Z_INT);

        /* Bot i -> Local Player */
        if (local_alive) {
            int dx = ix - px, dy = iy - py;
            if (dx * dx + dy * dy <= 1280 * 1280) {
                g_los_cache[i][MAX_BOTS] = (uint8_t)nav_has_los(ix, iy, iz, px, py, pz);
            } else {
                g_los_cache[i][MAX_BOTS] = 0;
            }
        } else {
            g_los_cache[i][MAX_BOTS] = 0;
        }

        /* Half-matrix Bot i -> Bot j (j > i, symmetric fill cuts bot-vs-bot raycasts in half) */
        g_los_cache[i][i] = 0;
        for (int j = i + 1; j < g_num_bots; j++) {
            BotSlot *bj = &g_bots[j];
            if (!bj->active || bj->actor_idx <= 0 || bj->actor_idx >= MAX_ACTORS) {
                g_los_cache[i][j] = 0;
                g_los_cache[j][i] = 0;
                continue;
            }
            uint8_t *aj = actor_ptr(bj->actor_idx);
            if (!aj || *(int16_t *)(aj + ACT_OFF_ACTIVE) == 0 ||
                *(int16_t *)(aj + ACT_OFF_TYPE) != 2 ||
                *(int16_t *)(aj + ACT_OFF_CUR_HITS) <= 0) {
                g_los_cache[i][j] = 0;
                g_los_cache[j][i] = 0;
                continue;
            }
            int jx = (uint16_t)(*(int16_t *)(aj + ACT_OFF_X_INT));
            int jy = (uint16_t)(*(int16_t *)(aj + ACT_OFF_Y_INT));
            int jz = *(int16_t *)(aj + ACT_OFF_Z_INT);
            int dx = ix - jx, dy = iy - jy;
            uint8_t vis = 0;
            if (dx * dx + dy * dy <= 1280 * 1280) {
                vis = (uint8_t)nav_has_los(ix, iy, iz, jx, jy, jz);
            }
            g_los_cache[i][j] = vis;
            g_los_cache[j][i] = vis;
        }
    }
}

int nav_bot_sees_local(int shooter_actor) {
    int s = bots_find_by_actor(shooter_actor);
    if (s < 0) return 1;
    return (int)g_los_cache[s][MAX_BOTS];
}

int nav_bot_sees_bot(int shooter_actor, int target_actor) {
    int s = bots_find_by_actor(shooter_actor);
    int t = bots_find_by_actor(target_actor);
    if (s < 0 || t < 0) return 1;
    return (int)g_los_cache[s][t];
}

/* ============================================================================
 * Phase 2A: Physics-Matched 128x128 NavGrid + Cached DoorEntry Registry +
 * Static Prop Awareness + 4-Bucket Dial's Octile Flow Fields (+2/+3)
 * ============================================================================ */
#define NAV_CACHE_SLOTS       48
#define NAV_MAX_BFS_PER_FRAME 4
#define NAV_STEP_LIMIT        36 /* Matches 32u seam step + 33-34u retail ramp tile-center deltas */
#define NAV_OCTILE_CAP        512
#define MAX_DOORS             64

typedef struct {
    int     thin_idx;
    int     trig_id;
    int     x1, y1, x2, y2;
    int     mx, my;
    uint8_t axis; /* 0 = door runs along X (cross along Y), 1 = door runs along Y (cross along X) */
} DoorEntry;

static uint8_t   g_walk[NAV_SIZE][NAV_SIZE];
static uint8_t   g_no_door_reach[NAV_SIZE][NAV_SIZE];
static uint8_t   g_edge_blocked[NAV_SIZE][NAV_SIZE]; /* bits 0..3: +X, -X, +Y, -Y blocked by solid THIN */
static uint8_t   g_door_axis[NAV_SIZE][NAV_SIZE];    /* 1 = X-door (cross Y), 2 = Y-door (cross X) */
static uint8_t   g_prop_tile[NAV_SIZE][NAV_SIZE];    /* 1 = collidable static prop (type==0, +0x158==0, w>7) */
static int16_t   g_floor[NAV_SIZE][NAV_SIZE];
static uint16_t  g_field[NAV_CACHE_SLOTS][NAV_SIZE * NAV_SIZE];
static int32_t   g_field_goal[NAV_CACHE_SLOTS];
static uint32_t  g_field_used[NAV_CACHE_SLOTS];
static uint32_t  g_field_clock = 0;
static int       g_bfs_this_frame = 0;
static int       g_grid_ready = 0;

static DoorEntry g_doors[MAX_DOORS];
static int       g_num_doors = 0;

static uint16_t  g_walk_list[NAV_SIZE * NAV_SIZE];
static int       g_walk_list_count = 0;

/* 4-bucket Dial's ring queue for octile BFS (+2 cardinal / +3 diagonal) + flood-fill */
static uint16_t  g_dial_q[4][NAV_SIZE * NAV_SIZE];

static inline int clamp_tile(int t) {
    if (t < 0) return 0;
    if (t >= NAV_SIZE) return NAV_SIZE - 1;
    return t;
}

static int edge_dir_bit(int dx, int dy) {
    if (dx == 1 && dy == 0) return 0;
    if (dx == -1 && dy == 0) return 1;
    if (dx == 0 && dy == 1) return 2;
    if (dx == 0 && dy == -1) return 3;
    return -1;
}

static int is_door_axis_crossing(int tx1, int ty1, int tx2, int ty2, int ddx, int ddy) {
    if (ddx != 0 && ddy != 0) return 0; /* Only cardinal steps cross a door along its passable axis */
    uint8_t ax = 0;
    if (g_walk[tx1][ty1] == NAV_DOOR) ax = g_door_axis[tx1][ty1];
    else if (g_walk[tx2][ty2] == NAV_DOOR) ax = g_door_axis[tx2][ty2];
    if (ax == 1 && ddy != 0) return 1; /* X-spanning door -> cross along Y */
    if (ax == 2 && ddx != 0) return 1; /* Y-spanning door -> cross along X */
    return 0;
}

static int can_step_between(int tx1, int ty1, int tx2, int ty2) {
    if (tx1 < 0 || tx1 >= NAV_SIZE || ty1 < 0 || ty1 >= NAV_SIZE) return 0;
    if (tx2 < 0 || tx2 >= NAV_SIZE || ty2 < 0 || ty2 >= NAV_SIZE) return 0;
    if (g_walk[tx1][ty1] == NAV_BLOCKED || g_walk[tx2][ty2] == NAV_BLOCKED) return 0;

    int df = g_floor[tx2][ty2] - g_floor[tx1][ty1];
    if (df > NAV_STEP_LIMIT || df < -NAV_STEP_LIMIT) return 0;

    int ddx = tx2 - tx1;
    int ddy = ty2 - ty1;

    /* Allow crossing a NAV_DOOR along its passable axis (bypassing closed-door THIN edge),
     * while falling through to normal g_edge_blocked checks on perpendicular/L-shaped sides. */
    if ((g_walk[tx1][ty1] == NAV_DOOR || g_walk[tx2][ty2] == NAV_DOOR) &&
        is_door_axis_crossing(tx1, ty1, tx2, ty2, ddx, ddy)) {
        return 1;
    }

    int bit = edge_dir_bit(ddx, ddy);
    if (bit >= 0 && (g_edge_blocked[tx1][ty1] & (1u << bit))) return 0;
    if (ddx != 0 && ddy != 0) {
        int bx = edge_dir_bit(ddx, 0);
        int by = edge_dir_bit(0, ddy);
        if ((bx >= 0 && (g_edge_blocked[tx1][ty1] & (1u << bx))) ||
            (by >= 0 && (g_edge_blocked[tx1][ty1] & (1u << by))) ||
            (by >= 0 && (g_edge_blocked[tx1 + ddx][ty1] & (1u << by))) ||
            (bx >= 0 && (g_edge_blocked[tx1][ty1 + ddy] & (1u << bx)))) {
            return 0;
        }
    }
    return 1;
}

static void tag_door_tile(uint8_t raw_walk[NAV_SIZE][NAV_SIZE], int tx, int ty, uint8_t axis_code) {
    if (tx < 0 || tx >= NAV_SIZE || ty < 0 || ty >= NAV_SIZE) return;
    /* Never overwrite solid wall tiles (headroom < 56) with NAV_DOOR */
    int cx = (tx << 6) + 32;
    int cy = (ty << 6) + 32;
    int fz = bots_floor_z(cx, cy, -1000);
    int cz = bots_ceil_z(cx, cy);
    if (cz - fz < 56) return;
    const uint8_t *solid  = (const uint8_t *)VA_SOLID_GRID;
    const uint8_t *tflags = (const uint8_t *)VA_TILE_FLAGS;
    int tidx = (tx << 7) + ty;
    if (solid[tidx] != 0 || tflags[tidx] == 0xFA || tflags[tidx] == 0xFB) return;

    g_floor[tx][ty] = (int16_t)fz;
    raw_walk[tx][ty] = NAV_DOOR;
    g_door_axis[tx][ty] = axis_code;
}

static uint32_t g_door_last_trig_ms[64];

void nav_build_grid(void) {
    memset(g_walk, NAV_BLOCKED, sizeof(g_walk));
    memset(g_no_door_reach, 0, sizeof(g_no_door_reach));
    memset(g_edge_blocked, 0, sizeof(g_edge_blocked));
    memset(g_door_axis, 0, sizeof(g_door_axis));
    memset(g_prop_tile, 0, sizeof(g_prop_tile));
    memset(g_floor, 0, sizeof(g_floor));
    memset(g_door_last_trig_ms, 0, sizeof(g_door_last_trig_ms));
    g_num_doors = 0;

    for (int s = 0; s < NAV_CACHE_SLOTS; s++) {
        g_field_goal[s] = -1;
        g_field_used[s] = 0;
    }
    g_field_clock = 0;
    g_walk_list_count = 0;
    g_grid_ready = 0;

    const uint8_t *solid  = (const uint8_t *)VA_SOLID_GRID;
    const uint8_t *tflags = (const uint8_t *)VA_TILE_FLAGS;

    /* Load water_depth (GRID.DAT cell field 18) */
    static uint8_t water_grid[NAV_SIZE][NAV_SIZE];
    memset(water_grid, 0, sizeof(water_grid));
    {
        char gpath[64];
        snprintf(gpath, sizeof(gpath), "%s/GRID.DAT", (const char *)VA_GRID_NAME);
        FILE *gf = fopen(gpath, "rb");
        if (gf) {
            uint8_t hdr[4];
            if (fread(hdr, 1, 4, gf) == 4) {
                uint8_t cell[38];
                for (int ty = 0; ty < NAV_SIZE; ty++) {
                    for (int tx = 0; tx < NAV_SIZE; tx++) {
                        if (fread(cell, 1, 38, gf) != 38) break;
                        if (cell[36] != 0) water_grid[tx][ty] = 1;
                    }
                }
            }
            fclose(gf);
        }
    }

    /* Pass 1: Sample solid grid, blocked flags, submerged water, and floor/ceil + diagonal stair support */
    static uint8_t raw_walk[NAV_SIZE][NAV_SIZE];
    memset(raw_walk, NAV_BLOCKED, sizeof(raw_walk));

    for (int tx = 0; tx < NAV_SIZE; tx++) {
        for (int ty = 0; ty < NAV_SIZE; ty++) {
            int tidx = (tx << 7) + ty;
            if (solid[tidx] != 0) continue;
            uint8_t fl = tflags[tidx];
            if (fl == 0xFA || fl == 0xFB) continue;

            int cx = (tx << 6) + 32;
            int cy = (ty << 6) + 32;
            int fz = bots_floor_z(cx, cy, -1000);
            int cz = bots_ceil_z(cx, cy);
            g_floor[tx][ty] = (int16_t)fz;

            /* Block submerged deep water (GRID01 harbor fz=-64), keep shallow/elevated water walkable */
            if (water_grid[tx][ty] != 0 && fz < 0) continue;
            if (cz - fz < 56) continue;

            /* Sample 4 quadrants (+/-24): accept flat/standard ramps (|sf-fz|<=32) AND smooth diagonal stairs
             * (e.g. GRID04 tile8#37: all 4 headroom>=54, max-min<=64, adjacent quadrant diffs <=36). */
            static const int ox[4] = { -24, 24, -24, 24 };
            static const int oy[4] = { -24, -24, 24, 24 };
            int qf[4];
            int flat_ok = 0;
            int head_ok = 0;
            for (int k = 0; k < 4; k++) {
                int sx = cx + ox[k];
                int sy = cy + oy[k];
                int sf = bots_floor_z(sx, sy, fz);
                int sc = bots_ceil_z(sx, sy);
                qf[k] = sf;
                if (sc - sf >= 54) {
                    head_ok++;
                    int df = sf - fz;
                    if (df < 0) df = -df;
                    if (df <= 32) flat_ok++;
                }
            }
            if (flat_ok == 4) {
                raw_walk[tx][ty] = NAV_WALKABLE;
            } else if (head_ok == 4) {
                int qmin = qf[0], qmax = qf[0];
                for (int k = 1; k < 4; k++) {
                    if (qf[k] < qmin) qmin = qf[k];
                    if (qf[k] > qmax) qmax = qf[k];
                }
                int d01 = qf[0] - qf[1]; if (d01 < 0) d01 = -d01;
                int d23 = qf[2] - qf[3]; if (d23 < 0) d23 = -d23;
                int d02 = qf[0] - qf[2]; if (d02 < 0) d02 = -d02;
                int d13 = qf[1] - qf[3]; if (d13 < 0) d13 = -d13;
                if ((qmax - qmin) <= 64 && d01 <= 36 && d23 <= 36 && d02 <= 36 && d13 <= 36) {
                    raw_walk[tx][ty] = NAV_WALKABLE;
                }
            }
        }
    }

    /* Pass 2: Build cached DoorEntry registry from ttype==1 THINs (trig_id > 0) and tag doorway midpoint/span */
    int num_thins = *(int32_t *)VA_THIN_COUNT;
    if (num_thins < 0) num_thins = 0;
    if (num_thins > 512) num_thins = 512;
    uint8_t *thin_base = (uint8_t *)VA_THIN_BASE;
    for (int i = 0; i < num_thins; i++) {
        uint8_t *th = thin_base + i * 0x114;
        if (*(int32_t *)(th - 4) != 1) continue;
        int32_t ttype = *(int32_t *)(th + 0x84);
        if (ttype != 1) continue;
        int32_t trig_id = *(int32_t *)(th + 0xF8);
        if (trig_id <= 0 || trig_id >= 256) continue; /* Skip unopenable doors (e.g. GRID04 door#42) */

        int x1 = *(int32_t *)(th + 0x00);
        int y1 = *(int32_t *)(th + 0x04);
        int x2 = *(int32_t *)(th + 0x08);
        int y2 = *(int32_t *)(th + 0x0C);
        int mx = (x1 + x2) / 2;
        int my = (y1 + y2) / 2;
        int adx = x2 - x1; if (adx < 0) adx = -adx;
        int ady = y2 - y1; if (ady < 0) ady = -ady;
        uint8_t axis = (adx >= ady) ? 0 : 1; /* 0=X-spanning (cross Y), 1=Y-spanning (cross X) */
        uint8_t axis_code = (uint8_t)(axis + 1);

        if (g_num_doors < MAX_DOORS) {
            DoorEntry *de = &g_doors[g_num_doors++];
            de->thin_idx = i;
            de->trig_id  = trig_id;
            de->x1 = x1; de->y1 = y1;
            de->x2 = x2; de->y2 = y2;
            de->mx = mx; de->my = my;
            de->axis = axis;
        }

        /* Tag midpoint and +/-16u span along the door leaf (only on open-headroom tiles!) */
        tag_door_tile(raw_walk, mx >> 6, my >> 6, axis_code);
        if (axis == 0) {
            tag_door_tile(raw_walk, (mx - 16) >> 6, my >> 6, axis_code);
            tag_door_tile(raw_walk, (mx + 16) >> 6, my >> 6, axis_code);
        } else {
            tag_door_tile(raw_walk, mx >> 6, (my - 16) >> 6, axis_code);
            tag_door_tile(raw_walk, mx >> 6, (my + 16) >> 6, axis_code);
        }
    }

    /* Pass 2a: Record collidable static props (type==0, +0x158==0, width>7) for fish exclusion & full-tile blocking */
    int32_t total_a = *(int32_t *)VA_TOTAL_ACTORS;
    if (total_a < 0) total_a = 0;
    if (total_a > MAX_ACTORS) total_a = MAX_ACTORS;
    for (int aidx = 1; aidx < total_a; aidx++) {
        uint8_t *a = actor_ptr(aidx);
        if (!a || *(int16_t *)(a + ACT_OFF_ACTIVE) == 0) continue;
        if (*(int16_t *)(a + ACT_OFF_TYPE) != 0) continue;
        if (*(int32_t *)(a + 0x158) != 0) continue; /* Non-collidable phantom prop */
        int w = (uint16_t)(*(int16_t *)(a + ACT_OFF_WIDTH));
        if (w <= 7) continue;
        int ptx = ((uint16_t)(*(int16_t *)(a + ACT_OFF_X_INT))) >> 6;
        int pty = ((uint16_t)(*(int16_t *)(a + ACT_OFF_Y_INT))) >> 6;
        if (ptx >= 0 && ptx < NAV_SIZE && pty >= 0 && pty < NAV_SIZE) {
            g_prop_tile[ptx][pty] = 1;
            /* Block genuinely full-tile props (width >= 24 = 48u+ diameter), never overwriting NAV_DOOR */
            if (w >= 24 && raw_walk[ptx][pty] == NAV_WALKABLE) {
                raw_walk[ptx][pty] = NAV_BLOCKED;
            }
        }
    }

    /* Pass 2b: Precompute 4-bit per-tile edge barriers for solid (passable==0) THIN walls (including NAV_DOOR edges) */
    if (num_thins > 0) {
        static const int e4x[4] = { 1, -1, 0, 0 };
        static const int e4y[4] = { 0, 0, 1, -1 };
        for (int tx = 1; tx < NAV_SIZE - 1; tx++) {
            for (int ty = 1; ty < NAV_SIZE - 1; ty++) {
                if (raw_walk[tx][ty] == NAV_BLOCKED) continue;
                int x1 = (tx << 6) + 32;
                int y1 = (ty << 6) + 32;
                int z1 = g_floor[tx][ty] + 32;
                for (int d = 0; d < 4; d++) {
                    int nx = tx + e4x[d];
                    int ny = ty + e4y[d];
                    if (raw_walk[nx][ny] == NAV_BLOCKED) continue;
                    int x2 = (nx << 6) + 32;
                    int y2 = (ny << 6) + 32;
                    int z2 = g_floor[nx][ny] + 32;
                    if (nav_thin_segment_hit(x1, y1, z1, x2, y2, z2, NULL)) {
                        g_edge_blocked[tx][ty] |= (uint8_t)(1u << d);
                    }
                }
            }
        }
    }

    /* Pass 3: Flood-fill from all valid droppoints (+16 tile margin), aligned with can_step_between door-axis & step cap */
    int32_t *dx = (int32_t *)VA_DROPPOINTS_X;
    int32_t *dy = (int32_t *)VA_DROPPOINTS_Y;
    int32_t n_drops = *(int32_t *)VA_NUM_DROPPOINTS;
    if (n_drops <= 0 || n_drops > MAX_DROPPOINTS) n_drops = MAX_DROPPOINTS;
    int head = 0, tail = 0;
    int min_x = NAV_SIZE, max_x = 0, min_y = NAV_SIZE, max_y = 0;
    uint16_t *fq = g_dial_q[0];

    for (int i = 0; i < n_drops; i++) {
        if (dx[i] <= 0 || dy[i] <= 0 || dx[i] >= NAV_SIZE || dy[i] >= NAV_SIZE) continue;
        int sx = dx[i], sy = dy[i];
        if (sx < min_x) min_x = sx;
        if (sx > max_x) max_x = sx;
        if (sy < min_y) min_y = sy;
        if (sy > max_y) max_y = sy;
        if (raw_walk[sx][sy] == NAV_BLOCKED) {
            raw_walk[sx][sy] = NAV_WALKABLE;
        }
        if (g_walk[sx][sy] == NAV_BLOCKED) {
            g_walk[sx][sy] = raw_walk[sx][sy];
            fq[tail++] = (uint16_t)((sx << 7) | sy);
        }
    }
    if (min_x <= max_x && min_y <= max_y) {
        min_x = (min_x > 16) ? (min_x - 16) : 1;
        max_x = (max_x + 16 < NAV_SIZE - 1) ? (max_x + 16) : (NAV_SIZE - 2);
        min_y = (min_y > 16) ? (min_y - 16) : 1;
        max_y = (max_y + 16 < NAV_SIZE - 1) ? (max_y + 16) : (NAV_SIZE - 2);
    } else {
        min_x = 1; max_x = NAV_SIZE - 2; min_y = 1; max_y = NAV_SIZE - 2;
    }

    static const int d4x[4] = { 1, -1, 0, 0 };
    static const int d4y[4] = { 0, 0, 1, -1 };

    while (head < tail) {
        uint16_t cur = fq[head++];
        int cx = cur >> 7;
        int cy = cur & 127;
        for (int k = 0; k < 4; k++) {
            int nx = cx + d4x[k];
            int ny = cy + d4y[k];
            if (nx < min_x || nx > max_x || ny < min_y || ny > max_y) continue;
            if (g_walk[nx][ny] != NAV_BLOCKED) continue;
            if (raw_walk[nx][ny] == NAV_BLOCKED) continue;
            int df = g_floor[nx][ny] - g_floor[cx][cy];
            if (df > NAV_STEP_LIMIT || df < -NAV_STEP_LIMIT) continue;

            int door_ok = 0;
            if (raw_walk[cx][cy] == NAV_DOOR || raw_walk[nx][ny] == NAV_DOOR) {
                uint8_t ax = (raw_walk[cx][cy] == NAV_DOOR) ? g_door_axis[cx][cy] : g_door_axis[nx][ny];
                if ((ax == 1 && d4y[k] != 0) || (ax == 2 && d4x[k] != 0)) {
                    door_ok = 1;
                }
            }
            if (!door_ok && (g_edge_blocked[cx][cy] & (1u << k))) continue;

            g_walk[nx][ny] = raw_walk[nx][ny];
            fq[tail++] = (uint16_t)((nx << 7) | ny);
        }
    }

    /* Pass 3b: Flood-fill from droppoints WITHOUT crossing any NAV_DOOR for EFNY open-area fish spawns */
    head = 0; tail = 0;
    for (int i = 0; i < n_drops; i++) {
        if (dx[i] <= 0 || dy[i] <= 0 || dx[i] >= NAV_SIZE || dy[i] >= NAV_SIZE) continue;
        int sx = dx[i], sy = dy[i];
        if (g_walk[sx][sy] == NAV_WALKABLE && !g_no_door_reach[sx][sy]) {
            g_no_door_reach[sx][sy] = 1;
            fq[tail++] = (uint16_t)((sx << 7) | sy);
        }
    }
    while (head < tail) {
        uint16_t cur = fq[head++];
        int cx = cur >> 7;
        int cy = cur & 127;
        for (int k = 0; k < 4; k++) {
            int nx = cx + d4x[k];
            int ny = cy + d4y[k];
            if (nx < min_x || nx > max_x || ny < min_y || ny > max_y) continue;
            if (g_no_door_reach[nx][ny]) continue;
            if (g_walk[nx][ny] != NAV_WALKABLE) continue;
            if (g_edge_blocked[cx][cy] & (1u << k)) continue;
            int df = g_floor[nx][ny] - g_floor[cx][cy];
            if (df > NAV_STEP_LIMIT || df < -NAV_STEP_LIMIT) continue;
            g_no_door_reach[nx][ny] = 1;
            fq[tail++] = (uint16_t)((nx << 7) | ny);
        }
    }

    /* Build compact list of walkable tiles for fast random roaming */
    for (int tx = 0; tx < NAV_SIZE; tx++) {
        for (int ty = 0; ty < NAV_SIZE; ty++) {
            if (g_walk[tx][ty] == NAV_WALKABLE) {
                g_walk_list[g_walk_list_count++] = (uint16_t)((tx << 7) | ty);
            }
        }
    }

    g_grid_ready = (g_walk_list_count > 0);
    bots_log("NavGrid built (%s): %d reachable walkable tiles, %d cached doors",
             (const char *)VA_GRID_NAME, g_walk_list_count, g_num_doors);
}

void nav_reset_frame_budget(void) {
    g_bfs_this_frame = 0;
}

int nav_is_walkable(int tx, int ty) {
    if (tx < 0 || tx >= NAV_SIZE || ty < 0 || ty >= NAV_SIZE) return 0;
    return g_walk[tx][ty] != NAV_BLOCKED;
}

int nav_is_open_no_door(int tx, int ty) {
    if (tx < 0 || tx >= NAV_SIZE || ty < 0 || ty >= NAV_SIZE) return 0;
    return g_no_door_reach[tx][ty] != 0;
}

int nav_has_prop(int tx, int ty) {
    if (tx < 0 || tx >= NAV_SIZE || ty < 0 || ty >= NAV_SIZE) return 0;
    return g_prop_tile[tx][ty] != 0;
}

int nav_can_step_tile(int tx1, int ty1, int tx2, int ty2) {
    return can_step_between(tx1, ty1, tx2, ty2);
}

int nav_tile_type(int tx, int ty) {
    if (tx < 0 || tx >= NAV_SIZE || ty < 0 || ty >= NAV_SIZE) return NAV_BLOCKED;
    return (int)g_walk[tx][ty];
}

int nav_pick_random_walkable(int *out_tx, int *out_ty) {
    if (!g_grid_ready || g_walk_list_count <= 0) return 0;
    uint16_t cell = g_walk_list[rand() % g_walk_list_count];
    *out_tx = cell >> 7;
    *out_ty = cell & 127;
    return 1;
}

static int find_nearest_walkable(int tx, int ty, int *out_tx, int *out_ty) {
    tx = clamp_tile(tx);
    ty = clamp_tile(ty);
    if (g_walk[tx][ty] != NAV_BLOCKED) {
        *out_tx = tx;
        *out_ty = ty;
        return 1;
    }
    for (int r = 1; r <= 6; r++) {
        for (int dx = -r; dx <= r; dx++) {
            for (int dy = -r; dy <= r; dy++) {
                if (dx != -r && dx != r && dy != -r && dy != r) continue;
                int nx = tx + dx, ny = ty + dy;
                if (nx >= 0 && nx < NAV_SIZE && ny >= 0 && ny < NAV_SIZE &&
                    g_walk[nx][ny] != NAV_BLOCKED) {
                    *out_tx = nx;
                    *out_ty = ny;
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* 4-bucket Dial's octile flow-field (+2 cardinal, +3 diagonal, cap <= 512) */
static int nav_get_or_build_field(int gx, int gy) {
    int goal_key = (gx << 7) | gy;

    for (int s = 0; s < NAV_CACHE_SLOTS; s++) {
        if (g_field_goal[s] == goal_key) {
            g_field_used[s] = ++g_field_clock;
            return s;
        }
    }

    if (g_bfs_this_frame >= NAV_MAX_BFS_PER_FRAME) {
        telemetry_on_bfs_miss();
        return -1;
    }
    g_bfs_this_frame++;

    int slot = 0;
    uint32_t oldest = g_field_used[0];
    for (int s = 1; s < NAV_CACHE_SLOTS; s++) {
        if (g_field_goal[s] < 0) {
            slot = s;
            break;
        }
        if (g_field_used[s] < oldest) {
            oldest = g_field_used[s];
            slot = s;
        }
    }

    uint16_t *dist = g_field[slot];
    memset(dist, 0xFF, NAV_SIZE * NAV_SIZE * sizeof(uint16_t));

    int b_head[4] = { 0, 0, 0, 0 };
    int b_tail[4] = { 0, 0, 0, 0 };
    dist[goal_key] = 0;
    g_dial_q[0][b_tail[0]++] = (uint16_t)goal_key;
    int remaining = 1;
    uint16_t cur_d = 0;

    static const int d8x[8] = { 1, -1, 0, 0,  1,  1, -1, -1 };
    static const int d8y[8] = { 0, 0, 1, -1,  1, -1,  1, -1 };

    while (remaining > 0 && cur_d <= NAV_OCTILE_CAP) {
        int b = (int)(cur_d & 3u);
        while (b_head[b] < b_tail[b]) {
            uint16_t cur = g_dial_q[b][b_head[b]++];
            remaining--;
            if (dist[cur] < cur_d) continue; /* Stale relaxed entry */

            int cx = cur >> 7;
            int cy = cur & 127;
            for (int k = 0; k < 8; k++) {
                int nx = cx + d8x[k];
                int ny = cy + d8y[k];
                if (!can_step_between(nx, ny, cx, cy)) continue;
                if (k >= 4) {
                    if (!nav_is_walkable(cx + d8x[k], cy) || !nav_is_walkable(cx, cy + d8y[k])) {
                        continue;
                    }
                }
                uint16_t step_cost = (k < 4) ? 2u : 3u;
                uint16_t nd = (uint16_t)(cur_d + step_cost);
                if (nd > NAV_OCTILE_CAP) continue;
                int nkey = (nx << 7) | ny;
                if (nd < dist[nkey]) {
                    int nb = (int)(nd & 3u);
                    if (b_tail[nb] < NAV_SIZE * NAV_SIZE) {
                        dist[nkey] = nd;
                        g_dial_q[nb][b_tail[nb]++] = (uint16_t)nkey;
                        remaining++;
                    }
                }
            }
        }
        b_head[b] = 0;
        b_tail[b] = 0;
        cur_d++;
    }

    g_field_goal[slot] = goal_key;
    g_field_used[slot] = ++g_field_clock;
    return slot;
}

void nav_open_nearby_doors_cached(int bx, int by) {
    if (g_num_doors <= 0) return;
    uint32_t now_ms = bots_now_ms();
    uint8_t **trig_tbl = (uint8_t **)0x007793A8;
    for (int i = 0; i < g_num_doors; i++) {
        int dx = g_doors[i].mx - bx;
        int dy = g_doors[i].my - by;
        if (dx * dx + dy * dy > 128 * 128) continue;
        if (i < 64 && g_door_last_trig_ms[i] != 0 && (int32_t)(now_ms - g_door_last_trig_ms[i]) < 2500) {
            continue; /* 2.5s cooldown prevents bots from re-toggling base doors shut! */
        }
        int tid = g_doors[i].trig_id;
        if (tid > 0 && tid < 256) {
            uint8_t *tobj = trig_tbl[tid];
            if (tobj && *(int32_t *)(tobj + 0x1C) == 0) {
                if (i < 64) g_door_last_trig_ms[i] = now_ms;
                bots_toggle_trig(tid, 1, 1);
                telemetry_on_door_open();
            }
        }
    }
}

void nav_open_door_at_tile(int tx, int ty) {
    if (tx < 0 || tx >= NAV_SIZE || ty < 0 || ty >= NAV_SIZE) return;
    if (g_walk[tx][ty] != NAV_DOOR) return;
    nav_open_nearby_doors_cached((tx << 6) + 32, (ty << 6) + 32);
}

int nav_steer_toward(int sx, int sy, int goal_tx, int goal_ty, int *out_nx, int *out_ny) {
    if (!g_grid_ready) {
        *out_nx = (goal_tx << 6) + 32;
        *out_ny = (goal_ty << 6) + 32;
        return 1;
    }

    int stx = clamp_tile(sx >> 6);
    int sty = clamp_tile(sy >> 6);

    if (!nav_is_walkable(stx, sty)) {
        int rx = stx, ry = sty;
        if (find_nearest_walkable(stx, sty, &rx, &ry)) {
            *out_nx = (rx << 6) + 32;
            *out_ny = (ry << 6) + 32;
            return 1;
        }
        return 0;
    }

    int gx = goal_tx, gy = goal_ty;
    if (!find_nearest_walkable(gx, gy, &gx, &gy)) return 0;

    if (stx == gx && sty == gy) {
        *out_nx = (gx << 6) + 32;
        *out_ny = (gy << 6) + 32;
        return 1;
    }

    int slot = nav_get_or_build_field(gx, gy);
    if (slot < 0) return 0;

    uint16_t *dist = g_field[slot];
    uint16_t best_d = dist[(stx << 7) | sty];
    int best_x = stx, best_y = sty;

    static const int d8x[8] = { 1, -1, 0, 0,  1,  1, -1, -1 };
    static const int d8y[8] = { 0, 0, 1, -1,  1, -1,  1, -1 };

    for (int k = 0; k < 8; k++) {
        int nx = stx + d8x[k];
        int ny = sty + d8y[k];
        if (!can_step_between(stx, sty, nx, ny)) continue;
        if (k >= 4 && (!nav_is_walkable(stx + d8x[k], sty) || !nav_is_walkable(stx, sty + d8y[k]))) {
            continue;
        }
        uint16_t d = dist[(nx << 7) | ny];
        if (d < best_d) {
            best_d = d;
            best_x = nx;
            best_y = ny;
        }
    }

    if (best_x == stx && best_y == sty) return 0;

    if (g_walk[best_x][best_y] == NAV_DOOR) {
        nav_open_door_at_tile(best_x, best_y);
    }

    /* Swept 8-neighbor open-space check before 1-step LOS smoothing (eliminates corner cutting) */
    int open_around = 1;
    for (int k = 0; k < 8; k++) {
        if (!nav_is_walkable(best_x + d8x[k], best_y + d8y[k])) {
            open_around = 0;
            break;
        }
    }
    int sm_x = best_x, sm_y = best_y;
    if (open_around && g_walk[best_x][best_y] != NAV_DOOR) {
        uint16_t sm_d = best_d;
        for (int k = 0; k < 8; k++) {
            int nx = best_x + d8x[k];
            int ny = best_y + d8y[k];
            if (!can_step_between(best_x, best_y, nx, ny)) continue;
            if (k >= 4 && (!nav_is_walkable(best_x + d8x[k], best_y) || !nav_is_walkable(best_x, best_y + d8y[k]))) {
                continue;
            }
            uint16_t d = dist[(nx << 7) | ny];
            if (d < sm_d) {
                sm_d = d;
                sm_x = nx;
                sm_y = ny;
            }
        }
    }
    if ((sm_x != best_x || sm_y != best_y) && g_walk[sm_x][sm_y] == NAV_DOOR) {
        nav_open_door_at_tile(sm_x, sm_y);
    }

    int wx = (sm_x << 6) + 32;
    int wy = (sm_y << 6) + 32;
    int fz = g_floor[stx][sty];
    if ((sm_x != best_x || sm_y != best_y) && !nav_has_los(sx, sy, fz, wx, wy, g_floor[sm_x][sm_y])) {
        wx = (best_x << 6) + 32;
        wy = (best_y << 6) + 32;
    }

    *out_nx = wx;
    *out_ny = wy;
    return 1;
}
