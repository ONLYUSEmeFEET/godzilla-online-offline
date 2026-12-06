#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <stdint.h>
#include "offline_bots.h"

/* ============================================================================
 * Phase 4A: Native Dynamic XInput Gamepad Support (ZERO static xinput imports)
 *   - Dynamically loads xinput1_4.dll (fallback xinput9_1_0.dll) in bots_init()
 *   - 1000ms disconnect probe backoff -> zero HID stutter for keyboard players
 *   - Scales Left/Right stick axes by 10 kHz engine dt (0x0076C7D4)
 *   - Clears mouse-look override (action_ctx+0x60 = -1, 0x004978AC = -1) when
 *     Right Stick X is active
 *   - Auto-swaps .data HUD prompts on live controller input
 * ============================================================================ */

typedef struct {
    WORD  wButtons;
    BYTE  bLeftTrigger;
    BYTE  bRightTrigger;
    SHORT sThumbLX;
    SHORT sThumbLY;
    SHORT sThumbRX;
    SHORT sThumbRY;
} MY_XINPUT_GAMEPAD;

typedef struct {
    DWORD             dwPacketNumber;
    MY_XINPUT_GAMEPAD Gamepad;
} MY_XINPUT_STATE;

typedef DWORD (WINAPI *fn_xinput_get_state_t)(DWORD dwUserIndex, MY_XINPUT_STATE *pState);

static fn_xinput_get_state_t p_XInputGetState = NULL;
static uint32_t              g_next_probe_ms  = 0;
static WORD                  g_prev_buttons   = 0;
static int                   g_gp_weap_slot   = 1;
static int                   g_gp_last_role   = -1;

#define XBTN_DPAD_UP    0x0001
#define XBTN_DPAD_DOWN  0x0002
#define XBTN_DPAD_LEFT  0x0004
#define XBTN_DPAD_RIGHT 0x0008
#define XBTN_START      0x0010
#define XBTN_BACK       0x0020
#define XBTN_LS         0x0040
#define XBTN_RS         0x0080
#define XBTN_LB         0x0100
#define XBTN_RB         0x0200
#define XBTN_A          0x1000
#define XBTN_B          0x2000
#define XBTN_X          0x4000
#define XBTN_Y          0x8000

void gamepad_init(void) {
    /* Called strictly from bots_init() (never DllMain) */
    HMODULE h = LoadLibraryA("xinput1_4.dll");
    if (!h) h = LoadLibraryA("xinput9_1_0.dll");
    if (!h) h = LoadLibraryA("xinput1_3.dll");
    if (h) {
        p_XInputGetState = (fn_xinput_get_state_t)(void *)GetProcAddress(h, "XInputGetState");
    }
    g_next_probe_ms = 0;
    g_prev_buttons  = 0;
    if (p_XInputGetState) {
        bots_log("XInput Gamepad ready (dynamic xinput loaded, enabled=%d).", g_cfg.gamepad.enabled);
    }
}

void gamepad_shutdown(void) {
    /* Never call FreeLibrary inside DllMain; simply disarm the function pointer */
    p_XInputGetState = NULL;
}

static int gp_btn_down(const MY_XINPUT_GAMEPAD *gp, int id) {
    switch (id) {
        case GP_A:          return (gp->wButtons & XBTN_A) != 0;
        case GP_B:          return (gp->wButtons & XBTN_B) != 0;
        case GP_X:          return (gp->wButtons & XBTN_X) != 0;
        case GP_Y:          return (gp->wButtons & XBTN_Y) != 0;
        case GP_LB:         return (gp->wButtons & XBTN_LB) != 0;
        case GP_RB:         return (gp->wButtons & XBTN_RB) != 0;
        case GP_LT:         return gp->bLeftTrigger > 48;
        case GP_RT:         return gp->bRightTrigger > 48;
        case GP_START:      return (gp->wButtons & XBTN_START) != 0;
        case GP_BACK:       return (gp->wButtons & XBTN_BACK) != 0;
        case GP_LS:         return (gp->wButtons & XBTN_LS) != 0;
        case GP_RS:         return (gp->wButtons & XBTN_RS) != 0;
        case GP_DPAD_UP:    return (gp->wButtons & XBTN_DPAD_UP) != 0;
        case GP_DPAD_DOWN:  return (gp->wButtons & XBTN_DPAD_DOWN) != 0;
        case GP_DPAD_LEFT:  return (gp->wButtons & XBTN_DPAD_LEFT) != 0;
        case GP_DPAD_RIGHT: return (gp->wButtons & XBTN_DPAD_RIGHT) != 0;
        default:            return 0;
    }
}

static WORD gp_pack_mask(const MY_XINPUT_GAMEPAD *gp) {
    WORD m = gp->wButtons;
    if (gp->bLeftTrigger > 48)  m |= 0x0400;
    if (gp->bRightTrigger > 48) m |= 0x0800;
    return m;
}

static int gp_btn_rising(const MY_XINPUT_GAMEPAD *gp, WORD prev_mask, int id) {
    if (!gp_btn_down(gp, id)) return 0;
    MY_XINPUT_GAMEPAD prev_gp;
    prev_gp.wButtons      = prev_mask & (WORD)~0x0C00;
    prev_gp.bLeftTrigger  = (prev_mask & 0x0400) ? 255 : 0;
    prev_gp.bRightTrigger = (prev_mask & 0x0800) ? 255 : 0;
    return !gp_btn_down(&prev_gp, id);
}

static void apply_radial_deadzone(int raw_x, int raw_y, int dz, float *out_x, float *out_y, float *out_mag) {
    float fx = (float)raw_x;
    float fy = (float)raw_y;
    float mag = sqrtf(fx * fx + fy * fy);
    if (dz < 0) dz = 0;
    if (dz > 30000) dz = 30000;
    if (mag <= (float)dz || mag < 1.0f) {
        *out_x = 0.0f;
        *out_y = 0.0f;
        *out_mag = 0.0f;
        return;
    }
    float norm = (mag - (float)dz) / (32767.0f - (float)dz);
    if (norm > 1.0f) norm = 1.0f;
    *out_x = (fx / mag) * norm;
    *out_y = (fy / mag) * norm;
    *out_mag = norm;
}

static void gp_cycle_weapon(uint8_t *action_ctx, int dir) {
    uint8_t *ch = *(uint8_t **)VA_CHAR_PTR;
    if (!ch) return;
    int role = *(int32_t *)(ch + 0x7C);
    if (role != g_gp_last_role) {
        g_gp_last_role = role;
        g_gp_weap_slot = 1;
    }
    int picked = g_gp_weap_slot;
    for (int tries = 0; tries < 10; tries++) {
        g_gp_weap_slot += dir;
        if (g_gp_weap_slot > 10) g_gp_weap_slot = 1;
        if (g_gp_weap_slot < 1)  g_gp_weap_slot = 10;
        if (*(int32_t *)(ch + 0xD0 + (g_gp_weap_slot - 1) * 4) != 0) {
            picked = g_gp_weap_slot;
            break;
        }
    }
    g_gp_weap_slot = picked;
    *(int32_t *)(action_ctx + 0x30) = picked;
}

void gamepad_poll(uint8_t *action_ctx, uint32_t now_ms) {
    if (!g_cfg.gamepad.enabled || !p_XInputGetState || !action_ctx) return;
    if (g_next_probe_ms != 0 && (int32_t)(now_ms - g_next_probe_ms) < 0) return;

    MY_XINPUT_STATE st;
    if (p_XInputGetState(0, &st) != 0 /* ERROR_SUCCESS */) {
        g_next_probe_ms = now_ms + 1000u; /* 1s disconnect probe backoff */
        g_prev_buttons = 0;
        return;
    }
    g_next_probe_ms = 0;

    const MY_XINPUT_GAMEPAD *gp = &st.Gamepad;
    float lx = 0.0f, ly = 0.0f, lmag = 0.0f;
    float rx = 0.0f, ry = 0.0f, rmag = 0.0f;
    apply_radial_deadzone(gp->sThumbLX, gp->sThumbLY, g_cfg.gamepad.deadzone_left,  &lx, &ly, &lmag);
    apply_radial_deadzone(gp->sThumbRX, gp->sThumbRY, g_cfg.gamepad.deadzone_right, &rx, &ry, &rmag);

    WORD cur_mask = gp_pack_mask(gp);
    int any_active = (lmag > 0.0f || rmag > 0.0f || cur_mask != 0);
    if (any_active) {
        hooks_set_hud_prompts(1);
    }

    /* Engine frame dt in 10 kHz deci-ms (~167 at 60 FPS), clamped safely against Alt-Tab spikes */
    int32_t dt = *(int32_t *)0x0076C7D4;
    if (dt < 10) dt = 167;
    if (dt > 2000) dt = 2000;

    /* Left Stick: Forward (+0x00) / Back (+0x04) / Strafe (+0x20 R, +0x24 L) / Fast (+0x14) */
    if (ly > 0.08f) {
        int32_t v = (int32_t)(ly * (float)dt);
        if (v > *(int32_t *)(action_ctx + 0x00)) *(int32_t *)(action_ctx + 0x00) = v;
    } else if (ly < -0.08f) {
        int32_t v = (int32_t)(-ly * (float)dt);
        if (v > *(int32_t *)(action_ctx + 0x04)) *(int32_t *)(action_ctx + 0x04) = v;
    }
    if (lx > 0.25f) {
        int32_t v = (int32_t)(lx * (float)dt);
        if (v > *(int32_t *)(action_ctx + 0x20)) *(int32_t *)(action_ctx + 0x20) = v;
    } else if (lx < -0.25f) {
        int32_t v = (int32_t)(-lx * (float)dt);
        if (v > *(int32_t *)(action_ctx + 0x24)) *(int32_t *)(action_ctx + 0x24) = v;
    }
    if (lmag > 0.85f) {
        *(int32_t *)(action_ctx + 0x14) = 1;
    }

    /* Right Stick: Analog Turn (+0x08 L, +0x0C R) & Pitch (+0x38 Up, +0x3C Down) */
    float sens = (float)g_cfg.gamepad.look_sensitivity / 100.0f;
    if (sens < 0.2f) sens = 0.2f;
    if (sens > 3.0f) sens = 3.0f;

    if (rx < -0.06f || rx > 0.06f) {
        /* Clear mouse-look absolute yaw override so FUN_00445aa0 honors Right Stick turning */
        *(int32_t *)(action_ctx + 0x60) = -1;
        *(int32_t *)0x004978AC = -1;
        int32_t tv = (int32_t)(fabsf(rx) * (float)dt * sens);
        if (tv < 1) tv = 1;
        if (rx < 0.0f) {
            if (tv > *(int32_t *)(action_ctx + 0x08)) *(int32_t *)(action_ctx + 0x08) = tv;
        } else {
            if (tv > *(int32_t *)(action_ctx + 0x0C)) *(int32_t *)(action_ctx + 0x0C) = tv;
        }
    }

    float py = g_cfg.gamepad.invert_y ? -ry : ry;
    if (py > 0.30f) {
        int32_t pv = (int32_t)(py * (float)dt * sens);
        if (pv < 167) pv = 167; /* Ensure (pv * 30) / 5000 >= 1 */
        if (pv > *(int32_t *)(action_ctx + 0x38)) *(int32_t *)(action_ctx + 0x38) = pv;
    } else if (py < -0.30f) {
        int32_t pv = (int32_t)(-py * (float)dt * sens);
        if (pv < 167) pv = 167;
        if (pv > *(int32_t *)(action_ctx + 0x3C)) *(int32_t *)(action_ctx + 0x3C) = pv;
    }

    /* Held digital buttons (merge-1 only so keyboard is never overwritten) */
    if (gp_btn_down(gp, g_cfg.gamepad.btn_fire))     *(int32_t *)(action_ctx + 0x2C) = 1;
    if (gp_btn_down(gp, g_cfg.gamepad.btn_alt_fire)) *(int32_t *)(action_ctx + 0x28) = 1; /* Crawl / Crouch */
    if (gp_btn_down(gp, g_cfg.gamepad.btn_jump))   *(int32_t *)(action_ctx + 0x10) = 1;
    if (gp_btn_down(gp, g_cfg.gamepad.btn_action)) *(int32_t *)(action_ctx + 0x34) = 1;
    if (gp_btn_down(gp, g_cfg.gamepad.btn_egg))    *(int32_t *)(action_ctx + 0xA8) = 1;
    if (gp_btn_down(gp, g_cfg.gamepad.btn_medkit)) *(int32_t *)(action_ctx + 0x118) = 1;

    /* Rising-edge toggles & roster scroll (delegating to native engine handlers) */
    if (gp_btn_rising(gp, g_prev_buttons, g_cfg.gamepad.btn_weapon_next)) gp_cycle_weapon(action_ctx, +1);
    if (gp_btn_rising(gp, g_prev_buttons, g_cfg.gamepad.btn_weapon_prev)) gp_cycle_weapon(action_ctx, -1);
    if (gp_btn_rising(gp, g_prev_buttons, g_cfg.gamepad.btn_scroll_up))   *(int32_t *)(action_ctx + 0xC8) = 1;
    if (gp_btn_rising(gp, g_prev_buttons, g_cfg.gamepad.btn_scroll_down)) *(int32_t *)(action_ctx + 0xCC) = 1;
    if (gp_btn_rising(gp, g_prev_buttons, g_cfg.gamepad.btn_menu)) {
        /* Safe native viewport/roster border toggle via +0xB4 (shrink) / +0xB0 (enlarge) */
        if (*(int32_t *)0x0076CA00 == 0) *(int32_t *)(action_ctx + 0xB4) = 1;
        else *(int32_t *)(action_ctx + 0xB0) = 1;
    }

    g_prev_buttons = cur_mask;
}
