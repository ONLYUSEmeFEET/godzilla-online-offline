#ifndef NODE_CAMPAIGN_H
#define NODE_CAMPAIGN_H

#include <stddef.h>
#include <stdint.h>

/* ============================================================================
 * Portable GameStorm Offline Node Core - Campaign & Persistence Engine
 *   - 100% game-agnostic C99 (zero engine VAs; bridges via NodeHostVTable)
 *   - Reusable across Godzilla Online, Aliens Online, BattleTech 3025, etc.
 *   - Strictly KERNEL32.dll + msvcrt.dll safe
 * ============================================================================ */

#define NODE_MAX_FACTIONS       8
#define NODE_MAX_RANKS          12
#define NODE_MAX_OPS            64
#define NODE_MAX_PROFILES       32
#define NODE_MAX_LINE_CHARS     95  /* Hard cap for 1998 HUD/Lobby chat wrap safety */

typedef enum {
    NODE_BOARD_ALL      = 0, /* Unified Server Board: Campaign Ops + Free Play */
    NODE_BOARD_CAMPAIGN = 1, /* Campaign Ops only (auto-fallback if 0 ops) */
    NODE_BOARD_FREEPLAY = 2  /* Free Play rooms only */
} NodeBoardFilter;

typedef enum {
    NODE_MEDAL_NONE   = 0,
    NODE_MEDAL_BRONZE = 1,
    NODE_MEDAL_SILVER = 2,
    NODE_MEDAL_GOLD   = 3
} NodeMedal;

typedef struct {
    int  active;
    int  faction_id;
    char name[24];
    char handler[9];                   /* <= 8 visible chars + NUL */
    int  rank_count;
    char ranks[NODE_MAX_RANKS][32];
    char greeting[NODE_MAX_LINE_CHARS + 1];
} NodeFactionDef;

typedef struct {
    int  active;
    char id[24];
    int  faction_id;
    int  act;                          /* 1..4 */
    int  op_num;                       /* 1..8 */
    int  bit_index;                    /* 0..31 per-faction bit index */
    char name[20];                     /* <= 19 visible chars + NUL */
    char map_id[16];                   /* e.g. GRID00 */
    char mode_str[16];                 /* e.g. tdm, efny, eggs, ffa, lms */
    int  game_type;                    /* 0..4 */
    int  bot_count;                    /* 1..48 */
    int  support_count;                /* 0..46 (Reporters / neutral support) */
    int  limit_primary;                /* kill_limit / escape_limit / lms_lives */
    int  limit_secondary;              /* optional override (0 = mode default) */
    int  difficulty;                   /* 0=easy, 1=normal, 2=hard, 3=veteran */
    int  xp_bronze;
    int  xp_silver;
    int  xp_gold;
    int  silver_max_deaths;            /* -1 = unused */
    int  silver_min_kills;             /* -1 = unused */
    int  silver_max_escapes;           /* -1 = unused */
    int  gold_max_deaths;              /* -1 = unused */
    int  gold_min_kills;               /* -1 = unused */
    int  gold_max_escapes;             /* -1 = unused */
    char brief1[NODE_MAX_LINE_CHARS + 1];
    char brief2[NODE_MAX_LINE_CHARS + 1];
} NodeOpDef;

typedef struct {
    int      active;
    char     char_name[20];            /* Sanitized ASCII character key */
    int      faction_id;
    int      highest_act;
    uint32_t op_cleared_mask;
    uint32_t bronze_mask;
    uint32_t silver_mask;
    uint32_t gold_mask;
    int      rank_idx;
    int      active_tier;              /* 1..4 (Normal..Ultimate) */
    int      ops_attempted;
    int      ops_won;
    char     last_op_id[24];
    int      last_medal;               /* NodeMedal */
} NodeCharProgress;

typedef struct {
    int      won;
    int      is_draw;
    int      objective_completed;      /* Must be 1 for Campaign Victory (blocks early abort) */
    int      player_kills;
    int      player_deaths;
    int      player_score;
    int      team_score_us;
    int      team_score_them;
    int      escapes_against;
    uint32_t duration_s;
} NodeMatchReport;

typedef struct {
    void (*print_line)(const char *msg);
    void (*log_line)(const char *msg);
    int  (*get_active_char)(char *out_name, size_t name_sz, int *out_faction, int *out_level);
    void (*award_bonus_xp)(int bonus_xp);
    void (*set_rank_title)(const char *title);
    void (*refresh_board)(void);
    int  (*can_refresh_board)(void);
} NodeHostVTable;

/* Lifecycle & persistence */
void node_campaign_init(const NodeHostVTable *host, const char *ops_path, const char *save_path);
int  node_campaign_save(void);
const NodeHostVTable *node_campaign_host(void);

/* Board filter */
NodeBoardFilter node_campaign_get_board_filter(void);
void            node_campaign_set_board_filter(NodeBoardFilter f);

/* Queries */
const NodeFactionDef *node_campaign_find_faction(int faction_id);
int  node_campaign_get_available_ops(int faction_id, const NodeOpDef **out_ops, int max_out);
int  node_campaign_count_ops_for_faction(int faction_id);
const NodeCharProgress *node_campaign_get_active_progress(void);

/* Active operation lifecycle */
void             node_campaign_begin_op(const NodeOpDef *op);
void             node_campaign_clear_active(void);
int              node_campaign_is_active(void);
const NodeOpDef *node_campaign_active_op(void);

/* Match evaluation & debriefs */
int  node_campaign_finish_match(const NodeMatchReport *rep, char *out_summary, size_t out_sz);
int  node_campaign_take_pending_debrief(const char *char_name, int faction_id,
                                        char *out_buf, size_t out_sz);

/* Compact <=95-char Lobby Terminal formatters */
void node_campaign_format_greeting(char *out, size_t out_sz);
void node_campaign_format_brief(int op_1based, char *l1, size_t n1, char *l2, size_t n2);
void node_campaign_format_rank(char *l1, size_t n1, char *l2, size_t n2);

/* Safe bounded string copy (always NUL-terminates) */
void node_strlcpy(char *dst, const char *src, size_t dst_sz);

#endif /* NODE_CAMPAIGN_H */
