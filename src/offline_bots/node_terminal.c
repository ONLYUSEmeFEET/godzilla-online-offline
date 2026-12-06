#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "node_campaign.h"
#include "node_terminal.h"

/* ============================================================================
 * Portable GameStorm Offline Node Core - Lobby Terminal Router
 * ============================================================================ */

static void term_print(const char *msg) {
    const NodeHostVTable *h = node_campaign_host();
    if (h && h->print_line && msg && msg[0]) {
        char safe[NODE_MAX_LINE_CHARS + 1];
        node_strlcpy(safe, msg, sizeof(safe));
        h->print_line(safe);
    }
}

int node_terminal_handle_cmd(const char *raw_line, int raw_len) {
    const NodeHostVTable *h = node_campaign_host();
    if (!h || !raw_line || raw_len < 2 || raw_line[0] != '/') return 0;

    char buf[128];
    int n = raw_len;
    if (n > (int)sizeof(buf) - 1) n = (int)sizeof(buf) - 1;
    memcpy(buf, raw_line, (size_t)n);
    buf[n] = '\0';
    while (n > 0 && (buf[n - 1] == ' ' || buf[n - 1] == '\r' || buf[n - 1] == '\n' || buf[n - 1] == '\t')) {
        buf[--n] = '\0';
    }

    char *cmd = buf + 1;
    char *arg = strchr(cmd, ' ');
    if (arg) {
        *arg = '\0';
        arg++;
        while (*arg == ' ') arg++;
    } else {
        arg = "";
    }

    if (_stricmp(cmd, "campaign") == 0 || _stricmp(cmd, "c") == 0) {
        if (h->can_refresh_board && !h->can_refresh_board()) {
            term_print("Return to Match Listing before switching view.");
            return 1;
        }
        char cname[32];
        int fid = 0, lvl = 1;
        if (h->get_active_char && h->get_active_char(cname, sizeof(cname), &fid, &lvl)) {
            if (node_campaign_count_ops_for_faction(fid) <= 0) {
                term_print("No Campaign Ops loaded for this class yet - Free Play active.");
                return 1;
            }
        }
        node_campaign_set_board_filter(NODE_BOARD_CAMPAIGN);
        if (h->refresh_board) h->refresh_board();
        term_print("Board view: Campaign Ops only. Use /all for Unified or /brief for details.");
        return 1;
    }

    if (_stricmp(cmd, "freeplay") == 0 || _stricmp(cmd, "f") == 0) {
        if (h->can_refresh_board && !h->can_refresh_board()) {
            term_print("Return to Match Listing before switching view.");
            return 1;
        }
        node_campaign_set_board_filter(NODE_BOARD_FREEPLAY);
        if (h->refresh_board) h->refresh_board();
        term_print("Board view: Free Play rooms only. Use /all or /campaign to return.");
        return 1;
    }

    if (_stricmp(cmd, "all") == 0 || _stricmp(cmd, "a") == 0) {
        if (h->can_refresh_board && !h->can_refresh_board()) {
            term_print("Return to Match Listing before switching view.");
            return 1;
        }
        node_campaign_set_board_filter(NODE_BOARD_ALL);
        if (h->refresh_board) h->refresh_board();
        term_print("Board view: Unified Server Board (Campaign Ops + Free Play).");
        return 1;
    }

    if (_stricmp(cmd, "brief") == 0 || _stricmp(cmd, "b") == 0 || _stricmp(cmd, "ops") == 0) {
        int idx = (arg && arg[0]) ? atoi(arg) : 0;
        char l1[NODE_MAX_LINE_CHARS + 1];
        char l2[NODE_MAX_LINE_CHARS + 1];
        node_campaign_format_brief(idx, l1, sizeof(l1), l2, sizeof(l2));
        if (l1[0]) term_print(l1);
        if (l2[0]) term_print(l2);
        return 1;
    }

    if (_stricmp(cmd, "rank") == 0 || _stricmp(cmd, "r") == 0) {
        char l1[NODE_MAX_LINE_CHARS + 1];
        char l2[NODE_MAX_LINE_CHARS + 1];
        node_campaign_format_rank(l1, sizeof(l1), l2, sizeof(l2));
        if (l1[0]) term_print(l1);
        if (l2[0]) term_print(l2);
        return 1;
    }

    return 0;
}
