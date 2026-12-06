#include "offline_bots.h"
#include <stdio.h>
#include <stdlib.h>

static uint32_t g_next_global_chat_ms = 0;

void chatter_reset(void) {
    g_next_global_chat_ms = 0;
}

static int can_speak(BotSlot *b, uint32_t now_ms) {
    if (!g_cfg.chatter || !b) return 0;
    if ((int32_t)(now_ms - g_next_global_chat_ms) < 0) return 0;
    if ((int32_t)(now_ms - b->next_chatter_ms) < 0) return 0;
    return 1;
}

static void emit_line(BotSlot *b, const char *line, uint32_t now_ms) {
    char buf[120];
    snprintf(buf, sizeof(buf), "%s: %s", b->name, line);
    bots_hud_msg(buf);
    g_next_global_chat_ms = now_ms + 8000;  /* 8s global cooldown */
    b->next_chatter_ms    = now_ms + 30000; /* 30s per-bot cooldown */
}

void chatter_on_kill(int killer_idx, const char *victim_name, uint32_t now_ms) {
    if (killer_idx < 0 || killer_idx >= g_num_bots) return;
    BotSlot *b = &g_bots[killer_idx];
    if (!can_speak(b, now_ms)) return;
    if ((rand() % 3) != 0) return; /* ~33% chance on eligible kill */

    static const char *const k_soldier[4] = {
        "Target neutralized.",
        "Scratch one!",
        "Clear the sector!",
        "Got 'em!"
    };
    static const char *const k_sci[3] = {
        "Fascinating specimen!",
        "High voltage works every time.",
        "Logged for research."
    };
    static const char *const k_godzilla[3] = {
        "SKREEEONK!",
        "*roars triumphantly*",
        "Rawr!"
    };

    (void)victim_name;
    const char *msg;
    if (b->role == 3)      msg = k_godzilla[rand() % 3];
    else if (b->role == 1) msg = k_sci[rand() % 3];
    else                   msg = k_soldier[rand() % 4];
    emit_line(b, msg, now_ms);
}

void chatter_on_callout(int bot_idx, int kind, uint32_t now_ms) {
    if (bot_idx < 0 || bot_idx >= g_num_bots) return;
    BotSlot *b = &g_bots[bot_idx];
    if (!can_speak(b, now_ms)) return;

    if (kind == 0) {
        static const char *const c_backup[2] = { "Need backup!", "Taking fire here!" };
        emit_line(b, c_backup[rand() % 2], now_ms);
    } else if (kind == 1) {
        static const char *const c_push[2] = { "Moving up!", "Pushing forward!" };
        emit_line(b, c_push[rand() % 2], now_ms);
    } else if (kind == 2 && b->role == 2) {
        static const char *const c_film[2] = { "Live from Manhattan!", "Rolling tape on the action!" };
        emit_line(b, c_film[rand() % 2], now_ms);
    }
}
