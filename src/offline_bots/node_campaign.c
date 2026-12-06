#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "node_campaign.h"

/* ============================================================================
 * Portable GameStorm Offline Node Core - Campaign Implementation
 * ============================================================================ */

static NodeHostVTable   g_host;
static int              g_has_host = 0;
static char             g_ops_path[260]  = "OPS.DAT";
static char             g_save_path[260] = "CAMPAIGN.DAT";

static NodeFactionDef   g_factions[NODE_MAX_FACTIONS];
static int              g_num_factions = 0;

static NodeOpDef        g_ops[NODE_MAX_OPS];
static int              g_num_ops = 0;

static NodeCharProgress g_profiles[NODE_MAX_PROFILES];
static int              g_num_profiles = 0;

static int              g_account_unlocked_tier = 1;
static int              g_account_total_cleared = 0;
static NodeBoardFilter  g_board_filter = NODE_BOARD_ALL;

static int              g_active_op_idx = -1;

/* Tagged post-match debrief so character switches never bleed debrief banners */
static int              g_debrief_valid = 0;
static char             g_debrief_char[20];
static int              g_debrief_faction = -1;
static char             g_debrief_text[NODE_MAX_LINE_CHARS + 1];

void node_strlcpy(char *dst, const char *src, size_t dst_sz) {
    if (!dst || dst_sz == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    size_t i = 0;
    while (i + 1 < dst_sz && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void host_log(const char *msg) {
    if (g_has_host && g_host.log_line && msg) {
        g_host.log_line(msg);
    }
}

static void trim_ws(char *s) {
    if (!s) return;
    char *p = s;
    while (*p == ' ' || *p == '\t') p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\r' || s[n - 1] == '\n' || s[n - 1] == ' ' || s[n - 1] == '\t')) {
        s[--n] = '\0';
    }
}

static void sanitize_char_key(const char *raw_name, char *out, size_t out_sz) {
    if (!out || out_sz == 0) return;
    size_t w = 0;
    if (raw_name) {
        for (size_t i = 0; raw_name[i] != '\0' && w + 1 < out_sz; i++) {
            unsigned char c = (unsigned char)raw_name[i];
            if (c >= 32 && c < 127 && c != '[' && c != ']' && c != ':' && c != '=') {
                out[w++] = (char)c;
            }
        }
    }
    while (w > 0 && out[w - 1] == ' ') w--;
    out[w] = '\0';
    if (w == 0) {
        node_strlcpy(out, "Player", out_sz);
    }
}

static int clamp_int(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static int parse_difficulty_str(const char *val) {
    if (!val) return 1;
    if (_stricmp(val, "easy") == 0)    return 0;
    if (_stricmp(val, "normal") == 0)  return 1;
    if (_stricmp(val, "hard") == 0)    return 2;
    if (_stricmp(val, "veteran") == 0) return 3;
    return clamp_int(atoi(val), 0, 3);
}

static int mode_str_to_gametype(const char *m) {
    if (!m) return 0;
    if (_stricmp(m, "tdm") == 0)  return 1;
    if (_stricmp(m, "eggs") == 0) return 2;
    if (_stricmp(m, "efny") == 0) return 3;
    if (_stricmp(m, "lms") == 0)  return 4;
    return 0;
}

static void init_op_defaults(NodeOpDef *op) {
    memset(op, 0, sizeof(*op));
    op->active             = 1;
    op->act                = 1;
    op->op_num             = 1;
    op->bot_count          = 9;
    op->support_count      = 1;
    op->limit_primary      = 20;
    op->difficulty         = 1;
    op->xp_bronze          = 150;
    op->xp_silver          = 300;
    op->xp_gold            = 500;
    op->silver_max_deaths  = -1;
    op->silver_min_kills   = -1;
    op->silver_max_escapes = -1;
    op->gold_max_deaths    = -1;
    op->gold_min_kills     = -1;
    op->gold_max_escapes   = -1;
    node_strlcpy(op->map_id, "GRID00", sizeof(op->map_id));
    node_strlcpy(op->mode_str, "tdm", sizeof(op->mode_str));
    op->game_type = 1;
}

static void clamp_op_def(NodeOpDef *op) {
    if (!op) return;
    op->faction_id    = clamp_int(op->faction_id, 0, NODE_MAX_FACTIONS - 1);
    op->act           = clamp_int(op->act, 1, 4);
    op->op_num        = clamp_int(op->op_num, 1, 8);
    op->game_type     = clamp_int(op->game_type, 0, 4);
    op->support_count = clamp_int(op->support_count, 0, 46);
    op->bot_count     = clamp_int(op->bot_count, 1, 48 - op->support_count);
    if (op->limit_primary < 0)   op->limit_primary = 0;
    if (op->limit_secondary < 0) op->limit_secondary = 0;
    op->difficulty    = clamp_int(op->difficulty, 0, 3);
    if (op->xp_bronze < 0) op->xp_bronze = 0;
    if (op->xp_silver < op->xp_bronze) op->xp_silver = op->xp_bronze;
    if (op->xp_gold < op->xp_silver)   op->xp_gold   = op->xp_silver;
    if (!op->name[0]) node_strlcpy(op->name, op->id[0] ? op->id : "Campaign Op", sizeof(op->name));
    if (!op->map_id[0]) node_strlcpy(op->map_id, "GRID00", sizeof(op->map_id));
}

static void load_ops_dat(const char *path) {
    memset(g_factions, 0, sizeof(g_factions));
    memset(g_ops, 0, sizeof(g_ops));
    g_num_factions = 0;
    g_num_ops = 0;

    FILE *fp = fopen(path, "r");
    if (!fp) {
        char msg[360];
        snprintf(msg, sizeof(msg), "NodeCampaign: %s not found (Campaign board inactive, Free Play fallback).", path);
        host_log(msg);
        return;
    }

    int cur_kind = 0; /* 0=none, 1=faction, 2=op */
    int cur_idx  = -1;
    char line[512];

    while (fgets(line, sizeof(line), fp)) {
        trim_ws(line);
        if (!line[0] || line[0] == ';' || line[0] == '#') continue;

        if (line[0] == '[') {
            char *end = strchr(line, ']');
            if (!end) continue;
            *end = '\0';
            const char *sec = line + 1;

            if (_strnicmp(sec, "faction", 7) == 0 && isdigit((unsigned char)sec[7])) {
                if (g_num_factions < NODE_MAX_FACTIONS) {
                    cur_kind = 1;
                    cur_idx  = g_num_factions++;
                    NodeFactionDef *f = &g_factions[cur_idx];
                    memset(f, 0, sizeof(*f));
                    f->active     = 1;
                    f->faction_id = atoi(sec + 7);
                    node_strlcpy(f->handler, "Command", sizeof(f->handler));
                } else {
                    cur_kind = 0;
                    cur_idx  = -1;
                }
            } else if (_strnicmp(sec, "op_", 3) == 0) {
                if (g_num_ops < NODE_MAX_OPS) {
                    cur_kind = 2;
                    cur_idx  = g_num_ops++;
                    NodeOpDef *op = &g_ops[cur_idx];
                    init_op_defaults(op);
                    node_strlcpy(op->id, sec, sizeof(op->id));
                } else {
                    cur_kind = 0;
                    cur_idx  = -1;
                }
            } else {
                cur_kind = 0;
                cur_idx  = -1;
            }
            continue;
        }

        char *eq = strchr(line, '=');
        if (!eq || cur_idx < 0) continue;
        *eq = '\0';
        char *key = line;
        char *val = eq + 1;
        trim_ws(key);
        trim_ws(val);

        if (cur_kind == 1) {
            NodeFactionDef *f = &g_factions[cur_idx];
            if (_stricmp(key, "name") == 0) {
                node_strlcpy(f->name, val, sizeof(f->name));
            } else if (_stricmp(key, "handler") == 0) {
                node_strlcpy(f->handler, val, sizeof(f->handler));
            } else if (_stricmp(key, "greeting") == 0) {
                node_strlcpy(f->greeting, val, sizeof(f->greeting));
            } else if (_stricmp(key, "ranks") == 0) {
                f->rank_count = 0;
                char tmp[512];
                node_strlcpy(tmp, val, sizeof(tmp));
                char *tok = tmp;
                while (tok && *tok && f->rank_count < NODE_MAX_RANKS) {
                    char *comma = strchr(tok, ',');
                    if (comma) *comma = '\0';
                    trim_ws(tok);
                    if (*tok) {
                        node_strlcpy(f->ranks[f->rank_count], tok, sizeof(f->ranks[0]));
                        f->rank_count++;
                    }
                    tok = comma ? (comma + 1) : NULL;
                }
            }
        } else if (cur_kind == 2) {
            NodeOpDef *op = &g_ops[cur_idx];
            if (_stricmp(key, "faction") == 0)             op->faction_id = atoi(val);
            else if (_stricmp(key, "act") == 0)            op->act = atoi(val);
            else if (_stricmp(key, "op_num") == 0)         op->op_num = atoi(val);
            else if (_stricmp(key, "name") == 0)           node_strlcpy(op->name, val, sizeof(op->name));
            else if (_stricmp(key, "map") == 0)            node_strlcpy(op->map_id, val, sizeof(op->map_id));
            else if (_stricmp(key, "mode") == 0) {
                node_strlcpy(op->mode_str, val, sizeof(op->mode_str));
                op->game_type = mode_str_to_gametype(val);
            }
            else if (_stricmp(key, "bot_count") == 0)      op->bot_count = atoi(val);
            else if (_stricmp(key, "support_count") == 0)  op->support_count = atoi(val);
            else if (_stricmp(key, "limit_primary") == 0)  op->limit_primary = atoi(val);
            else if (_stricmp(key, "limit_secondary") == 0)op->limit_secondary = atoi(val);
            else if (_stricmp(key, "difficulty") == 0)     op->difficulty = parse_difficulty_str(val);
            else if (_stricmp(key, "xp_bronze") == 0)      op->xp_bronze = atoi(val);
            else if (_stricmp(key, "xp_silver") == 0)      op->xp_silver = atoi(val);
            else if (_stricmp(key, "xp_gold") == 0)        op->xp_gold = atoi(val);
            else if (_stricmp(key, "silver_max_deaths") == 0)  op->silver_max_deaths = atoi(val);
            else if (_stricmp(key, "silver_min_kills") == 0)   op->silver_min_kills = atoi(val);
            else if (_stricmp(key, "silver_max_escapes") == 0) op->silver_max_escapes = atoi(val);
            else if (_stricmp(key, "gold_max_deaths") == 0)    op->gold_max_deaths = atoi(val);
            else if (_stricmp(key, "gold_min_kills") == 0)     op->gold_min_kills = atoi(val);
            else if (_stricmp(key, "gold_max_escapes") == 0)   op->gold_max_escapes = atoi(val);
            else if (_stricmp(key, "brief1") == 0)         node_strlcpy(op->brief1, val, sizeof(op->brief1));
            else if (_stricmp(key, "brief2") == 0)         node_strlcpy(op->brief2, val, sizeof(op->brief2));
        }
    }
    fclose(fp);

    /* Assign deterministic per-faction bit indices (0..31) & enforce bounds clamps */
    int f_bits[NODE_MAX_FACTIONS];
    memset(f_bits, 0, sizeof(f_bits));
    for (int i = 0; i < g_num_ops; i++) {
        clamp_op_def(&g_ops[i]);
        int fid = g_ops[i].faction_id;
        if (f_bits[fid] < 32) {
            g_ops[i].bit_index = f_bits[fid]++;
        } else {
            g_ops[i].active = 0;
        }
    }

    char msg[360];
    snprintf(msg, sizeof(msg), "NodeCampaign: loaded %d factions, %d ops from %s",
             g_num_factions, g_num_ops, path);
    host_log(msg);
}

static NodeCharProgress *find_or_create_profile(const char *raw_name, int faction_id, int create) {
    char key[20];
    sanitize_char_key(raw_name, key, sizeof(key));
    for (int i = 0; i < g_num_profiles; i++) {
        if (g_profiles[i].active &&
            g_profiles[i].faction_id == faction_id &&
            _stricmp(g_profiles[i].char_name, key) == 0) {
            return &g_profiles[i];
        }
    }
    if (!create || g_num_profiles >= NODE_MAX_PROFILES) return NULL;
    NodeCharProgress *p = &g_profiles[g_num_profiles++];
    memset(p, 0, sizeof(*p));
    p->active      = 1;
    node_strlcpy(p->char_name, key, sizeof(p->char_name));
    p->faction_id  = clamp_int(faction_id, 0, NODE_MAX_FACTIONS - 1);
    p->highest_act = 1;
    p->active_tier = 1;
    return p;
}

static void load_campaign_dat(const char *path) {
    memset(g_profiles, 0, sizeof(g_profiles));
    g_num_profiles = 0;
    g_account_unlocked_tier = 1;
    g_account_total_cleared = 0;
    g_board_filter = NODE_BOARD_ALL;

    FILE *fp = fopen(path, "r");
    if (!fp) return;

    int cur_sec = 0; /* 0=none, 1=account, 2=profile */
    NodeCharProgress *cur_p = NULL;
    char line[512];

    while (fgets(line, sizeof(line), fp)) {
        trim_ws(line);
        if (!line[0] || line[0] == ';' || line[0] == '#') continue;

        if (line[0] == '[') {
            char *end = strchr(line, ']');
            if (!end) continue;
            *end = '\0';
            const char *sec = line + 1;
            if (_stricmp(sec, "account") == 0) {
                cur_sec = 1;
                cur_p = NULL;
            } else if (_strnicmp(sec, "char:", 5) == 0) {
                const char *rest = sec + 5;
                const char *colon = strrchr(rest, ':');
                if (colon && colon > rest) {
                    char cname[20];
                    size_t clen = (size_t)(colon - rest);
                    if (clen >= sizeof(cname)) clen = sizeof(cname) - 1;
                    memcpy(cname, rest, clen);
                    cname[clen] = '\0';
                    int fid = clamp_int(atoi(colon + 1), 0, NODE_MAX_FACTIONS - 1);
                    cur_p = find_or_create_profile(cname, fid, 1);
                    cur_sec = cur_p ? 2 : 0;
                } else {
                    cur_sec = 0;
                    cur_p = NULL;
                }
            } else {
                cur_sec = 0;
                cur_p = NULL;
            }
            continue;
        }

        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        char *key = line;
        char *val = eq + 1;
        trim_ws(key);
        trim_ws(val);

        if (cur_sec == 1) {
            if (_stricmp(key, "unlocked_tier") == 0) {
                g_account_unlocked_tier = clamp_int(atoi(val), 1, 4);
            } else if (_stricmp(key, "total_ops_cleared") == 0) {
                g_account_total_cleared = atoi(val);
                if (g_account_total_cleared < 0) g_account_total_cleared = 0;
            } else if (_stricmp(key, "board_filter") == 0) {
                int bf = atoi(val);
                if (bf >= NODE_BOARD_ALL && bf <= NODE_BOARD_FREEPLAY) {
                    g_board_filter = (NodeBoardFilter)bf;
                }
            }
        } else if (cur_sec == 2 && cur_p) {
            if (_stricmp(key, "highest_act") == 0)       cur_p->highest_act = clamp_int(atoi(val), 1, 4);
            else if (_stricmp(key, "op_cleared_mask") == 0) cur_p->op_cleared_mask = (uint32_t)strtoul(val, NULL, 0);
            else if (_stricmp(key, "bronze_mask") == 0)  cur_p->bronze_mask = (uint32_t)strtoul(val, NULL, 0);
            else if (_stricmp(key, "silver_mask") == 0)  cur_p->silver_mask = (uint32_t)strtoul(val, NULL, 0);
            else if (_stricmp(key, "gold_mask") == 0)    cur_p->gold_mask = (uint32_t)strtoul(val, NULL, 0);
            else if (_stricmp(key, "rank_idx") == 0)     cur_p->rank_idx = clamp_int(atoi(val), 0, NODE_MAX_RANKS - 1);
            else if (_stricmp(key, "active_tier") == 0)  cur_p->active_tier = clamp_int(atoi(val), 1, 4);
            else if (_stricmp(key, "ops_attempted") == 0) {
                cur_p->ops_attempted = atoi(val);
                if (cur_p->ops_attempted < 0) cur_p->ops_attempted = 0;
            }
            else if (_stricmp(key, "ops_won") == 0) {
                cur_p->ops_won = atoi(val);
                if (cur_p->ops_won < 0) cur_p->ops_won = 0;
            }
            else if (_stricmp(key, "last_op_id") == 0)   node_strlcpy(cur_p->last_op_id, val, sizeof(cur_p->last_op_id));
            else if (_stricmp(key, "last_medal") == 0)   cur_p->last_medal = clamp_int(atoi(val), 0, 3);
        }
    }
    fclose(fp);

    char msg[360];
    snprintf(msg, sizeof(msg), "NodeCampaign: loaded %d character profiles from %s", g_num_profiles, path);
    host_log(msg);
}

int node_campaign_save(void) {
    char tmp_path[280];
    char bak_path[280];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", g_save_path);
    snprintf(bak_path, sizeof(bak_path), "%s.bak", g_save_path);

    FILE *fp = fopen(tmp_path, "w");
    if (!fp) {
        host_log("NodeCampaign: WARNING failed to open temp save file (read-only dir?)");
        return 0;
    }

    fprintf(fp, "; GameStorm Offline Node - Campaign Save (CAMPAIGN.DAT)\n\n");
    fprintf(fp, "[account]\n");
    fprintf(fp, "unlocked_tier=%d\n", g_account_unlocked_tier);
    fprintf(fp, "total_ops_cleared=%d\n", g_account_total_cleared);
    fprintf(fp, "board_filter=%d\n\n", (int)g_board_filter);

    for (int i = 0; i < g_num_profiles; i++) {
        const NodeCharProgress *p = &g_profiles[i];
        if (!p->active) continue;
        fprintf(fp, "[char:%s:%d]\n", p->char_name, p->faction_id);
        fprintf(fp, "highest_act=%d\n", p->highest_act);
        fprintf(fp, "op_cleared_mask=0x%08X\n", (unsigned)p->op_cleared_mask);
        fprintf(fp, "bronze_mask=0x%08X\n", (unsigned)p->bronze_mask);
        fprintf(fp, "silver_mask=0x%08X\n", (unsigned)p->silver_mask);
        fprintf(fp, "gold_mask=0x%08X\n", (unsigned)p->gold_mask);
        fprintf(fp, "rank_idx=%d\n", p->rank_idx);
        fprintf(fp, "active_tier=%d\n", p->active_tier);
        fprintf(fp, "ops_attempted=%d\n", p->ops_attempted);
        fprintf(fp, "ops_won=%d\n", p->ops_won);
        fprintf(fp, "last_op_id=%s\n", p->last_op_id);
        fprintf(fp, "last_medal=%d\n\n", p->last_medal);
    }

    if (ferror(fp) || fflush(fp) != 0) {
        fclose(fp);
        DeleteFileA(tmp_path);
        return 0;
    }
    if (fclose(fp) != 0) {
        DeleteFileA(tmp_path);
        return 0;
    }

    /* Preserve a one-time backup if CAMPAIGN.DAT already exists */
    CopyFileA(g_save_path, bak_path, TRUE);

    if (!MoveFileExA(tmp_path, g_save_path, MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileA(tmp_path);
        host_log("NodeCampaign: WARNING MoveFileExA failed saving CAMPAIGN.DAT");
        return 0;
    }
    return 1;
}

void node_campaign_init(const NodeHostVTable *host, const char *ops_path, const char *save_path) {
    memset(&g_host, 0, sizeof(g_host));
    if (host) {
        g_host = *host;
        g_has_host = 1;
    } else {
        g_has_host = 0;
    }
    if (ops_path && ops_path[0])   node_strlcpy(g_ops_path, ops_path, sizeof(g_ops_path));
    if (save_path && save_path[0]) node_strlcpy(g_save_path, save_path, sizeof(g_save_path));

    g_active_op_idx = -1;
    g_debrief_valid = 0;
    g_debrief_char[0] = '\0';
    g_debrief_faction = -1;
    g_debrief_text[0] = '\0';

    load_ops_dat(g_ops_path);
    load_campaign_dat(g_save_path);
}

const NodeHostVTable *node_campaign_host(void) {
    return g_has_host ? &g_host : NULL;
}

NodeBoardFilter node_campaign_get_board_filter(void) {
    return g_board_filter;
}

void node_campaign_set_board_filter(NodeBoardFilter f) {
    g_board_filter = f;
    node_campaign_save();
}

const NodeFactionDef *node_campaign_find_faction(int faction_id) {
    for (int i = 0; i < g_num_factions; i++) {
        if (g_factions[i].active && g_factions[i].faction_id == faction_id) {
            return &g_factions[i];
        }
    }
    return NULL;
}

int node_campaign_count_ops_for_faction(int faction_id) {
    int cnt = 0;
    for (int i = 0; i < g_num_ops; i++) {
        if (g_ops[i].active && g_ops[i].faction_id == faction_id) cnt++;
    }
    return cnt;
}

static NodeCharProgress *get_active_profile_mut(int create) {
    if (!g_has_host || !g_host.get_active_char) return NULL;
    char cname[32];
    int fid = 0, lvl = 1;
    if (!g_host.get_active_char(cname, sizeof(cname), &fid, &lvl)) return NULL;
    return find_or_create_profile(cname, fid, create);
}

const NodeCharProgress *node_campaign_get_active_progress(void) {
    return get_active_profile_mut(0);
}

int node_campaign_get_available_ops(int faction_id, const NodeOpDef **out_ops, int max_out) {
    if (!out_ops || max_out <= 0) return 0;

    uint32_t cleared_mask = 0;
    if (g_has_host && g_host.get_active_char) {
        char cname[32];
        int fid = 0, lvl = 1;
        if (g_host.get_active_char(cname, sizeof(cname), &fid, &lvl) && fid == faction_id) {
            NodeCharProgress *p = find_or_create_profile(cname, fid, 0);
            if (p) cleared_mask = p->op_cleared_mask;
        }
    }

    int count = 0;
    int frontier_added = 0;
    for (int i = 0; i < g_num_ops && count < max_out; i++) {
        const NodeOpDef *op = &g_ops[i];
        if (!op->active || op->faction_id != faction_id) continue;
        uint32_t bit = (1u << (unsigned)op->bit_index);
        if ((cleared_mask & bit) != 0) {
            out_ops[count++] = op;
        } else if (!frontier_added) {
            out_ops[count++] = op;
            frontier_added = 1;
        }
    }
    return count;
}

void node_campaign_begin_op(const NodeOpDef *op) {
    g_active_op_idx = -1;
    if (!op) return;
    for (int i = 0; i < g_num_ops; i++) {
        if (&g_ops[i] == op) {
            g_active_op_idx = i;
            return;
        }
    }
}

void node_campaign_clear_active(void) {
    g_active_op_idx = -1;
}

int node_campaign_is_active(void) {
    return (g_active_op_idx >= 0 && g_active_op_idx < g_num_ops && g_ops[g_active_op_idx].active);
}

const NodeOpDef *node_campaign_active_op(void) {
    return node_campaign_is_active() ? &g_ops[g_active_op_idx] : NULL;
}

static int meets_thresholds(const NodeMatchReport *rep, int max_deaths, int min_kills, int max_escapes) {
    if (max_deaths >= 0  && rep->player_deaths   > max_deaths)  return 0;
    if (min_kills >= 0   && rep->player_kills    < min_kills)   return 0;
    if (max_escapes >= 0 && rep->escapes_against > max_escapes) return 0;
    return 1;
}

static int popcount32(uint32_t v) {
    int c = 0;
    while (v) {
        c += (int)(v & 1u);
        v >>= 1;
    }
    return c;
}

static const char *medal_label(NodeMedal m) {
    switch (m) {
        case NODE_MEDAL_GOLD:   return "GOLD";
        case NODE_MEDAL_SILVER: return "SILVER";
        case NODE_MEDAL_BRONZE: return "BRONZE";
        default:                return "FAILED";
    }
}

static int medal_xp_for_op(const NodeOpDef *op, NodeMedal m) {
    switch (m) {
        case NODE_MEDAL_GOLD:   return op->xp_gold;
        case NODE_MEDAL_SILVER: return op->xp_silver;
        case NODE_MEDAL_BRONZE: return op->xp_bronze;
        default:                return 0;
    }
}

int node_campaign_finish_match(const NodeMatchReport *rep, char *out_summary, size_t out_sz) {
    if (out_summary && out_sz > 0) out_summary[0] = '\0';
    if (!node_campaign_is_active() || !rep) {
        node_campaign_clear_active();
        return 0;
    }

    const NodeOpDef *op = &g_ops[g_active_op_idx];
    char cname[32];
    int fid = op->faction_id;
    int lvl = 1;
    if (!g_has_host || !g_host.get_active_char || !g_host.get_active_char(cname, sizeof(cname), &fid, &lvl)) {
        node_campaign_clear_active();
        return 0;
    }

    /* Guard against character mismatch */
    if (fid != op->faction_id) {
        node_campaign_clear_active();
        return 0;
    }

    NodeCharProgress *p = find_or_create_profile(cname, fid, 1);
    if (!p) {
        node_campaign_clear_active();
        return 0;
    }

    p->ops_attempted++;
    node_strlcpy(p->last_op_id, op->id, sizeof(p->last_op_id));

    char raw_sum[192];
    char summary[NODE_MAX_LINE_CHARS + 1];
    summary[0] = '\0';

    if (!rep->won || !rep->objective_completed) {
        p->last_medal = NODE_MEDAL_NONE;
        const NodeFactionDef *f = node_campaign_find_faction(fid);
        const char *handler = (f && f->handler[0]) ? f->handler : "Command";
        snprintf(raw_sum, sizeof(raw_sum), "%s: %s incomplete. Keep your XP and redeploy!",
                 handler, op->name);
        node_strlcpy(summary, raw_sum, sizeof(summary));
        node_strlcpy(g_debrief_char, p->char_name, sizeof(g_debrief_char));
        g_debrief_faction = fid;
        node_strlcpy(g_debrief_text, summary, sizeof(g_debrief_text));
        g_debrief_valid = 1;

        node_campaign_save();
        if (out_summary && out_sz > 0) node_strlcpy(out_summary, summary, out_sz);
        host_log(summary);
        node_campaign_clear_active();
        return 1;
    }

    /* True natural objective victory: grade Bronze / Silver / Gold */
    NodeMedal earned = NODE_MEDAL_BRONZE;
    if (meets_thresholds(rep, op->silver_max_deaths, op->silver_min_kills, op->silver_max_escapes)) {
        earned = NODE_MEDAL_SILVER;
    }
    if (earned >= NODE_MEDAL_SILVER &&
        meets_thresholds(rep, op->gold_max_deaths, op->gold_min_kills, op->gold_max_escapes)) {
        earned = NODE_MEDAL_GOLD;
    }

    uint32_t bit = (1u << (unsigned)op->bit_index);
    NodeMedal prev_best = NODE_MEDAL_NONE;
    if (p->gold_mask & bit)        prev_best = NODE_MEDAL_GOLD;
    else if (p->silver_mask & bit) prev_best = NODE_MEDAL_SILVER;
    else if (p->bronze_mask & bit) prev_best = NODE_MEDAL_BRONZE;

    int first_clear = ((p->op_cleared_mask & bit) == 0);
    p->ops_won++;
    p->op_cleared_mask |= bit;
    p->last_medal = (int)earned;
    if (earned >= NODE_MEDAL_BRONZE) p->bronze_mask |= bit;
    if (earned >= NODE_MEDAL_SILVER) p->silver_mask |= bit;
    if (earned >= NODE_MEDAL_GOLD)   p->gold_mask   |= bit;

    if (first_clear) {
        g_account_total_cleared++;
    }

    /* Additive Bonus XP: full medal XP on first clear, delta on upgrade, 25% repeat bonus */
    int bonus_xp = 0;
    if (first_clear) {
        bonus_xp = medal_xp_for_op(op, earned);
    } else if (earned > prev_best) {
        bonus_xp = medal_xp_for_op(op, earned) - medal_xp_for_op(op, prev_best);
    } else {
        bonus_xp = op->xp_bronze / 4;
    }
    if (bonus_xp > 0 && g_host.award_bonus_xp) {
        g_host.award_bonus_xp(bonus_xp);
    }

    /* Advance Rank Title based on cleared op count */
    int cleared_cnt = popcount32(p->op_cleared_mask);
    const NodeFactionDef *f = node_campaign_find_faction(fid);
    int promoted = 0;
    const char *new_title = NULL;
    if (f && f->rank_count > 0) {
        if (p->rank_idx >= f->rank_count) p->rank_idx = f->rank_count - 1;
        int target_rank = cleared_cnt;
        if (target_rank >= f->rank_count) target_rank = f->rank_count - 1;
        if (target_rank > p->rank_idx) {
            p->rank_idx = target_rank;
            promoted = 1;
        }
        new_title = f->ranks[p->rank_idx];
        if (g_host.set_rank_title && new_title[0]) {
            g_host.set_rank_title(new_title);
        }
    }

    if (promoted && new_title) {
        snprintf(raw_sum, sizeof(raw_sum), "OP CLEAR [%s] %s (+%d XP)! Promoted: %s",
                 medal_label(earned), op->name, bonus_xp, new_title);
    } else {
        snprintf(raw_sum, sizeof(raw_sum), "OP CLEAR [%s] %s (+%d XP)!",
                 medal_label(earned), op->name, bonus_xp);
    }
    node_strlcpy(summary, raw_sum, sizeof(summary));

    node_strlcpy(g_debrief_char, p->char_name, sizeof(g_debrief_char));
    g_debrief_faction = fid;
    node_strlcpy(g_debrief_text, summary, sizeof(g_debrief_text));
    g_debrief_valid = 1;

    node_campaign_save();
    if (out_summary && out_sz > 0) node_strlcpy(out_summary, summary, out_sz);
    host_log(summary);
    node_campaign_clear_active();
    return 1;
}

int node_campaign_take_pending_debrief(const char *char_name, int faction_id,
                                       char *out_buf, size_t out_sz) {
    if (!g_debrief_valid || !out_buf || out_sz == 0) return 0;
    char key[20];
    sanitize_char_key(char_name, key, sizeof(key));
    g_debrief_valid = 0;
    if (faction_id != g_debrief_faction || _stricmp(key, g_debrief_char) != 0) {
        /* Character switched after Summary Screen: discard stale debrief */
        g_debrief_text[0] = '\0';
        return 0;
    }
    node_strlcpy(out_buf, g_debrief_text, out_sz);
    g_debrief_text[0] = '\0';
    return 1;
}

void node_campaign_format_greeting(char *out, size_t out_sz) {
    if (!out || out_sz == 0) return;
    out[0] = '\0';
    if (!g_has_host || !g_host.get_active_char) return;
    char cname[32];
    int fid = 0, lvl = 1;
    if (!g_host.get_active_char(cname, sizeof(cname), &fid, &lvl)) return;

    const NodeFactionDef *f = node_campaign_find_faction(fid);
    if (f && f->greeting[0]) {
        node_strlcpy(out, f->greeting, out_sz);
    } else if (f && f->handler[0]) {
        snprintf(out, out_sz, "%s: Free Play active. Type /help for Lobby commands.", f->handler);
    } else {
        node_strlcpy(out, "Offline Node ready. Type /help for Lobby commands.", out_sz);
    }
}

void node_campaign_format_brief(int op_1based, char *l1, size_t n1, char *l2, size_t n2) {
    if (l1 && n1 > 0) l1[0] = '\0';
    if (l2 && n2 > 0) l2[0] = '\0';
    if (!g_has_host || !g_host.get_active_char) return;

    char cname[32];
    int fid = 0, lvl = 1;
    if (!g_host.get_active_char(cname, sizeof(cname), &fid, &lvl)) return;

    const NodeOpDef *avail[8];
    int cnt = node_campaign_get_available_ops(fid, avail, 8);
    if (cnt <= 0) {
        if (l1 && n1 > 0) node_strlcpy(l1, "No Campaign Ops loaded for this class yet - Free Play active.", n1);
        return;
    }

    int idx = (op_1based >= 1 && op_1based <= cnt) ? (op_1based - 1) : (cnt - 1);
    const NodeOpDef *op = avail[idx];
    const NodeFactionDef *f = node_campaign_find_faction(fid);
    const char *handler = (f && f->handler[0]) ? f->handler : "Command";

    if (l1 && n1 > 0) {
        char raw_l1[192];
        if (op->brief1[0]) {
            snprintf(raw_l1, sizeof(raw_l1), "%s [%d/%d] %s: %s", handler, idx + 1, cnt, op->name, op->brief1);
        } else {
            snprintf(raw_l1, sizeof(raw_l1), "%s [%d/%d]: %s (%s / %s)", handler, idx + 1, cnt, op->name, op->map_id, op->mode_str);
        }
        node_strlcpy(l1, raw_l1, n1);
    }
    if (l2 && n2 > 0 && op->brief2[0]) {
        node_strlcpy(l2, op->brief2, n2);
    }
}

void node_campaign_format_rank(char *l1, size_t n1, char *l2, size_t n2) {
    if (l1 && n1 > 0) l1[0] = '\0';
    if (l2 && n2 > 0) l2[0] = '\0';
    if (!g_has_host || !g_host.get_active_char) return;

    char cname[32];
    int fid = 0, lvl = 1;
    if (!g_host.get_active_char(cname, sizeof(cname), &fid, &lvl)) return;

    const NodeFactionDef *f = node_campaign_find_faction(fid);
    const NodeCharProgress *p = find_or_create_profile(cname, fid, 0);
    int total_ops = node_campaign_count_ops_for_faction(fid);

    int rank_idx = p ? p->rank_idx : 0;
    const char *title = (f && rank_idx < f->rank_count) ? f->ranks[rank_idx] : "Recruit";
    int cleared = p ? popcount32(p->op_cleared_mask) : 0;
    int bronze  = p ? popcount32(p->bronze_mask) : 0;
    int silver  = p ? popcount32(p->silver_mask) : 0;
    int gold    = p ? popcount32(p->gold_mask) : 0;
    int tier    = p ? p->active_tier : 1;

    if (l1 && n1 > 0) {
        snprintf(l1, n1, "%s (%s) - Rank: %s | Ops: %d/%d",
                 cname, (f && f->name[0]) ? f->name : "Unit", title, cleared, total_ops);
    }
    if (l2 && n2 > 0) {
        snprintf(l2, n2, "Medals: %dB / %dS / %dG | Threat Tier: %d | Use /brief for active Op.",
                 bronze, silver, gold, tier);
    }
}
