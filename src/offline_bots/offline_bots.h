#ifndef OFFLINE_BOTS_H
#define OFFLINE_BOTS_H

#include <stdint.h>

#define MAX_BOTS           48
#define MAX_POOL           96
#define MAX_DROPPOINTS     21
#define MAX_ACTORS         1000  /* Verified actor_alloc @ 0x004301D2 (0..999; 1000+ is map grid!) */
#define BOT_ID_BASE        30000 /* Dedicated player_id / UID range (fits int16, never collides with engine UIDs) */

/* Verified Godzilla Online v0.71 Virtual Addresses */
#define VA_NET_MODE        0x0049DFE4  /* int32: 2 = online, != 2 = offline */
#define VA_PLAYER_CTX_PTR  0x007158C0  /* ptr to player context (+0x1c=id, +0x20/+0x24=x/y, +0x30=eye_z, +0x38=angle, +0x64=eye_h, +0x74=spell, +0xd4=team, +0xdc=is_dead, +0xca4=actor, +0xccc=session_kills) */
#define VA_SUMMARY_ROSTER  0x007158D0  /* PlayerEntry[500], stride 0xa4 */
#define VA_ARENA_STATE_PTR 0x00729924  /* ptr to arena state (+0x03=game_type, +0x40=ended, +0x44=winner_id) */
#define VA_LIVE_ROSTER     0x0072D288  /* PlayerEntry[500], stride 0xa4 */
#define VA_GRID_NAME       0x00741AC8  /* char[32]: current grid folder name e.g. "grid01" */
#define VA_TOTAL_ACTORS    0x00741AFC  /* int32: active high-water actor count */
#define VA_SCORE_PTR       0x0074D7F8  /* ptr to checksummed score struct (+0x7c=total_xp, +0x84=session_score, +0x90=deaths, +0x94=kills) */
#define VA_CHAR_PTR        0x0076C794  /* ptr to active character (+0x00=name, +0x7c=role) */
#define VA_END_MATCH_FLAG  0x0076CA60  /* int32: set to 1 to end match -> Summary Screen */
#define VA_MAX_PLAYER_IDX  0x0076CA64  /* int32: max populated slot index in players[] */
#define VA_SPELLS_TABLE    0x0076CAF8  /* void*[45]: +0x04=type, Type6 +0xE4..EC=dice/num/base +0x120=range, Type1 +0xC8..D0 */
#define VA_ACTORS_BASE     0x007F5870  /* Actor[1000] base+0x58, stride 0x2c4 (matches all ACT_OFF_* offsets) */
#define VA_SOLID_GRID      0x007F1818  /* uint8[128*128]: solid wall grid ((tx<<7)+ty; 1 = solid wall, @ 0x42DFC0) */
#define VA_TILE_FLAGS      0x0095A640  /* uint8[128*128]: tile flags ((tx<<7)+ty; 0xFA/0xFB = blocked, 0x0A = no-fire safe zone) */
#define VA_THIN_COUNT      0x006F8570  /* int32: live THIN/door count */
#define VA_THIN_BASE       0x009B140C  /* THIN array, stride 0x114 (active flag at th - 4 = 0x9B1408) */
#define VA_DROPPOINTS_X    0x006F8370  /* int32[21] tile X */
#define VA_DROPPOINTS_Y    0x006F83C4  /* int32[21] tile Y */
#define VA_NUM_DROPPOINTS  0x006F8568  /* int32 current arena droppoint count (verified @ 0x0044D02B) */
#define VA_MONGEN_COUNTS   0x006484F8  /* int32[] active count per monster_type */
#define VA_COS_TABLE       0x0049FEB8  /* int32[4096]: 16.16 fp cos(ang) */
#define VA_SIN_TABLE       0x004A3EB8  /* int32[4096]: 16.16 fp sin(ang) */

/* Verified struct strides & offsets */
#define PLAYER_ENTRY_STRIDE 0xA4
#define ACTOR_STRIDE        0x2C4

#define PE_OFF_ID           0x00  /* int16 (-1 = empty) */
#define PE_OFF_NAME         0x02  /* char[20] */
#define PE_OFF_DEATHS       0x2C  /* int16 */
#define PE_OFF_KILLS        0x2E  /* int16 */
#define PE_OFF_SCORE        0x32  /* int16 */
#define PE_OFF_ARENA        0x34  /* int16 (current arena ID, checked by ReporterCam @ 0x447980) */
#define PE_OFF_TEAM         0x36  /* int16 */
#define PE_OFF_CARRY_EGG    0x38  /* int16 (1 = carrying egg in EggStatica HUD) */
#define PE_OFF_IS_DEAD      0x3A  /* int16 (1 = eliminated / red name in LMS HUD) */
#define PE_OFF_ROLE         0x3C  /* int16 (0=Soldier, 1=Scientist, 2=Reporter, 3=BabyG) */
#define PE_OFF_ACTOR        0x56  /* int16 (0x72d2de - 0x72d288 = 0x56, used by ReporterCam) */
#define PE_OFF_SQUAD        0x98  /* char[12] */

#define ACT_OFF_UID         0x04  /* int32 */
#define ACT_OFF_ACTIVE      0x0C  /* int16 (0x7f587c, != 0 when live) */
#define ACT_OFF_TYPE        0x0E  /* int16 (2 = monster/bot, 4 = remote player) */
#define ACT_OFF_MTYPE       0x10  /* int16 */
#define ACT_OFF_X_FP        0x1C  /* int32 (x << 16) */
#define ACT_OFF_Y_FP        0x20  /* int32 (y << 16) */
#define ACT_OFF_Z_FP        0x24  /* int32 (z << 16) */
#define ACT_OFF_X_INT       0x28  /* int16 (read as uint16) */
#define ACT_OFF_Y_INT       0x2A  /* int16 (read as uint16) */
#define ACT_OFF_Z_INT       0x2C  /* int16 (signed) */
#define ACT_OFF_CUR_VEL     0x30  /* int16 (0x7f58a0) */
#define ACT_OFF_MAX_VEL     0x32  /* int16 (0x7f58a2) */
#define ACT_OFF_Z_VEL       0x34  /* int16 (0x7f58a4) */
#define ACT_OFF_ANGLE       0x36  /* int16 (0x7f58a6, 0..4095) */
#define ACT_OFF_IMAGE       0x3A  /* int16 */
#define ACT_OFF_WIDTH       0x78  /* int16 (0x7f58e8) */
#define ACT_OFF_HEIGHT      0x7A  /* int16 (0x7f58ea) */
#define ACT_OFF_CUR_HITS    0x7C  /* int16 */
#define ACT_OFF_MAX_HITS    0x7E  /* int16 */
#define ACT_OFF_NAMETAG     0x92  /* int16 (0x7f5902, floating team-colored name sprite) */
#define ACT_OFF_OVERHEAD    0x9A  /* int16 (0x7f590a, overhead sprite: 33=eggover.pcx) */
#define ACT_OFF_ATTACKER    0x1D4 /* int16 (-1 = local player, >0 = actor idx) */
#define ACT_OFF_SPELL       0x1D6 /* int16 (0x7f5a46) */
#define ACT_OFF_TEAM        0x1E0 /* int16 */
#define ACT_OFF_VOXEL       0x248 /* int16 (0x7f5ab8, voxel_model_id set by 0x00435680) */
#define ACT_OFF_IS_FILMED   0x258 /* int16 (0x7f5ac8, set by Reporter Acquire Target) */

typedef enum {
    MODE_FFA     = 0,
    MODE_CLASSIC = 1,
    MODE_TDM     = 2,
    MODE_EFNY    = 3,
    MODE_EGGS    = 4,
    MODE_LMS     = 5,
} GameModeId;

typedef enum {
    DIFF_EASY    = 0,
    DIFF_NORMAL  = 1,
    DIFF_HARD    = 2,
    DIFF_VETERAN = 3,
} BotDifficulty;

typedef enum {
    SKILL_ROOKIE  = 0,
    SKILL_REGULAR = 1,
    SKILL_ELITE   = 2,
} BotSkill;

typedef enum {
    TRAIT_CAUTIOUS = 0,
    TRAIT_BALANCED = 1,
    TRAIT_RECKLESS = 2,
} BotTrait;

typedef enum {
    STATE_ROAM    = 0,
    STATE_HUNT    = 1,
    STATE_ENGAGE  = 2,
    STATE_RETREAT = 3,
    STATE_REGROUP = 4,
    STATE_FILM    = 5,
    STATE_FORAGE  = 6,
} BotState;

typedef struct {
    char     name[20];
    int      role;            /* 0=Soldier, 1=Scientist, 2=Reporter, 3=Baby Godzilla */
    int      primary_spell;
    int      secondary_spell;
    int      image_id;
    int      max_hits;
    int      max_velocity;
    BotSkill skill;
    BotTrait trait;
} BotTemplate;

typedef struct {
    int   active;
    int   roster_slot;    /* 1-based slot in 0x0072d288 */
    int   actor_idx;      /* live index in 0x007f5870, or 0 if dead/waiting respawn */
    char  name[20];
    int   role;
    int   team_id;
    int   monster_template;
    int   primary_spell;
    int   secondary_spell;
    int   image_id;
    int   max_hits;
    int   max_velocity;
    BotSkill skill;
    BotTrait trait;

    /* Loadout & BabyG breath (6 charges, 1 charge / 10s = 60s full refill) */
    int      breath_charges;
    uint32_t next_breath_ms;
    uint32_t next_swap_ms;
    int      melee_cycle;

    /* Lifecycle & stuck watchdog */
    uint32_t respawn_at_ms;
    uint32_t spawn_protect_until_ms;
    int16_t  last_x;
    int16_t  last_y;
    uint32_t next_stuck_ms;
    int      stuck_strikes;

    /* Phase B Brain & Perception state */
    BotState state;
    BotState last_logged_state;
    int      target_actor;       /* -1 = local player, >0 = bot actor_idx, 0 = none */
    int      last_seen_x;
    int      last_seen_y;
    uint32_t last_seen_ms;
    uint32_t first_spotted_ms;   /* for skill-scaled reaction delay */
    int      spotted_target;     /* target_actor for which first_spotted_ms applies */
    int      goal_tx;
    int      goal_ty;
    uint32_t goal_until_ms;
    int      strafe_dir;         /* -1 or +1 */
    uint32_t strafe_until_ms;
    uint32_t last_combat_ms;     /* last time bot fired or took damage (for bot_regen) */
    uint32_t next_regen_ms;
    int      film_target_pid;    /* Reporter: persisted PE_OFF_ACTOR target ID (0 = self) */
    uint32_t next_chatter_ms;    /* Per-bot 30s chatter cooldown */
    uint32_t next_tag_ms;        /* F8 nametag rate limit */
    int      tag_showing_state;  /* -1 = bot name, >=0 = BotState currently shown */
    int16_t  prev_hp;            /* Previous tick HP for detecting local-player hits from behind */
    uint32_t next_fire_ms;       /* Sole-AI weapon fire cooldown */
    uint32_t los_lost_ms;        /* ENGAGE -> HUNT grace timer */
    uint32_t retreat_until_ms;   /* Max retreat duration (prevents lock when bot_regen=0) */
    int      steer_x;            /* Last valid NavGrid waypoint X (0 = none) */
    int      steer_y;            /* Last valid NavGrid waypoint Y (0 = none) */
    int      steer_src_tx;       /* Tile X where steer_x/y was computed (-1 = none) */
    int      steer_src_ty;       /* Tile Y where steer_x/y was computed (-1 = none) */
    int      steer_goal_tx;      /* Goal tile X for cached steer_x/y (-1 = none) */
    int      steer_goal_ty;      /* Goal tile Y for cached steer_x/y (-1 = none) */
    uint32_t next_steer_ms;      /* Cached steering refresh timer (250 ms) */
    uint32_t state_dwell_until_ms;    /* Min dwell on non-lethal FSM transitions (600 ms) */
    uint32_t gunfire_ignore_until_ms; /* Post-empty-HUNT gunfire cooldown (3000 ms) */
    uint32_t retreat_cooldown_until_ms; /* Cooldown after leaving STATE_RETREAT (6000 ms) */
    uint32_t unstuck_until_ms;   /* Active unstuck escape override timer */
    int16_t  unstuck_angle;      /* Verified walkable escape heading */
    uint32_t next_door_ms;       /* Deterministic 100ms cached door-opener timer */
    uint32_t film_lock_until_ms; /* Smart Reporter 3s target hysteresis lock */
    int16_t  blacklist_tx;       /* Temporarily blacklisted stuck goal tile X (-1 = none) */
    int16_t  blacklist_ty;       /* Temporarily blacklisted stuck goal tile Y (-1 = none) */
    uint32_t blacklist_until_ms; /* Blacklist expiry (10s) */
    int8_t   claimed_fish_idx;   /* EFNY fish reservation index (-1 = none) */

    /* Phase 3A: Crowd Control (CC), Lunge, Medkit & Mine state */
    uint32_t slow_until_ms;      /* Slot 11 Slow expiry (Taser 20%, Baton 50%, Foam 80%) */
    int      slow_pct;           /* Active slow percentage (0..80) */
    uint32_t blind_until_ms;     /* Slot 5 Pepper blind/DoT expiry */
    uint32_t dot_next_ms;        /* Next Pepper DoT tick (1000 ms interval) */
    int      dot_dmg;            /* Per-tick DoT damage */
    int      dot_owner_actor;    /* Actor index that applied Pepper DoT (-1=player, >0=bot) */
    int      dot_owner_slot;     /* Bot slot snapshot for safe kill attribution (-1=none/player) */
    uint32_t stun_until_ms;      /* Slot 21 Tail full-stun expiry (1500 ms) */
    uint32_t lunge_until_ms;     /* BabyG #16 Lunge 250ms forward velocity burst */
    int      medkits_left;       /* Soldier #20 Medkit charges per life (default 2) */
    uint32_t medkit_cd_until_ms; /* Soldier Medkit cooldown */
    uint32_t mine_cd_until_ms;   /* Soldier #17 Proximity Mine placement cooldown */

    /* Escape From New York (EFNY) & Godzilla Growth state */
    int      growth_stage;       /* 0 = Stage 1, 1 = Stage 2, 2 = Stage 3 */
    uint8_t  fish_mask;          /* Bitmask 0x01..0x08 of 4 colored fish collected */

    /* Scoreboard stats */
    int   kills;
    int   deaths;
    int   score;
} BotSlot;

#define BOT_REGEN_OFF    0
#define BOT_REGEN_ALL    1
#define BOT_REGEN_RETAIL 2

#define SFX_MEDKIT       9
#define SFX_PLACE_MINE   22
#define SFX_MINE_EXPL    24
#define SFX_PICKUP       25
#define SFX_GZ_EAT       47
#define SFX_GZ_ROAR      51
#define SFX_FOAM         63

typedef struct {
    int  scroll_end;       /* 0 = retail (0x4F), else 0x01..0x7F */
    int  scroll_home;      /* 0 = retail (0x47), else 0x01..0x7F */
    int  scroll_pgup;      /* 0 = retail (0x49), else 0x01..0x7F */
    int  scroll_pgdn;      /* 0 = retail (0x51), else 0x01..0x7F */
    int  chat;             /* 0 = retail (0x28), else 0x01..0x7F */
    int  hotkey_esc;       /* default 0x4A (Num-) */
    int  hotkey_weapon;    /* default 0x4C (Num5) */
    int  hotkey_god;       /* default 0x37 (Num*) */
    int  hotkey_end_match; /* default 0x4E (Num+) */
    int  hotkey_inspector; /* default 0x0135 (Num/) */
    int  hotkey_mode;      /* default 0x3F (F5) */
    int  hotkey_difficulty;/* default 0x40 (F6) */
    int  hotkey_bot_count; /* default 0x41 (F7) */
} KeybindConfig;

typedef enum {
    PROFILE_RETAIL   = 0,
    PROFILE_ENHANCED = 1,
} ProfileId;

typedef struct {
    int enabled;
    int deadzone_left;     /* 0..30000, default 7849 */
    int deadzone_right;    /* 0..30000, default 8689 */
    int look_sensitivity;  /* 20..300 %, default 100 */
    int invert_y;          /* 0|1 */
    int btn_fire;          /* GamepadBtnId */
    int btn_alt_fire;
    int btn_jump;
    int btn_action;
    int btn_egg;
    int btn_medkit;
    int btn_weapon_next;
    int btn_weapon_prev;
    int btn_menu;
    int btn_scroll_up;
    int btn_scroll_down;
} GamepadConfig;

typedef enum {
    GP_NONE = 0,
    GP_A, GP_B, GP_X, GP_Y,
    GP_LB, GP_RB, GP_LT, GP_RT,
    GP_START, GP_BACK, GP_LS, GP_RS,
    GP_DPAD_UP, GP_DPAD_DOWN, GP_DPAD_LEFT, GP_DPAD_RIGHT
} GamepadBtnId;

typedef struct {
    ProfileId     profile;          /* 0=retail (1998 authentic), 1=enhanced (offline QoL) */
    GameModeId    mode;
    int           bot_count;
    int           reporter_count;
    int           kill_limit;
    int           escape_limit;
    int           efny_human_kill_limit; /* Enhanced only: >0 overrides 3*escape_limit */
    int           respawn_delay_ms;
    int           winner_xp_bonus_pct;
    int           kill_feed;
    int           debug;
    BotDifficulty difficulty;
    int           bot_regen;        /* 0=off, 1=all, 2=retail */
    int           chatter;
    int           xp_curve_offline; /* 1=offline (500..60k), 0=retail (50k..6.4M) */
    int           god_mode_hotkey;  /* 1=Numpad * toggles God Mode, 0=disabled */
    int           max_fps;          /* 0=uncapped, 30..120 (enforced in Phase 1B) */
    int           has_squad_override;
    char          squad_tag[8];     /* strictly <= 7 chars + NUL (matches VA_CHAR_PTR+0x48) */
    int           lms_grace_s;      /* Phase 3B LMS staging countdown (default 10) */
    int           lms_lives;        /* Phase 3B LMS lives per combatant (default 3) */
    int           in_game_lobby;    /* Phase 4.5A: 1=Play Offline opens native 1998 Lobby Hub */
    KeybindConfig keys;
    GamepadConfig gamepad;
    int           weight_soldier;
    int           weight_scientist;
    int           weight_godzilla;
    int           weight_reporter;
    int           pool_count;
    BotTemplate   pool[MAX_POOL];
} BotConfig;

typedef struct {
    const char *name;
    void (*on_match_start)(void);
    void (*on_tick)(uint32_t now_ms);
    void (*on_actor_death)(int victim_actor, int killer_id);
    void (*on_player_death)(int killer_actor);
    void (*on_match_end)(void);
    int  (*allow_mongen_spawn)(void);
} GameModeVTable;

static inline uint8_t *actor_ptr(int idx) {
    return (idx > 0 && idx < MAX_ACTORS)
        ? ((uint8_t *)VA_ACTORS_BASE + idx * ACTOR_STRIDE)
        : NULL;
}

static inline int bot_player_id(const BotSlot *b) {
    return BOT_ID_BASE + b->roster_slot;
}

/* Shared state & helpers exported across modules */
extern BotConfig             g_cfg;
extern BotSlot               g_bots[MAX_BOTS];
extern int                   g_num_bots;
extern const GameModeVTable *g_mode;
extern int                   g_in_match;

static inline int bots_is_team_mode(void) {
    return g_cfg.mode == MODE_TDM || g_cfg.mode == MODE_EFNY || g_cfg.mode == MODE_EGGS;
}

/* crash.c */
void crash_init(void);

/* engine_api.c */
void bots_log(const char *fmt, ...);
void bots_log_reset(void);
void bots_log_close(void);
void bots_hud_msg(const char *msg);
void engine_enable_dep_rwx(void);
void engine_init_clock_base(void);
uint32_t engine_get_boot_tick(void);
void engine_apply_xp_curve(int offline_curve);
void engine_arena_write_begin(void);
void engine_arena_write_end(void);
void engine_lock_state(int id);
void engine_unlock_state(int id);
void engine_award_score(int pts);
uint32_t engine_get_time(void);
void engine_match_start(void *this_ptr, int edx_unused, int arg);
void engine_win_bonus(void *ebp_ctx);
void engine_monster_ai(void *ctx, int actor_idx);
int  engine_escape_godzilla(void);
void engine_load_char(void *ebp_ctx, int edx_slot);
void engine_load_play_bg(void);
int  engine_acquire_target(void);
int  engine_look_raycast(void *pctx, int *max_dist, int *out_hit_type, int a2, int a3, int a4);
int  engine_alloc_actor(int type);
void engine_init_monster(int actor_idx, int mtype);
void engine_reg_actor(int actor_idx);
int16_t engine_make_nametag(const char *name, int color_idx);
void engine_free_nametag(int slot);
int  engine_init_item(int actor_idx, int item_type);
void engine_init_egg(int actor_idx, int16_t egg_id);
void bots_play_spatial_sfx(int x, int y, int sound_id, int max_range);
int  engine_key_pressed(int scancode);

/* gamepad.c (Phase 4A Native Dynamic XInput) */
void gamepad_init(void);
void gamepad_shutdown(void);
void gamepad_poll(uint8_t *action_ctx, uint32_t now_ms);

/* hooks.c */
void hooks_set_hud_prompts(int use_gamepad);

/* config.c */
void bots_load_config(void);
int  config_save_setting(const char *key, const char *val);
const char *config_scancode_label(int scancode);

/* actors.c */
void bots_clear_roster(void);
void bots_sync_roster_slot(int idx);
int  bots_spawn_slot(int idx, int drop_hint);
void bots_despawn_managed_actor(int aidx);
void bots_despawn_all(void);
int  bots_find_by_actor(int actor_idx);
void bots_clear_actor_lut(int actor_idx);
void bots_pick_droppoint(int team_id, int *out_x, int *out_y);
int16_t bots_set_nametag(int actor_idx, const char *text, int color_slot);
void bots_free_actor_nametag(int actor_idx);
void bots_dump_debug_state(uint32_t now_ms);
void bots_reserve_nametag_slot0(void);

/* reporter.c */
void reporter_reset(void);
void reporter_tick(uint32_t now_ms);
void reporter_on_event(int actor_idx, int bonus_pts, const char *label);
void reporter_on_kill(int victim_actor, int killer_actor);
int  __cdecl hook_reporter_acquire_target(void);
int  bots_is_live_bot_c(int actor_idx);

/* mode_common.c */
void mode_tick_respawns(uint32_t now_ms);
void mode_copy_live_to_summary_roster(void);
void mode_append_weighted_bots(int count, int team_id, const int *allowed_roles, int num_allowed);
void mode_append_reporters(int count);
uint32_t bots_now_ms(void);
int  bots_floor_z(int x, int y, int cur_z);
int  bots_ceil_z(int x, int y);
int  bots_thin_los(int px, int py, int pz_eye, int tx, int ty, int tz_mid);
void bots_monster_cast(int shooter_actor);
int  bots_roll_dmg(int dice, int num_dice, int base);
void bots_kill_actor(int actor_idx);
void bots_remove_actor(int actor_idx);
int  bots_spawn_item(int item_type, int wx, int wy);
void bots_scale_actor(int actor_idx, int stage, int play_fx, int flag);
void bots_reset_local_growth(int32_t base_max_hp, int reset_scale);
void bots_set_local_growth_stage(int stage, int32_t base_max_hp);
int  bots_toggle_trig(int trig_id, int new_state, int flag);
void bots_award_player_kill(int points, int inc_kill_count);
void bots_award_player_bonus_xp(int bonus_xp);
void bots_trigger_match_end(void);
void bots_reset_natural_win(void);
int  bots_was_natural_win(void);
int  bots_get_local_player_kills(void);
int  bots_get_local_player_score(void);
int  bots_is_offline_mode(void);
int  bots_in_match(void);

/* Shared angle helper matching engine 0x004015D0: forward = (-sin, +cos) */
int16_t bots_angle_to(int sx, int sy, int tx, int ty);

/* nav.c (Phase A LOS cache + Phase B1 NavGrid & BFS flow fields) */
#define NAV_SIZE      128
#define NAV_BLOCKED   0
#define NAV_WALKABLE  1
#define NAV_DOOR      2
#define NAV_MAX_DIST  0xFFFF

int  nav_has_los(int x1, int y1, int z1, int x2, int y2, int z2);
void nav_reset_los(void);
void nav_clear_bot_los(int slot);
void nav_tick_los(void);
int  nav_bot_sees_local(int shooter_actor);
int  nav_bot_sees_bot(int shooter_actor, int target_actor);

void nav_build_grid(void);
void nav_reset_frame_budget(void);
int  nav_is_walkable(int tx, int ty);
int  nav_is_open_no_door(int tx, int ty);
int  nav_has_prop(int tx, int ty);
int  nav_can_step_tile(int tx1, int ty1, int tx2, int ty2);
int  nav_tile_type(int tx, int ty);
int  nav_pick_random_walkable(int *out_tx, int *out_ty);
int  nav_steer_toward(int sx, int sy, int goal_tx, int goal_ty, int *out_nx, int *out_ny);
void nav_open_door_at_tile(int tx, int ty);
void nav_open_nearby_doors_cached(int bx, int by);
int  nav_thin_segment_hit(int x1, int y1, int z1, int x2, int y2, int z2, int *out_thin_idx);

/* locomotion.c (Phase 2B Unified Boids + 5-Whisker + Door + 3-Tier Stuck) */
void loco_steer_to_goal(int bot_idx, BotSlot *b, uint8_t *a, int bx, int by, int gtx, int gty, int max_vel, uint32_t now_ms);
void loco_tick_doors_and_stuck(int bot_idx, BotSlot *b, uint8_t *a, uint32_t now_ms);
int  loco_probe_whisker(int bx, int by, int bz, int16_t ang);

/* perception.c (Phase B2) */
void perception_reset(void);
void perception_tick(uint32_t now_ms);
void perception_on_gunfire(int shooter_actor, int sx, int sy, uint32_t now_ms);
void perception_on_damage(int victim_actor, int attacker_actor, int vx, int vy, uint32_t now_ms);
int  perception_reaction_ready(const BotSlot *b, int target_actor, uint32_t now_ms);

/* combat.c (Phase B3 + Phase 2A Native Bolt Authority + Phase 3A CC/Splash/Mines) */
void combat_reset(void);
void combat_tick(uint32_t now_ms);
void combat_apply_cc(int victim_slot, int spell_id, int owner_actor, int owner_slot, uint32_t now_ms);
int  combat_place_mine(int bot_idx, uint32_t now_ms);
void combat_load_weapon_specs(void);
int  combat_weapon_range(int spell_id);
int  __fastcall hook_raycast_actor_bolt(int shooter_actor, int *in_out_range, int *out_hit_type);
int  combat_fire_at_player(int shooter_actor);
int  combat_fire_at_bot(int shooter_actor);

/* telemetry.c (Phase 2A Always-On Match Telemetry) */
void telemetry_reset(void);
void telemetry_on_shot(int role);
void telemetry_on_bolt_hit(int shooter_actor, int tx, int ty);
void telemetry_on_kill(int role);
void telemetry_on_death(int role);
void telemetry_on_stuck(int tier);
void telemetry_on_door_open(void);
void telemetry_on_bfs_miss(void);
void telemetry_on_fish_eaten(void);
void telemetry_on_stage_grown(void);
void telemetry_on_escape(void);
void telemetry_on_fish_timeout(void);
void telemetry_record_ai_tick_us(uint32_t us);
void telemetry_tick(uint32_t now_ms);
void telemetry_flush(const char *reason);

/* brain.c (Phase B4-B6) */
void brain_reset(void);
void brain_on_bot_spawn(int idx, uint32_t now_ms);
void brain_on_bot_death(int idx);
void brain_tick(uint32_t now_ms);
const char *brain_state_short(BotState s);
const char *brain_state_name(BotState s);

/* chatter.c (Phase B7) */
void chatter_reset(void);
void chatter_on_kill(int killer_idx, const char *victim_name, uint32_t now_ms);
void chatter_on_callout(int bot_idx, int kind, uint32_t now_ms); /* 0=backup, 1=push, 2=film */

/* debug.c (Phase B8) */
void debug_reset(void);
void debug_dump_nav_bmp(void);
void debug_dump_inspector(uint32_t now_ms);
void debug_log_state(const BotSlot *b, BotState old_s, BotState new_s, uint32_t now_ms);
void debug_tick(uint32_t now_ms);
void debug_on_f8(uint32_t now_ms);

/* mode_efny.c (Escape From New York + Godzilla Growth) */
void efny_despawn_fish(int remove_actors);
void efny_on_local_escape(void);
void efny_release_bot_fish_claim(int bot_idx);
int  efny_find_needed_fish_ex(int bot_idx, const BotSlot *b, int bx, int by, uint32_t now_ms,
                              int *out_tx, int *out_ty, int *out_fish_idx);
int  efny_find_heal_fish(int bx, int by, int *out_tx, int *out_ty);
int  efny_get_escaped_count(void);

/* mode_eggs.c (EggStatica) */
void eggs_despawn_all(int remove_actors);
int  eggs_bot_is_carrying(int bot_idx);
int  eggs_get_bot_objective(int bot_idx, const BotSlot *b, int bx, int by, int *out_tx, int *out_ty);

/* mode_lms.c (Last Man Standing) */
int  lms_is_staging(uint32_t now_ms);

/* lobby.c (Phase 4.5A + Phase 5A: Native 1998 Lobby Hub & Unified Campaign Board) */
void lobby_on_enter(void);
void lobby_refresh_board(void);
int  lobby_take_launch_pending(void);
void lobby_on_quick_join(void);
void lobby_on_create_arena(void);
void lobby_apply_pending_overrides(void);
int  lobby_handle_slash_cmd(const char *raw_line, int raw_len);

extern const GameModeVTable g_mode_ffa;
extern const GameModeVTable g_mode_tdm;
extern const GameModeVTable g_mode_efny;
extern const GameModeVTable g_mode_eggs;
extern const GameModeVTable g_mode_lms;
extern const GameModeVTable g_mode_classic;

#endif /* OFFLINE_BOTS_H */
