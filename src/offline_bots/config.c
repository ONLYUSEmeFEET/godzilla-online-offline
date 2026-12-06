#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "offline_bots.h"

static void trim_line(char *s) {
    char *p = s;
    while (*p == ' ' || *p == '\t') p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\r' || s[len - 1] == '\n' || s[len - 1] == ' ' || s[len - 1] == '\t')) {
        s[--len] = '\0';
    }
}

static const struct { const char *name; int sc; } k_key_names[] = {
    { "Esc", 0x01 }, { "1", 0x02 }, { "2", 0x03 }, { "3", 0x04 }, { "4", 0x05 },
    { "5", 0x06 }, { "6", 0x07 }, { "7", 0x08 }, { "8", 0x09 }, { "9", 0x0A },
    { "0", 0x0B }, { "-", 0x0C }, { "=", 0x0D }, { "Bksp", 0x0E }, { "Tab", 0x0F },
    { "Q", 0x10 }, { "W", 0x11 }, { "E", 0x12 }, { "R", 0x13 }, { "T", 0x14 },
    { "Y", 0x15 }, { "U", 0x16 }, { "I", 0x17 }, { "O", 0x18 }, { "P", 0x19 },
    { "[", 0x1A }, { "]", 0x1B }, { "Enter", 0x1C }, { "Ctrl", 0x1D },
    { "A", 0x1E }, { "S", 0x1F }, { "D", 0x20 }, { "F", 0x21 }, { "G", 0x22 },
    { "H", 0x23 }, { "J", 0x24 }, { "K", 0x25 }, { "L", 0x26 }, { ";", 0x27 },
    { "'", 0x28 }, { "~", 0x29 }, { "LShift", 0x2A }, { "\\", 0x2B },
    { "Z", 0x2C }, { "X", 0x2D }, { "C", 0x2E }, { "V", 0x2F }, { "B", 0x30 },
    { "N", 0x31 }, { "M", 0x32 }, { ",", 0x33 }, { ".", 0x34 }, { "/", 0x35 },
    { "RShift", 0x36 }, { "Num*", 0x37 }, { "Alt", 0x38 }, { "Space", 0x39 },
    { "F1", 0x3B }, { "F2", 0x3C }, { "F3", 0x3D }, { "F4", 0x3E }, { "F5", 0x3F },
    { "F6", 0x40 }, { "F7", 0x41 }, { "F8", 0x42 }, { "F9", 0x43 }, { "F10", 0x44 },
    { "Home", 0x47 }, { "Up", 0x48 }, { "PgUp", 0x49 }, { "Num-", 0x4A },
    { "Left", 0x4B }, { "Num5", 0x4C }, { "Right", 0x4D }, { "Num+", 0x4E },
    { "End", 0x4F }, { "Down", 0x50 }, { "PgDn", 0x51 }, { "Ins", 0x52 },
    { "Del", 0x53 }, { "F11", 0x57 }, { "F12", 0x58 }, { "Num/", 0x0135 },
    { NULL, 0 }
};

static int parse_scancode(const char *val) {
    if (!val || !val[0]) return 0;
    if (_stricmp(val, "retail") == 0 || _stricmp(val, "default") == 0) return 0;
    if (_stricmp(val, "quote") == 0) return 0x28;
    if (_stricmp(val, "tilde") == 0 || _stricmp(val, "grave") == 0) return 0x29;
    if (_stricmp(val, "pageup") == 0 || _stricmp(val, "page up") == 0) return 0x49;
    if (_stricmp(val, "pagedown") == 0 || _stricmp(val, "page down") == 0) return 0x51;
    for (int i = 0; k_key_names[i].name; i++) {
        if (_stricmp(val, k_key_names[i].name) == 0) return k_key_names[i].sc;
    }
    char *end = NULL;
    long v = strtol(val, &end, 0);
    if (end && end != val && v > 0 && v <= 0x01FF) return (int)v;
    return 0;
}

/* Guaranteed %-free key label for safe .data HUD prompt formatting */
const char *config_scancode_label(int scancode) {
    for (int i = 0; k_key_names[i].name; i++) {
        if (k_key_names[i].sc == scancode) return k_key_names[i].name;
    }
    return "Key";
}

static int parse_gp_btn(const char *val, int def_id) {
    if (!val || !val[0]) return def_id;
    if (_stricmp(val, "none") == 0)      return GP_NONE;
    if (_stricmp(val, "A") == 0)         return GP_A;
    if (_stricmp(val, "B") == 0)         return GP_B;
    if (_stricmp(val, "X") == 0)         return GP_X;
    if (_stricmp(val, "Y") == 0)         return GP_Y;
    if (_stricmp(val, "LB") == 0)        return GP_LB;
    if (_stricmp(val, "RB") == 0)        return GP_RB;
    if (_stricmp(val, "LT") == 0)        return GP_LT;
    if (_stricmp(val, "RT") == 0)        return GP_RT;
    if (_stricmp(val, "Start") == 0)     return GP_START;
    if (_stricmp(val, "Back") == 0)      return GP_BACK;
    if (_stricmp(val, "LS") == 0)        return GP_LS;
    if (_stricmp(val, "RS") == 0)        return GP_RS;
    if (_stricmp(val, "DPadUp") == 0)    return GP_DPAD_UP;
    if (_stricmp(val, "DPadDown") == 0)  return GP_DPAD_DOWN;
    if (_stricmp(val, "DPadLeft") == 0)  return GP_DPAD_LEFT;
    if (_stricmp(val, "DPadRight") == 0) return GP_DPAD_RIGHT;
    return def_id;
}

void bots_load_config(void) {
    memset(&g_cfg, 0, sizeof(g_cfg));
    g_cfg.profile = PROFILE_ENHANCED;
    g_cfg.mode = MODE_FFA;
    g_cfg.bot_count = 8;
    g_cfg.reporter_count = 2;
    g_cfg.kill_limit = 25;
    g_cfg.escape_limit = 5;
    g_cfg.efny_human_kill_limit = 0; /* 0 = retail 3 * escape_limit */
    g_cfg.respawn_delay_ms = 5000;
    g_cfg.winner_xp_bonus_pct = 50;
    g_cfg.kill_feed = 1;
    g_cfg.debug = 0;
    g_cfg.difficulty = DIFF_NORMAL;
    g_cfg.bot_regen = BOT_REGEN_RETAIL;
    g_cfg.chatter = 1;
    g_cfg.xp_curve_offline = 1;
    g_cfg.god_mode_hotkey = 1;
    g_cfg.max_fps = 60;
    g_cfg.lms_grace_s = 10;
    g_cfg.lms_lives = 3;
    g_cfg.in_game_lobby = 1;
    g_cfg.keys.hotkey_esc        = 0x4A;
    g_cfg.keys.hotkey_weapon     = 0x4C;
    g_cfg.keys.hotkey_god        = 0x37;
    g_cfg.keys.hotkey_end_match  = 0x4E;
    g_cfg.keys.hotkey_inspector  = 0x0135;
    g_cfg.keys.hotkey_mode       = 0x3F;
    g_cfg.keys.hotkey_difficulty = 0x40;
    g_cfg.keys.hotkey_bot_count  = 0x41;
    g_cfg.gamepad.enabled          = 1;
    g_cfg.gamepad.deadzone_left    = 7849;
    g_cfg.gamepad.deadzone_right   = 8689;
    g_cfg.gamepad.look_sensitivity = 100;
    g_cfg.gamepad.invert_y         = 0;
    g_cfg.gamepad.btn_fire         = GP_RT;
    g_cfg.gamepad.btn_alt_fire     = GP_LT;
    g_cfg.gamepad.btn_jump         = GP_A;
    g_cfg.gamepad.btn_action       = GP_X;
    g_cfg.gamepad.btn_egg          = GP_B;
    g_cfg.gamepad.btn_medkit       = GP_Y;
    g_cfg.gamepad.btn_weapon_next  = GP_RB;
    g_cfg.gamepad.btn_weapon_prev  = GP_LB;
    g_cfg.gamepad.btn_menu         = GP_START;
    g_cfg.gamepad.btn_scroll_up    = GP_DPAD_UP;
    g_cfg.gamepad.btn_scroll_down  = GP_DPAD_DOWN;
    g_cfg.weight_soldier = 3;
    g_cfg.weight_scientist = 3;
    g_cfg.weight_godzilla = 2;
    g_cfg.weight_reporter = 0;

    FILE *f = fopen("BOTS.DAT", "r");
    if (!f) {
        bots_log("WARNING: BOTS.DAT not found; using defaults (mode=ffa, bot_count=8)");
        g_mode = &g_mode_ffa;
        engine_apply_xp_curve(g_cfg.xp_curve_offline);
        return;
    }

    char line[256];
    char section[32] = "";
    while (fgets(line, sizeof(line), f)) {
        trim_line(line);
        if (!line[0] || line[0] == ';' || line[0] == '#') continue;
        if (line[0] == '[') {
            char *end = strchr(line, ']');
            if (end) {
                *end = '\0';
                strncpy(section, line + 1, sizeof(section) - 1);
                section[sizeof(section) - 1] = '\0';
            }
            continue;
        }
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        char *key = line;
        char *val = eq + 1;
        trim_line(key);
        trim_line(val);

        if (_stricmp(section, "settings") == 0) {
            if (_stricmp(key, "profile") == 0) {
                g_cfg.profile = (_stricmp(val, "retail") == 0) ? PROFILE_RETAIL : PROFILE_ENHANCED;
            } else if (_stricmp(key, "mode") == 0) {
                if (_stricmp(val, "classic") == 0) g_cfg.mode = MODE_CLASSIC;
                else if (_stricmp(val, "tdm") == 0) g_cfg.mode = MODE_TDM;
                else if (_stricmp(val, "efny") == 0) g_cfg.mode = MODE_EFNY;
                else if (_stricmp(val, "eggs") == 0 || _stricmp(val, "eggstatica") == 0) g_cfg.mode = MODE_EGGS;
                else if (_stricmp(val, "lms") == 0) g_cfg.mode = MODE_LMS;
                else g_cfg.mode = MODE_FFA;
            } else if (_stricmp(key, "bot_count") == 0) {
                g_cfg.bot_count = atoi(val);
            } else if (_stricmp(key, "reporter_count") == 0) {
                g_cfg.reporter_count = atoi(val);
            } else if (_stricmp(key, "kill_limit") == 0) {
                g_cfg.kill_limit = atoi(val);
            } else if (_stricmp(key, "escape_limit") == 0) {
                int v = atoi(val);
                if (v < 1) v = 1;
                if (v > 1000) v = 1000;
                g_cfg.escape_limit = v;
            } else if (_stricmp(key, "efny_human_kill_limit") == 0) {
                int v = atoi(val);
                if (v < 0) v = 0;
                if (v > 1000) v = 1000;
                g_cfg.efny_human_kill_limit = v;
            } else if (_stricmp(key, "respawn_delay_ms") == 0) {
                g_cfg.respawn_delay_ms = atoi(val);
            } else if (_stricmp(key, "winner_xp_bonus_pct") == 0) {
                g_cfg.winner_xp_bonus_pct = atoi(val);
            } else if (_stricmp(key, "kill_feed") == 0) {
                g_cfg.kill_feed = atoi(val);
            } else if (_stricmp(key, "debug") == 0) {
                g_cfg.debug = atoi(val);
            } else if (_stricmp(key, "difficulty") == 0) {
                if (_stricmp(val, "easy") == 0) g_cfg.difficulty = DIFF_EASY;
                else if (_stricmp(val, "hard") == 0) g_cfg.difficulty = DIFF_HARD;
                else if (_stricmp(val, "veteran") == 0) g_cfg.difficulty = DIFF_VETERAN;
                else g_cfg.difficulty = DIFF_NORMAL;
            } else if (_stricmp(key, "bot_regen") == 0) {
                if (_stricmp(val, "retail") == 0) g_cfg.bot_regen = BOT_REGEN_RETAIL;
                else if (_stricmp(val, "0") == 0 || _stricmp(val, "off") == 0) g_cfg.bot_regen = BOT_REGEN_OFF;
                else g_cfg.bot_regen = BOT_REGEN_ALL;
            } else if (_stricmp(key, "chatter") == 0) {
                g_cfg.chatter = atoi(val);
            } else if (_stricmp(key, "xp_curve") == 0) {
                g_cfg.xp_curve_offline = (_stricmp(val, "retail") == 0) ? 0 : 1;
            } else if (_stricmp(key, "god_mode_hotkey") == 0) {
                g_cfg.god_mode_hotkey = atoi(val) ? 1 : 0;
            } else if (_stricmp(key, "squad_tag") == 0) {
                g_cfg.has_squad_override = 1;
                memset(g_cfg.squad_tag, 0, sizeof(g_cfg.squad_tag));
                if (_stricmp(val, "none") != 0 && _stricmp(val, "clear") != 0) {
                    strncpy(g_cfg.squad_tag, val, 7);
                    g_cfg.squad_tag[7] = '\0';
                }
            } else if (_stricmp(key, "lms_grace_s") == 0) {
                int g = atoi(val);
                if (g < 0) g = 0;
                if (g > 120) g = 120;
                g_cfg.lms_grace_s = g;
            } else if (_stricmp(key, "lms_lives") == 0) {
                int lv = atoi(val);
                if (lv < 1) lv = 1;
                if (lv > 20) lv = 20;
                g_cfg.lms_lives = lv;
            } else if (_stricmp(key, "max_fps") == 0) {
                int fps = atoi(val);
                if (fps <= 0) g_cfg.max_fps = 0;
                else if (fps < 30) g_cfg.max_fps = 30;
                else if (fps > 120) g_cfg.max_fps = 120;
                else g_cfg.max_fps = fps;
            } else if (_stricmp(key, "in_game_lobby") == 0) {
                g_cfg.in_game_lobby = (atoi(val) != 0) ? 1 : 0;
            }
        } else if (_stricmp(section, "keybinds") == 0) {
            int sc = parse_scancode(val);
            if (_stricmp(key, "scroll_end") == 0)             g_cfg.keys.scroll_end = sc;
            else if (_stricmp(key, "scroll_home") == 0)       g_cfg.keys.scroll_home = sc;
            else if (_stricmp(key, "scroll_pgup") == 0)       g_cfg.keys.scroll_pgup = sc;
            else if (_stricmp(key, "scroll_pgdn") == 0)       g_cfg.keys.scroll_pgdn = sc;
            else if (_stricmp(key, "chat") == 0)              g_cfg.keys.chat = sc;
            else if (_stricmp(key, "hotkey_esc") == 0 && sc > 0)       g_cfg.keys.hotkey_esc = sc;
            else if (_stricmp(key, "hotkey_weapon") == 0 && sc > 0)    g_cfg.keys.hotkey_weapon = sc;
            else if (_stricmp(key, "hotkey_god") == 0 && sc > 0)       g_cfg.keys.hotkey_god = sc;
            else if (_stricmp(key, "hotkey_end_match") == 0 && sc > 0) g_cfg.keys.hotkey_end_match = sc;
            else if (_stricmp(key, "hotkey_inspector") == 0 && sc > 0) g_cfg.keys.hotkey_inspector = sc;
            else if (_stricmp(key, "hotkey_mode") == 0 && sc > 0)      g_cfg.keys.hotkey_mode = sc;
            else if (_stricmp(key, "hotkey_difficulty") == 0 && sc > 0) g_cfg.keys.hotkey_difficulty = sc;
            else if (_stricmp(key, "hotkey_bot_count") == 0 && sc > 0) g_cfg.keys.hotkey_bot_count = sc;
        } else if (_stricmp(section, "gamepad") == 0) {
            if (_stricmp(key, "enabled") == 0)               g_cfg.gamepad.enabled = atoi(val) ? 1 : 0;
            else if (_stricmp(key, "deadzone_left") == 0)    g_cfg.gamepad.deadzone_left = atoi(val);
            else if (_stricmp(key, "deadzone_right") == 0)   g_cfg.gamepad.deadzone_right = atoi(val);
            else if (_stricmp(key, "look_sensitivity") == 0) {
                double f = atof(val);
                g_cfg.gamepad.look_sensitivity = (f > 0.0 && f <= 5.0) ? (int)(f * 100.0 + 0.5) : atoi(val);
            }
            else if (_stricmp(key, "invert_y") == 0)         g_cfg.gamepad.invert_y = atoi(val) ? 1 : 0;
            else if (_stricmp(key, "btn_fire") == 0)         g_cfg.gamepad.btn_fire = parse_gp_btn(val, GP_RT);
            else if (_stricmp(key, "btn_alt_fire") == 0)     g_cfg.gamepad.btn_alt_fire = parse_gp_btn(val, GP_LT);
            else if (_stricmp(key, "btn_jump") == 0)         g_cfg.gamepad.btn_jump = parse_gp_btn(val, GP_A);
            else if (_stricmp(key, "btn_action") == 0)       g_cfg.gamepad.btn_action = parse_gp_btn(val, GP_X);
            else if (_stricmp(key, "btn_egg") == 0)          g_cfg.gamepad.btn_egg = parse_gp_btn(val, GP_B);
            else if (_stricmp(key, "btn_medkit") == 0)       g_cfg.gamepad.btn_medkit = parse_gp_btn(val, GP_Y);
            else if (_stricmp(key, "btn_weapon_next") == 0)  g_cfg.gamepad.btn_weapon_next = parse_gp_btn(val, GP_RB);
            else if (_stricmp(key, "btn_weapon_prev") == 0)  g_cfg.gamepad.btn_weapon_prev = parse_gp_btn(val, GP_LB);
            else if (_stricmp(key, "btn_menu") == 0)         g_cfg.gamepad.btn_menu = parse_gp_btn(val, GP_START);
            else if (_stricmp(key, "btn_scroll_up") == 0)    g_cfg.gamepad.btn_scroll_up = parse_gp_btn(val, GP_DPAD_UP);
            else if (_stricmp(key, "btn_scroll_down") == 0)  g_cfg.gamepad.btn_scroll_down = parse_gp_btn(val, GP_DPAD_DOWN);
        } else if (_stricmp(section, "class_weights") == 0) {
            if (_stricmp(key, "soldier") == 0) g_cfg.weight_soldier = atoi(val);
            else if (_stricmp(key, "scientist") == 0) g_cfg.weight_scientist = atoi(val);
            else if (_stricmp(key, "godzilla") == 0) g_cfg.weight_godzilla = atoi(val);
            else if (_stricmp(key, "reporter") == 0) g_cfg.weight_reporter = atoi(val);
        } else if (_stricmp(section, "bot_pool") == 0) {
            if (g_cfg.pool_count < MAX_POOL) {
                BotTemplate t;
                memset(&t, 0, sizeof(t));
                t.skill = SKILL_REGULAR;
                t.trait = TRAIT_BALANCED;
                char *tok = strtok(val, ",");
                if (tok) { trim_line(tok); strncpy(t.name, tok, sizeof(t.name) - 1); }
                tok = strtok(NULL, ","); if (tok) t.role = atoi(tok);
                tok = strtok(NULL, ","); if (tok) t.primary_spell = atoi(tok);
                tok = strtok(NULL, ","); if (tok) t.secondary_spell = atoi(tok);
                tok = strtok(NULL, ","); if (tok) t.image_id = atoi(tok);
                tok = strtok(NULL, ","); if (tok) t.max_hits = atoi(tok);
                tok = strtok(NULL, ","); if (tok) t.max_velocity = atoi(tok);
                tok = strtok(NULL, ",");
                if (tok) {
                    trim_line(tok);
                    if (_stricmp(tok, "rookie") == 0) t.skill = SKILL_ROOKIE;
                    else if (_stricmp(tok, "elite") == 0) t.skill = SKILL_ELITE;
                    else t.skill = SKILL_REGULAR;
                }
                tok = strtok(NULL, ",");
                if (tok) {
                    trim_line(tok);
                    if (_stricmp(tok, "cautious") == 0) t.trait = TRAIT_CAUTIOUS;
                    else if (_stricmp(tok, "reckless") == 0) t.trait = TRAIT_RECKLESS;
                    else t.trait = TRAIT_BALANCED;
                }
                if (t.name[0]) {
                    g_cfg.pool[g_cfg.pool_count++] = t;
                }
            }
        }
    }
    fclose(f);

    if (g_cfg.bot_count < 1) g_cfg.bot_count = 1;
    if (g_cfg.bot_count > MAX_BOTS) g_cfg.bot_count = MAX_BOTS;
    if (g_cfg.reporter_count < 0) g_cfg.reporter_count = 0;
    if (g_cfg.reporter_count > MAX_BOTS - 2) g_cfg.reporter_count = MAX_BOTS - 2;
    if (g_cfg.escape_limit < 1) g_cfg.escape_limit = 5;
    if (g_cfg.respawn_delay_ms < 500) g_cfg.respawn_delay_ms = 500;

    if (g_cfg.gamepad.deadzone_left < 0) g_cfg.gamepad.deadzone_left = 0;
    if (g_cfg.gamepad.deadzone_left > 30000) g_cfg.gamepad.deadzone_left = 30000;
    if (g_cfg.gamepad.deadzone_right < 0) g_cfg.gamepad.deadzone_right = 0;
    if (g_cfg.gamepad.deadzone_right > 30000) g_cfg.gamepad.deadzone_right = 30000;
    if (g_cfg.gamepad.look_sensitivity < 20) g_cfg.gamepad.look_sensitivity = 20;
    if (g_cfg.gamepad.look_sensitivity > 300) g_cfg.gamepad.look_sensitivity = 300;

    /* Enforce strict 1998 rules when profile=retail is active */
    if (g_cfg.profile == PROFILE_RETAIL) {
        g_cfg.xp_curve_offline = 0;
        g_cfg.god_mode_hotkey = 0;
        g_cfg.bot_regen = BOT_REGEN_RETAIL;
        g_cfg.efny_human_kill_limit = 0;
    }

    g_mode = (g_cfg.mode == MODE_CLASSIC) ? &g_mode_classic
           : (g_cfg.mode == MODE_TDM)     ? &g_mode_tdm
           : (g_cfg.mode == MODE_EFNY)    ? &g_mode_efny
           : (g_cfg.mode == MODE_EGGS)    ? &g_mode_eggs
           : (g_cfg.mode == MODE_LMS)     ? &g_mode_lms
           : &g_mode_ffa;

    engine_apply_xp_curve(g_cfg.xp_curve_offline);

    bots_log("BOTS.DAT loaded: mode=%s, bot_count=%d, reporters=%d, kill_limit=%d, escape_limit=%d, xp=%s, max_fps=%d, pool=%d",
             g_mode->name, g_cfg.bot_count, g_cfg.reporter_count, g_cfg.kill_limit, g_cfg.escape_limit,
             g_cfg.xp_curve_offline ? "offline" : "retail", g_cfg.max_fps, g_cfg.pool_count);
}

/* Atomically update a single [settings] key in BOTS.DAT (preserves all comments & other sections). */
int config_save_setting(const char *key, const char *val) {
    if (!key || !key[0] || !val) return 0;
    FILE *in = fopen("BOTS.DAT", "r");
    if (!in) return 0;
    FILE *out = fopen("BOTS.DAT.tmp", "w");
    if (!out) {
        fclose(in);
        return 0;
    }

    char line[512];
    char section[64] = "";
    int in_settings = 0;
    int written = 0;
    while (fgets(line, sizeof(line), in)) {
        char copy[512];
        strncpy(copy, line, sizeof(copy) - 1);
        copy[sizeof(copy) - 1] = '\0';
        trim_line(copy);

        if (copy[0] == '[') {
            char *end = strchr(copy, ']');
            if (end) {
                if (in_settings && !written) {
                    fprintf(out, "%s=%s\n", key, val);
                    written = 1;
                }
                *end = '\0';
                strncpy(section, copy + 1, sizeof(section) - 1);
                section[sizeof(section) - 1] = '\0';
                in_settings = (_stricmp(section, "settings") == 0);
            }
            fputs(line, out);
            continue;
        }

        if (in_settings && copy[0] && copy[0] != ';' && copy[0] != '#') {
            char *eq = strchr(copy, '=');
            if (eq) {
                *eq = '\0';
                trim_line(copy);
                if (_stricmp(copy, key) == 0) {
                    fprintf(out, "%s=%s\n", key, val);
                    written = 1;
                    continue;
                }
            }
        }
        fputs(line, out);
    }
    if (in_settings && !written) {
        fprintf(out, "%s=%s\n", key, val);
        written = 1;
    }

    int io_err = ferror(out) || (fflush(out) != 0);
    fclose(in);
    if (fclose(out) != 0) io_err = 1;

    if (io_err || !written) {
        DeleteFileA("BOTS.DAT.tmp");
        return 0;
    }
    if (!MoveFileExA("BOTS.DAT.tmp", "BOTS.DAT", MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileA("BOTS.DAT.tmp");
        return 0;
    }
    return 1;
}
