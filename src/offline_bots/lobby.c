#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "offline_bots.h"
#include "node_campaign.h"
#include "node_terminal.h"
#include "gz_node_adapter.h"

/* ============================================================================
 * Phase 4.5A + Phase 5A: Native 1998 In-Game Lobby Hub, Unified Campaign Board
 * & Match Creator (FUN_0044bab0)
 *   - Unified Server Board (<= 16 visible rows in g_arenas[0..15]):
 *       Top slots: unlocked Campaign Ops for active class (handler host <= 8 chars)
 *       Lower slots: Free Play rooms (always keeping 36P/48P Big Team Battles)
 *   - Clears VA_LIVE_ROSTER + slot 0 PE_OFF_ARENA = 0xFF on lobby entry so
 *     FUN_00412480 never blocks smaller rooms as "This arena is full!"
 *   - Routes /campaign (/c), /freeplay (/f), /all (/a), /brief (/b), /rank (/r)
 *     through portable node_terminal_handle_cmd()
 *   - Campaign Quick-Join never mutates BOTS.DAT; applies in-memory overrides
 *   - profile=retail stays 100% pure 12-room Free Play with zero Campaign UI
 * ============================================================================ */

#define VA_CONN_MODE          0x0049DFE0
#define VA_ACTIVE_GRID_DIR    0x00741A58
#define VA_ARENAS_MAP_COUNT   0x004D4110
#define VA_ARENAS_MAP_GRIDS   0x0074CB08
#define VA_ARENAS_MAP_STRIDE  0xA8
#define VA_G_ARENAS_BASE      0x0072B5B8
#define VA_G_ARENAS_STRIDE    0xA8
#define VA_LOBBY_SEL_ARENA    0x004D418C
#define VA_LOBBY_SEL_MAP      0x004D4198
#define VA_LOBBY_SEL_MODE     0x00496360
#define VA_LOBBY_SEL_LIMIT    0x004D41AC

#define LOBBY_NUM_FREEPLAY    12
#define LOBBY_MAX_VISIBLE     16 /* Verified FUN_0040d5e0 break at VA 0x0040DC1F (local_98 == 0x11) */
#define LOBBY_MAX_ARENAS      20
#define LOBBY_MAX_CAMPAIGN    6

typedef struct {
    const char *map_short;
    const char *grid;
} LobbyMapDef;

typedef struct {
    const char *mode_short;
    const char *mode_btb;       /* Compact label for Big Team Battle rooms (<= 19 total chars) */
    uint8_t     game_type;      /* 0=FFA, 1=TDM, 2=EggStatica, 3=EFNY, 4=LMS */
    GameModeId  mode_id;
    const char *mode_str;
} LobbyModeDef;

typedef struct {
    char        name[20];
    const char *grid;
    uint8_t     game_type;
    GameModeId  mode_id;
    const char *mode_str;
    int         bot_count;      /* Combat bots */
    int         reporter_count; /* Neutral Reporter bots (1 normal, 2 for 36/48 big lobbies) */
    int         kill_limit;     /* >0 overrides kill_limit (e.g. 75/100 for big TDM) */
    int         escape_limit;   /* >0 overrides escape_limit (e.g. 12/16 for big EFNY) */
} QuickArenaDef;

typedef struct {
    int              is_campaign;
    const NodeOpDef *op;
    int              fp_idx;
} LobbyBoardSlot;

/* Aligned with retail ARENA.DAT (GRID00..GRID04) */
static const LobbyMapDef g_lobby_maps[5] = {
    { "Subway",  "GRID00" },
    { "Market",  "GRID01" },
    { "Garden",  "GRID02" },
    { "Wall St", "GRID03" },
    { "Museum",  "GRID04" },
};

static const LobbyModeDef g_lobby_modes[5] = {
    { "FFA",       "FFA",  0, MODE_FFA,  "ffa"  },
    { "TDM",       "TDM",  1, MODE_TDM,  "tdm"  },
    { "Eggs",      "Eggs", 2, MODE_EGGS, "eggs" },
    { "Escape NY", "EFNY", 3, MODE_EFNY, "efny" },
    { "Last Man",  "LMS",  4, MODE_LMS,  "lms"  },
};

static QuickArenaDef  g_quick_arenas[LOBBY_NUM_FREEPLAY];
static int            g_quick_arenas_rolled = 0;

static LobbyBoardSlot g_board_slots[LOBBY_MAX_VISIBLE];
static int            g_board_count = 0;

static int        g_lobby_launch_pending = 0;
static int        g_pending_override_valid = 0;
static GameModeId g_pending_mode = MODE_FFA;
static int        g_pending_bot_count = 0;
static int        g_pending_reporter_count = -1;
static int        g_pending_kill_limit = 0;
static int        g_pending_escape_limit = 0;
static int        g_pending_efny_human_kill_limit = -1; /* -1 = unused, >=0 overrides */
static int        g_pending_lms_lives = 0;
static int        g_pending_difficulty = -1;            /* -1 = unused, 0..3 overrides */

static void lobby_shuffle5(int perm[5], uint32_t *seed) {
    for (int i = 0; i < 5; i++) perm[i] = i;
    for (int i = 4; i > 0; i--) {
        *seed = (*seed) * 1664525u + 1013904223u;
        int j = (int)(((*seed) >> 16) % (uint32_t)(i + 1));
        int tmp = perm[i];
        perm[i] = perm[j];
        perm[j] = tmp;
    }
}

static void lobby_scale_limits(GameModeId mode_id, int bot_count,
                               int *out_kill_limit, int *out_escape_limit) {
    int total_combat = bot_count + 1; /* bots + local player */
    if (total_combat < 2) total_combat = 2;

    /* EFNY: scale escape target proportionally with player count (~1 escape per 3 combatants).
     * Native EFNY HUD displays "Godzillas Killed: X / (3 * escape_limit)":
     *   10P -> 4 escapes / 12 kills, 16P -> 6 / 18, 24P -> 8 / 24, 34P -> 12 / 36, 46P -> 16 / 48 */
    int esc = (total_combat + 2) / 3;
    if (esc < 3) esc = 3;
    if (esc > 20) esc = 20;

    int kills = 30;
    if (mode_id == MODE_TDM) {
        /* TDM: ~2 kills per combatant, rounded to nearest 5 (10P->20, 16P->35, 24P->50, 34P->70, 46P->95) */
        kills = ((total_combat * 2 + 2) / 5) * 5;
        if (kills < 20) kills = 20;
        if (kills > 100) kills = 100;
    } else {
        /* FFA: ~1.5x combatant scaling, rounded to nearest 5 (10P->20, 16P->25, 24P->35, 36P->50) */
        kills = (((total_combat + 10) + 2) / 5) * 5;
        if (kills < 15) kills = 15;
        if (kills > 60) kills = 60;
    }

    if (out_kill_limit)   *out_kill_limit   = kills;
    if (out_escape_limit) *out_escape_limit = esc;
}

static void lobby_roll_quick_arenas_once(void) {
    if (g_quick_arenas_rolled) return;
    g_quick_arenas_rolled = 1;

    uint32_t seed = GetTickCount() ^ (GetCurrentProcessId() * 2654435761u);
    int perm_a[5], perm_b[5];
    lobby_shuffle5(perm_a, &seed);
    /* Roll a second permutation with zero (map, mode) collisions against perm_a (derangement) */
    for (int tries = 0; tries < 32; tries++) {
        lobby_shuffle5(perm_b, &seed);
        int clash = 0;
        for (int i = 0; i < 5; i++) {
            if (perm_b[i] == perm_a[i]) { clash = 1; break; }
        }
        if (!clash) break;
    }
    for (int i = 0; i < 5; i++) {
        if (perm_b[i] == perm_a[i]) perm_b[i] = (perm_a[i] + 1) % 5;
    }

    for (int i = 0; i < 10; i++) {
        int mi = i % 5;
        int map_idx = (i < 5) ? perm_a[mi] : perm_b[mi];
        const LobbyMapDef  *mp = &g_lobby_maps[map_idx];
        const LobbyModeDef *md = &g_lobby_modes[mi];
        seed = seed * 1664525u + 1013904223u;
        int bots;
        if (md->mode_id == MODE_TDM || md->mode_id == MODE_EGGS || md->mode_id == MODE_EFNY) {
            /* Team modes: odd bot count in 9..23 so bots + local player = exact even 5v5..12v12 */
            bots = 9 + 2 * (int)((seed >> 16) % 8u);
        } else {
            bots = 8 + (int)((seed >> 16) % 17u); /* 8..24 bots for FFA / LMS */
        }

        snprintf(g_quick_arenas[i].name, sizeof(g_quick_arenas[i].name),
                 "%s - %s", mp->map_short, md->mode_short);
        g_quick_arenas[i].grid           = mp->grid;
        g_quick_arenas[i].game_type      = md->game_type;
        g_quick_arenas[i].mode_id        = md->mode_id;
        g_quick_arenas[i].mode_str       = md->mode_str;
        int k_lim = 30, e_lim = 5;
        lobby_scale_limits(md->mode_id, bots, &k_lim, &e_lim);
        g_quick_arenas[i].bot_count      = bots;
        g_quick_arenas[i].reporter_count = (md->mode_id == MODE_TDM || md->mode_id == MODE_EGGS || md->mode_id == MODE_EFNY) ? 1 : 0;
        g_quick_arenas[i].kill_limit     = k_lim;
        g_quick_arenas[i].escape_limit   = e_lim;
    }

    /* Bonus Big Team Battle lobbies (exact 36 and 48 total people including 2 Reporters!):
     *   #11: 33 combat bots + you = 17v17 (34) + 2 Reporters = 36 total
     *   #12: 45 combat bots + you = 23v23 (46) + 2 Reporters = 48 total */
    static const int team_modes[3]   = { 1, 2, 3 };   /* TDM, Eggs, Escape NY */
    static const int big_combat[2]   = { 33, 45 };    /* 17v17 and 23v23 */
    static const int big_total[2]    = { 36, 48 };    /* combat + you + 2 Reporters */
    static const int big_kills[2]    = { 75, 100 };
    static const int big_escapes[2]  = { 12, 16 };    /* 36 kills & 48 kills in native EFNY HUD */
    int big_maps[5];
    lobby_shuffle5(big_maps, &seed);
    for (int k = 0; k < 2; k++) {
        int slot = 10 + k;
        seed = seed * 1664525u + 1013904223u;
        int tm_idx = team_modes[(int)((seed >> 16) % 3u)];
        const LobbyMapDef  *mp = &g_lobby_maps[big_maps[k]];
        const LobbyModeDef *md = &g_lobby_modes[tm_idx];

        /* Compact mode_btb ("EFNY") keeps max length <= 15 chars ("Wall St EFNY 48") */
        snprintf(g_quick_arenas[slot].name, sizeof(g_quick_arenas[slot].name),
                 "%s %s %d", mp->map_short, md->mode_btb, big_total[k]);
        g_quick_arenas[slot].grid           = mp->grid;
        g_quick_arenas[slot].game_type      = md->game_type;
        g_quick_arenas[slot].mode_id        = md->mode_id;
        g_quick_arenas[slot].mode_str       = md->mode_str;
        g_quick_arenas[slot].bot_count      = big_combat[k];
        g_quick_arenas[slot].reporter_count = 2;
        g_quick_arenas[slot].kill_limit     = big_kills[k];
        g_quick_arenas[slot].escape_limit   = big_escapes[k];
    }
}

static void lobby_set_active_grid(const char *grid) {
    if (!grid || !grid[0]) return;
    node_strlcpy((char *)VA_ACTIVE_GRID_DIR, grid, 32);
}

static const char *mode_id_to_str(GameModeId m) {
    switch (m) {
        case MODE_TDM:     return "tdm";
        case MODE_EFNY:    return "efny";
        case MODE_EGGS:    return "eggs";
        case MODE_LMS:     return "lms";
        case MODE_CLASSIC: return "classic";
        default:           return "ffa";
    }
}

static GameModeId game_type_to_mode(int gt) {
    switch (gt) {
        case 1: return MODE_TDM;
        case 2: return MODE_EGGS;
        case 3: return MODE_EFNY;
        case 4: return MODE_LMS;
        default: return MODE_FFA;
    }
}

static GameModeId mode_str_to_id(const char *s) {
    if (!s) return MODE_FFA;
    if (_stricmp(s, "tdm") == 0)     return MODE_TDM;
    if (_stricmp(s, "efny") == 0)    return MODE_EFNY;
    if (_stricmp(s, "eggs") == 0)    return MODE_EGGS;
    if (_stricmp(s, "lms") == 0)     return MODE_LMS;
    if (_stricmp(s, "classic") == 0) return MODE_CLASSIC;
    return MODE_FFA;
}

static void write_arena_slot(int slot, uint8_t game_type, const char *name,
                             const char *host_name, int max_p) {
    if (slot < 0 || slot >= LOBBY_MAX_ARENAS) return;
    if (max_p < 2) max_p = 2;
    if (max_p > 50) max_p = 50;

    uint8_t *a = (uint8_t *)VA_G_ARENAS_BASE + slot * VA_G_ARENAS_STRIDE;
    memset(a, 0, VA_G_ARENAS_STRIDE);
    *(int16_t *)(a + 0x00) = (int16_t)(slot + 1);    /* arena_id != -1 */
    *(uint8_t *)(a + 0x02) = 1;                      /* active */
    *(uint8_t *)(a + 0x03) = game_type;
    node_strlcpy((char *)(a + 0x04), name, 20);      /* <= 19 chars + NUL */
    *(uint8_t *)(a + 0x22) = (uint8_t)max_p;         /* max_players >= 2 (FUN_00412480) */
    *(int32_t *)(a + 0x3C) = 0;                      /* lms_timer = 0 (joinable) */
    node_strlcpy((char *)(a + 0x62), host_name, 9);  /* <= 8 visible chars (FUN_0040d5e0) */
    *(int32_t *)(a + 0x7C) = 0;                      /* private_type = Public */
    *(int32_t *)(a + 0x8C) = 0;                      /* level_bracket = 0 */
    *(int32_t *)(a + 0x90) = 0;                      /* table_id = 0 (Public) */
}

static void clear_arena_slot(int slot) {
    if (slot < 0 || slot >= LOBBY_MAX_ARENAS) return;
    uint8_t *a = (uint8_t *)VA_G_ARENAS_BASE + slot * VA_G_ARENAS_STRIDE;
    memset(a, 0, VA_G_ARENAS_STRIDE);
    *(int16_t *)(a + 0x00) = -1; /* Verified FUN_0040c170 checks arena_id != -1 && active != 0 */
    *(uint8_t *)(a + 0x02) = 0;
}

static void append_freeplay_slot(int fp_idx) {
    if (g_board_count >= LOBBY_MAX_VISIBLE || fp_idx < 0 || fp_idx >= LOBBY_NUM_FREEPLAY) return;
    const QuickArenaDef *qa = &g_quick_arenas[fp_idx];
    int max_p = qa->bot_count + qa->reporter_count + 1;

    g_board_slots[g_board_count].is_campaign = 0;
    g_board_slots[g_board_count].op          = NULL;
    g_board_slots[g_board_count].fp_idx      = fp_idx;
    write_arena_slot(g_board_count, qa->game_type, qa->name, "Offline", max_p);
    g_board_count++;
}

void lobby_refresh_board(void) {
    lobby_roll_quick_arenas_once();

    g_board_count = 0;
    memset(g_board_slots, 0, sizeof(g_board_slots));

    engine_arena_write_begin();

    if (!gz_node_is_enabled()) {
        /* Retail preservation profile: pure 12-room Free Play board */
        for (int i = 0; i < LOBBY_NUM_FREEPLAY; i++) {
            append_freeplay_slot(i);
        }
    } else {
        int role = 0;
        uint8_t *ch = *(uint8_t **)VA_CHAR_PTR;
        if (ch) {
            role = *(int32_t *)(ch + 0x7C);
            if (role < 0 || role > 3) role = 0;
        }

        const NodeFactionDef *fac = node_campaign_find_faction(role);
        const char *handler = (fac && fac->handler[0]) ? fac->handler : "Command";

        const NodeOpDef *avail_ops[LOBBY_MAX_CAMPAIGN];
        int num_ops = node_campaign_get_available_ops(role, avail_ops, LOBBY_MAX_CAMPAIGN);
        NodeBoardFilter filt = node_campaign_get_board_filter();

        /* Auto-fallback to Unified/Free Play if Campaign-only view has 0 ops for active class */
        if (filt == NODE_BOARD_CAMPAIGN && num_ops == 0) {
            filt = NODE_BOARD_FREEPLAY;
        }

        if (filt == NODE_BOARD_ALL || filt == NODE_BOARD_CAMPAIGN) {
            for (int i = 0; i < num_ops && g_board_count < LOBBY_MAX_VISIBLE; i++) {
                const NodeOpDef *op = avail_ops[i];
                int max_p = op->bot_count + op->support_count + 1;
                g_board_slots[g_board_count].is_campaign = 1;
                g_board_slots[g_board_count].op          = op;
                g_board_slots[g_board_count].fp_idx      = -1;
                write_arena_slot(g_board_count, (uint8_t)op->game_type, op->name, handler, max_p);
                g_board_count++;
            }
        }

        if (filt == NODE_BOARD_ALL) {
            int rem = LOBBY_MAX_VISIBLE - g_board_count;
            if (rem >= LOBBY_NUM_FREEPLAY) {
                for (int i = 0; i < LOBBY_NUM_FREEPLAY; i++) {
                    append_freeplay_slot(i);
                }
            } else if (rem >= 2) {
                /* Always preserve the 2 Big Team Battle rooms (slots 10..11) at the end */
                int reg_cnt = rem - 2;
                for (int i = 0; i < reg_cnt && i < 10; i++) {
                    append_freeplay_slot(i);
                }
                append_freeplay_slot(10);
                append_freeplay_slot(11);
            } else {
                for (int i = 0; i < rem; i++) {
                    append_freeplay_slot(i);
                }
            }
        } else if (filt == NODE_BOARD_FREEPLAY) {
            for (int i = 0; i < LOBBY_NUM_FREEPLAY; i++) {
                append_freeplay_slot(i);
            }
        }
    }

    for (int i = g_board_count; i < LOBBY_MAX_ARENAS; i++) {
        clear_arena_slot(i);
    }

    engine_arena_write_end();

    /* Reset selection cursor unconditionally so it never points at a cleared slot */
    *(int32_t *)VA_LOBBY_SEL_ARENA = 0;
}

void lobby_on_enter(void) {
    g_lobby_launch_pending = 0;
    g_pending_override_valid = 0;
    node_campaign_clear_active();

    /* Clear stale VA_LIVE_ROSTER from prior matches so FUN_00412480 never rejects
     * smaller Campaign rooms as "This arena is full!" */
    bots_clear_roster();
    *(int16_t *)((uint8_t *)VA_LIVE_ROSTER + PE_OFF_ARENA) = 0xFF;

    bots_load_config();
    lobby_refresh_board();

    const char *diff = (g_cfg.difficulty == DIFF_EASY) ? "easy" :
                       (g_cfg.difficulty == DIFF_HARD) ? "hard" :
                       (g_cfg.difficulty == DIFF_VETERAN) ? "veteran" : "normal";
    const char *prof = (g_cfg.profile == PROFILE_RETAIL) ? "retail" : "enhanced";

    if (gz_node_is_enabled()) {
        gz_node_on_lobby_enter();
    } else {
        char msg[96];
        snprintf(msg, sizeof(msg), "Offline Lobby: bots=%d diff=%s prof=%s (/help for cmds)",
                 g_cfg.bot_count, diff, prof);
        bots_hud_msg(msg);
    }

    bots_log("Lobby entered: populated %d visible rooms (bots=%d, diff=%s, profile=%s)",
             g_board_count, g_cfg.bot_count, diff, prof);
}

int lobby_take_launch_pending(void) {
    if (!g_lobby_launch_pending) return 0;
    g_lobby_launch_pending = 0;
    return 1;
}

void lobby_on_quick_join(void) {
    int idx = *(int32_t *)VA_LOBBY_SEL_ARENA;
    if (idx < 0 || idx >= g_board_count) return;

    const LobbyBoardSlot *bs = &g_board_slots[idx];
    if (bs->is_campaign && bs->op && gz_node_is_enabled()) {
        const NodeOpDef *op = bs->op;
        GameModeId mid = mode_str_to_id(op->mode_str);
        lobby_set_active_grid(op->map_id);

        g_pending_override_valid        = 1;
        g_pending_mode                  = mid;
        g_pending_bot_count             = op->bot_count;
        g_pending_reporter_count        = op->support_count;
        g_pending_kill_limit            = (mid == MODE_FFA || mid == MODE_TDM) ? op->limit_primary : 0;
        g_pending_escape_limit          = (mid == MODE_EFNY) ? op->limit_primary : 0;
        g_pending_efny_human_kill_limit = (mid == MODE_EFNY) ? op->limit_secondary : -1;
        g_pending_lms_lives             = (mid == MODE_LMS) ? op->limit_primary : 0;
        g_pending_difficulty            = op->difficulty;

        node_campaign_begin_op(op);
        /* Campaign Ops strictly keep overrides in-memory (BOTS.DAT untouched!) */
        bots_log("Lobby Campaign Join: slot=%d (%s) -> op=%s grid=%s mode=%s combat=%d rep=%d lim=%d diff=%d",
                 idx, op->name, op->id, op->map_id, op->mode_str, op->bot_count,
                 op->support_count, op->limit_primary, op->difficulty);
        return;
    }

    int fp_idx = bs->fp_idx;
    if (fp_idx < 0 || fp_idx >= LOBBY_NUM_FREEPLAY) return;

    node_campaign_clear_active();
    const QuickArenaDef *qa = &g_quick_arenas[fp_idx];
    lobby_set_active_grid(qa->grid);
    g_pending_override_valid        = 1;
    g_pending_mode                  = qa->mode_id;
    g_pending_bot_count             = qa->bot_count;
    g_pending_reporter_count        = qa->reporter_count;
    g_pending_kill_limit            = qa->kill_limit;
    g_pending_escape_limit          = qa->escape_limit;
    g_pending_efny_human_kill_limit = -1;
    g_pending_lms_lives             = 0;
    g_pending_difficulty            = -1;

    config_save_setting("mode", qa->mode_str);
    char nbuf[16];
    snprintf(nbuf, sizeof(nbuf), "%d", qa->bot_count);
    config_save_setting("bot_count", nbuf);
    snprintf(nbuf, sizeof(nbuf), "%d", qa->reporter_count);
    config_save_setting("reporter_count", nbuf);
    if (qa->kill_limit > 0) {
        snprintf(nbuf, sizeof(nbuf), "%d", qa->kill_limit);
        config_save_setting("kill_limit", nbuf);
    }
    if (qa->escape_limit > 0) {
        snprintf(nbuf, sizeof(nbuf), "%d", qa->escape_limit);
        config_save_setting("escape_limit", nbuf);
    }
    bots_log("Lobby Quick-Join: slot=%d (%s) -> grid=%s mode=%s combat=%d rep=%d kill_lim=%d esc_lim=%d",
             idx, qa->name, qa->grid, qa->mode_str, qa->bot_count, qa->reporter_count,
             qa->kill_limit, qa->escape_limit);
}

void lobby_on_create_arena(void) {
    node_campaign_clear_active();

    int map_idx = *(int32_t *)VA_LOBBY_SEL_MAP;
    int map_count = *(int32_t *)VA_ARENAS_MAP_COUNT;
    if (map_count <= 0 || map_count > 20) map_count = 5;
    if (map_idx < 0 || map_idx >= map_count) map_idx = 0;

    const char *grid = (const char *)((uint8_t *)VA_ARENAS_MAP_GRIDS + map_idx * VA_ARENAS_MAP_STRIDE);
    if (grid[0] != '\0') {
        lobby_set_active_grid(grid);
    }

    int gt = *(int32_t *)VA_LOBBY_SEL_MODE;
    if (gt < 0 || gt > 4) gt = 0;
    int lim = *(int32_t *)VA_LOBBY_SEL_LIMIT;

    GameModeId m = game_type_to_mode(gt);
    const char *mstr = mode_id_to_str(m);

    g_pending_override_valid        = 1;
    g_pending_mode                  = m;
    g_pending_bot_count             = 0;
    g_pending_reporter_count        = -1;
    g_pending_kill_limit            = 0;
    g_pending_escape_limit          = 0;
    g_pending_efny_human_kill_limit = -1;
    g_pending_lms_lives             = 0;
    g_pending_difficulty            = -1;

    config_save_setting("mode", mstr);
    char nbuf[16];
    if ((m == MODE_FFA || m == MODE_TDM) && lim >= 5 && lim <= 200) {
        g_pending_kill_limit = lim;
        snprintf(nbuf, sizeof(nbuf), "%d", lim);
        config_save_setting("kill_limit", nbuf);
    } else if (m == MODE_EFNY && lim >= 1 && lim <= 50) {
        g_pending_escape_limit = lim;
        snprintf(nbuf, sizeof(nbuf), "%d", lim);
        config_save_setting("escape_limit", nbuf);
    } else if (m == MODE_LMS && lim >= 1 && lim <= 20) {
        g_pending_lms_lives = lim;
        snprintf(nbuf, sizeof(nbuf), "%d", lim);
        config_save_setting("lms_lives", nbuf);
    }

    g_lobby_launch_pending = 1;
    bots_log("Lobby Create Match: map_idx=%d grid=%s mode=%s limit=%d",
             map_idx, (const char *)VA_ACTIVE_GRID_DIR, mstr, lim);
}

void lobby_apply_pending_overrides(void) {
    if (!g_pending_override_valid) return;
    g_cfg.mode = g_pending_mode;
    switch (g_cfg.mode) {
        case MODE_TDM:     g_mode = &g_mode_tdm;     break;
        case MODE_EFNY:    g_mode = &g_mode_efny;    break;
        case MODE_EGGS:    g_mode = &g_mode_eggs;    break;
        case MODE_LMS:     g_mode = &g_mode_lms;     break;
        case MODE_CLASSIC: g_mode = &g_mode_classic; break;
        default:           g_mode = &g_mode_ffa;     break;
    }

    if (g_pending_reporter_count >= 0) {
        int rc = g_pending_reporter_count;
        if (rc > MAX_BOTS - 2) rc = MAX_BOTS - 2;
        g_cfg.reporter_count = rc;
    }
    if (g_pending_bot_count > 0) {
        int bc = g_pending_bot_count;
        int max_c = MAX_BOTS - (g_cfg.reporter_count > 0 ? g_cfg.reporter_count : 0);
        if (max_c < 1) max_c = 1;
        if (bc > max_c) bc = max_c;
        g_cfg.bot_count = bc;
    }
    if (g_pending_kill_limit > 0)            g_cfg.kill_limit            = g_pending_kill_limit;
    if (g_pending_escape_limit > 0)          g_cfg.escape_limit          = g_pending_escape_limit;
    if (g_pending_efny_human_kill_limit >= 0) g_cfg.efny_human_kill_limit = g_pending_efny_human_kill_limit;
    if (g_pending_lms_lives > 0)             g_cfg.lms_lives             = g_pending_lms_lives;
    if (g_pending_difficulty >= 0 && g_pending_difficulty <= 3) {
        g_cfg.difficulty = (BotDifficulty)g_pending_difficulty;
    }

    g_pending_override_valid        = 0;
    g_pending_difficulty            = -1;
    g_pending_efny_human_kill_limit = -1;
}

int lobby_handle_slash_cmd(const char *raw_line, int raw_len) {
    if (!raw_line || raw_len < 2 || raw_line[0] != '/') return 0;

    if (gz_node_is_enabled() && node_terminal_handle_cmd(raw_line, raw_len)) {
        return 1;
    }

    char buf[128];
    int n = raw_len;
    if (n > (int)sizeof(buf) - 1) n = (int)sizeof(buf) - 1;
    memcpy(buf, raw_line, (size_t)n);
    buf[n] = '\0';
    while (n > 0 && (buf[n - 1] == ' ' || buf[n - 1] == '\r' || buf[n - 1] == '\n' || buf[n - 1] == '\t')) {
        buf[--n] = '\0';
    }

    /* Split command and optional argument */
    char *cmd = buf + 1;
    char *arg = strchr(cmd, ' ');
    if (arg) {
        *arg = '\0';
        arg++;
        while (*arg == ' ') arg++;
    } else {
        arg = "";
    }

    if (_stricmp(cmd, "help") == 0 || _stricmp(cmd, "h") == 0) {
        if (gz_node_is_enabled()) {
            bots_hud_msg("Campaign: /all(/a), /campaign(/c), /freeplay(/f), /brief(/b), /rank(/r)");
            bots_hud_msg("Match: /bots <1-48>, /diff <easy|normal|hard>, /profile <retail|enhanced>, /mode");
        } else {
            bots_hud_msg("Lobby: /bots <1-48>, /diff <easy|normal|hard>, /profile <retail|enhanced>, /mode");
        }
        return 1;
    }
    if (_stricmp(cmd, "bots") == 0) {
        if (!gz_node_can_refresh_board()) {
            bots_hud_msg("Return to Match Listing before changing bots.");
            return 1;
        }
        int v = atoi(arg);
        if (v < 1 || v > 48) {
            bots_hud_msg("Usage: /bots <1-48>");
            return 1;
        }
        char nbuf[16];
        snprintf(nbuf, sizeof(nbuf), "%d", v);
        g_cfg.bot_count = v;
        for (int i = 0; i < LOBBY_NUM_FREEPLAY; i++) {
            g_quick_arenas[i].bot_count = v;
            lobby_scale_limits(g_quick_arenas[i].mode_id, v,
                               &g_quick_arenas[i].kill_limit,
                               &g_quick_arenas[i].escape_limit);
        }
        config_save_setting("bot_count", nbuf);
        lobby_refresh_board();
        char msg[96];
        snprintf(msg, sizeof(msg), "Offline Bot Count set to %d (saved to BOTS.DAT).", v);
        bots_hud_msg(msg);
        return 1;
    }
    if (_stricmp(cmd, "diff") == 0 || _stricmp(cmd, "difficulty") == 0) {
        if (_stricmp(arg, "easy") == 0)        g_cfg.difficulty = DIFF_EASY;
        else if (_stricmp(arg, "normal") == 0) g_cfg.difficulty = DIFF_NORMAL;
        else if (_stricmp(arg, "hard") == 0)   g_cfg.difficulty = DIFF_HARD;
        else {
            bots_hud_msg("Usage: /diff <easy|normal|hard>");
            return 1;
        }
        const char *ds = (g_cfg.difficulty == DIFF_EASY) ? "easy" :
                         (g_cfg.difficulty == DIFF_HARD) ? "hard" : "normal";
        config_save_setting("difficulty", ds);
        char msg[96];
        snprintf(msg, sizeof(msg), "Offline Difficulty set to %s (saved to BOTS.DAT).", ds);
        bots_hud_msg(msg);
        return 1;
    }
    if (_stricmp(cmd, "profile") == 0) {
        if (!gz_node_can_refresh_board()) {
            bots_hud_msg("Return to Match Listing before changing profile.");
            return 1;
        }
        if (_stricmp(arg, "retail") == 0)        config_save_setting("profile", "retail");
        else if (_stricmp(arg, "enhanced") == 0) config_save_setting("profile", "enhanced");
        else {
            bots_hud_msg("Usage: /profile <retail|enhanced>");
            return 1;
        }
        bots_load_config();
        lobby_refresh_board();
        char msg[96];
        snprintf(msg, sizeof(msg), "Ruleset Profile set to %s (saved to BOTS.DAT).",
                 g_cfg.profile == PROFILE_RETAIL ? "retail" : "enhanced");
        bots_hud_msg(msg);
        return 1;
    }
    if (_stricmp(cmd, "mode") == 0) {
        const char *mstr = NULL;
        GameModeId mid = MODE_FFA;
        if (_stricmp(arg, "ffa") == 0)          { mstr = "ffa";     mid = MODE_FFA; }
        else if (_stricmp(arg, "tdm") == 0)     { mstr = "tdm";     mid = MODE_TDM; }
        else if (_stricmp(arg, "efny") == 0)    { mstr = "efny";    mid = MODE_EFNY; }
        else if (_stricmp(arg, "eggs") == 0)    { mstr = "eggs";    mid = MODE_EGGS; }
        else if (_stricmp(arg, "lms") == 0)     { mstr = "lms";     mid = MODE_LMS; }
        else if (_stricmp(arg, "classic") == 0) { mstr = "classic"; mid = MODE_CLASSIC; }
        else {
            bots_hud_msg("Usage: /mode <ffa|tdm|efny|eggs|lms|classic>");
            return 1;
        }
        g_cfg.mode = mid;
        config_save_setting("mode", mstr);
        char msg[96];
        snprintf(msg, sizeof(msg), "Default Mode set to %s (saved to BOTS.DAT).", mstr);
        bots_hud_msg(msg);
        return 1;
    }
    return 0;
}
