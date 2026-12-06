#include <stdio.h>
#include <string.h>
#include "offline_bots.h"

void mode_tick_respawns(uint32_t now_ms) {
    for (int i = 0; i < g_num_bots; i++) {
        BotSlot *b = &g_bots[i];
        if (!b->active) continue;
        if (b->actor_idx <= 0 && b->respawn_at_ms > 0 && (int32_t)(now_ms - b->respawn_at_ms) >= 0) {
            b->respawn_at_ms = 0;
            bots_spawn_slot(i, i);
            bots_sync_roster_slot(i);
        }
    }
}

void mode_copy_live_to_summary_roster(void) {
    memcpy((void *)VA_SUMMARY_ROSTER, (const void *)VA_LIVE_ROSTER,
           500 * PLAYER_ENTRY_STRIDE);
}

void mode_append_weighted_bots(int count, int team_id, const int *allowed_roles, int num_allowed) {
    if (count <= 0 || !allowed_roles || num_allowed <= 0) return;

    int role_pool[4][MAX_POOL];
    int role_cnt[4] = {0, 0, 0, 0};
    for (int i = 0; i < g_cfg.pool_count; i++) {
        int r = g_cfg.pool[i].role;
        if (r >= 0 && r < 4 && role_cnt[r] < MAX_POOL) {
            role_pool[r][role_cnt[r]++] = i;
        }
    }

    int weights[4] = { g_cfg.weight_soldier, g_cfg.weight_scientist, g_cfg.weight_reporter, g_cfg.weight_godzilla };
    int w_sum = 0;
    for (int k = 0; k < num_allowed; k++) {
        int r = allowed_roles[k];
        if (r >= 0 && r < 4 && weights[r] > 0) w_sum += weights[r];
    }

    static int s_cursor[4] = {0, 0, 0, 0};
    for (int i = 0; i < count && g_num_bots < MAX_BOTS; i++) {
        int role = allowed_roles[i % num_allowed];
        if (w_sum > 0) {
            int m = i % w_sum;
            int acc = 0;
            for (int k = 0; k < num_allowed; k++) {
                int r = allowed_roles[k];
                int w = (r >= 0 && r < 4 && weights[r] > 0) ? weights[r] : 0;
                if (m < acc + w) { role = r; break; }
                acc += w;
            }
        }

        BotSlot *b = &g_bots[g_num_bots];
        memset(b, 0, sizeof(*b));
        b->active = 1;
        b->roster_slot = g_num_bots + 1;
        b->role = role;
        b->team_id = team_id;
        b->breath_charges = 6;
        b->monster_template = (role == 3) ? 1 : (role == 1 ? 4 : 2);

        if (role_cnt[role] > 0) {
            int p_idx = role_pool[role][s_cursor[role] % role_cnt[role]];
            const BotTemplate *t = &g_cfg.pool[p_idx];
            strncpy(b->name, t->name, sizeof(b->name) - 1);
            s_cursor[role]++;
            b->primary_spell   = t->primary_spell;
            b->secondary_spell = t->secondary_spell;
            b->image_id        = t->image_id;
            b->max_hits        = t->max_hits;
            b->max_velocity    = t->max_velocity;
            b->skill           = t->skill;
            b->trait           = t->trait;
        } else {
            const char *pfx = (role == 0) ? "Trooper" : (role == 1 ? "LabTech" : "Hatchling");
            snprintf(b->name, sizeof(b->name), "%s-%u", pfx, (unsigned)(g_num_bots + 1) & 0x3Fu);
            b->primary_spell   = (role == 0) ? 1 : (role == 1 ? 23 : 3);
            b->secondary_spell = (role == 0) ? 35 : (role == 1 ? 24 : 16);
            b->image_id        = (role == 0) ? 1 : (role == 1 ? 11 : 16);
            b->max_hits        = (role == 3) ? 125 : 100;
            b->max_velocity    = (role == 3) ? 132 : 108;
            b->skill           = SKILL_REGULAR;
            b->trait           = TRAIT_BALANCED;
        }
        g_num_bots++;
    }
}

void mode_append_reporters(int count) {
    if (count <= 0) return;
    int rep_pool[MAX_POOL], rep_cnt = 0;
    for (int i = 0; i < g_cfg.pool_count; i++) {
        if (g_cfg.pool[i].role == 2 && rep_cnt < MAX_POOL) {
            rep_pool[rep_cnt++] = i;
        }
    }
    for (int i = 0; i < count && g_num_bots < MAX_BOTS; i++) {
        BotSlot *b = &g_bots[g_num_bots];
        memset(b, 0, sizeof(*b));
        b->active = 1;
        b->roster_slot = g_num_bots + 1;
        b->role = 2;
        b->team_id = 0;
        b->monster_template = 5;
        if (rep_cnt > 0) {
            const BotTemplate *t = &g_cfg.pool[rep_pool[i % rep_cnt]];
            strncpy(b->name, t->name, sizeof(b->name) - 1);
            b->primary_spell   = t->primary_spell;
            b->secondary_spell = t->secondary_spell;
            b->image_id        = t->image_id;
            b->max_hits        = t->max_hits;
            b->max_velocity    = t->max_velocity;
            b->skill           = t->skill;
            b->trait           = t->trait;
        } else {
            snprintf(b->name, sizeof(b->name), "Reporter-%u", (unsigned)(i + 1) & 0x3Fu);
            b->primary_spell   = 14;
            b->image_id        = 6 + (i % 5);
            b->max_hits        = 70;
            b->max_velocity    = 105;
            b->skill           = SKILL_REGULAR;
            b->trait           = TRAIT_CAUTIOUS;
        }
        g_num_bots++;
    }
}
