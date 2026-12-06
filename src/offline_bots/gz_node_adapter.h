#ifndef GZ_NODE_ADAPTER_H
#define GZ_NODE_ADAPTER_H

/* ============================================================================
 * Thin Godzilla Online v0.71 Adapter for Portable GameStorm Offline Node Core
 *   - Isolates all GODZILLA.EXE virtual addresses & locks from node_campaign.c
 *   - Strictly inactive under profile=retail (100% 1998 preservation safety)
 * ============================================================================ */

void gz_node_init(void);
int  gz_node_is_enabled(void);
int  gz_node_can_refresh_board(void);
void gz_node_on_lobby_enter(void);
void gz_node_on_match_start(void);
void gz_node_on_match_end(void);

#endif /* GZ_NODE_ADAPTER_H */
