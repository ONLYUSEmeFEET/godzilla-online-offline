#include "offline_bots.h"
#include <stdlib.h>
#include <string.h>

/* ============================================================================
 * Phase 3A: Flight-Time Projectiles, AOE Splash, Proximity Mines & Bot CC
 * ============================================================================ */
#define MAX_PENDING_IMPACTS 64
#define MAX_PENDING_MINES   24

typedef struct {
    int      active;
    int      tx, ty, tz;
    int      spell_id;
    int      splash_r;
    int      owner_actor;
    int      owner_slot;
    int      owner_team;
    uint32_t impact_ms;
} PendingImpact;

typedef struct {
    int      active;
    int      x, y, z;
    int      owner_actor;
    int      owner_slot;
    int      owner_team;
    uint32_t armed_ms;
    uint32_t expire_ms;
} PendingMine;

static PendingImpact g_impacts[MAX_PENDING_IMPACTS];
static PendingMine   g_mines[MAX_PENDING_MINES];

void combat_reset(void) {
    memset(g_impacts, 0, sizeof(g_impacts));
    memset(g_mines, 0, sizeof(g_mines));
}

void combat_apply_cc(int victim_slot, int spell_id, int owner_actor, int owner_slot, uint32_t now_ms) {
    if (victim_slot < 0 || victim_slot >= g_num_bots) return;
    BotSlot *v = &g_bots[victim_slot];
    if (!v->active || v->actor_idx <= 0) return;

    switch (spell_id) {
        case 23: /* Air Taser: 20% slow 3s */
            if (v->slow_until_ms == 0 || (int32_t)(now_ms - v->slow_until_ms) >= 0 || v->slow_pct <= 20) {
                v->slow_pct = 20;
                v->slow_until_ms = now_ms + 3000u;
            }
            break;
        case 24: /* Stun Baton: 50% slow 3s */
            if (v->slow_until_ms == 0 || (int32_t)(now_ms - v->slow_until_ms) >= 0 || v->slow_pct <= 50) {
                v->slow_pct = 50;
                v->slow_until_ms = now_ms + 3000u;
            }
            break;
        case 27: /* Foam Ball: 80% slow 3s */
            v->slow_pct = 80;
            v->slow_until_ms = now_ms + 3000u;
            break;
        case 26: /* Pepper Spray: blind + DoT 3s */
            v->blind_until_ms = now_ms + 3000u;
            v->dot_dmg = 4;
            v->dot_next_ms = now_ms + 1000u;
            v->dot_owner_actor = owner_actor;
            v->dot_owner_slot  = owner_slot;
            break;
        case 25: /* Pepper Grenade */
        case 32: /* Pepper Cloud: blind + DoT 5s */
            v->blind_until_ms = now_ms + 5000u;
            v->dot_dmg = 5;
            v->dot_next_ms = now_ms + 1000u;
            v->dot_owner_actor = owner_actor;
            v->dot_owner_slot  = owner_slot;
            break;
        case 34: /* BabyG Tail: 33% chance 1.5s full stun */
            if ((rand() % 3) == 0) {
                v->stun_until_ms = now_ms + 1500u;
            }
            break;
        default:
            break;
    }
}

static int spell_splash_radius(int spell_id) {
    switch (spell_id) {
        case 2:  return 128; /* Rocket Launcher */
        case 3:  return 64;  /* Breath Burst */
        case 4:  return 48;  /* Grenade Launcher */
        case 18: return 48;  /* Hand Grenade */
        case 25: return 48;  /* Pepper Grenade */
        default: return 0;
    }
}

static int spell_proj_velocity(int spell_id) {
    switch (spell_id) {
        case 2:  return 260;
        case 3:  return 280;
        case 4:  return 240;
        case 18: return 210;
        case 25: return 210;
        default: return 240;
    }
}

static int resolve_safe_attacker_actor(int owner_actor, int owner_slot) {
    if (owner_actor == -1) return -1;
    if (owner_slot >= 0 && owner_slot < g_num_bots &&
        g_bots[owner_slot].active && g_bots[owner_slot].actor_idx == owner_actor) {
        return owner_actor;
    }
    return 0;
}

int combat_place_mine(int bot_idx, uint32_t now_ms) {
    if (bot_idx < 0 || bot_idx >= g_num_bots) return 0;
    BotSlot *b = &g_bots[bot_idx];
    if (!b->active || b->role != 0 || b->actor_idx <= 0) return 0;
    if (b->mine_cd_until_ms != 0 && (int32_t)(now_ms - b->mine_cd_until_ms) < 0) return 0;

    int owned = 0, free_slot = -1;
    for (int i = 0; i < MAX_PENDING_MINES; i++) {
        if (g_mines[i].active) {
            if (g_mines[i].owner_slot == bot_idx && g_mines[i].owner_actor == b->actor_idx) owned++;
        } else if (free_slot < 0) {
            free_slot = i;
        }
    }
    if (owned >= 2 || free_slot < 0) return 0;

    uint8_t *a = actor_ptr(b->actor_idx);
    if (!a) return 0;
    int x = (uint16_t)(*(int16_t *)(a + ACT_OFF_X_INT));
    int y = (uint16_t)(*(int16_t *)(a + ACT_OFF_Y_INT));
    int z = *(int16_t *)(a + ACT_OFF_Z_INT);

    PendingMine *m = &g_mines[free_slot];
    m->active      = 1;
    m->x           = x;
    m->y           = y;
    m->z           = z;
    m->owner_actor = b->actor_idx;
    m->owner_slot  = bot_idx;
    m->owner_team  = *(int16_t *)(a + ACT_OFF_TEAM);
    m->armed_ms    = now_ms + 1500u;
    m->expire_ms   = now_ms + 180000u;
    b->mine_cd_until_ms = now_ms + 35000u;
    bots_play_spatial_sfx(x, y, SFX_PLACE_MINE, 512);
    return 1;
}

static int roll_spell_damage(int spell_id);

static void apply_bot_damage_and_cc(int target_actor, int target_slot, int dmg, int spell_id,
                                    int owner_actor, int owner_slot, uint32_t now_ms) {
    uint8_t *t = actor_ptr(target_actor);
    if (!t || *(int16_t *)(t + ACT_OFF_ACTIVE) == 0 ||
        *(int16_t *)(t + ACT_OFF_TYPE) != 2 ||
        *(int16_t *)(t + ACT_OFF_CUR_HITS) <= 0) return;

    if (target_slot >= 0 && g_bots[target_slot].spawn_protect_until_ms != 0 &&
        (int32_t)(now_ms - g_bots[target_slot].spawn_protect_until_ms) < 0) {
        return;
    }

    int safe_att = resolve_safe_attacker_actor(owner_actor, owner_slot);
    int tx = (uint16_t)(*(int16_t *)(t + ACT_OFF_X_INT));
    int ty = (uint16_t)(*(int16_t *)(t + ACT_OFF_Y_INT));

    if (target_slot >= 0 && spell_id > 0) {
        combat_apply_cc(target_slot, spell_id, owner_actor, owner_slot, now_ms);
    }
    if (dmg <= 0) return;

    *(int16_t *)(t + ACT_OFF_CUR_HITS) -= (int16_t)dmg;
    if (safe_att != 0) {
        *(int16_t *)(t + ACT_OFF_ATTACKER) = (int16_t)safe_att;
        perception_on_damage(target_actor, safe_att, tx, ty, now_ms);
    }
    if (*(int16_t *)(t + ACT_OFF_CUR_HITS) <= 0) {
        bots_kill_actor(target_actor);
    }
}

void combat_tick(uint32_t now_ms) {
    /* 1. Tick Pepper DoT on live bots (fixes retail 0x004330E0 Slot-5 off-by-one) */
    for (int i = 0; i < g_num_bots; i++) {
        BotSlot *b = &g_bots[i];
        if (!b->active || b->actor_idx <= 0) continue;
        if (b->blind_until_ms != 0 && (int32_t)(now_ms - b->blind_until_ms) >= 0) {
            b->blind_until_ms = 0;
            b->dot_dmg = 0;
            b->dot_next_ms = 0;
        }
        if (b->dot_dmg > 0 && b->dot_next_ms != 0 && (int32_t)(now_ms - b->dot_next_ms) >= 0) {
            b->dot_next_ms = now_ms + 1000u;
            apply_bot_damage_and_cc(b->actor_idx, i, b->dot_dmg, 0, b->dot_owner_actor, b->dot_owner_slot, now_ms);
        }
    }

    /* 2. Resolve due flight-time projectile impacts (bot-vs-bot AOE splash + CC) */
    for (int i = 0; i < MAX_PENDING_IMPACTS; i++) {
        PendingImpact *im = &g_impacts[i];
        if (!im->active) continue;
        if ((int32_t)(now_ms - im->impact_ms) < 0) continue;
        im->active = 0;

        int r = im->splash_r > 0 ? im->splash_r : 36;
        int r2 = r * r;
        int base_dmg = roll_spell_damage(im->spell_id);
        for (int j = 0; j < g_num_bots; j++) {
            BotSlot *v = &g_bots[j];
            if (!v->active || v->actor_idx <= 0 || v->role == 2) continue;
            if (bots_is_team_mode() && v->team_id == im->owner_team) continue;
            uint8_t *va = actor_ptr(v->actor_idx);
            if (!va || *(int16_t *)(va + ACT_OFF_ACTIVE) == 0 ||
                *(int16_t *)(va + ACT_OFF_CUR_HITS) <= 0) continue;
            int16_t vteam = *(int16_t *)(va + ACT_OFF_TEAM);
            if (vteam == 0 || (bots_is_team_mode() && vteam == im->owner_team)) continue;
            if (v->actor_idx == im->owner_actor) continue;

            int dx = (uint16_t)(*(int16_t *)(va + ACT_OFF_X_INT)) - im->tx;
            int dy = (uint16_t)(*(int16_t *)(va + ACT_OFF_Y_INT)) - im->ty;
            int dz = *(int16_t *)(va + ACT_OFF_Z_INT) - im->tz;
            if (dz < -80 || dz > 80) continue;
            int d2 = dx * dx + dy * dy;
            if (d2 > r2) continue;
            int dmg = base_dmg - (base_dmg * d2) / (2 * r2 + 1);
            if (dmg < 1) dmg = 1;
            apply_bot_damage_and_cc(v->actor_idx, j, dmg, im->spell_id, im->owner_actor, im->owner_slot, now_ms);
        }
    }

    /* 3. Tick Soldier Proximity Mines (64u trigger, 180s lifetime, 50..120 dmg) */
    uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
    uint8_t *ch   = *(uint8_t **)VA_CHAR_PTR;
    for (int i = 0; i < MAX_PENDING_MINES; i++) {
        PendingMine *m = &g_mines[i];
        if (!m->active) continue;
        if ((int32_t)(now_ms - m->expire_ms) >= 0) {
            m->active = 0;
            continue;
        }
        if ((int32_t)(now_ms - m->armed_ms) < 0) continue;

        int triggered = 0;
        for (int j = 0; j < g_num_bots; j++) {
            BotSlot *v = &g_bots[j];
            if (!v->active || v->actor_idx <= 0 || v->role == 2) continue;
            if (v->actor_idx == m->owner_actor) continue;
            if (bots_is_team_mode() && v->team_id == m->owner_team) continue;
            uint8_t *va = actor_ptr(v->actor_idx);
            if (!va || *(int16_t *)(va + ACT_OFF_ACTIVE) == 0 ||
                *(int16_t *)(va + ACT_OFF_CUR_HITS) <= 0) continue;
            int dx = (uint16_t)(*(int16_t *)(va + ACT_OFF_X_INT)) - m->x;
            int dy = (uint16_t)(*(int16_t *)(va + ACT_OFF_Y_INT)) - m->y;
            int dz = *(int16_t *)(va + ACT_OFF_Z_INT) - m->z;
            if (dz >= -72 && dz <= 72 && dx * dx + dy * dy <= 64 * 64) {
                triggered = 1;
                break;
            }
        }
        if (!triggered && pctx && ch && *(int32_t *)(pctx + 0xDC) == 0 && *(int32_t *)(ch + 0x7C) != 2) {
            int lteam = *(int32_t *)(pctx + 0xD4);
            if (!bots_is_team_mode() || lteam != m->owner_team) {
                int dx = *(int32_t *)(pctx + 0x20) - m->x;
                int dy = *(int32_t *)(pctx + 0x24) - m->y;
                int dz = (*(int32_t *)(pctx + 0x30) - *(int32_t *)(pctx + 0x64)) - m->z;
                if (dz >= -72 && dz <= 72 && dx * dx + dy * dy <= 64 * 64) {
                    triggered = 1;
                }
            }
        }
        if (!triggered) continue;

        m->active = 0;
        bots_play_spatial_sfx(m->x, m->y, SFX_MINE_EXPL, 640);
        int mdmg = 50 + (rand() % 71);
        for (int j = 0; j < g_num_bots; j++) {
            BotSlot *v = &g_bots[j];
            if (!v->active || v->actor_idx <= 0 || v->role == 2) continue;
            if (v->actor_idx == m->owner_actor) continue;
            if (bots_is_team_mode() && v->team_id == m->owner_team) continue;
            uint8_t *va = actor_ptr(v->actor_idx);
            if (!va || *(int16_t *)(va + ACT_OFF_ACTIVE) == 0 ||
                *(int16_t *)(va + ACT_OFF_CUR_HITS) <= 0) continue;
            int dx = (uint16_t)(*(int16_t *)(va + ACT_OFF_X_INT)) - m->x;
            int dy = (uint16_t)(*(int16_t *)(va + ACT_OFF_Y_INT)) - m->y;
            if (dx * dx + dy * dy <= 96 * 96) {
                apply_bot_damage_and_cc(v->actor_idx, j, mdmg, 17, m->owner_actor, m->owner_slot, now_ms);
            }
        }
        if (pctx && ch && *(int32_t *)(pctx + 0xDC) == 0 && *(int32_t *)(ch + 0x7C) != 2 &&
            *(int32_t *)0x0076CA30 == 0) {
            int lteam = *(int32_t *)(pctx + 0xD4);
            if (!bots_is_team_mode() || lteam != m->owner_team) {
                int dx = *(int32_t *)(pctx + 0x20) - m->x;
                int dy = *(int32_t *)(pctx + 0x24) - m->y;
                if (dx * dx + dy * dy <= 96 * 96) {
                    engine_lock_state(2);
                    int32_t hp = *(int32_t *)(ch + 0x54);
                    hp -= mdmg * 100;
                    if (hp < 100) hp = 100;
                    *(int32_t *)(ch + 0x54) = hp;
                    engine_unlock_state(2);
                    bots_hud_msg("Proximity Mine detonated!");
                }
            }
        }
    }
}

/* ============================================================================
 * Phase 2A: Native Single-Authority Bolt Raycast & SPELL.BIN WeaponSpec Table
 * Replaces retail combat_raycast_actor_bolt (VA 0x00454BD0, hooked at sole
 * caller VA 0x004533FE / raw 0x0527FE) to fix:
 *   1. Retail 64x64 tile cutoff (47%-86% deadzone across 128x128 arenas)
 *   2. Flat 2D Z ray (adds 3D Z-pitch toward target mid-height)
 *   3. Missing team / Reporter / item (type==0) / spawn-protect filters
 *   4. Missing VA_SOLID_GRID / VA_TILE_FLAGS / passable-aware THIN checks
 * ============================================================================ */

typedef struct {
    int loaded;
    int spell_type; /* 1=PROJ, 6=BOLT */
    int range;      /* True SPELL.BIN range (+0x120 for Bolt, 520 for Proj) */
    int travel_ms;  /* Bolt travel duration (+0x124) */
    int dice;
    int num_dice;
    int base;
    int overlay_id; /* Type 6 Bolt status overlay (+0x84) */
} WeaponSpec;

static WeaponSpec g_weapons[45];

/* Transient 3D aim pitch context set strictly around bots_monster_cast() */
static int g_aim_z_valid       = 0;
static int g_aim_shooter_actor = 0;
static int g_aim_target_z      = 0;
static int g_aim_target_dist   = 0;

static int isqrt32_c(int v) {
    if (v <= 0) return 0;
    uint32_t x = (uint32_t)v;
    uint32_t r = 0;
    uint32_t bit = 1u << 30;
    while (bit > x) bit >>= 2;
    while (bit != 0) {
        if (x >= r + bit) {
            x -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return (int)r;
}

void combat_load_weapon_specs(void) {
    memset(g_weapons, 0, sizeof(g_weapons));
    g_aim_z_valid = 0;
    g_aim_shooter_actor = 0;

    uint8_t **tbl = (uint8_t **)VA_SPELLS_TABLE;
    for (int id = 1; id <= 44; id++) {
        uint8_t *obj = tbl[id];
        if (!obj) continue;
        int stype = *(int32_t *)(obj + 0x04);
        g_weapons[id].loaded = 1;
        g_weapons[id].spell_type = stype;
        if (stype == 6) {
            int rng = *(int32_t *)(obj + 0x120);
            if (rng < 44) rng = 44;
            if (rng > 768) rng = 768;
            g_weapons[id].range      = rng;
            g_weapons[id].travel_ms  = *(int32_t *)(obj + 0x124);
            g_weapons[id].dice       = *(int32_t *)(obj + 0xE4);
            g_weapons[id].num_dice   = *(int32_t *)(obj + 0xE8);
            g_weapons[id].base       = *(int32_t *)(obj + 0xEC);
            g_weapons[id].overlay_id = *(int32_t *)(obj + 0x84);
        } else if (stype == 1) {
            g_weapons[id].range     = 520;
            g_weapons[id].travel_ms = 500;
            g_weapons[id].dice      = *(int32_t *)(obj + 0xC8);
            g_weapons[id].num_dice  = *(int32_t *)(obj + 0xCC);
            g_weapons[id].base      = *(int32_t *)(obj + 0xD0);
        } else {
            g_weapons[id].range = 320;
        }
    }
}

int combat_weapon_range(int spell_id) {
    if (spell_id >= 1 && spell_id <= 44 && g_weapons[spell_id].loaded) {
        int rng = g_weapons[spell_id].range;
        if (rng > 620) rng = 620;
        if (rng < 44) rng = 44;
        return rng;
    }
    if (spell_id == 15 || spell_id == 34) return 48;
    if (spell_id == 24) return 64;
    if (spell_id == 16) return 112;
    if (spell_id == 26) return 200;
    if (spell_id == 23) return 256;
    if (spell_id == 3)  return 312;
    if (spell_id == 35) return 350;
    return 620;
}

/* Irwin-Hall Gaussian-ish sample in [-1.0, +1.0] (mean 0, sigma ~0.29) without <math.h> */
static double gaussian_unit(void) {
    double s = 0.0;
    for (int i = 0; i < 4; i++) {
        s += (double)(rand() & 1023) / 1024.0;
    }
    return (s - 2.0) * 0.5;
}

/* Compute aim spread sigma in engine angle units (4096 = 360 deg -> 11.38 units/deg) */
static double compute_spread_units(const BotSlot *b, int spell_id, int dist2) {
    double base_deg = 6.5;
    if (b->skill == SKILL_ROOKIE) base_deg = 10.5;
    else if (b->skill == SKILL_ELITE) base_deg = 4.2;

    /* Automatic MG recoil + Rocket spread so Soldier bots don't melt other classes at 90% accuracy */
    if (spell_id == 1) {
        base_deg *= 1.25;
    } else if (spell_id == 2 && b->skill != SKILL_ELITE) {
        base_deg *= 1.30;
    }

    switch (g_cfg.difficulty) {
        case DIFF_EASY:    base_deg *= 1.45; break;
        case DIFF_HARD:    base_deg *= 0.80; break;
        case DIFF_VETERAN: base_deg *= 0.60; break;
        default: break;
    }

    if (dist2 > 256 * 256) {
        base_deg *= 1.20;
    }
    return base_deg * (4096.0 / 360.0);
}

static int is_explosive_spell(int spell_id) {
    return (spell_id == 2 || spell_id == 3 || spell_id == 4 || spell_id == 18 || spell_id == 25);
}

static int roll_spell_damage(int spell_id) {
    int dmg = 0;
    if (spell_id >= 1 && spell_id <= 44 && g_weapons[spell_id].loaded) {
        int dice = g_weapons[spell_id].dice;
        int nd   = g_weapons[spell_id].num_dice;
        int base = g_weapons[spell_id].base;
        if (dice > 0 && nd > 0) {
            dmg = bots_roll_dmg(dice, nd, base);
        }
    }
    if (is_explosive_spell(spell_id)) {
        dmg = (dmg + 1) / 2;
    }
    if (dmg < 6) dmg = 6 + (rand() % 4);
    if (dmg > 45) dmg = 45;
    return dmg;
}

static void consume_babyg_breath(BotSlot *b, int spell_id, uint32_t now_ms) {
    if (b && b->role == 3 && spell_id == 3) {
        if (b->breath_charges > 0) b->breath_charges--;
        if (b->next_breath_ms == 0) {
            b->next_breath_ms = now_ms + 10000; /* 1 charge / 10s = 60s full refill */
        }
    }
}

/* Hook #23 @ VA 0x004533FE (raw 0x0527FE): replaces combat_raycast_actor_bolt (VA 0x00454BD0).
 * __fastcall int(int shooter_actor, int *in_out_range, int *out_hit_type) [ret 4]. */
int __fastcall hook_raycast_actor_bolt(int shooter_actor, int *in_out_range, int *out_hit_type) {
    if (!in_out_range || !out_hit_type) return 0xFFFF;
    *out_hit_type = 0;

    int max_range = *in_out_range;
    if (max_range <= 0) return 0xFFFF;
    if (max_range > 2048) max_range = 2048;

    uint8_t *s = actor_ptr(shooter_actor);
    if (!s) return 0xFFFF;

    int sx = (uint16_t)(*(int16_t *)(s + ACT_OFF_X_INT));
    int sy = (uint16_t)(*(int16_t *)(s + ACT_OFF_Y_INT));
    int sz = *(int16_t *)(s + ACT_OFF_Z_INT);
    int ang = ((int)*(int16_t *)(s + ACT_OFF_ANGLE)) & 4095;
    int16_t s_team = *(int16_t *)(s + ACT_OFF_TEAM);

    int32_t cur_x = sx << 16;
    int32_t cur_y = sy << 16;
    int64_t cur_z = (int64_t)(sz + 32) * 65536LL;

    const int32_t *sin_tbl = (const int32_t *)VA_SIN_TABLE;
    const int32_t *cos_tbl = (const int32_t *)VA_COS_TABLE;
    int32_t step_x = -(sin_tbl[ang] * 8);
    int32_t step_y =  (cos_tbl[ang] * 8);
    int64_t step_z = 0;

    if (g_aim_z_valid && shooter_actor == g_aim_shooter_actor) {
        int steps_to_t = g_aim_target_dist >> 3;
        if (steps_to_t < 1) steps_to_t = 1;
        step_z = ((int64_t)(g_aim_target_z - (sz + 32)) * 65536LL) / (int64_t)steps_to_t;
        if (step_z >  16LL * 65536LL) step_z =  16LL * 65536LL;
        if (step_z < -16LL * 65536LL) step_z = -16LL * 65536LL;
    }

    const uint8_t *solid       = (const uint8_t *)VA_SOLID_GRID;
    const uint8_t *tflags      = (const uint8_t *)VA_TILE_FLAGS;
    const int16_t *base_ceil   = (const int16_t *)0x00940D48;
    const int16_t *upper_floor = (const int16_t *)0x0095E640;

    int32_t total_a = *(int32_t *)VA_TOTAL_ACTORS;
    if (total_a < 0) total_a = 0;
    if (total_a > MAX_ACTORS) total_a = MAX_ACTORS;

    uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
    uint8_t *ch   = *(uint8_t **)VA_CHAR_PTR;
    int local_alive = (pctx && *(int32_t *)(pctx + 0xDC) == 0);
    int local_is_rep = (ch && *(int32_t *)(ch + 0x7C) == 2);
    int local_team = pctx ? *(int32_t *)(pctx + 0xD4) : 0;
    int px = local_alive ? *(int32_t *)(pctx + 0x20) : 0;
    int py = local_alive ? *(int32_t *)(pctx + 0x24) : 0;
    int pz = local_alive ? *(int32_t *)(pctx + 0x30) : 0;
    int p_feet_z = local_alive ? (pz - *(int32_t *)(pctx + 0x64)) : 0;

    int bot_mode = (bots_is_offline_mode() && bots_in_match() && g_cfg.mode != MODE_CLASSIC);
    uint32_t now_ms = bots_now_ms();
    int num_steps = max_range >> 3;
    int prev_wx = sx, prev_wy = sy, prev_wz = sz + 32;

    int s_slot  = bots_find_by_actor(shooter_actor);
    int s_spell = *(int16_t *)(s + ACT_OFF_SPELL);
    for (int step = 0; step < num_steps; step++) {
        int tx = cur_x >> 22;
        int ty = cur_y >> 22;
        int dist = (step + 1) * 8;
        if (dist < 8) dist = 8;

        if (tx < 0 || tx >= NAV_SIZE || ty < 0 || ty >= NAV_SIZE) {
            *in_out_range = dist;
            return 0xFFFF;
        }
        int tidx = (tx << 7) + ty;
        if (solid[tidx] == 1 || tflags[tidx] == 0xFA || tflags[tidx] == 0xFB) {
            *in_out_range = dist;
            return 0xFFFF;
        }

        int wx = cur_x >> 16;
        int wy = cur_y >> 16;
        int wz = (int)(cur_z >> 16);

        int fz = bots_floor_z(wx, wy, wz);
        if (wz < fz || (wz < (int)upper_floor[tidx] && wz > (int)base_ceil[tidx])) {
            *in_out_range = dist;
            return 0xFFFF;
        }

        /* Passable-aware THIN wall intersection */
        if (step > 0) {
            int hit_thin = -1;
            if (nav_thin_segment_hit(prev_wx, prev_wy, prev_wz, wx, wy, wz, &hit_thin)) {
                *out_hit_type = 3;
                *in_out_range = dist;
                return hit_thin;
            }
        }

        /* Check active combat actors (skip shooter, non-combat types like items/fish, teammates, Reporters, spawn-protected) */
        for (int aidx = 1; aidx < total_a; aidx++) {
            if (aidx == shooter_actor) continue;
            uint8_t *a = actor_ptr(aidx);
            if (!a || *(int16_t *)(a + ACT_OFF_ACTIVE) == 0) continue;
            int16_t atype = *(int16_t *)(a + ACT_OFF_TYPE);
            if (atype != 2 && atype != 4) continue;
            if (*(int16_t *)(a + ACT_OFF_CUR_HITS) <= 0) continue;

            if (bot_mode) {
                int16_t ateam = *(int16_t *)(a + ACT_OFF_TEAM);
                if (ateam == 0 || (bots_is_team_mode() && ateam == s_team)) continue;
            }

            int ax = (uint16_t)(*(int16_t *)(a + ACT_OFF_X_INT));
            int ay = (uint16_t)(*(int16_t *)(a + ACT_OFF_Y_INT));
            int az = *(int16_t *)(a + ACT_OFF_Z_INT);
            int aw = (uint16_t)(*(int16_t *)(a + ACT_OFF_WIDTH));
            int ah = (uint16_t)(*(int16_t *)(a + ACT_OFF_HEIGHT));
            if (aw < 12) aw = 16;
            if (ah < 24) ah = 48;

            if (wx > ax - aw - 8 && wx < ax + aw + 8 &&
                wy > ay - aw - 8 && wy < ay + aw + 8 &&
                wz > az && wz < az + ah) {
                if (bot_mode) {
                    int bslot = bots_find_by_actor(aidx);
                    if (bslot >= 0 && g_bots[bslot].spawn_protect_until_ms != 0 &&
                        (int32_t)(now_ms - g_bots[bslot].spawn_protect_until_ms) < 0) {
                        continue;
                    }
                    if (bslot >= 0) {
                        combat_apply_cc(bslot, s_spell, shooter_actor, s_slot, now_ms);
                    }
                }
                *out_hit_type = 2;
                *in_out_range = dist;
                telemetry_on_bolt_hit(shooter_actor, tx, ty);
                return aidx;
            }
        }

        /* Check local player (skip dead, Reporter, or same-team in offline bot modes) */
        if (local_alive) {
            int skip_local = 0;
            if (bot_mode) {
                if (local_is_rep) skip_local = 1;
                else if (bots_is_team_mode() && s_team == local_team) skip_local = 1;
            }
            if (!skip_local &&
                wx > px - 20 && wx < px + 20 &&
                wy > py - 20 && wy < py + 20 &&
                wz > p_feet_z && wz < pz + 56) {
                *out_hit_type = 1;
                *in_out_range = dist;
                telemetry_on_bolt_hit(shooter_actor, tx, ty);
                return 0;
            }
        }

        prev_wx = wx;
        prev_wy = wy;
        prev_wz = wz;
        cur_x += step_x;
        cur_y += step_y;
        cur_z += step_z;
    }

    *in_out_range = max_range;
    return 0xFFFF;
}

/* Called directly from brain.c: bot firing at local player (returns 1 if shot fired) */
int combat_fire_at_player(int shooter_actor) {
    if (shooter_actor <= 0 || shooter_actor >= MAX_ACTORS) return 0;
    if (!bots_is_offline_mode() || !bots_in_match() || g_cfg.mode == MODE_CLASSIC) {
        bots_monster_cast(shooter_actor);
        return 1;
    }

    int s_idx = bots_find_by_actor(shooter_actor);
    if (s_idx < 0) {
        bots_monster_cast(shooter_actor);
        return 1;
    }

    BotSlot *b = &g_bots[s_idx];
    if (b->role == 2) return 0; /* Reporters never fire */

    uint8_t *pctx = *(uint8_t **)VA_PLAYER_CTX_PTR;
    uint8_t *ch   = *(uint8_t **)VA_CHAR_PTR;
    if (!pctx || *(int32_t *)(pctx + 0xDC) != 0) return 0;
    if (ch && *(int32_t *)(ch + 0x7C) == 2) return 0;

    uint8_t *s = actor_ptr(shooter_actor);
    if (!s || *(int16_t *)(s + ACT_OFF_ACTIVE) == 0 || *(int16_t *)(s + ACT_OFF_CUR_HITS) <= 0) return 0;

    int16_t s_team = *(int16_t *)(s + ACT_OFF_TEAM);
    int local_team = *(int32_t *)(pctx + 0xD4);
    if (s_team == 0 || (bots_is_team_mode() && s_team == local_team)) return 0;

    uint32_t now_ms = bots_now_ms();
    if (lms_is_staging(now_ms)) return 0;
    if (eggs_bot_is_carrying(s_idx)) return 0; /* Retail EggStatica rule: egg carriers cannot fire */
    if (b->stun_until_ms != 0 && (int32_t)(now_ms - b->stun_until_ms) < 0) return 0;
    if (!perception_reaction_ready(b, -1, now_ms)) return 0;

    int sx = (uint16_t)(*(int16_t *)(s + ACT_OFF_X_INT));
    int sy = (uint16_t)(*(int16_t *)(s + ACT_OFF_Y_INT));
    int sz = *(int16_t *)(s + ACT_OFF_Z_INT);
    int px = *(int32_t *)(pctx + 0x20);
    int py = *(int32_t *)(pctx + 0x24);
    int pz_feet = *(int32_t *)(pctx + 0x30) - *(int32_t *)(pctx + 0x64);

    if (!nav_has_los(sx, sy, sz, px, py, pz_feet)) return 0;

    int dx = px - sx, dy = py - sy;
    int dist2 = dx * dx + dy * dy;
    int spell_id = *(int16_t *)(s + ACT_OFF_SPELL);
    int max_range = combat_weapon_range(spell_id);
    if (dist2 > max_range * max_range) return 0;

    int16_t orig_ang = *(int16_t *)(s + ACT_OFF_ANGLE);
    double spread = compute_spread_units(b, spell_id, dist2);
    if (ch && *(int32_t *)(ch + 0x7C) == 3) spread *= 1.35; /* BabyG speed/agility evasion */
    if (b->blind_until_ms != 0 && (int32_t)(now_ms - b->blind_until_ms) < 0) spread *= 3.0;
    int err_units = (int)(gaussian_unit() * spread * 2.0);
    *(int16_t *)(s + ACT_OFF_ANGLE) = (int16_t)((orig_ang + err_units) & 4095);
    if (spell_id == 16 && b->role == 3) {
        b->lunge_until_ms = now_ms + 250u;
    }

    g_aim_shooter_actor = shooter_actor;
    g_aim_target_z      = pz_feet + 32;
    g_aim_target_dist   = isqrt32_c(dist2);
    g_aim_z_valid       = 1;
    bots_monster_cast(shooter_actor);
    g_aim_z_valid       = 0;

    *(int16_t *)(s + ACT_OFF_ANGLE) = orig_ang;
    b->last_combat_ms = now_ms;
    consume_babyg_breath(b, spell_id, now_ms);
    telemetry_on_shot(b->role);
    perception_on_gunfire(shooter_actor, sx, sy, now_ms);
    return 1;
}

/* Called directly from brain.c: bot firing at another bot (returns 1 if shot fired) */
int combat_fire_at_bot(int shooter_actor) {
    if (shooter_actor <= 0 || shooter_actor >= MAX_ACTORS) return 0;
    if (!bots_is_offline_mode() || !bots_in_match() || g_cfg.mode == MODE_CLASSIC) {
        bots_monster_cast(shooter_actor);
        return 1;
    }

    uint8_t *s = actor_ptr(shooter_actor);
    if (!s || *(int16_t *)(s + ACT_OFF_ACTIVE) == 0 || *(int16_t *)(s + ACT_OFF_CUR_HITS) <= 0) return 0;

    int target_actor = *(int16_t *)(s + ACT_OFF_ATTACKER);
    if (target_actor <= 0 || target_actor >= MAX_ACTORS || target_actor == shooter_actor) {
        return 0;
    }

    uint8_t *t = actor_ptr(target_actor);
    if (!t || *(int16_t *)(t + ACT_OFF_ACTIVE) == 0 ||
        *(int16_t *)(t + ACT_OFF_TYPE) != 2 ||
        *(int16_t *)(t + ACT_OFF_CUR_HITS) <= 0) {
        return 0;
    }

    int16_t s_team = *(int16_t *)(s + ACT_OFF_TEAM);
    int16_t t_team = *(int16_t *)(t + ACT_OFF_TEAM);
    if (s_team == 0 || t_team == 0 || s_team == t_team) return 0;

    int s_idx = bots_find_by_actor(shooter_actor);
    BotSlot *sb = (s_idx >= 0) ? &g_bots[s_idx] : NULL;
    if (sb && sb->role == 2) return 0;

    uint32_t now_ms = bots_now_ms();
    if (lms_is_staging(now_ms)) return 0;
    if (s_idx >= 0 && eggs_bot_is_carrying(s_idx)) return 0; /* Retail EggStatica rule */
    if (sb && sb->stun_until_ms != 0 && (int32_t)(now_ms - sb->stun_until_ms) < 0) return 0;
    if (sb && !perception_reaction_ready(sb, target_actor, now_ms)) return 0;

    /* Respect spawn protection BEFORE casting */
    int t_slot = bots_find_by_actor(target_actor);
    if (t_slot >= 0 && g_bots[t_slot].spawn_protect_until_ms != 0 &&
        (int32_t)(now_ms - g_bots[t_slot].spawn_protect_until_ms) < 0) {
        return 0;
    }

    int sx = (uint16_t)(*(int16_t *)(s + ACT_OFF_X_INT));
    int sy = (uint16_t)(*(int16_t *)(s + ACT_OFF_Y_INT));
    int sz = *(int16_t *)(s + ACT_OFF_Z_INT);
    int tx = (uint16_t)(*(int16_t *)(t + ACT_OFF_X_INT));
    int ty = (uint16_t)(*(int16_t *)(t + ACT_OFF_Y_INT));
    int tz = *(int16_t *)(t + ACT_OFF_Z_INT);

    if (!nav_has_los(sx, sy, sz, tx, ty, tz)) {
        *(int16_t *)(s + ACT_OFF_ATTACKER) = 0;
        return 0;
    }

    int dx = tx - sx, dy = ty - sy;
    int dist2 = dx * dx + dy * dy;
    int spell_id = *(int16_t *)(s + ACT_OFF_SPELL);
    int max_range = combat_weapon_range(spell_id);
    if (dist2 > max_range * max_range) return 0;

    double spread = sb ? compute_spread_units(sb, spell_id, dist2) : (6.0 * (4096.0 / 360.0));
    if (sb && sb->blind_until_ms != 0 && (int32_t)(now_ms - sb->blind_until_ms) < 0) spread *= 3.0;
    int err_units = (int)(gaussian_unit() * spread * 2.0);
    if (sb && spell_id == 16 && sb->role == 3) {
        sb->lunge_until_ms = now_ms + 250u;
    }

    int16_t orig_ang = *(int16_t *)(s + ACT_OFF_ANGLE);
    *(int16_t *)(s + ACT_OFF_ANGLE) = (int16_t)((orig_ang + err_units) & 4095);

    int th = (uint16_t)(*(int16_t *)(t + ACT_OFF_HEIGHT));
    if (th < 24) th = 48;
    g_aim_shooter_actor = shooter_actor;
    g_aim_target_z      = tz + (th / 2);
    g_aim_target_dist   = isqrt32_c(dist2);
    g_aim_z_valid       = 1;
    bots_monster_cast(shooter_actor);
    g_aim_z_valid       = 0;

    *(int16_t *)(s + ACT_OFF_ANGLE) = orig_ang;

    if (sb) {
        sb->last_combat_ms = now_ms;
        consume_babyg_breath(sb, spell_id, now_ms);
        telemetry_on_shot(sb->role);
    }
    perception_on_gunfire(shooter_actor, sx, sy, now_ms);

    /* Type 6 (BOLT) weapons use native 0x00457850 as single damage authority (zero double-damage).
     * Type 1 (PROJ) explosive/slow weapons resolve via flight-time splash queue g_impacts[]. */
    int stype = (spell_id >= 1 && spell_id <= 44 && g_weapons[spell_id].loaded)
                ? g_weapons[spell_id].spell_type : 6;
    if (stype == 6) {
        return 1;
    }

    int splash_r = spell_splash_radius(spell_id);
    if (splash_r > 0) {
        int dist = isqrt32_c(dist2);
        if (dist < 0) dist = 0;
        int vel = spell_proj_velocity(spell_id);
        if (vel < 1) vel = 1;
        uint32_t delay_ms = (uint32_t)((dist * 1000) / vel);
        if (delay_ms < 50u) delay_ms = 50u;
        if (delay_ms > 2500u) delay_ms = 2500u;
        for (int k = 0; k < MAX_PENDING_IMPACTS; k++) {
            if (!g_impacts[k].active) {
                g_impacts[k].active      = 1;
                g_impacts[k].tx          = tx;
                g_impacts[k].ty          = ty;
                g_impacts[k].tz          = tz;
                g_impacts[k].spell_id    = spell_id;
                g_impacts[k].splash_r    = splash_r;
                g_impacts[k].owner_actor = shooter_actor;
                g_impacts[k].owner_slot  = s_idx;
                g_impacts[k].owner_team  = s_team;
                g_impacts[k].impact_ms   = now_ms + delay_ms;
                break;
            }
        }
        return 1;
    }

    int width = (uint16_t)(*(int16_t *)(t + ACT_OFF_WIDTH));
    if (width < 16) width = 20;
    double hit_radius = (double)width * (is_explosive_spell(spell_id) ? 2.2 : 1.45);
    double err_rad = (double)(err_units < 0 ? -err_units : err_units) * (6.2831853 / 4096.0);
    if ((err_rad * err_rad) * (double)dist2 > hit_radius * hit_radius) {
        return 1;
    }

    int dmg = roll_spell_damage(spell_id);
    apply_bot_damage_and_cc(target_actor, t_slot, dmg, spell_id, shooter_actor, s_idx, now_ms);
    return 1;
}
