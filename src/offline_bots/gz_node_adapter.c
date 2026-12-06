#include <stdio.h>
#include <string.h>
#include "offline_bots.h"
#include "node_campaign.h"
#include "gz_node_adapter.h"

/* ============================================================================
 * Thin Godzilla Online v0.71 Adapter -> Portable GameStorm Node Core
 * ============================================================================ */

#define VA_LOBBY_SCREEN_ID  0x004D4188 /* 1=Match Listing, 2=Match Detail */
#define VA_GOD_MODE_FLAG    0x0076CA30 /* int32: 1=God Mode + Infinite Ammo */

static uint32_t g_op_start_ms = 0;

static void gz_host_print(const char *msg) {
    if (msg && msg[0]) {
        bots_hud_msg(msg);
    }
}

static void gz_host_log(const char *msg) {
    if (msg && msg[0]) {
        bots_log("%s", msg);
    }
}

static int gz_host_get_active_char(char *out_name, size_t name_sz, int *out_faction, int *out_level) {
    uint8_t *ch = *(uint8_t **)VA_CHAR_PTR;
    if (!ch) return 0;
    if (out_name && name_sz > 0) {
        const char *raw = (const char *)(ch + 0x00);
        node_strlcpy(out_name, (raw[0] != '\0') ? raw : "Player", name_sz);
    }
    if (out_faction) {
        int r = *(int32_t *)(ch + 0x7C);
        if (r < 0 || r > 3) r = 0;
        *out_faction = r;
    }
    if (out_level) {
        int lvl = *(int32_t *)(ch + 0x6C);
        if (lvl < 1) lvl = 1;
        *out_level = lvl;
    }
    return 1;
}

static void gz_host_award_bonus_xp(int bonus_xp) {
    if (bonus_xp > 0) {
        bots_award_player_bonus_xp(bonus_xp);
    }
}

static void gz_host_set_rank_title(const char *title) {
    uint8_t *ch = *(uint8_t **)VA_CHAR_PTR;
    if (!ch || !title || !title[0]) return;
    /* Verified FUN_00407080 (VA 0x00407080 / raw 0x006480) locks state 2 and
     * serializes ch+0x28 (32 bytes) -> CHAR.BIN +0xC8 with FUN_00412760 checksums. */
    engine_lock_state(2);
    memset(ch + 0x28, 0, 32);
    node_strlcpy((char *)(ch + 0x28), title, 32);
    engine_unlock_state(2);
    bots_log("NodeAdapter: updated CharStruct+0x28 Rank Title -> '%s'", (const char *)(ch + 0x28));
}

static void gz_host_refresh_board(void) {
    lobby_refresh_board();
}

int gz_node_can_refresh_board(void) {
    /* Screen 2 (Match Detail) holds mode-specific team hotspots tied to VA_LOBBY_SEL_ARENA */
    return (*(int32_t *)VA_LOBBY_SCREEN_ID != 2);
}

int gz_node_is_enabled(void) {
    return (bots_is_offline_mode() && g_cfg.profile == PROFILE_ENHANCED);
}

void gz_node_init(void) {
    static const NodeHostVTable k_gz_host = {
        gz_host_print,
        gz_host_log,
        gz_host_get_active_char,
        gz_host_award_bonus_xp,
        gz_host_set_rank_title,
        gz_host_refresh_board,
        gz_node_can_refresh_board
    };
    g_op_start_ms = 0;
    node_campaign_init(&k_gz_host, "OPS.DAT", "CAMPAIGN.DAT");
}

void gz_node_on_lobby_enter(void) {
    if (!gz_node_is_enabled()) return;

    char cname[32];
    int fid = 0, lvl = 1;
    if (!gz_host_get_active_char(cname, sizeof(cname), &fid, &lvl)) return;

    char msg[NODE_MAX_LINE_CHARS + 1];
    if (node_campaign_take_pending_debrief(cname, fid, msg, sizeof(msg))) {
        bots_hud_msg(msg);
        return;
    }

    node_campaign_format_greeting(msg, sizeof(msg));
    if (msg[0]) {
        bots_hud_msg(msg);
    }
}

void gz_node_on_match_start(void) {
    if (!gz_node_is_enabled() || !node_campaign_is_active()) {
        g_op_start_ms = 0;
        return;
    }

    g_op_start_ms = bots_now_ms();
    /* Enforce fair Campaign medals: God Mode strictly OFF during Campaign Ops */
    *(int32_t *)VA_GOD_MODE_FLAG = 0;

    const NodeOpDef *op = node_campaign_active_op();
    if (op) {
        char raw_msg[160];
        char msg[NODE_MAX_LINE_CHARS + 1];
        if (op->brief1[0]) {
            snprintf(raw_msg, sizeof(raw_msg), "OP %s: %s", op->name, op->brief1);
        } else {
            snprintf(raw_msg, sizeof(raw_msg), "Campaign Op started: %s", op->name);
        }
        node_strlcpy(msg, raw_msg, sizeof(msg));
        bots_hud_msg(msg);
        bots_log("NodeAdapter: started Campaign Op '%s' (map=%s mode=%s diff=%d bots=%d rep=%d)",
                 op->id, op->map_id, op->mode_str, op->difficulty, op->bot_count, op->support_count);
    }
}

void gz_node_on_match_end(void) {
    if (!gz_node_is_enabled() || !node_campaign_is_active()) {
        node_campaign_clear_active();
        g_op_start_ms = 0;
        return;
    }

    uint8_t *arena = *(uint8_t **)VA_ARENA_STATE_PTR;
    uint8_t *pctx  = *(uint8_t **)VA_PLAYER_CTX_PTR;
    uint8_t *sc    = *(uint8_t **)VA_SCORE_PTR;

    uint32_t winner_code = arena ? *(uint32_t *)(arena + 0x88) : 0u;
    int local_team = pctx ? *(int32_t *)(pctx + 0xD4) : 1;

    int won = 0;
    if (g_cfg.mode == MODE_TDM || g_cfg.mode == MODE_EFNY || g_cfg.mode == MODE_EGGS) {
        if ((winner_code == 3u && local_team == 1) || (winner_code == 4u && local_team == 2)) {
            won = 1;
        }
    } else if (arena && pctx) {
        uint16_t winner_id = *(uint16_t *)(arena + 0x44);
        uint32_t local_id  = *(uint32_t *)(pctx + 0x1C);
        if (winner_id != 0 && (uint32_t)winner_id == (local_id & 0xFFFFu)) {
            won = 1;
        }
    }

    NodeMatchReport rep;
    memset(&rep, 0, sizeof(rep));
    rep.won                 = won;
    rep.is_draw             = (winner_code == 0u);
    rep.objective_completed = bots_was_natural_win();
    rep.player_kills        = sc ? *(int32_t *)(sc + 0x94) : bots_get_local_player_kills();
    rep.player_deaths       = sc ? *(int32_t *)(sc + 0x90) : 0;
    rep.player_score        = sc ? *(int32_t *)(sc + 0x84) : bots_get_local_player_score();
    rep.escapes_against     = (g_cfg.mode == MODE_EFNY) ? efny_get_escaped_count() : 0;
    rep.duration_s          = (g_op_start_ms != 0) ? ((bots_now_ms() - g_op_start_ms) / 1000u) : 0u;

    char summary[NODE_MAX_LINE_CHARS + 1];
    summary[0] = '\0';
    if (node_campaign_finish_match(&rep, summary, sizeof(summary)) && summary[0]) {
        bots_hud_msg(summary);
    }
    g_op_start_ms = 0;
}
