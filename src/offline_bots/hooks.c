#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "offline_bots.h"
#include "node_campaign.h"
#include "gz_node_adapter.h"

static uint32_t      g_actor_log_ms        = 0;
static uint32_t      g_f8_debounce_ms      = 0;
static int           g_cur_scan_shooter    = 0;
__attribute__((used)) volatile int g_inspector_requested = 0;
__attribute__((used)) volatile int32_t g_hotkey_inspector_sc = 0x0135;
__attribute__((used)) volatile int32_t g_hotkey_esc_sc       = 0x4A;
static int           g_inited              = 0;

static void bots_sync_local_squad_tag(void) {
    if (!g_cfg.has_squad_override) return;
    char desired[8];
    memcpy(desired, g_cfg.squad_tag, 8);
    desired[7] = '\0';
    uint8_t *ch = *(uint8_t **)VA_CHAR_PTR;
    if (ch) {
        if (memcmp(ch + 0x48, desired, 8) != 0) {
            engine_lock_state(2);
            memcpy(ch + 0x48, desired, 8);
            engine_unlock_state(2);
        }
    }
    uint8_t *slot0 = (uint8_t *)VA_LIVE_ROSTER;
    if (slot0) {
        memcpy(slot0 + PE_OFF_SQUAD, desired, 8);
    }
}

/* Hook #24 @ VA 0x00432915 (raw 0x031D15, E8 A6 2E 00 00):
 * Restore 1998 online-retail mongen item pool expansion:
 *   206 (unhandled roll from 200) -> 201..205 (Soldier pickups)
 *   220 -> 221..224 (Grow Fish)
 *   230 -> 231..233 (Scientist pickups: Battery / Pepper / Foam)
 * Eliminates all 172 invisible 32x20 solid ghost actors across GRID00..GRID05. */
static int __fastcall hook_mongen_init_item(int actor_idx, int object_id) {
    if (bots_is_offline_mode()) {
        if (object_id == 206) {
            object_id = 201 + (rand() % 5);
        } else if (object_id == 220) {
            object_id = 221 + (rand() % 4);
        } else if (object_id == 230) {
            object_id = 231 + (rand() % 3);
        }
    }
    return engine_init_item(actor_idx, object_id);
}

static int patch_verified_imm8(uintptr_t site, uint8_t expected_imm, uint8_t new_imm, const char *name) {
    if (*(const uint8_t *)site != 0x6A || *(const uint8_t *)(site + 1) != expected_imm) {
        bots_log("KEYBIND SKIPPED @ 0x%08X (%s): expected 6A %02X", (unsigned)site, name, expected_imm);
        return 0;
    }
    DWORD old_prot = 0;
    if (!VirtualProtect((void *)site, 2, PAGE_EXECUTE_READWRITE, &old_prot)) return 0;
    *(uint8_t *)(site + 1) = new_imm;
    FlushInstructionCache(GetCurrentProcess(), (void *)site, 2);
    VirtualProtect((void *)site, 2, old_prot, &old_prot);
    return 1;
}

static char g_kb_prompt_pgup[12];
static char g_kb_prompt_pgdn[12];
static char g_kb_prompt_chat1[36];
static char g_kb_prompt_chat2[52];
static int  g_kb_prompts_saved   = 0;
static int  g_hud_prompts_gamepad = 0;

void hooks_set_hud_prompts(int use_gamepad) {
    if (!g_kb_prompts_saved) return;
    int want = use_gamepad ? 1 : 0;
    if (want == g_hud_prompts_gamepad) return;
    g_hud_prompts_gamepad = want;
    if (want) {
        snprintf((char *)0x0049C700, 12, "*D-Up More*");
        ((char *)0x0049C700)[11] = '\0';
        snprintf((char *)0x0049C6F4, 12, "*D-Dn More*");
        ((char *)0x0049C6F4)[11] = '\0';
        snprintf((char *)0x0049BD84, 36, "Gamepad active (Start: Roster)");
        ((char *)0x0049BD84)[35] = '\0';
        snprintf((char *)0x0049E4FC, 52, "Gamepad: RT Fire, A Jump, X Open, RB/LB Weap.");
        ((char *)0x0049E4FC)[51] = '\0';
    } else {
        memcpy((void *)0x0049C700, g_kb_prompt_pgup, 12);
        memcpy((void *)0x0049C6F4, g_kb_prompt_pgdn, 12);
        memcpy((void *)0x0049BD84, g_kb_prompt_chat1, 36);
        memcpy((void *)0x0049E4FC, g_kb_prompt_chat2, 52);
    }
}

static void bots_apply_keybinds_once(void) {
    g_hotkey_inspector_sc = (g_cfg.keys.hotkey_inspector > 0) ? g_cfg.keys.hotkey_inspector : 0x0135;
    g_hotkey_esc_sc       = (g_cfg.keys.hotkey_esc >= 0x01 && g_cfg.keys.hotkey_esc <= 0x7F) ? g_cfg.keys.hotkey_esc : 0x4A;

    int sc_end  = (g_cfg.keys.scroll_end  >= 0x01 && g_cfg.keys.scroll_end  <= 0x7F) ? g_cfg.keys.scroll_end  : 0;
    int sc_home = (g_cfg.keys.scroll_home >= 0x01 && g_cfg.keys.scroll_home <= 0x7F) ? g_cfg.keys.scroll_home : 0;
    int sc_pgup = (g_cfg.keys.scroll_pgup >= 0x01 && g_cfg.keys.scroll_pgup <= 0x7F) ? g_cfg.keys.scroll_pgup : 0;
    int sc_pgdn = (g_cfg.keys.scroll_pgdn >= 0x01 && g_cfg.keys.scroll_pgdn <= 0x7F) ? g_cfg.keys.scroll_pgdn : 0;
    int sc_chat = (g_cfg.keys.chat        >= 0x01 && g_cfg.keys.chat        <= 0x7F) ? g_cfg.keys.chat        : 0;

    int any = 0;
    if (sc_end  && sc_end  != 0x4F) any += patch_verified_imm8(0x0041324D, 0x4F, (uint8_t)sc_end,  "scroll_end");
    if (sc_home && sc_home != 0x47) any += patch_verified_imm8(0x0041325F, 0x47, (uint8_t)sc_home, "scroll_home");
    if (sc_pgup && sc_pgup != 0x49) any += patch_verified_imm8(0x00413271, 0x49, (uint8_t)sc_pgup, "scroll_pgup");
    if (sc_pgdn && sc_pgdn != 0x51) any += patch_verified_imm8(0x00413283, 0x51, (uint8_t)sc_pgdn, "scroll_pgdn");
    if (sc_chat && sc_chat != 0x28) any += patch_verified_imm8(0x00413295, 0x28, (uint8_t)sc_chat, "chat");

    if (any > 0) {
        const char *l_pgup = config_scancode_label(sc_pgup ? sc_pgup : 0x49);
        const char *l_pgdn = config_scancode_label(sc_pgdn ? sc_pgdn : 0x51);
        const char *l_home = config_scancode_label(sc_home ? sc_home : 0x47);
        const char *l_end  = config_scancode_label(sc_end  ? sc_end  : 0x4F);
        const char *l_chat = config_scancode_label(sc_chat ? sc_chat : 0x28);

        if (sc_pgup && sc_pgup != 0x49) {
            snprintf((char *)0x0049C700, 12, "*%s More*", l_pgup);
            ((char *)0x0049C700)[11] = '\0';
        }
        if (sc_pgdn && sc_pgdn != 0x51) {
            snprintf((char *)0x0049C6F4, 12, "*%s More*", l_pgdn);
            ((char *)0x0049C6F4)[11] = '\0';
        }
        if (sc_chat && sc_chat != 0x28) {
            snprintf((char *)0x0049BD84, 36, "Press the %s key to chat.", l_chat);
            ((char *)0x0049BD84)[35] = '\0';
        }
        if ((sc_chat && sc_chat != 0x28) || (sc_home && sc_home != 0x47) || (sc_end && sc_end != 0x4F)) {
            snprintf((char *)0x0049E4FC, 52, "Press %s to chat, %s/%s to scroll.", l_chat, l_home, l_end);
            ((char *)0x0049E4FC)[51] = '\0';
        }
        bots_log("Keybinds applied (%d overrides): end=%s home=%s pgup=%s pgdn=%s chat=%s",
                 any, l_end, l_home, l_pgup, l_pgdn, l_chat);
    }
    /* Snapshot exact keyboard HUD prompts (custom or retail) for seamless gamepad <-> keyboard swap */
    memcpy(g_kb_prompt_pgup,  (const void *)0x0049C700, 12);
    memcpy(g_kb_prompt_pgdn,  (const void *)0x0049C6F4, 12);
    memcpy(g_kb_prompt_chat1, (const void *)0x0049BD84, 36);
    memcpy(g_kb_prompt_chat2, (const void *)0x0049E4FC, 52);
    g_kb_prompts_saved = 1;
}
static LARGE_INTEGER g_qpc_freq            = { {0, 0} };
static LONGLONG      g_last_frame_qpc      = 0;
static int           g_timer_period_active = 0;

typedef UINT (WINAPI *fn_time_period_t)(UINT uPeriod);
static fn_time_period_t p_timeBeginPeriod = NULL;
static fn_time_period_t p_timeEndPeriod   = NULL;

typedef HWND  (WINAPI *fn_get_fg_wnd_t)(void);
typedef DWORD (WINAPI *fn_get_wnd_pid_t)(HWND hWnd, LPDWORD lpdwProcessId);
typedef BOOL  (WINAPI *fn_set_wnd_text_t)(HWND hWnd, LPCSTR lpString);
static fn_get_fg_wnd_t   p_GetForegroundWindow      = NULL;
static fn_get_wnd_pid_t  p_GetWindowThreadProcessId = NULL;
static fn_set_wnd_text_t p_SetWindowTextA           = NULL;

static int      g_picker_inited    = 0;
static int      g_picker_mode      = 0;
static int      g_picker_bot_count = 9;
static uint32_t g_picker_debounce_ms = 0;
__attribute__((used)) volatile int32_t g_hotkey_mode_sc = 0x3F;
__attribute__((used)) volatile int32_t g_hotkey_diff_sc = 0x40;
__attribute__((used)) volatile int32_t g_hotkey_bots_sc = 0x41;

static void picker_sync_from_cfg(void) {
    g_picker_mode      = (int)g_cfg.mode;
    g_picker_bot_count = g_cfg.bot_count;
    g_hotkey_mode_sc   = (g_cfg.keys.hotkey_mode > 0) ? g_cfg.keys.hotkey_mode : 0x3F;
    g_hotkey_diff_sc   = (g_cfg.keys.hotkey_difficulty > 0) ? g_cfg.keys.hotkey_difficulty : 0x40;
    g_hotkey_bots_sc   = (g_cfg.keys.hotkey_bot_count > 0) ? g_cfg.keys.hotkey_bot_count : 0x41;
    g_picker_inited    = 1;
}

static void picker_update_window_title(const char *mode_name, const char *diff_name, int bot_cnt) {
    if (!p_GetForegroundWindow || !p_GetWindowThreadProcessId || !p_SetWindowTextA) return;
    HWND fg = p_GetForegroundWindow();
    if (!fg) return;
    DWORD pid = 0;
    p_GetWindowThreadProcessId(fg, &pid);
    if (pid != GetCurrentProcessId()) return;
    char title[128];
    snprintf(title, sizeof(title), "Godzilla Online v0.71 Offline [Mode: %s | Diff: %s | Bots: %d]",
             mode_name, diff_name, bot_cnt);
    p_SetWindowTextA(fg, title);
}

__attribute__((used)) void __cdecl bots_trigger_picker_c(int which) {
    if (!g_picker_inited) return;
    uint32_t now_ms = bots_now_ms();
    if (g_picker_debounce_ms != 0 && (int32_t)(now_ms - g_picker_debounce_ms) < 0) return;
    g_picker_debounce_ms = now_ms + 300u;

    if (node_campaign_is_active()) {
        if (g_in_match) bots_hud_msg("Locked during Campaign Op.");
        return;
    }

    static const int k_modes[6] = { MODE_EFNY, MODE_TDM, MODE_FFA, MODE_EGGS, MODE_LMS, MODE_CLASSIC };
    static const char *k_mnames[6] = { "efny", "tdm", "ffa", "eggs", "lms", "classic" };
    static const char *k_dnames[4] = { "easy", "normal", "hard", "veteran" };

    int midx = 0;
    for (int i = 0; i < 6; i++) { if (k_modes[i] == g_picker_mode) { midx = i; break; } }

    if (which == 1) {
        midx = (midx + 1) % 6;
        g_picker_mode = k_modes[midx];
        config_save_setting("mode", k_mnames[midx]);
        bots_log("Mode Picker: next match mode -> %s (saved to BOTS.DAT)", k_mnames[midx]);
        if (g_in_match) {
            char msg[96];
            snprintf(msg, sizeof(msg), "Next Match Mode: %s (saved to BOTS.DAT)", k_mnames[midx]);
            bots_hud_msg(msg);
        }
    } else if (which == 2) {
        int d = ((int)g_cfg.difficulty + 1) % 4;
        g_cfg.difficulty = (BotDifficulty)d;
        config_save_setting("difficulty", k_dnames[d]);
        bots_log("Mode Picker: difficulty -> %s (saved to BOTS.DAT)", k_dnames[d]);
        if (g_in_match) {
            char msg[96];
            snprintf(msg, sizeof(msg), "Bot Difficulty: %s (saved to BOTS.DAT)", k_dnames[d]);
            bots_hud_msg(msg);
        }
    } else if (which == 3) {
        static const int k_counts[5] = { 6, 9, 12, 18, 24 };
        int ci = 0;
        for (int i = 0; i < 5; i++) { if (k_counts[i] >= g_picker_bot_count) { ci = (i + 1) % 5; break; } }
        g_picker_bot_count = k_counts[ci];
        char nbuf[16];
        snprintf(nbuf, sizeof(nbuf), "%d", g_picker_bot_count);
        config_save_setting("bot_count", nbuf);
        bots_log("Mode Picker: next match bot_count -> %d (saved to BOTS.DAT)", g_picker_bot_count);
        if (g_in_match) {
            char msg[96];
            snprintf(msg, sizeof(msg), "Next Match Bots: %d (saved to BOTS.DAT)", g_picker_bot_count);
            bots_hud_msg(msg);
        }
    }
    int didx = ((int)g_cfg.difficulty >= 0 && (int)g_cfg.difficulty < 4) ? (int)g_cfg.difficulty : 1;
    picker_update_window_title(k_mnames[midx], k_dnames[didx], g_picker_bot_count);
}

__attribute__((used)) void __cdecl bots_menu_key_check_c(int sc_and_flags) {
    /* Restore keyboard HUD prompts on any key-down (both in-match and in menus) */
    if (g_hud_prompts_gamepad && !(sc_and_flags & 0x8000)) {
        hooks_set_hud_prompts(0);
    }
    if (g_in_match) return; /* In-match picker handled cleanly by bots_poll_hotkeys_c (respects chat input) */
    if (*(int32_t *)0x0062FA00 != 0) return; /* Do not steal printable keys while typing in Lobby chat */
    if (sc_and_flags & 0xC000) return; /* Ignore key-up / repeat */
    int sc = sc_and_flags & 0x01FF;
    if (sc == g_hotkey_mode_sc) bots_trigger_picker_c(1);
    else if (sc == g_hotkey_diff_sc) bots_trigger_picker_c(2);
    else if (sc == g_hotkey_bots_sc) bots_trigger_picker_c(3);
}

static void pacer_begin_match(void) {
    g_last_frame_qpc = 0;
    if (!g_timer_period_active && p_timeBeginPeriod) {
        if (p_timeBeginPeriod(1) == 0) {
            g_timer_period_active = 1;
        }
    }
}

static void pacer_end_match(void) {
    g_last_frame_qpc = 0;
    if (g_timer_period_active && p_timeEndPeriod) {
        p_timeEndPeriod(1);
        g_timer_period_active = 0;
    }
}

static void pacer_wait_frame(void) {
    if (g_cfg.max_fps <= 0 || g_qpc_freq.QuadPart <= 0) return;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (g_last_frame_qpc == 0) {
        g_last_frame_qpc = now.QuadPart;
        return;
    }
    LONGLONG target = g_qpc_freq.QuadPart / (LONGLONG)g_cfg.max_fps;
    LONGLONG margin = (g_qpc_freq.QuadPart * 2) / 1000; /* 2 ms spin threshold */
    LONGLONG elapsed = now.QuadPart - g_last_frame_qpc;
    if (elapsed < target) {
        while (elapsed < target) {
            LONGLONG rem = target - elapsed;
            if (rem > margin) {
                Sleep(1);
            } else {
                __asm__ __volatile__("pause" ::: "memory");
            }
            QueryPerformanceCounter(&now);
            elapsed = now.QuadPart - g_last_frame_qpc;
        }
        g_last_frame_qpc += target;
        /* Prevent burst catch-up after long stalls (e.g. Alt-Tab) */
        if (now.QuadPart - g_last_frame_qpc > target * 2) {
            g_last_frame_qpc = now.QuadPart;
        }
    } else {
        g_last_frame_qpc = now.QuadPart;
    }
}

/* Hook @ VA 0x00413920 (raw 0x012D20): Rebase 10 kHz engine clock from process boot tick */
static uint32_t __cdecl hook_eng_get_time(void) {
    uint32_t t = ((uint32_t)GetTickCount() - engine_get_boot_tick()) * 10u;
    *(uint32_t *)0x004D5628 = t;
    return t;
}

/* Hook @ VA 0x0047EB90 (raw 0x07DF90): Safe GWS widget unregister (fixes self-destroy UAF + tooltip timer 0xC9) */
static int __fastcall hook_gws_unregister_widget(void *widget) {
    typedef int  (__fastcall *fn_find_slot_t)(void *w);
    typedef void (__fastcall *fn_report_err_t)(const char *msg);
    typedef BOOL (WINAPI     *fn_kill_timer_t)(HWND hwnd, UINT_PTR id);
    typedef void (__cdecl    *fn_rel_tt_t)(void);

    if (!widget) return 0;
    int slot = ((fn_find_slot_t)0x0047EAF0)(widget);
    if (slot < 0 || slot >= 50) {
        ((fn_report_err_t)0x0047FFC0)((const char *)0x004B8980);
        return 0;
    }
    if (*(void **)0x004B892C == widget) {
        *(void **)0x004B892C = NULL;
    }
    if (*(int32_t *)((uint8_t *)widget + 0x1C) != 0) {
        *(int32_t *)0x004B891C = 0;
    }
    if (*(int32_t *)0x004B8924 == slot) {
        *(int32_t *)0x004B8924 = -1;
    }
    if (*(int32_t *)0x00A06218 == slot) {
        if (*(int32_t *)0x00A061F4 != 0) {
            fn_kill_timer_t pKill = *(fn_kill_timer_t *)0x00492178;
            if (pKill) pKill(*(HWND *)0x00A061F0, 0xC9);
            *(int32_t *)0x00A061F4 = 0;
        }
        if (*(int32_t *)0x004B8930 != 0) {
            ((fn_rel_tt_t)0x00481290)();
            *(int32_t *)0x004B8930 = 0;
        }
        *(int32_t *)0x004B8934 = 0;
        *(int32_t *)0x00A06218 = -1;
    }
    memset((uint8_t *)0x00A06348 + slot * 0x20, 0, 0x20);
    return 1;
}

/* ============================================================================
 * C Hook Handlers
 * ============================================================================ */
static void __fastcall hook_monster_ai_tick(void *ctx, int actor_idx) {
    if (bots_is_offline_mode() && g_in_match && g_cfg.mode != MODE_CLASSIC &&
        actor_idx > 0 && actor_idx < MAX_ACTORS && bots_find_by_actor(actor_idx) >= 0) {
        return;
    }
    engine_monster_ai(ctx, actor_idx);
}

static int __cdecl hook_local_escape(void) {
    int r = engine_escape_godzilla();
    if (bots_is_offline_mode() && g_in_match && g_cfg.mode == MODE_EFNY) {
        efny_on_local_escape();
    }
    return r;
}

static int32_t g_trig_dt_acc = 0;

static void __fastcall hook_match_start_call(void *this_ptr, int edx_unused, int arg) {
    engine_match_start(this_ptr, edx_unused, arg);
    if (!bots_is_offline_mode()) return;
    bots_despawn_all();
    efny_despawn_fish(0);
    eggs_despawn_all(0);
    *(int16_t *)((uint8_t *)VA_LIVE_ROSTER + PE_OFF_IS_DEAD) = 0;
    uint8_t *arena_rst = *(uint8_t **)VA_ARENA_STATE_PTR;
    if (arena_rst) {
        engine_arena_write_begin();
        *(uint8_t  *)(arena_rst + 0x03) = 0;
        *(uint32_t *)(arena_rst + 0x3C) = 0;
        *(uint32_t *)(arena_rst + 0x40) = 0;
        *(uint16_t *)(arena_rst + 0x48) = 0;
        *(uint16_t *)(arena_rst + 0x4A) = 0;
        *(uint16_t *)(arena_rst + 0x4C) = 0;
        *(uint32_t *)(arena_rst + 0x88) = 0; /* Clear prior match Summary winner */
        engine_arena_write_end();
    }
    bots_load_config();
    lobby_apply_pending_overrides();
    bots_reset_natural_win();
    picker_sync_from_cfg();
    g_hotkey_inspector_sc = (g_cfg.keys.hotkey_inspector > 0) ? g_cfg.keys.hotkey_inspector : 0x0135;
    g_hotkey_esc_sc       = (g_cfg.keys.hotkey_esc >= 0x01 && g_cfg.keys.hotkey_esc <= 0x7F) ? g_cfg.keys.hotkey_esc : 0x4A;
    if (!g_cfg.god_mode_hotkey) {
        *(int32_t *)0x0076CA30 = 0;
    }
    bots_sync_local_squad_tag();
    g_trig_dt_acc = 0;
    pacer_begin_match();
    telemetry_reset();
    combat_reset();
    combat_load_weapon_specs();
    nav_reset_los();
    brain_reset();
    perception_reset();
    chatter_reset();
    debug_reset();
    reporter_reset();
    g_actor_log_ms = 0;
    g_f8_debounce_ms = 0;
    g_in_match = 1;
    if (g_cfg.mode != MODE_CLASSIC) {
        nav_build_grid();
        debug_dump_nav_bmp();
    }
    if (g_mode && g_mode->on_match_start) {
        g_mode->on_match_start();
    }
    gz_node_on_match_start();
}

static uint32_t __cdecl hook_match_tick_call(void) {
    if (g_in_match && bots_is_offline_mode()) {
        pacer_wait_frame();
    }
    uint32_t eng_now = engine_get_time();
    uint32_t now_ms  = bots_now_ms();
    if (g_in_match && bots_is_offline_mode()) {
        nav_reset_frame_budget();
        if (g_cfg.mode != MODE_CLASSIC) {
            LARGE_INTEGER t0, t1;
            QueryPerformanceCounter(&t0);
            nav_tick_los();
            perception_tick(now_ms);
            combat_tick(now_ms);
            brain_tick(now_ms);
            debug_tick(now_ms);
            QueryPerformanceCounter(&t1);
            if (g_qpc_freq.QuadPart > 0 && t1.QuadPart >= t0.QuadPart) {
                uint64_t us = (uint64_t)(t1.QuadPart - t0.QuadPart) * 1000000ULL / (uint64_t)g_qpc_freq.QuadPart;
                telemetry_record_ai_tick_us((uint32_t)us);
            }
            telemetry_tick(now_ms);
        }
        if (g_mode && g_mode->on_tick) {
            g_mode->on_tick(now_ms);
        }

        bots_sync_local_squad_tag();
        reporter_tick(now_ms);

        if (g_actor_log_ms == 0) {
            g_actor_log_ms = now_ms + 60000;
        } else if ((int32_t)(now_ms - g_actor_log_ms) >= 0) {
            g_actor_log_ms = now_ms + 60000;
            bots_log("Heartbeat: total_actors=%d (t=%u ms)", *(int32_t *)0x00741AFC, now_ms);
        }

        if (g_inspector_requested) {
            g_inspector_requested = 0;
            if ((int32_t)(now_ms - g_f8_debounce_ms) >= 0) {
                g_f8_debounce_ms = now_ms + 500;
                debug_dump_inspector(now_ms);
                bots_dump_debug_state(now_ms);
                if (g_cfg.debug && g_cfg.mode != MODE_CLASSIC) {
                    debug_on_f8(now_ms);
                }
            }
        }
    }
    return eng_now;
}

static void __fastcall hook_match_end_call(void *ebp_ctx) {
    engine_win_bonus(ebp_ctx);
    if (g_in_match && bots_is_offline_mode()) {
        if (g_mode && g_mode->on_match_end) {
            g_mode->on_match_end();
        }
        gz_node_on_match_end();
        telemetry_flush("match_end");
        combat_reset();
        bots_despawn_all();
    }
    pacer_end_match();
    g_in_match = 0;
}

__attribute__((used)) int __cdecl bots_allow_mongen_c(void) {
    if (!bots_is_offline_mode()) return 1;
    if (g_mode && g_mode->allow_mongen_spawn) {
        return g_mode->allow_mongen_spawn();
    }
    return 1;
}

__attribute__((used)) void __cdecl bots_handle_actor_death_c(int victim_actor) {
    uint8_t *a = actor_ptr(victim_actor);
    if (!a) return;
    if (*(int16_t *)(a + ACT_OFF_TYPE) != 2) return;

    int mtype  = *(int16_t *)(a + ACT_OFF_MTYPE);
    int killer = *(int16_t *)(a + ACT_OFF_ATTACKER);

    if (!g_in_match || g_cfg.mode == MODE_CLASSIC) {
        if (mtype > 0 && mtype < 64) { /* defensive cap on VA_MONGEN_COUNTS */
            int32_t *cnts = (int32_t *)VA_MONGEN_COUNTS;
            if (cnts[mtype] > 0) cnts[mtype]--;
        }
        if (bots_is_offline_mode() && killer == -1) {
            if (mtype == 5) {
                /* Classic mode [monster05] News Reporter: retail -100 penalty, no kill credit */
                bots_award_player_kill(-100, 0);
                if (g_cfg.kill_feed) bots_hud_msg("PENALTY: You killed a Reporter! (-100 pts)");
            } else {
                bots_award_player_kill(50, 1);
                if (g_cfg.kill_limit > 0 && bots_get_local_player_kills() >= g_cfg.kill_limit) {
                    bots_trigger_match_end();
                }
            }
        }
        return;
    }

    if (bots_is_offline_mode() && g_mode && g_mode->on_actor_death) {
        bots_free_actor_nametag(victim_actor);
        int v_idx = bots_find_by_actor(victim_actor);
        if (v_idx >= 0) {
            telemetry_on_death(g_bots[v_idx].role);
            brain_on_bot_death(v_idx);
        }
        if (killer > 0) {
            int k_idx = bots_find_by_actor(killer);
            if (k_idx >= 0 && k_idx != v_idx) {
                telemetry_on_kill(g_bots[k_idx].role);
            }
        }
        reporter_on_kill(victim_actor, killer);
        g_mode->on_actor_death(victim_actor, killer);
        bots_clear_actor_lut(victim_actor);
    }
}

__attribute__((used)) void __cdecl bots_handle_player_death_c(int killer_id) {
    if (!g_in_match || !bots_is_offline_mode()) return;
    if (g_cfg.mode != MODE_CLASSIC && killer_id > 0) {
        int k_idx = bots_find_by_actor(killer_id);
        if (k_idx >= 0) {
            telemetry_on_kill(g_bots[k_idx].role);
        }
    }
    if (g_mode && g_mode->on_player_death) {
        g_mode->on_player_death(killer_id);
    }
}

__attribute__((used)) int __cdecl bots_resolve_player_actor_c(int player_id) {
    if (g_in_match && bots_is_offline_mode() &&
        player_id >= BOT_ID_BASE + 1 && player_id <= BOT_ID_BASE + g_num_bots) {
        int aidx = g_bots[player_id - BOT_ID_BASE - 1].actor_idx;
        if (aidx > 0 && aidx < MAX_ACTORS) return aidx;
    }
    return -1;
}

__attribute__((used)) int __cdecl bots_can_target_local_c(int shooter_actor, int local_team) {
    g_cur_scan_shooter = shooter_actor;
    uint8_t *s = actor_ptr(shooter_actor);
    if (!s) return 0;
    uint8_t *ch = *(uint8_t **)VA_CHAR_PTR;
    if (ch && *(int32_t *)(ch + 0x7C) == 2) return 0;
    int16_t s_team = *(int16_t *)(s + ACT_OFF_TEAM);
    if (s_team == 0 || s_team == local_team) return 0;
    if (g_in_match && g_cfg.mode != MODE_CLASSIC && !nav_bot_sees_local(shooter_actor)) return 0;
    return 1;
}

__attribute__((used)) int __cdecl bots_can_target_bot_c(int target_actor) {
    int shooter_actor = g_cur_scan_shooter;
    uint8_t *s = actor_ptr(shooter_actor);
    uint8_t *t = actor_ptr(target_actor);
    if (!s || !t || target_actor == shooter_actor) return 0;
    int16_t s_team = *(int16_t *)(s + ACT_OFF_TEAM);
    int16_t t_team = *(int16_t *)(t + ACT_OFF_TEAM);
    if (s_team == 0 || t_team == 0 || s_team == t_team) return 0;
    if (g_in_match && g_cfg.mode != MODE_CLASSIC && !nav_bot_sees_bot(shooter_actor, target_actor)) return 0;
    return 1;
}

__attribute__((used)) int __cdecl bots_map_dot_c(uint32_t actor_addr) {
    if (!g_in_match || !bots_is_offline_mode()) return 0;
    if (actor_addr < 0x007F5874u) return 0;
    uint32_t rel = actor_addr - 0x007F5874u;
    if (rel % ACTOR_STRIDE) return 0;
    int actor_idx = (int)(rel / ACTOR_STRIDE);
    uint8_t *a = actor_ptr(actor_idx);
    if (!a || bots_find_by_actor(actor_idx) < 0) return 0;
    return (*(int16_t *)(a + ACT_OFF_CUR_HITS) > 0) ? 1 : 0;
}

/* Relocated Hotkeys (formerly EXE Cave 3 @ 0x0041371D): Numpad 5, *, + */
__attribute__((used)) void __cdecl bots_poll_hotkeys_c(uint8_t *action_ctx) {
    static int s_weap_slot = 1;
    static int s_last_role = -1;
    if (!action_ctx) return;

    /* Weapon cycle hotkey (default Numpad 5 = 0x4C) */
    int k_weap = g_cfg.keys.hotkey_weapon > 0 ? g_cfg.keys.hotkey_weapon : 0x4C;
    if (k_weap <= 0xFF && engine_key_pressed(k_weap)) {
        uint8_t *ch = *(uint8_t **)VA_CHAR_PTR;
        if (ch) {
            int role = *(int32_t *)(ch + 0x7C);
            if (role != s_last_role) {
                s_last_role = role;
                s_weap_slot = 1;
            }
            int picked = 1;
            for (int tries = 0; tries < 10; tries++) {
                s_weap_slot++;
                if (s_weap_slot > 10) s_weap_slot = 1;
                if (*(int32_t *)(ch + 0xD0 + (s_weap_slot - 1) * 4) != 0) {
                    picked = s_weap_slot;
                    break;
                }
            }
            s_weap_slot = picked;
            *(int32_t *)(action_ctx + 0x30) = picked;
        }
    }

    /* God Mode hotkey (default Numpad * = 0x37; gated by BOTS.DAT god_mode_hotkey, locked in Campaign Ops) */
    int k_god = g_cfg.keys.hotkey_god > 0 ? g_cfg.keys.hotkey_god : 0x37;
    if (g_cfg.god_mode_hotkey && k_god <= 0xFF && engine_key_pressed(k_god)) {
        if (node_campaign_is_active()) {
            *(int32_t *)0x0076CA30 = 0;
            bots_hud_msg("God Mode locked during Campaign Op.");
        } else {
            int32_t *gm = (int32_t *)0x0076CA30;
            *gm ^= 1;
            bots_hud_msg(*gm ? "God Mode: ON" : "God Mode: OFF");
        }
    }

    /* End Match hotkey (default Numpad + = 0x4E) */
    int k_end = g_cfg.keys.hotkey_end_match > 0 ? g_cfg.keys.hotkey_end_match : 0x4E;
    if (k_end <= 0xFF && engine_key_pressed(k_end)) {
        *(int32_t *)VA_END_MATCH_FLAG = 1;
    }

    /* In-match Mode / Difficulty / Bot Count cycle hotkeys (respects chat input cleanly!) */
    if (g_hotkey_mode_sc > 0 && g_hotkey_mode_sc <= 0xFF && engine_key_pressed(g_hotkey_mode_sc)) {
        bots_trigger_picker_c(1);
    }
    if (g_hotkey_diff_sc > 0 && g_hotkey_diff_sc <= 0xFF && engine_key_pressed(g_hotkey_diff_sc)) {
        bots_trigger_picker_c(2);
    }
    if (g_hotkey_bots_sc > 0 && g_hotkey_bots_sc <= 0xFF && engine_key_pressed(g_hotkey_bots_sc)) {
        bots_trigger_picker_c(3);
    }

    /* Phase 4A: Native dynamic XInput Gamepad polling & action_ctx injection */
    gamepad_poll(action_ctx, bots_now_ms());
}

static void __fastcall hook_load_char_and_bg(void *ebp_ctx, int edx_slot) {
    engine_load_char(ebp_ctx, edx_slot);
    engine_load_play_bg();
}

static void regen_accum(int32_t *cur_ptr, int32_t max_val, int32_t dt_ms, int32_t div_sec, int64_t *rem) {
    int32_t cur = *cur_ptr;
    if (cur < max_val && dt_ms > 0 && div_sec > 0) {
        int64_t denom = (int64_t)div_sec * 1000;
        *rem += (int64_t)dt_ms * (int64_t)max_val;
        int64_t add = *rem / denom;
        *rem %= denom;
        cur += (int32_t)add;
        if (cur > max_val) cur = max_val;
        *cur_ptr = cur;
    } else if (cur >= max_val) {
        if (cur > max_val) *cur_ptr = max_val;
        *rem = 0;
    }
}

static void __fastcall hook_regen_stats(void *ebp_ctx, int dt_ms) {
    static int64_t s_rem_stamina = 0;
    static int64_t s_rem_breath  = 0;
    static int64_t s_rem_hp      = 0;
    static int32_t s_last_role   = -1;

    engine_lock_state(2);
    uint8_t *ch = *(uint8_t **)0x0076C794;
    if (ch) {
        int32_t role = *(int32_t *)(ch + 0x7C);
        if (role != s_last_role) {
            s_rem_stamina = 0;
            s_rem_breath  = 0;
            s_rem_hp      = 0;
            s_last_role   = role;
        }
        regen_accum((int32_t *)(ch + 0x5C), *(int32_t *)(ch + 0x60), dt_ms,
                    *(int32_t *)0x0049CE80, &s_rem_stamina);
        if (ebp_ctx && *(int32_t *)((uint8_t *)ebp_ctx + 0xDC) == 0) {
            if (role == 3) {
                regen_accum((int32_t *)(ch + 0x64), *(int32_t *)(ch + 0x68), dt_ms,
                            *(int32_t *)0x0049CE7C, &s_rem_breath);
            } else if (role == 2 || role == 1) {
                regen_accum((int32_t *)(ch + 0x54), *(int32_t *)(ch + 0x58), dt_ms,
                            *(int32_t *)0x0049CE78, &s_rem_hp);
            }
        }
    }
    engine_unlock_state(2);
}

/* Hook #25 @ VA 0x0044B592 (raw 0x04A992): Fixed-step 50ms (20 Hz) accumulator for trigger_tick (0x00459460).
 * Retail 0x00459460 computes (dt_10khz * max_rate) / 10000 in integer math. At 60+ FPS (dt <= 166),
 * doors with max_rate=60 (e.g. GRID01 EggStatica base doors trigger09..12) truncate to 0 units/frame
 * while reset_timer still ticks down by dt/10 (16 ms/frame), slamming doors shut before they open.
 * Stepping trigger_tick in exact 500-tick (50 ms) quanta yields (500 * 60) / 10000 = 3 exact units/step
 * (60.0 units/sec) and exact 50 ms reset_timer decrements at 30, 60, 120, or higher FPS. */
static void __cdecl hook_trigger_tick_high_fps(void) {
    typedef void (__cdecl *fn_trigger_tick_t)(void);
    static const fn_trigger_tick_t orig_trigger_tick = (fn_trigger_tick_t)0x00459460;

    int32_t orig_dt = *(int32_t *)0x0076C7D4;
    int32_t clamped = orig_dt;
    if (clamped < 0) clamped = 0;
    if (clamped > 2000) clamped = 2000; /* Cap single-frame stall at 200ms */

    g_trig_dt_acc += clamped;
    int steps = 0;
    while (g_trig_dt_acc >= 500 && steps < 4) {
        g_trig_dt_acc -= 500;
        *(int32_t *)0x0076C7D4 = 500;
        orig_trigger_tick();
        steps++;
    }
    *(int32_t *)0x0076C7D4 = orig_dt;
}

/* ============================================================================
 * Phase 4.5A Hooks (#26–#30): Native 1998 In-Game Lobby Hub & Match Creator
 * ============================================================================ */
static int __fastcall hook_main_menu_call(void *this_ptr) {
    typedef int (__fastcall *fn_main_menu_t)(void *this_ptr);
    int r = ((fn_main_menu_t)0x0045CF70)(this_ptr);
    if (*(int32_t *)0x0049DFE0 != 2 && g_cfg.in_game_lobby && r == 1) {
        return 2; /* Route Play Offline -> Native 1998 Lobby Hub (FUN_0044bab0) */
    }
    return r;
}

static void __fastcall hook_lobby_init_call(void *this_ptr, int target_screen) {
    typedef void (__fastcall *fn_lobby_init_t)(void *this_ptr, int target_screen);
    ((fn_lobby_init_t)0x0040B5D0)(this_ptr, target_screen);
    if (*(int32_t *)0x0049DFE0 != 2) {
        lobby_on_enter();
        picker_sync_from_cfg();
    }
}

static void __fastcall hook_lobby_input_call(void *this_ptr, uint8_t *frame_ptr) {
    typedef void (__fastcall *fn_lobby_input_t)(void *this_ptr, uint8_t *frame_ptr);
    ((fn_lobby_input_t)0x00409020)(this_ptr, frame_ptr);
    if (*(int32_t *)0x0049DFE0 != 2 && frame_ptr) {
        /* Never allow FUN_0044bab0 to return 0xB (no case in FUN_00449400 -> hang) */
        *(int32_t *)(frame_ptr + 0x98) = 0;
        if (lobby_take_launch_pending()) {
            *(int32_t *)(frame_ptr + 0xD0) = 1; /* local_60 = 1: exit lobby loop */
            *(int32_t *)(frame_ptr + 0x94) = 1; /* local_9c = 1: return 1 (launch match) */
        } else if (*(int32_t *)(frame_ptr + 0x94) == 1) {
            lobby_on_quick_join();
        }
    }
}

static void __fastcall hook_lobby_chat_call(void *this_ptr) {
    typedef void (__fastcall *fn_lobby_chat_t)(void *this_ptr);
    typedef void (__fastcall *fn_chat_clear_t)(void *ui_ctx, int edx_unused, int flag);
    typedef void (__cdecl    *fn_void_t)(void);

    if (*(int32_t *)0x0049DFE0 != 2 && *(int32_t *)0x0062F5FC != 0) {
        const char *buf = (const char *)0x0062F190;
        int len = *(int32_t *)0x0063021C;
        if (len >= 2 && buf[0] == '/' && lobby_handle_slash_cmd(buf, len)) {
            picker_sync_from_cfg();
            /* Exact retail epilogue cleanup from FUN_004256F0 (0x00425C3D..0x00425C6C) */
            *(int32_t *)0x0063021C = 0;
            ((fn_chat_clear_t)0x00440510)((void *)0x00741BD8, 0, 1);
            *(int32_t *)0x0062FA00 = 0;
            ((fn_void_t)0x00418240)();
            *(int32_t *)0x0062F5FC = 0;
            ((fn_void_t)0x004256E0)();
            return;
        }
    }
    ((fn_lobby_chat_t)0x004256F0)(this_ptr);
}

static void __fastcall hook_create_arena(int p1, int p2, int p3, int p4, int p5, int p6, char *p7, char *p8) {
    (void)p1; (void)p2; (void)p3; (void)p4; (void)p5; (void)p6; (void)p7; (void)p8;
    if (*(int32_t *)0x0049DFE0 != 2) {
        lobby_on_create_arena();
    }
}

/* ============================================================================
 * Naked Assembly Detour Stubs
 * ============================================================================ */
__attribute__((naked)) static void stub_ai_local_filter(void) {
    __asm__ __volatile__ (
        "push %%edx\n\t"
        "push %%eax\n\t"
        "push %%ecx\n\t"
        "call _bots_can_target_local_c\n\t"
        "add $8, %%esp\n\t"
        "pop %%edx\n\t"
        "test %%eax, %%eax\n\t"
        "jz 1f\n\t"
        "push $0x00401247\n\t"
        "ret\n\t"
        "1:\n\t"
        "push $0x0040129f\n\t"
        "ret\n\t"
        ::: "memory"
    );
}

__attribute__((naked)) static void stub_ai_team_filter(void) {
    __asm__ __volatile__ (
        "push %%ecx\n\t"
        "push %%edx\n\t"
        "push %%ebx\n\t"
        "call _bots_can_target_bot_c\n\t"
        "add $4, %%esp\n\t"
        "pop %%edx\n\t"
        "pop %%ecx\n\t"
        "test %%eax, %%eax\n\t"
        "jz 1f\n\t"
        "push $0x004012d0\n\t"
        "ret\n\t"
        "1:\n\t"
        "push $0x00401325\n\t"
        "ret\n\t"
        ::: "memory"
    );
}

__attribute__((naked)) static void stub_map_dot_filter(void) {
    __asm__ __volatile__ (
        "cmpw $4, %%ax\n\t"
        "je 1f\n\t"
        "cmpw $2, %%ax\n\t"
        "jne 2f\n\t"
        "push %%eax\n\t"
        "push %%ecx\n\t"
        "push %%edx\n\t"
        "push %%ebp\n\t"
        "call _bots_map_dot_c\n\t"
        "add $4, %%esp\n\t"
        "test %%eax, %%eax\n\t"
        "pop %%edx\n\t"
        "pop %%ecx\n\t"
        "pop %%eax\n\t"
        "jnz 1f\n\t"
        "2:\n\t"
        "push $0x0043d13a\n\t"
        "ret\n\t"
        "1:\n\t"
        "push $0x0043d0a5\n\t"
        "ret\n\t"
        ::: "memory"
    );
}

__attribute__((naked)) static void stub_find_player_actor(void) {
    __asm__ __volatile__ (
        "push %%ecx\n\t"
        "push %%edx\n\t"
        "push %%ecx\n\t"
        "call _bots_resolve_player_actor_c\n\t"
        "add $4, %%esp\n\t"
        "pop %%edx\n\t"
        "pop %%ecx\n\t"
        "test %%eax, %%eax\n\t"
        "jg 1f\n\t"
        "push %%esi\n\t"
        "mov 0x00741afc, %%esi\n\t"
        "push $0x0041ece7\n\t"
        "ret\n\t"
        "1:\n\t"
        "ret\n\t"
        ::: "memory"
    );
}

/* Hook @ VA 0x0047EF75 (raw 0x07E375, 6 bytes: 8B 02 3B F0 7C 25):
 * Skip NULL widget_ptr ([edx-8] == 0) in GWS hit-test loop so freed (0,0,0,0) slots never match (0,0). */
__attribute__((naked)) static void stub_gws_hittest_null_skip(void) {
    __asm__ __volatile__ (
        "cmpl $0, -8(%%edx)\n\t"
        "je 1f\n\t"
        "mov (%%edx), %%eax\n\t"
        "cmp %%eax, %%esi\n\t"
        "jl 1f\n\t"
        "push $0x0047ef7b\n\t"
        "ret\n\t"
        "1:\n\t"
        "push $0x0047efa0\n\t"
        "ret\n\t"
        ::: "memory"
    );
}

__attribute__((naked)) static void stub_ui_mouse_guard(void) {
    __asm__ __volatile__ (
        "test %%ecx, %%ecx\n\t"
        "jz 1f\n\t"
        "jmp *0x0047f3c4(,%%ebp,4)\n\t"
        "1:\n\t"
        "push $0x0047f3ae\n\t"
        "ret\n\t"
        ::: "memory"
    );
}

__attribute__((naked)) static void stub_mongen_gate(void) {
    __asm__ __volatile__ (
        "pushal\n\t"
        "call _bots_allow_mongen_c\n\t"
        "test %%eax, %%eax\n\t"
        "popal\n\t"
        "jz 1f\n\t"
        "mov 0x006484f8(,%%ebp,4), %%eax\n\t"
        "push $0x00432942\n\t"
        "ret\n\t"
        "1:\n\t"
        "push $0x00432954\n\t"
        "ret\n\t"
        ::: "memory"
    );
}

__attribute__((naked)) static void stub_actor_death(void) {
    __asm__ __volatile__ (
        "push %%ecx\n\t"
        "push %%edx\n\t"
        "push %%ecx\n\t"
        "call _bots_handle_actor_death_c\n\t"
        "add $4, %%esp\n\t"
        "pop %%edx\n\t"
        "pop %%ecx\n\t"
        "mov 0x007158c0, %%eax\n\t"
        "push $0x0042f585\n\t"
        "ret\n\t"
        ::: "memory"
    );
}

__attribute__((naked)) static void stub_player_death(void) {
    __asm__ __volatile__ (
        "push %%ecx\n\t"
        "push %%edx\n\t"
        "push %%edx\n\t"
        "call _bots_handle_player_death_c\n\t"
        "add $4, %%esp\n\t"
        "pop %%edx\n\t"
        "pop %%ecx\n\t"
        "push %%ebx\n\t"
        "push %%ebp\n\t"
        "push %%esi\n\t"
        "push %%edi\n\t"
        "mov %%ecx, %%esi\n\t"
        "push $0x0042fa86\n\t"
        "ret\n\t"
        ::: "memory"
    );
}

__attribute__((naked)) static void stub_ui_focus_guard(void) {
    __asm__ __volatile__ (
        "mov 0x00a06348(%%eax), %%ecx\n\t"
        "test %%ecx, %%ecx\n\t"
        "jz 1f\n\t"
        "push $0x0047f016\n\t"
        "ret\n\t"
        "1:\n\t"
        "push $0x0047f01b\n\t"
        "ret\n\t"
        ::: "memory"
    );
}

/* Relocated from EXE Cave 2 @ VA 0x00417D80 (6 bytes: 8B C1 53 C1 F8 08)
 * Maps Numpad - (0x4A) -> Esc (0x01) and intercepts Numpad / (extended 0x0135) for World/Bot Inspector. */
__attribute__((naked)) static void stub_numpad_minus_esc(void) {
    __asm__ __volatile__ (
        "pushal\n\t"
        "push %%ecx\n\t"
        "call _bots_menu_key_check_c\n\t"
        "add $4, %%esp\n\t"
        "popal\n\t"
        "mov %%ecx, %%eax\n\t"
        "and $0x01ff, %%eax\n\t"
        "cmp _g_hotkey_inspector_sc, %%eax\n\t"
        "jne 0f\n\t"
        "test $0xc000, %%ecx\n\t"
        "jnz 2f\n\t"
        "movl $1, _g_inspector_requested\n\t"
        "2:\n\t"
        "ret\n\t"
        "0:\n\t"
        "cmp _g_hotkey_esc_sc, %%eax\n\t"
        "jne 1f\n\t"
        "mov $1, %%cl\n\t"
        "1:\n\t"
        "mov %%ecx, %%eax\n\t"
        "push %%ebx\n\t"
        "sar $8, %%eax\n\t"
        "push $0x00417d86\n\t"
        "ret\n\t"
        ::: "memory"
    );
}

/* Relocated from EXE Cave 3 @ VA 0x0041371D (7 bytes: 5B 5D 5F 5E 83 C4 08 + ret 4) */
__attribute__((naked)) static void stub_hotkeys_epilogue(void) {
    __asm__ __volatile__ (
        "pushal\n\t"
        "push %%esi\n\t"
        "call _bots_poll_hotkeys_c\n\t"
        "add $4, %%esp\n\t"
        "popal\n\t"
        "pop %%ebx\n\t"
        "pop %%ebp\n\t"
        "pop %%edi\n\t"
        "pop %%esi\n\t"
        "add $8, %%esp\n\t"
        "ret $4\n\t"
        ::: "memory"
    );
}

/* ============================================================================
 * Hardened Verified Patching Helpers + Exported bots_init() & Minimal DllMain
 * ============================================================================ */
static void log_bytes_mismatch(uintptr_t site, int len, const char *name) {
    char hex[64];
    int pos = 0;
    int n = len < 16 ? len : 16;
    for (int i = 0; i < n && pos < (int)sizeof(hex) - 4; i++) {
        pos += snprintf(hex + pos, sizeof(hex) - (size_t)pos, "%02X ", ((const uint8_t *)site)[i]);
    }
    bots_log("HOOK SKIPPED @ 0x%08X (%s): byte mismatch (found: %s)", (unsigned)site, name, hex);
}

static int patch_verified_call(uintptr_t site, const uint8_t *expected, void *target, const char *name) {
    if (memcmp((const void *)site, expected, 5) != 0) {
        log_bytes_mismatch(site, 5, name);
        return 0;
    }
    DWORD old_prot = 0;
    if (!VirtualProtect((void *)site, 5, PAGE_EXECUTE_READWRITE, &old_prot)) {
        bots_log("HOOK FAILED @ 0x%08X (%s): VirtualProtect err=%lu",
                 (unsigned)site, name, (unsigned long)GetLastError());
        return 0;
    }
    *(uint8_t *)site = 0xE8;
    *(int32_t *)(site + 1) = (int32_t)((uintptr_t)target - (site + 5));
    FlushInstructionCache(GetCurrentProcess(), (void *)site, 5);
    VirtualProtect((void *)site, 5, old_prot, &old_prot);
    bots_log("HOOK OK @ 0x%08X (%s)", (unsigned)site, name);
    return 1;
}

static int patch_verified_jmp(uintptr_t site, const uint8_t *expected, const uint8_t *alt_expected,
                              int total_len, void *target, const char *name) {
    if (total_len < 5) {
        bots_log("HOOK SKIPPED @ 0x%08X (%s): total_len=%d < 5", (unsigned)site, name, total_len);
        return 0;
    }
    int ok = (memcmp((const void *)site, expected, (size_t)total_len) == 0);
    if (!ok && alt_expected) {
        ok = (memcmp((const void *)site, alt_expected, (size_t)total_len) == 0);
    }
    if (!ok) {
        log_bytes_mismatch(site, total_len, name);
        return 0;
    }
    DWORD old_prot = 0;
    if (!VirtualProtect((void *)site, (SIZE_T)total_len, PAGE_EXECUTE_READWRITE, &old_prot)) {
        bots_log("HOOK FAILED @ 0x%08X (%s): VirtualProtect err=%lu",
                 (unsigned)site, name, (unsigned long)GetLastError());
        return 0;
    }
    *(uint8_t *)site = 0xE9;
    *(int32_t *)(site + 1) = (int32_t)((uintptr_t)target - (site + 5));
    for (int i = 5; i < total_len; i++) {
        *(uint8_t *)(site + i) = 0x90;
    }
    FlushInstructionCache(GetCurrentProcess(), (void *)site, (SIZE_T)total_len);
    VirtualProtect((void *)site, (SIZE_T)total_len, old_prot, &old_prot);
    bots_log("HOOK OK @ 0x%08X (%s)", (unsigned)site, name);
    return 1;
}

__declspec(dllexport) void __cdecl bots_init(void) {
    if (g_inited) return;
    g_inited = 1;

    bots_log_reset();
    crash_init();
    engine_init_clock_base();
    engine_enable_dep_rwx();
    bots_reserve_nametag_slot0();
    QueryPerformanceFrequency(&g_qpc_freq);
    {
        HMODULE hWinmm = GetModuleHandleA("winmm.dll");
        if (!hWinmm) hWinmm = LoadLibraryA("winmm.dll");
        if (hWinmm) {
            p_timeBeginPeriod = (fn_time_period_t)(void *)GetProcAddress(hWinmm, "timeBeginPeriod");
            p_timeEndPeriod   = (fn_time_period_t)(void *)GetProcAddress(hWinmm, "timeEndPeriod");
        }
        HMODULE hUser32 = GetModuleHandleA("user32.dll");
        if (hUser32) {
            p_GetForegroundWindow      = (fn_get_fg_wnd_t)(void *)GetProcAddress(hUser32, "GetForegroundWindow");
            p_GetWindowThreadProcessId = (fn_get_wnd_pid_t)(void *)GetProcAddress(hUser32, "GetWindowThreadProcessId");
            p_SetWindowTextA           = (fn_set_wnd_text_t)(void *)GetProcAddress(hUser32, "SetWindowTextA");
        }
    }
    bots_load_config();
    gz_node_init();
    lobby_apply_pending_overrides();
    picker_sync_from_cfg();
    bots_apply_keybinds_once();
    gamepad_init();

    static const uint8_t exp_start[5]    = { 0xE8, 0x21, 0x13, 0xFE, 0xFF };
    static const uint8_t exp_tick[5]     = { 0xE8, 0xA3, 0x87, 0xFC, 0xFF };
    static const uint8_t exp_end[5]      = { 0xE8, 0x23, 0x33, 0x00, 0x00 };
    static const uint8_t exp_mongen[7]   = { 0x8B, 0x04, 0xAD, 0xF8, 0x84, 0x64, 0x00 };
    static const uint8_t exp_ad_stk[5]   = { 0xA1, 0xC0, 0x58, 0x71, 0x00 };
    static const uint8_t exp_pd[6]       = { 0x53, 0x55, 0x56, 0x57, 0x8B, 0xF1 };
    static const uint8_t exp_loc[11]     = { 0x0F, 0xBF, 0x8F, 0x50, 0x5A, 0x7F, 0x00, 0x3B, 0xC1, 0x74, 0x58 };
    static const uint8_t exp_team[16]    = { 0x66, 0x8B, 0x87, 0x50, 0x5A, 0x7F, 0x00, 0x66,
                                             0x39, 0x86, 0xD2, 0x01, 0x00, 0x00, 0x74, 0x55 };
    static const uint8_t exp_res[7]      = { 0x56, 0x8B, 0x35, 0xFC, 0x1A, 0x74, 0x00 };
    static const uint8_t exp_acq[5]      = { 0xE8, 0x8B, 0x54, 0x00, 0x00 };
    static const uint8_t exp_mapdot[10]  = { 0x66, 0x3D, 0x04, 0x00, 0x0F, 0x85, 0x95, 0x00, 0x00, 0x00 };
    static const uint8_t exp_uimouse[7]  = { 0xFF, 0x24, 0xAD, 0xC4, 0xF3, 0x47, 0x00 };
    static const uint8_t exp_uifocus[6]  = { 0x8B, 0x88, 0x48, 0x63, 0xA0, 0x00 };
    static const uint8_t exp_charbg[5]   = { 0xE8, 0xE1, 0xBF, 0xFB, 0xFF };
    static const uint8_t exp_regen[5]    = { 0xE8, 0xFE, 0x4E, 0x00, 0x00 };
    static const uint8_t exp_ai[5]       = { 0xE8, 0xED, 0x28, 0xFD, 0xFF };
    static const uint8_t exp_escape[5]   = { 0xE8, 0xE7, 0xD9, 0xFE, 0xFF };
    static const uint8_t exp_numesc[6]   = { 0x8B, 0xC1, 0x53, 0xC1, 0xF8, 0x08 };
    static const uint8_t exp_hotkeys[7]  = { 0x5B, 0x5D, 0x5F, 0x5E, 0x83, 0xC4, 0x08 };
    static const uint8_t exp_gettime[6]  = { 0xFF, 0x15, 0x50, 0x20, 0x49, 0x00 };
    static const uint8_t exp_gwshit[6]   = { 0x8B, 0x02, 0x3B, 0xF0, 0x7C, 0x25 };
    static const uint8_t exp_gwsunreg[9] = { 0x56, 0x57, 0x8B, 0xF1, 0xE8, 0x57, 0xFF, 0xFF, 0xFF };
    static const uint8_t exp_raycast[5]  = { 0xE8, 0xCD, 0x17, 0x00, 0x00 };
    static const uint8_t exp_monginit[5] = { 0xE8, 0xA6, 0x2E, 0x00, 0x00 };
    static const uint8_t exp_trig[5]     = { 0xE8, 0xC9, 0xDE, 0x00, 0x00 };
    static const uint8_t exp_mainmenu[5] = { 0xE8, 0x4C, 0x32, 0x01, 0x00 };
    static const uint8_t exp_lobinit[5]  = { 0xE8, 0xFE, 0xF7, 0xFB, 0xFF };
    static const uint8_t exp_lobinp[5]   = { 0xE8, 0x91, 0xD1, 0xFB, 0xFF };
    static const uint8_t exp_lobchat[5]  = { 0xE8, 0x81, 0x98, 0xFD, 0xFF };
    static const uint8_t exp_crearena[6] = { 0x83, 0xEC, 0x08, 0x8B, 0xC2, 0x57 };

    int ok = 0;
    ok += patch_verified_call(0x0044B14A, exp_start,   (void *)hook_match_start_call,        "match_start");
    ok += patch_verified_call(0x0044B178, exp_tick,    (void *)hook_match_tick_call,         "match_tick");
    ok += patch_verified_call(0x0044B9E8, exp_end,     (void *)hook_match_end_call,          "match_end");
    ok += patch_verified_jmp (0x0043293B, exp_mongen,  NULL, 7,  (void *)stub_mongen_gate,       "mongen_gate");
    ok += patch_verified_jmp (0x0042F580, exp_ad_stk,  NULL, 5,  (void *)stub_actor_death,       "actor_death");
    ok += patch_verified_jmp (0x0042FA80, exp_pd,      NULL, 6,  (void *)stub_player_death,      "player_death");
    ok += patch_verified_jmp (0x0040123C, exp_loc,     NULL, 11, (void *)stub_ai_local_filter,   "ai_local_filter");
    ok += patch_verified_jmp (0x004012C0, exp_team,    NULL, 16, (void *)stub_ai_team_filter,    "ai_team_filter");
    ok += patch_verified_jmp (0x0041ECE0, exp_res,     NULL, 7,  (void *)stub_find_player_actor, "find_player_actor");
    ok += patch_verified_call(0x004423D0, exp_acq,     (void *)hook_reporter_acquire_target, "reporter_acquire");
    ok += patch_verified_jmp (0x0043D09B, exp_mapdot,  NULL, 10, (void *)stub_map_dot_filter,    "map_dots");
    ok += patch_verified_jmp (0x0047F347, exp_uimouse, NULL, 7,  (void *)stub_ui_mouse_guard,    "ui_mouse_guard");
    ok += patch_verified_jmp (0x0047F010, exp_uifocus, NULL, 6,  (void *)stub_ui_focus_guard,    "ui_focus_guard");
    ok += patch_verified_call(0x0044AB1A, exp_charbg,  (void *)hook_load_char_and_bg,        "char_play_bg");
    ok += patch_verified_call(0x004421CD, exp_regen,   (void *)hook_regen_stats,             "regen_high_fps");
    ok += patch_verified_call(0x0042E70E, exp_ai,      (void *)hook_monster_ai_tick,         "sole_ai_tick");
    ok += patch_verified_call(0x004483A4, exp_escape,  (void *)hook_local_escape,            "local_escape");
    ok += patch_verified_jmp (0x00417D80, exp_numesc,  NULL, 6,  (void *)stub_numpad_minus_esc,  "numpad_minus_esc");
    ok += patch_verified_jmp (0x0041371D, exp_hotkeys, NULL, 7,  (void *)stub_hotkeys_epilogue,  "hotkeys_epilogue");
    ok += patch_verified_jmp (0x00413920, exp_gettime, NULL, 6,  (void *)hook_eng_get_time,      "eng_get_time_rebase");
    ok += patch_verified_jmp (0x0047EF75, exp_gwshit,  NULL, 6,  (void *)stub_gws_hittest_null_skip, "gws_hittest_null_skip");
    ok += patch_verified_jmp (0x0047EB90, exp_gwsunreg,NULL, 9,  (void *)hook_gws_unregister_widget, "gws_unregister_safe");
    ok += patch_verified_call(0x004533FE, exp_raycast,           (void *)hook_raycast_actor_bolt,    "raycast_actor_bolt");
    ok += patch_verified_call(0x00432915, exp_monginit,          (void *)hook_mongen_init_item,      "mongen_init_item");
    ok += patch_verified_call(0x0044B592, exp_trig,              (void *)hook_trigger_tick_high_fps, "trigger_tick_high_fps");
    ok += patch_verified_call(0x00449D1F, exp_mainmenu,          (void *)hook_main_menu_call,        "main_menu_lobby_route");
    ok += patch_verified_call(0x0044BDCD, exp_lobinit,           (void *)hook_lobby_init_call,       "lobby_init_offline");
    ok += patch_verified_call(0x0044BE8A, exp_lobinp,            (void *)hook_lobby_input_call,      "lobby_input_offline");
    ok += patch_verified_call(0x0044BE6A, exp_lobchat,           (void *)hook_lobby_chat_call,       "lobby_chat_slash");
    ok += patch_verified_jmp (0x00427030, exp_crearena, NULL, 6, (void *)hook_create_arena,          "create_arena_offline");

    /* Reset pre-hook unrebased timestamps (written at 0x00449491 before Cave 5 called bots_init) */
    *(uint32_t *)0x004D5628 = 0;
    *(uint32_t *)0x0076C998 = 0;

    bots_log("offline_bots.dll Phase 5A ready: %d/30 hooks installed (profile=%s, lobby=%d, max_fps=%d).",
             ok, g_cfg.profile == PROFILE_RETAIL ? "retail" : "enhanced", g_cfg.in_game_lobby, g_cfg.max_fps);
}

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hinst);
    } else if (reason == DLL_PROCESS_DETACH) {
        if (reserved == NULL) {
            gamepad_shutdown();
            bots_log_close();
        }
    }
    return TRUE;
}
