#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "offline_bots.h"

/* ============================================================================
 * Native Godzilla Online v0.71 Engine Function Typedefs (verified)
 * ============================================================================ */
typedef int      (__fastcall *fn_alloc_actor_t)(int type);
typedef void     (__fastcall *fn_init_monster_t)(int actor_idx, int mtype);
typedef void     (__fastcall *fn_reg_actor_t)(int actor_idx);
typedef void     (__fastcall *fn_award_score_t)(int pts);
typedef void     (__fastcall *fn_lock_t)(int id);
typedef void     (__fastcall *fn_unlock_t)(int id);
typedef void     (__fastcall *fn_hud_msg_t)(int chan, const char *msg, int color, int flag);
typedef void     (__fastcall *fn_match_start_t)(void *this_ptr, int edx_unused, int arg);
typedef uint32_t (__cdecl    *fn_get_time_t)(void);
typedef void     (__fastcall *fn_win_bonus_t)(void *ebp_ctx);
typedef int      (__fastcall *fn_roll_dmg_t)(int dice, int num_dice, int base);
typedef void     (__fastcall *fn_kill_actor_t)(int actor_idx);
typedef void     (__fastcall *fn_remove_actor_t)(int actor_idx);
typedef int      (__fastcall *fn_init_item_t)(int actor_idx, int item_type);
typedef void     (__fastcall *fn_init_egg_t)(int actor_idx, int16_t egg_id);
typedef void     (__fastcall *fn_play_spatial_sfx_t)(int x, int y, int sound_id, int max_range);
typedef int      (__fastcall *fn_scale_actor_t)(int actor_idx, int stage, int play_fx, int flag);
typedef int      (__cdecl    *fn_escape_godzilla_t)(void);
typedef void     (__fastcall *fn_monster_cast_t)(int shooter_actor);
typedef void     (__fastcall *fn_monster_ai_t)(void *ctx, int actor_idx);
typedef int16_t  (__fastcall *fn_make_nametag_t)(const char *name, int color_idx);
typedef void     (__fastcall *fn_free_nametag_t)(int slot);
typedef int      (__fastcall *fn_floor_z_t)(int x, int y, int cur_z, int flag);
typedef int      (__fastcall *fn_ceil_z_t)(int x, int y);
typedef int      (__fastcall *fn_toggle_trig_t)(int trig_id, int new_state, int flag);
typedef void     (__fastcall *fn_load_char_t)(void *ebp_ctx, int edx_slot);
typedef void     (__cdecl    *fn_load_play_bg_t)(void);
typedef int      (__cdecl    *fn_acquire_target_t)(void);
typedef int      (__fastcall *fn_look_raycast_t)(void *pctx, int *max_dist, int *out_hit_type, int a2, int a3, int a4);
typedef int      (__fastcall *fn_thin_los_t)(int px, int py, int pz_eye, int tx, int ty, int tz_mid);
typedef int      (__stdcall  *fn_key_pressed_t)(int scancode);

static const fn_alloc_actor_t     eng_alloc_actor     = (fn_alloc_actor_t)0x004301B0;
static const fn_init_monster_t    eng_init_monster    = (fn_init_monster_t)0x0042BCF0;
static const fn_reg_actor_t       eng_reg_actor       = (fn_reg_actor_t)0x00426790;
static const fn_award_score_t     eng_award_score     = (fn_award_score_t)0x00426AE0;
static const fn_lock_t            eng_lock            = (fn_lock_t)0x00412790;
static const fn_unlock_t          eng_unlock          = (fn_unlock_t)0x004128F0;
static const fn_hud_msg_t         eng_hud_msg         = (fn_hud_msg_t)0x00425FB0;
static const fn_match_start_t     eng_match_start     = (fn_match_start_t)0x0042C470;
static const fn_get_time_t        eng_get_time        = (fn_get_time_t)0x00413920;
static const fn_win_bonus_t       eng_win_bonus       = (fn_win_bonus_t)0x0044ED10;
static const fn_roll_dmg_t        eng_roll_dmg        = (fn_roll_dmg_t)0x00458190;
static const fn_kill_actor_t      eng_kill_actor      = (fn_kill_actor_t)0x0042F580;
static const fn_remove_actor_t    eng_remove_actor    = (fn_remove_actor_t)0x0042F920;
static const fn_init_item_t       eng_init_item       = (fn_init_item_t)0x004357C0;
static const fn_init_egg_t        eng_init_egg        = (fn_init_egg_t)0x00432DD0;
static const fn_scale_actor_t     eng_scale_actor     = (fn_scale_actor_t)0x00435C40;
static const fn_escape_godzilla_t eng_escape_godzilla = (fn_escape_godzilla_t)0x00435D90;
static const fn_monster_cast_t    eng_monster_cast    = (fn_monster_cast_t)0x00451D60;
static const fn_monster_ai_t      eng_monster_ai      = (fn_monster_ai_t)0x00401000;
static const fn_make_nametag_t    eng_make_nametag    = (fn_make_nametag_t)0x00402D70;
static const fn_free_nametag_t    eng_free_nametag    = (fn_free_nametag_t)0x00402DF0;
static const fn_floor_z_t         eng_floor_z         = (fn_floor_z_t)0x00443830;
static const fn_ceil_z_t          eng_ceil_z          = (fn_ceil_z_t)0x00443A10;
static const fn_toggle_trig_t     eng_toggle_trig     = (fn_toggle_trig_t)0x00459A40;
static const fn_load_char_t       eng_load_char       = (fn_load_char_t)0x00406B00;
static const fn_load_play_bg_t    eng_load_play_bg    = (fn_load_play_bg_t)0x0044FF40;
static const fn_acquire_target_t  eng_acquire_target  = (fn_acquire_target_t)0x00447860;
static const fn_look_raycast_t    eng_look_raycast    = (fn_look_raycast_t)0x00454280;
static const fn_thin_los_t        eng_thin_los        = (fn_thin_los_t)0x00447510;
static const fn_key_pressed_t     eng_key_pressed     = (fn_key_pressed_t)0x00418170;
static const fn_play_spatial_sfx_t eng_play_spatial_sfx = (fn_play_spatial_sfx_t)0x004632B0;

/* ============================================================================
 * Global Shared State
 * ============================================================================ */
BotConfig             g_cfg;
BotSlot               g_bots[MAX_BOTS];
int                   g_num_bots = 0;
const GameModeVTable *g_mode     = &g_mode_ffa;
int                   g_in_match = 0;

/* ============================================================================
 * Logging & HUD Helpers
 * ============================================================================ */
static FILE *g_log_fp = NULL;

void bots_log_reset(void) {
    if (g_log_fp) {
        fclose(g_log_fp);
        g_log_fp = NULL;
    }
    FILE *f = fopen("offline_bots.log", "w");
    if (f) fclose(f);
}

void bots_log_close(void) {
    if (g_log_fp) {
        fclose(g_log_fp);
        g_log_fp = NULL;
    }
}

void bots_log(const char *fmt, ...) {
    if (!g_log_fp) {
        g_log_fp = fopen("offline_bots.log", "a");
        if (!g_log_fp) return;
    }
    va_list ap;
    va_start(ap, fmt);
    vfprintf(g_log_fp, fmt, ap);
    fprintf(g_log_fp, "\n");
    va_end(ap);
    fflush(g_log_fp);
}

void bots_hud_msg(const char *msg) {
    if (!msg || !*msg) return;
    /* Clamped to <= 98 chars + NUL so retail FUN_00425fb0 (VA 0x00425FB0) can never
     * overflow its 100-byte line-wrap stack buffer local_164[100] at VA 0x00426314. */
    static char buf[99];
    size_t i = 0;
    while (i + 1 < sizeof(buf) && msg[i] != '\0') {
        buf[i] = msg[i];
        i++;
    }
    buf[i] = '\0';
    eng_hud_msg(-2, buf, 0x2C, 0);
}

int bots_is_offline_mode(void) {
    return (*(int32_t *)VA_NET_MODE) != 2;
}

int bots_in_match(void) {
    return g_in_match;
}

/* ============================================================================
 * DEP Safety, Clock Base, XP Curve & Safe Checksum Lock-4 Arena Helpers
 * ============================================================================ */
static uint32_t g_boot_tick = 0;

void engine_init_clock_base(void) {
    g_boot_tick = (uint32_t)GetTickCount();
}

uint32_t engine_get_boot_tick(void) {
    return g_boot_tick;
}

void engine_enable_dep_rwx(void) {
    DWORD old_prot = 0;
    /* .data self-modifying raycaster/blitter stubs (0x004952FC..0x0049FE0E) */
    if (!VirtualProtect((void *)0x00495000, 0xB000, PAGE_EXECUTE_READWRITE, &old_prot)) {
        bots_log("WARNING: VirtualProtect(.data 0x00495000) failed err=%lu", (unsigned long)GetLastError());
    }
    /* _SELFMOD self-modifying voxel rasterizer (0x00A0A000..0x00A0CD53) */
    if (!VirtualProtect((void *)0x00A0A000, 0x2D53, PAGE_EXECUTE_READWRITE, &old_prot)) {
        bots_log("WARNING: VirtualProtect(_SELFMOD 0x00A0A000) failed err=%lu", (unsigned long)GetLastError());
    }
}

void engine_apply_xp_curve(int offline_curve) {
    static const int32_t k_retail_xp[11] = {
        0, 0, 50000, 100000, 200000, 400000, 800000, 1600000, 3200000, 6400000, 0x7FFFFFFF
    };
    static const int32_t k_offline_xp[11] = {
        0, 0, 500, 1500, 3500, 7000, 12000, 20000, 35000, 60000, 0x7FFFFFFF
    };
    const int32_t *src = offline_curve ? k_offline_xp : k_retail_xp;
    memcpy((void *)0x00495778, src, sizeof(k_retail_xp));
}

static int s_arena_lock_depth = 0;

void engine_arena_write_begin(void) {
    if (s_arena_lock_depth == 0) {
        eng_lock(4);
    }
    s_arena_lock_depth++;
}

void engine_arena_write_end(void) {
    if (s_arena_lock_depth <= 0) {
        s_arena_lock_depth = 0;
        return;
    }
    s_arena_lock_depth--;
    if (s_arena_lock_depth == 0) {
        eng_unlock(4);
    }
}

/* ============================================================================
 * Thin Native Engine Wrappers
 * ============================================================================ */
void engine_lock_state(int id) { eng_lock(id); }
void engine_unlock_state(int id) { eng_unlock(id); }
void engine_award_score(int pts) { eng_award_score(pts); }
uint32_t engine_get_time(void) { return eng_get_time(); }
void engine_match_start(void *this_ptr, int edx_unused, int arg) { eng_match_start(this_ptr, edx_unused, arg); }
void engine_win_bonus(void *ebp_ctx) { eng_win_bonus(ebp_ctx); }
void engine_monster_ai(void *ctx, int actor_idx) { eng_monster_ai(ctx, actor_idx); }
int  engine_escape_godzilla(void) { return eng_escape_godzilla(); }
void engine_load_char(void *ebp_ctx, int edx_slot) { eng_load_char(ebp_ctx, edx_slot); }
void engine_load_play_bg(void) { eng_load_play_bg(); }
int  engine_acquire_target(void) { return eng_acquire_target(); }
int  engine_look_raycast(void *pctx, int *max_dist, int *out_hit_type, int a2, int a3, int a4) {
    return eng_look_raycast(pctx, max_dist, out_hit_type, a2, a3, a4);
}
int  engine_alloc_actor(int type) { return eng_alloc_actor(type); }
void engine_init_monster(int actor_idx, int mtype) { eng_init_monster(actor_idx, mtype); }
void engine_reg_actor(int actor_idx) { eng_reg_actor(actor_idx); }
int16_t engine_make_nametag(const char *name, int color_idx) { return eng_make_nametag(name, color_idx); }
void engine_free_nametag(int slot) { eng_free_nametag(slot); }
int  engine_init_item(int actor_idx, int item_type) { return eng_init_item(actor_idx, item_type); }
void engine_init_egg(int actor_idx, int16_t egg_id) { eng_init_egg(actor_idx, egg_id); }
void bots_play_spatial_sfx(int x, int y, int sound_id, int max_range) {
    if (!*(void **)VA_PLAYER_CTX_PTR || sound_id <= 0 || max_range <= 0) return;
    eng_play_spatial_sfx(x, y, sound_id, max_range);
}
int  engine_key_pressed(int scancode) { return eng_key_pressed(scancode); }

uint32_t bots_now_ms(void) {
    /* Rebased from g_boot_tick (+1 so 0 remains an unambiguous "unset" sentinel for 49.7 days). */
    return ((uint32_t)GetTickCount() - g_boot_tick) + 1u;
}

int bots_floor_z(int x, int y, int cur_z) {
    if (x < 0) x = 0; else if (x > 8191) x = 8191;
    if (y < 0) y = 0; else if (y > 8191) y = 8191;
    return eng_floor_z(x, y, cur_z, 0);
}

int bots_ceil_z(int x, int y) {
    if (x < 0) x = 0; else if (x > 8191) x = 8191;
    if (y < 0) y = 0; else if (y > 8191) y = 8191;
    return eng_ceil_z(x, y);
}

int bots_thin_los(int px, int py, int pz_eye, int tx, int ty, int tz_mid) {
    return eng_thin_los(px, py, pz_eye, tx, ty, tz_mid);
}

void bots_monster_cast(int shooter_actor) {
    eng_monster_cast(shooter_actor);
}

int bots_roll_dmg(int dice, int num_dice, int base) {
    return eng_roll_dmg(dice, num_dice, base);
}

void bots_kill_actor(int actor_idx) {
    if (actor_idx > 0 && actor_idx < MAX_ACTORS) {
        eng_kill_actor(actor_idx);
    }
}

void bots_remove_actor(int actor_idx) {
    if (actor_idx > 0 && actor_idx < MAX_ACTORS) {
        eng_remove_actor(actor_idx);
    }
}

int bots_spawn_item(int item_type, int wx, int wy) {
    int actor = eng_alloc_actor(0);
    uint8_t *a = actor_ptr(actor);
    if (!a) return 0;
    *(int16_t *)(a + ACT_OFF_X_INT) = (int16_t)wx;
    *(int16_t *)(a + ACT_OFF_Y_INT) = (int16_t)wy;
    *(int32_t *)(a + ACT_OFF_X_FP)  = wx << 16;
    *(int32_t *)(a + ACT_OFF_Y_FP)  = wy << 16;
    eng_init_item(actor, item_type);
    *(int32_t *)(a + ACT_OFF_UID)   = 0;
    eng_reg_actor(actor);
    return actor;
}

void bots_scale_actor(int actor_idx, int stage, int play_fx, int flag) {
    uint8_t *a = actor_ptr(actor_idx);
    if (!a || stage < 0 || stage > 2) return;
    if (*(int16_t *)(a + ACT_OFF_ACTIVE) == 0) return;
    if (*(uint16_t *)(a + 0x248) == 0) return;
    eng_scale_actor(actor_idx, stage, play_fx, flag);
}

void bots_reset_local_growth(int32_t base_max_hp, int reset_scale) {
    uint8_t *sc = *(uint8_t **)VA_SCORE_PTR;
    if (sc) {
        eng_lock(1);
        *(uint16_t *)(sc + 0x2C) = 0;
        *(uint16_t *)(sc + 0x2E) = 0;
        *(uint16_t *)(sc + 0x30) = 0;
        *(uint16_t *)(sc + 0x32) = 0;
        *(uint16_t *)(sc + 0x34) = 0;
        eng_unlock(1);
    }
    uint8_t *ch = *(uint8_t **)VA_CHAR_PTR;
    if (ch && base_max_hp > 0 && *(int32_t *)(ch + 0x7C) == 3) {
        eng_lock(2);
        *(int32_t *)(ch + 0x58) = base_max_hp;
        if (*(int32_t *)(ch + 0x54) > base_max_hp) {
            *(int32_t *)(ch + 0x54) = base_max_hp;
        }
        eng_unlock(2);
    }
    if (reset_scale) {
        uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
        if (pctx) {
            int p_actor = *(int32_t *)(pctx + 0xCA4);
            bots_scale_actor(p_actor, 0, 0, 1);
        }
    }
}

void bots_set_local_growth_stage(int stage, int32_t base_max_hp) {
    if (stage < 0) stage = 0;
    if (stage > 2) stage = 2;
    uint8_t *sc = *(uint8_t **)VA_SCORE_PTR;
    if (sc) {
        eng_lock(1);
        *(uint16_t *)(sc + 0x2C) = (uint16_t)stage;
        *(uint16_t *)(sc + 0x2E) = 0;
        *(uint16_t *)(sc + 0x30) = 0;
        *(uint16_t *)(sc + 0x32) = 0;
        *(uint16_t *)(sc + 0x34) = 0;
        eng_unlock(1);
    }
    uint8_t *ch = *(uint8_t **)VA_CHAR_PTR;
    if (ch && base_max_hp > 0 && *(int32_t *)(ch + 0x7C) == 3) {
        int32_t target_max = base_max_hp + stage * 5000;
        eng_lock(2);
        *(int32_t *)(ch + 0x58) = target_max;
        *(int32_t *)(ch + 0x54) = target_max;
        eng_unlock(2);
    }
    uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
    if (pctx) {
        int p_actor = *(int32_t *)(pctx + 0xCA4);
        bots_scale_actor(p_actor, stage, 0, 1);
    }
}

int bots_toggle_trig(int trig_id, int new_state, int flag) {
    return eng_toggle_trig(trig_id, new_state, flag);
}

int16_t bots_angle_to(int sx, int sy, int tx, int ty) {
    double x = (double)(ty - sy);     /* cos axis (+Y = 0) */
    double y = (double)(sx - tx);     /* sin axis (-X = 1024) */
    double ax = x < 0.0 ? -x : x;
    double ay = y < 0.0 ? -y : y;
    if (ax < 1e-6 && ay < 1e-6) return 0;

    double r = (ax >= ay) ? (ay / ax) : (ax / ay);
    double oct = 512.0 * r * (1.2732395 - 0.2732395 * r);
    double ang = (ax >= ay) ? oct : (1024.0 - oct);
    if (x < 0.0) ang = 2048.0 - ang;
    if (y < 0.0) ang = 4096.0 - ang;
    return (int16_t)(((int)(ang + 0.5)) & 4095);
}

void bots_award_player_kill(int points, int inc_kill_count) {
    uint8_t *sc = *(uint8_t **)VA_SCORE_PTR;
    if (!sc) return;
    eng_award_score(points);
    if (inc_kill_count) {
        eng_lock(1);
        (*(int32_t *)(sc + 0x94))++;
        eng_unlock(1);
        uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
        if (pctx) {
            (*(int32_t *)(pctx + 0xCCC))++;
        }
    }
}

void bots_award_player_bonus_xp(int bonus_xp) {
    uint8_t *sc = *(uint8_t **)VA_SCORE_PTR;
    if (!sc || bonus_xp <= 0) return;
    eng_lock(1);
    (*(int32_t *)(sc + 0x7C)) += bonus_xp;
    eng_unlock(1);
}

static int g_match_won_naturally = 0;

void bots_reset_natural_win(void) {
    g_match_won_naturally = 0;
}

int bots_was_natural_win(void) {
    return g_match_won_naturally;
}

void bots_trigger_match_end(void) {
    g_match_won_naturally = 1;
    *(int32_t *)VA_END_MATCH_FLAG = 1;
}

int bots_get_local_player_kills(void) {
    uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
    return pctx ? *(int32_t *)(pctx + 0xCCC) : 0;
}

int bots_get_local_player_score(void) {
    uint8_t *sc = *(uint8_t **)VA_SCORE_PTR;
    return sc ? *(int32_t *)(sc + 0x84) : 0;
}
