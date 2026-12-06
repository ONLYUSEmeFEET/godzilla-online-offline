#ifndef NODE_TERMINAL_H
#define NODE_TERMINAL_H

/* ============================================================================
 * Portable GameStorm Offline Node Core - In-Game Lobby Terminal Parser
 *   - Routes /campaign (/c), /freeplay (/f), /all (/a), /brief (/b), /rank (/r)
 *   - All output lines strictly <= 95 chars for 1998 chat-wrap safety
 * ============================================================================ */

int node_terminal_handle_cmd(const char *raw_line, int raw_len);

#endif /* NODE_TERMINAL_H */
