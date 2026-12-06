#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "offline_bots.h"
#include <stdio.h>
#include <string.h>

static int g_show_state_tags = 0;
static uint32_t g_match_start_ms = 0;

void debug_reset(void) {
    g_show_state_tags = 0;
    g_match_start_ms = bots_now_ms();
}

void debug_log_state(const BotSlot *b, BotState old_s, BotState new_s, uint32_t now_ms) {
    if (!g_cfg.debug || !b) return;
    uint32_t elapsed_ms = now_ms - g_match_start_ms;
    bots_log("[t=%u.%us] %s %s->%s (target=%d)",
             (unsigned)(elapsed_ms / 1000),
             (unsigned)((elapsed_ms % 1000) / 100),
             b->name,
             brain_state_name(old_s),
             brain_state_name(new_s),
             b->target_actor);
}

/* Write a 128x128 24-bit BMP of the NavGrid:
 * white = walkable, black = blocked, blue = door, red = droppoint */
void debug_dump_nav_bmp(void) {
    if (!g_cfg.debug) return;

    const char *gname = (const char *)VA_GRID_NAME;
    char clean[32];
    int n = 0;
    for (int i = 0; i < 24 && gname[i]; i++) {
        char c = gname[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_') {
            clean[n++] = c;
        }
    }
    clean[n] = '\0';
    if (n == 0) strcpy(clean, "arena");

    char path[64];
    snprintf(path, sizeof(path), "nav_grid_%s.bmp", clean);
    FILE *f = fopen(path, "wb");
    if (!f) return;

    const int W = NAV_SIZE, H = NAV_SIZE;
    const uint32_t img_size = (uint32_t)(W * H * 3);
    const uint32_t file_size = 54u + img_size;

    uint8_t hdr[54];
    memset(hdr, 0, sizeof(hdr));
    hdr[0] = 'B'; hdr[1] = 'M';
    *(uint32_t *)(hdr + 2)  = file_size;
    *(uint32_t *)(hdr + 10) = 54;
    *(uint32_t *)(hdr + 14) = 40;
    *(int32_t  *)(hdr + 18) = W;
    *(int32_t  *)(hdr + 22) = H;
    *(uint16_t *)(hdr + 26) = 1;
    *(uint16_t *)(hdr + 28) = 24;
    *(uint32_t *)(hdr + 34) = img_size;
    fwrite(hdr, 1, 54, f);

    /* Mark droppoints */
    static uint8_t is_drop[NAV_SIZE][NAV_SIZE];
    memset(is_drop, 0, sizeof(is_drop));
    int32_t *dx = (int32_t *)VA_DROPPOINTS_X;
    int32_t *dy = (int32_t *)VA_DROPPOINTS_Y;
    int32_t n_drops = *(int32_t *)VA_NUM_DROPPOINTS;
    if (n_drops <= 0 || n_drops > MAX_DROPPOINTS) n_drops = MAX_DROPPOINTS;
    for (int i = 0; i < n_drops; i++) {
        if (dx[i] > 0 && dy[i] > 0 && dx[i] < NAV_SIZE && dy[i] < NAV_SIZE) {
            is_drop[dx[i]][dy[i]] = 1;
        }
    }

    /* BMP rows are bottom-to-top, BGR order */
    uint8_t row[NAV_SIZE * 3];
    for (int ty = H - 1; ty >= 0; ty--) {
        for (int tx = 0; tx < W; tx++) {
            uint8_t b = 0, g = 0, r = 0;
            int tt = nav_tile_type(tx, ty);
            if (is_drop[tx][ty]) {
                r = 255; g = 32; b = 32;       /* Red = droppoint */
            } else if (tt == NAV_DOOR) {
                r = 32; g = 128; b = 255;      /* Blue = door */
            } else if (tt == NAV_WALKABLE) {
                r = 240; g = 240; b = 240;     /* White = walkable */
            }
            row[tx * 3 + 0] = b;
            row[tx * 3 + 1] = g;
            row[tx * 3 + 2] = r;
        }
        fwrite(row, 1, sizeof(row), f);
    }
    fclose(f);
    bots_log("Wrote %s", path);
}

static int bot_color_slot(const BotSlot *b) {
    return bots_is_team_mode() ? (b->team_id % 5) : (b->role == 2 ? 0 : 2);
}

void debug_on_f8(uint32_t now_ms) {
    g_show_state_tags = !g_show_state_tags;
    bots_hud_msg(g_show_state_tags ? "Debug: Bot state nametags ON" : "Debug: Bot state nametags OFF");

    /* Force immediate refresh on next debug_tick */
    for (int i = 0; i < g_num_bots; i++) {
        g_bots[i].next_tag_ms = now_ms;
    }
}

void debug_tick(uint32_t now_ms) {
    if (!g_cfg.debug) return;

    for (int i = 0; i < g_num_bots; i++) {
        BotSlot *b = &g_bots[i];
        if (!b->active || b->actor_idx <= 0 || b->actor_idx >= MAX_ACTORS) continue;
        if ((int32_t)(now_ms - b->next_tag_ms) < 0) continue;

        int want = g_show_state_tags ? (int)b->state : -1;
        if (b->tag_showing_state == want) continue;

        /* Nametag sprite renderer hard-caps at 6 chars; bots_set_nametag frees old slot first! */
        const char *label = g_show_state_tags ? brain_state_short(b->state) : b->name;
        bots_set_nametag(b->actor_idx, label, bot_color_slot(b));
        b->tag_showing_state = want;
        b->next_tag_ms = now_ms + 1000; /* 1 Hz rate limit */
    }
}

/* Numpad / World & Bot Inspector (always available, even when debug=0):
 * Appends full timestamped dump to persistent inspector_dumps.log and logs a
 * concise 1-line summary to offline_bots.log. */
void debug_dump_inspector(uint32_t now_ms) {
    uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
    uint8_t *ch   = *(uint8_t **)VA_CHAR_PTR;
    if (!pctx) return;

    const char *grid = (const char *)VA_GRID_NAME;
    int px = *(int32_t *)(pctx + 0x20);
    int py = *(int32_t *)(pctx + 0x24);
    int pz = *(int32_t *)(pctx + 0x30);
    int eye_h = *(int32_t *)(pctx + 0x64);
    int feet_z = pz - eye_h;
    int ptx = px >> 6;
    int pty = py >> 6;
    int role = ch ? *(int32_t *)(ch + 0x7C) : -1;
    int team = *(int32_t *)(pctx + 0xD4);
    int fz = bots_floor_z(px, py, feet_z);
    int cz = bots_ceil_z(px, py);

    SYSTEMTIME st;
    GetLocalTime(&st);

    FILE *df = fopen("inspector_dumps.log", "a");
    if (df) {
        fprintf(df, "\n=== INSPECTOR DUMP [%04u-%02u-%02u %02u:%02u:%02u] (t=%u ms, mode=%s, grid=%s) ===\n",
                (unsigned)st.wYear, (unsigned)st.wMonth, (unsigned)st.wDay,
                (unsigned)st.wHour, (unsigned)st.wMinute, (unsigned)st.wSecond,
                now_ms, g_mode ? g_mode->name : "?", grid ? grid : "?");
        fprintf(df, "  Player: pos=(%d,%d,%d) feet_z=%d tile=(%d,%d) role=%d team=%d floor_z=%d ceil_z=%d\n",
                px, py, pz, feet_z, ptx, pty, role, team, fz, cz);

        const uint8_t *solid  = (const uint8_t *)VA_SOLID_GRID;
        const uint8_t *tflags = (const uint8_t *)VA_TILE_FLAGS;
        fprintf(df, "  3x3 Tiles around (%d,%d) [solid/tflag/nav/fz/cz]:\n", ptx, pty);
        for (int dy = -1; dy <= 1; dy++) {
            char line[256];
            int pos = 0;
            for (int dx = -1; dx <= 1; dx++) {
                int tx = ptx + dx, ty = pty + dy;
                if (tx >= 0 && tx < NAV_SIZE && ty >= 0 && ty < NAV_SIZE) {
                    int tidx = (tx << 7) + ty;
                    int tfz = bots_floor_z((tx << 6) + 32, (ty << 6) + 32, feet_z);
                    int tcz = bots_ceil_z((tx << 6) + 32, (ty << 6) + 32);
                    pos += snprintf(line + pos, sizeof(line) - (size_t)pos,
                                    "(%d,%d):s=%u/f=%02X/n=%d/z=%d..%d  ",
                                    tx, ty, (unsigned)solid[tidx], (unsigned)tflags[tidx],
                                    nav_tile_type(tx, ty), tfz, tcz);
                }
            }
            fprintf(df, "    %s\n", line);
        }

        int num_thins = *(int32_t *)VA_THIN_COUNT;
        if (num_thins < 0) num_thins = 0;
        if (num_thins > 512) num_thins = 512;
        uint8_t *thin_base = (uint8_t *)VA_THIN_BASE;
        uint8_t **trig_tbl = (uint8_t **)0x007793A8;
        int thin_logged = 0;
        for (int i = 0; i < num_thins && thin_logged < 12; i++) {
            uint8_t *th = thin_base + i * 0x114;
            if (*(int32_t *)(th - 4) == 0) continue;
            int tx = *(int32_t *)(th + 0x00);
            int ty = *(int32_t *)(th + 0x04);
            int tz = *(int32_t *)(th + 0x08);
            int dx = tx - px, dy = ty - py;
            int d2 = dx * dx + dy * dy;
            if (d2 > 320 * 320) continue;
            int ttype = *(int32_t *)(th + 0x84);
            int trig_id = *(int32_t *)(th + 0xF8);
            int link = *(int32_t *)(th + 0xD4);
            int tstate = -1;
            if (trig_id > 0 && trig_id < 256 && trig_tbl[trig_id]) {
                tstate = *(int32_t *)(trig_tbl[trig_id] + 0x1C);
            }
            fprintf(df, "  THIN[%d]: type=%d pos=(%d,%d,%d) tile=(%d,%d) d2=%d trig=%d(st=%d) link=%d\n",
                    i, ttype, tx, ty, tz, tx >> 6, ty >> 6, d2, trig_id, tstate, link);
            thin_logged++;
        }
        if (thin_logged == 0) {
            fprintf(df, "  THIN: none within 320u (total_thins=%d)\n", num_thins);
        }

        int32_t total_a = *(int32_t *)VA_TOTAL_ACTORS;
        if (total_a < 0) total_a = 0;
        if (total_a > MAX_ACTORS) total_a = MAX_ACTORS;
        int act_logged = 0;
        for (int aidx = 1; aidx < total_a && act_logged < 16; aidx++) {
            uint8_t *a = actor_ptr(aidx);
            if (!a || *(int16_t *)(a + ACT_OFF_ACTIVE) == 0) continue;
            int ax = (uint16_t)(*(int16_t *)(a + ACT_OFF_X_INT));
            int ay = (uint16_t)(*(int16_t *)(a + ACT_OFF_Y_INT));
            int az = *(int16_t *)(a + ACT_OFF_Z_INT);
            int dx = ax - px, dy = ay - py;
            int d2 = dx * dx + dy * dy;
            if (d2 > 320 * 320) continue;
            fprintf(df, "  ACTOR[%d]: type=%d mtype=%d img=%d vox=%d uid=%d pos=(%d,%d,%d) size=%dx%d hp=%d/%d d2=%d\n",
                    aidx,
                    (int)*(int16_t *)(a + ACT_OFF_TYPE),
                    (int)*(int16_t *)(a + ACT_OFF_MTYPE),
                    (int)*(int16_t *)(a + ACT_OFF_IMAGE),
                    (int)*(int16_t *)(a + ACT_OFF_VOXEL),
                    (int)*(int32_t *)(a + ACT_OFF_UID),
                    ax, ay, az,
                    (int)*(int16_t *)(a + ACT_OFF_WIDTH),
                    (int)*(int16_t *)(a + ACT_OFF_HEIGHT),
                    (int)*(int16_t *)(a + ACT_OFF_CUR_HITS),
                    (int)*(int16_t *)(a + ACT_OFF_MAX_HITS),
                    d2);
            act_logged++;
        }
        if (act_logged == 0) {
            fprintf(df, "  ACTOR: none within 320u (total_actors=%d)\n", total_a);
        }
        fclose(df);
    }

    bots_log("Inspector dump appended to inspector_dumps.log (%s %s tile=(%d,%d) pos=(%d,%d,%d))",
             g_mode ? g_mode->name : "?", grid ? grid : "?", ptx, pty, px, py, feet_z);

    char toast[112];
    snprintf(toast, sizeof(toast), "Inspector saved -> inspector_dumps.log (%s %d,%d)",
             grid ? grid : "?", ptx, pty);
    bots_hud_msg(toast);
}
