# Godzilla Online v0.71 (`GODZILLA.EXE`) – Complete Function Index

- **Total Functions:** `1782` (`0` unlabeled)
- **Verified Seeds:** `42` | **High:** `1406` | **Medium:** `131` | **Low:** `11` | **Ghidra FID:** `21` | **Ghidra Built-in / Unwind:** `171` (`157` C++ EH `Unwind@*` thunks omitted below)
- **Full Machine-Readable JSON:** `work/ghidra/symbols_071.json`

## Subsystem Summary
| Subsystem | Count |
| :--- | ---: |
| `crt` | 294 |
| `net` | 203 |
| `render` | 149 |
| `menu` | 143 |
| `voxel` | 141 |
| `actor` | 83 |
| `hud` | 70 |
| `sprite` | 70 |
| `player` | 67 |
| `map` | 60 |
| `ui` | 48 |
| `gws` | 40 |
| `snd` | 30 |
| `spell` | 24 |
| `roster` | 20 |
| `arena` | 19 |
| `cfg` | 19 |
| `thin` | 19 |
| `char` | 18 |
| `math` | 17 |
| `util` | 14 |
| `ai` | 12 |
| `ddraw` | 12 |
| `commeg32` | 9 |
| `reporter` | 8 |
| `combat` | 7 |
| `thunks` | 7 |
| `match` | 5 |
| `eng` | 4 |
| `imports_and_entry` | 4 |
| `score` | 3 |
| `raycast` | 2 |
| `engine` | 1 |
| `file` | 1 |
| `game` | 1 |
| `initar` | 1 |

## `actor` (83)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x0041ECE0` | `0x0001E0E0` | `actor_find_by_player_id` | `verified_seed` | Resolve player_id -> actor_idx in g_actors[] |
| `0x0041ED20` | `0x0001E120` | `actor_find_nonplayer_by_uid` | `high` | Look up active g_actors[] entry by uid where type != 4 and type != 7 |
| `0x0041EE00` | `0x0001E200` | `actor_alloc_random_uid` | `high` | Pick unused random actor uid in 0x400..0xFFF across active g_actors[] |
| `0x00425660` | `0x00024A60` | `actor_remove_by_player_id` | `high` | Remove all active type-4 player actors matching given player UID |
| `0x00426790` | `0x00025B90` | `actor_register` | `verified_seed` | Register newly initialized actor into world: __fastcall void(int actor_idx) |
| `0x00428BB0` | `0x00027FB0` | `actor_update_linked_state` | `high` | Update shrine/zone entry (clamped 0..100) at DAT_0094e64c and sync linked actor timers. |
| `0x00428CD0` | `0x000280D0` | `actor_map_id_to_group` | `medium` | Map character IDs 1..16 to team/death group codes 2, 4, or 5 on death or escape. |
| `0x0042A7B0` | `0x00029BB0` | `actor_sync_roster_image_id` | `high` | Sync actor image_id/param_3 to g_live_roster and clamp actor image_id to 1..16. |
| `0x0042BCF0` | `0x0002B0F0` | `actor_init_monster` | `verified_seed` | Initialize monster actor from template: __fastcall void(int actor_idx, int mtype) |
| `0x0042DC60` | `0x0002D060` | `actor_build_collidable_lists` | `high` | Collect active collidable actors (width > 7) and thin walls into global lists. |
| `0x0042DD90` | `0x0002D190` | `actor_check_move_collision` | `high` | Check actor step against solid tiles, vertical fit, player box, and actors/walls. |
| `0x0042E490` | `0x0002D890` | `actor_check_vertical_fit` | `high` | Checks actor Z and height against floor/ceil Z and step-up offset; returns 1 if blocked. |
| `0x0042E5D0` | `0x0002D9D0` | `actor_update_all` | `high` | Builds collidable lists, ticks active actors and monster AI, and updates spawner timers. |
| `0x0042E7E0` | `0x0002DBE0` | `actor_interpolate_positions` | `high` | Smoothly interpolates render positions/angles of type 2/4 actors over countdown ticks. |
| `0x0042F030` | `0x0002E430` | `actor_remove_light` | `high` | Subtract actor light stamp from 512x512 light grid and clear active flag field_0xa2 |
| `0x0042F150` | `0x0002E550` | `actor_add_light` | `high` | Add actor light stamp into 512x512 light grid and set active flag field_0xa2 |
| `0x0042F270` | `0x0002E670` | `actor_update_light` | `high` | Tick actor light flicker/toggle timer and update 512x512 light grid |
| `0x0042F580` | `0x0002E980` | `actor_kill` | `verified_seed` | Kill actor (death FX, score/drop): __fastcall void(int actor_idx) |
| `0x0042F920` | `0x0002ED20` | `actor_remove` | `verified_seed` | Remove actor & free scaled voxel buffer: __fastcall void(int actor_idx) |
| `0x0042FC00` | `0x0002F000` | `actor_roll_damage` | `high` | Roll actor attack damage via combat_roll_scaled_dice or combat_roll_dice |
| `0x0042FC60` | `0x0002F060` | `actor_roll_breath_drain` | `high` | Roll random breath drain in [field_0x8a, field_0x8c) for actor hit effects |
| `0x0042FCB0` | `0x0002F0B0` | `actor_init_from_template` | `high` | Copy 0x2c-byte object template into g_actors[param_1] and clear runtime flags |
| `0x0042FE40` | `0x0002F240` | `actor_init_static` | `high` | Initialize static actor: snap Z to floor, zero velocity, attach voxel model if flagged |
| `0x0042FF20` | `0x0002F320` | `actor_init_body` | `high` | Initialize corpse/body actor with image_id 0x3e and floor Z snap |
| `0x00430020` | `0x0002F420` | `actor_init_static_image_offsets` | `high` | Randomize initial sprite frame/timer offsets across active static (type 0) actors |
| `0x004300F0` | `0x0002F4F0` | `actor_init_spell` | `high` | Initialize spell actor (projectile type 1 or rune type 10) from g_spells_table[param_2] |
| `0x004301B0` | `0x0002F5B0` | `actor_alloc` | `verified_seed` | Allocate actor slot in g_actors[]: __fastcall int(int type) |
| `0x00430220` | `0x0002F620` | `actor_handle_collision` | `high` | Handle non-projectile actor collision: wall/actor bounce, floor snap, or player hit |
| `0x00430560` | `0x0002F960` | `actor_handle_projectile_hit` | `high` | Handle projectile/spell impact: bounce, convert to effect type 3, apply damage/drain/spells |
| `0x00430C90` | `0x00030090` | `actor_bounce` | `high` | Reflect actor angle off walls or bounce vertical velocity off floor with field_0xca restitution |
| `0x00430ED0` | `0x000302D0` | `actor_clear_velocity` | `high` | Zero actor cur_vel and return 1 |
| `0x00430EF0` | `0x000302F0` | `actor_update_velocity` | `high` | Integrate actor acceleration field_0x18 into cur_vel clamped to [-max_vel, max_vel] |
| `0x00431020` | `0x00030420` | `actor_step_physics` | `high` | Step actor physics: gravity, thin-wall precheck, movement sweep, and collision dispatch |
| `0x00431650` | `0x00030A50` | `actor_update_angle` | `high` | Integrate angular velocity field_0x14 into actor angle wrapped to [0, 0x1000) |
| `0x004316B0` | `0x00030AB0` | `actor_update_sprite_frame` | `high` | Update actor sprite frame field_0x48 by view angle and end type-3 death anims |
| `0x00431FA0` | `0x000313A0` | `actor_calc_render_sprite_frame` | `high` | Compute render-pass sprite frame field_0x48 via screen-column angle table |
| `0x00432750` | `0x00031B50` | `actor_update_lifetime` | `high` | Count down actor lifetime field_0xb4 and remove or kill actor on expiry |
| `0x00432820` | `0x00031C20` | `actor_spawn_mongen` | `high` | Spawn monster or item actor from mongen entry in DAT_008b674c if under active cap |
| `0x00432A70` | `0x00031E70` | `actor_spawn_nearby_static` | `high` | Spawn static object from DAT_0096ed10 when local player is within 512 units in X/Y |
| `0x00432CD0` | `0x000320D0` | `actor_render` | `high` | Project actor sprite/voxel/status/shadow/overlay Y and compute light level field_0xec |
| `0x00432DD0` | `0x000321D0` | `actor_init_net_object` | `medium` | Initialize net-created object actor with image_id 0x39, 8x16 bounds, and voxel model |
| `0x00432E80` | `0x00032280` | `actor_trigger_spell_fx` | `high` | Invoke spell vtable+8 effect if player is within field_0x54 range (or 0) |
| `0x00432F10` | `0x00032310` | `actor_trigger_hit_spell_fx` | `high` | Invoke spell field_0x5a/0x5c vtable+8 hit effect if player within 512 units |
| `0x00432FB0` | `0x000323B0` | `actor_trigger_nearby_spell_fx` | `high` | Invoke spell field_0x52 vtable+8 effect if local player is within 512 units |
| `0x00433020` | `0x00032420` | `actor_apply_spell_to_actor` | `high` | Invoke spell field_0x58 vtable+4 on target actor if not on same team |
| `0x00433070` | `0x00032470` | `actor_apply_spell_to_player` | `high` | Invoke spell field_0x58 vtable+0xc on living player ctx if not on same team |
| `0x004330E0` | `0x000324E0` | `actor_update_status_effects` | `high` | Tick 5 actor status effect slots, apply bleeding DoT damage, and update status overlay |
| `0x00433280` | `0x00032680` | `actor_set_status_overlay` | `high` | Copy status slot visual overlay fields into actor and enable field_0x94 |
| `0x00433330` | `0x00032730` | `actor_set_overhead_sprite` | `medium` | Set overhead sprite/flag ID field_0x9a on actor when param_2 is nonzero |
| `0x00433350` | `0x00032750` | `actor_clear_overhead_sprite` | `medium` | Clear overhead sprite/flag ID field_0x9a on actor to 0 |
| `0x00433370` | `0x00032770` | `actor_trigger_status_overlay` | `high` | Activate status overlay for actor slot with type 4 and matching subtype |
| `0x004333C0` | `0x000327C0` | `actor_get_status_level` | `high` | Return level byte of actor status slot matching type param_2 and optional subtype param_3 |
| `0x00433430` | `0x00032830` | `actor_apply_elemental_shield` | `high` | Reduce incoming actor damage by elemental shield status slots (capped at 75%) |
| `0x004335F0` | `0x000329F0` | `actor_alloc_monster_uid` | `high` | Find first unused uid (1..254) among active type-2 actors |
| `0x00433670` | `0x00032A70` | `actor_find_type2_by_uid` | `high` | Return actor index for active type-2 actor matching uid |
| `0x00433790` | `0x00032B90` | `actor_detach_from_ctx` | `high` | Remove active player actor at ctx+0xca4 and clear actor index handle |
| `0x00433960` | `0x00032D60` | `actor_spawn_player_corpse` | `high` | Spawn type-7 player death body object from actor param_1 |
| `0x00433C50` | `0x00033050` | `actor_convert_to_corpse` | `high` | Convert killed actor into type-7 body object and clear duplicate |
| `0x00433DE0` | `0x000331E0` | `actor_play_kill_sfx` | `high` | Play spatial kill sound effect field_0xbe at range field_0xba if nonzero |
| `0x00435680` | `0x00034A80` | `actor_set_voxel_model` | `verified_seed` | Assign voxel_model_id (+0x248) to actor |
| `0x004357C0` | `0x00034BC0` | `actor_init_item` | `verified_seed` | Initialize pickup item actor (fish/ammo/etc.): __fastcall void(int actor_idx, int item_type) |
| `0x00435C40` | `0x00035040` | `actor_scale_voxel` | `verified_seed` | Scale actor voxel buffer for growth stage 0..2: __fastcall int(int actor_idx, int stage, int play_fx, ... |
| `0x00435E90` | `0x00035290` | `actor_godzilla_escape` | `high` | Trigger escape animation and clear state for remote Godzilla actor |
| `0x00435F20` | `0x00035320` | `actor_spawn_anim_object` | `high` | Spawn temporary type-7 voxel animation actor from source actor |
| `0x00441820` | `0x00040C20` | `actor_probe_x_collision` | `high` | Probes actor X-axis movement (+/-0x1C) against tile walls, floor/ceil Z, and actors |
| `0x00441B50` | `0x00040F50` | `actor_probe_current_tile` | `high` | Checks actor current (x,y) tile solid flags and sub-tile floor/ceiling Z clearance |
| `0x00441D90` | `0x00041190` | `actor_probe_y_collision` | `high` | Probes actor Y-axis movement (+/-0x1C) against tile walls, floor/ceil Z, and actors |
| `0x004474A0` | `0x000468A0` | `actor_find_type7_near_player` | `high` | Finds active actor of type 7 with substate 0x10 within +-32 XY of player |
| `0x00447D70` | `0x00047170` | `actor_chebyshev_dist_to_player` | `verified_seed` | Chebyshev distance from player to actor |
| `0x00447DE0` | `0x000471E0` | `actor_find_type5_in_box` | `high` | Finds active actor of type 5 within param_2 XYZ box of player |
| `0x00447E70` | `0x00047270` | `actor_find_pickup_in_box` | `high` | Find active pickup actor (type 0, mtype > 200) within param_2 XYZ box of player |
| `0x0044A780` | `0x00049B80` | `actor_reset_state_all` | `high` | Clears field_0xa2 and calls actor_add_light for active g_actors with field_0xa0 |
| `0x0044E4C0` | `0x0004D8C0` | `actor_alloc_view_slot` | `high` | Allocates mongen actor and nametag for view slot in DAT_0074d870 |
| `0x0044FC50` | `0x0004F050` | `actor_save_snapshot_all` | `high` | Saves conditional per-actor fields into backup offsets across g_actors[] |
| `0x0044FD10` | `0x0004F110` | `actor_restore_snapshot_all` | `high` | Restores per-actor fields from backup offsets saved by actor_save_snapshot_all |
| `0x00455100` | `0x00054500` | `actor_init_bolt_segment` | `high` | Initializes bolt segment actor fields from template for spell_spawn_bolt_segment |
| `0x004553B0` | `0x000547B0` | `actor_init_spell_tmpl_53b0` | `high` | Initializes spell actor fields and team flags from template (variant 53b0) |
| `0x00455660` | `0x00054A60` | `actor_init_spell_tmpl_5660` | `high` | Initializes spell actor fields and team flags from template (variant 5660) |
| `0x00455940` | `0x00054D40` | `actor_init_from_template_5940` | `medium` | Initializes g_actors[idx] fields from template struct (variant 5940) |
| `0x00456AF0` | `0x00055EF0` | `actor_get_status_effect` | `high` | Queries actor 5-slot status array (0x10-byte stride) for type and subtype |
| `0x00456F20` | `0x00056320` | `actor_rotate_offset_x` | `high` | Computes 2D rotated offset X coordinate relative to g_actors[idx].x |
| `0x00456F90` | `0x00056390` | `actor_rotate_offset_y` | `high` | Computes 2D rotated offset Y coordinate relative to g_actors[idx].y |
| `0x00458250` | `0x00057650` | `actor_check_xy_overlap` | `medium` | Checks if actor param_2 X/Y lies within width of any active flagged actor |

## `ai` (12)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00401000` | `0x00000400` | `ai_monster_tick` | `verified_seed` | Stock monster AI tick: __fastcall void(void *ctx, int actor_idx) |
| `0x004010E0` | `0x000004E0` | `ai_validate_attacker` | `high` | Validate monster attacker target is alive and within 2x aggro range |
| `0x004011F0` | `0x000005F0` | `ai_clear_attacker` | `high` | Clear monster attacker target field |
| `0x00401210` | `0x00000610` | `ai_find_nearest_target` | `high` | Find nearest enemy player or actor within aggro range |
| `0x00401350` | `0x00000750` | `ai_attack_target` | `high` | Face attacker target, halve velocity, and cast monster spell |
| `0x00401510` | `0x00000910` | `ai_chase_target` | `high` | Turn toward current attacker and pursue at max velocity |
| `0x00401630` | `0x00000A30` | `ai_state_roam` | `high` | Monster AI roam state: move at max speed, validate or find target, chase or attack |
| `0x00401770` | `0x00000B70` | `ai_state_idle` | `high` | Monster AI behavior state 1: stand idle with zero velocity |
| `0x00401790` | `0x00000B90` | `ai_state_guard_post` | `high` | Monster AI behavior states 2 and 4: engage targets or return to post |
| `0x00401950` | `0x00000D50` | `ai_state_hunt_player` | `high` | Monster AI behavior state 6: hunt local player and stop within melee range |
| `0x00401AB0` | `0x00000EB0` | `ai_state_patrol` | `high` | Monster AI behavior state 3: patrol between two waypoints and engage targets |
| `0x004336B0` | `0x00032AB0` | `ai_alert_nearby_allies` | `high` | Alert nearby same-team type-2 actors to param_1 attacker |

## `arena` (19)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x0040B3F0` | `0x0000A7F0` | `arena_get_visible_by_row` | `high` | Maps visible arena list row index to g_arenas index (0..19) or -1. |
| `0x0040C170` | `0x0000B570` | `arena_is_slot_active` | `high` | Return 1 if g_arenas[param_1] has valid ID and active flag |
| `0x0040C1D0` | `0x0000B5D0` | `arena_count_active` | `high` | Count active arena slots in g_arenas[0..19] |
| `0x0040C1F0` | `0x0000B5F0` | `arena_count_local_hosted` | `high` | Count active arenas hosted by local character |
| `0x0040C550` | `0x0000B950` | `arena_can_local_view` | `high` | Check if local player can view arena (admin, public, host, or same table) |
| `0x0040C5C0` | `0x0000B9C0` | `arena_can_local_manage` | `high` | Return 1 if local player is admin or host of an empty arena, else 0 |
| `0x0040C610` | `0x0000BA10` | `arena_can_local_create` | `high` | Check if local player can launch a new match (max 10 total, 1 per host) |
| `0x0040C650` | `0x0000BA50` | `arena_can_local_enter` | `high` | Check if local player can enter arena (guild, LMS late-join, capacity) |
| `0x00412430` | `0x00011830` | `arena_find_by_id` | `high` | Finds index in g_arenas matching arena ID, or -1 |
| `0x00412460` | `0x00011860` | `arena_find_id_in_table` | `high` | Find index in 20-entry chat table array at 0x007412d8 matching ID, or -1 |
| `0x00412480` | `0x00011880` | `arena_is_full` | `high` | Return true if g_live_roster count in arena >= max capacity field_0x22 |
| `0x004124E0` | `0x000118E0` | `arena_count_players` | `high` | Counts g_live_roster entries matching g_arenas[param_1] ID |
| `0x00412520` | `0x00011920` | `arena_count_players_in_table` | `high` | Count g_live_roster players whose arena_id matches table 0x007412d8[idx] |
| `0x0041EEC0` | `0x0001E2C0` | `arena_find_by_id_eec0` | `high` | Look up arena entry index in g_arenas[] by short arena ID |
| `0x00424B60` | `0x00023F60` | `arena_reset_tables` | `high` | Reset g_arenas[], lobby tables, and fireteams; init Main Tavern slot |
| `0x00424F60` | `0x00024360` | `arena_add_or_update` | `high` | Add or replace arena entry in g_arenas[] table |
| `0x00425560` | `0x00024960` | `arena_remove_by_id` | `high` | Remove arena entry by ID from g_arenas[] under engine lock |
| `0x004488B0` | `0x00047CB0` | `arena_check_action_allowed` | `high` | Returns 0 if game_type == 4 and arena field_0x3c < 0x79, else 1 |
| `0x0046E130` | `0x0006D530` | `arena_load_arenas_dat` | `high` | Parses arena00..arena19 entries (enabled, name, grid, description) into g_arenas |

## `cfg` (19)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x0041AC30` | `0x0001A030` | `cfg_load_key_bindings` | `high` | Loads 40 keyXX bindings from keyboard config into DAT_004d5630 table |
| `0x0041ACB0` | `0x0001A0B0` | `cfg_save_key_bindings` | `high` | Saves 40 keyXX bindings from DAT_004d5630 table to keyboard config |
| `0x0042B5A0` | `0x0002A9A0` | `cfg_load_monsters` | `high` | Parses monster.dat templates into monster definition table at DAT_00952630 |
| `0x004488D0` | `0x00047CD0` | `cfg_trim_leading_ws` | `high` | Trim leading whitespace from string in-place and return new length |
| `0x00448950` | `0x00047D50` | `cfg_is_ini_section` | `high` | Return true if line starts with '[' (INI section header) |
| `0x00448960` | `0x00047D60` | `cfg_match_ini_section` | `high` | Compare INI section name after '[' against param_2 |
| `0x00448990` | `0x00047D90` | `cfg_match_ini_key` | `high` | Compare INI key name before '=' against param_2 |
| `0x00448A00` | `0x00047E00` | `cfg_read_ini_line` | `high` | Read next non-empty, non-comment INI line via fgets and trim whitespace |
| `0x00448A70` | `0x00047E70` | `cfg_find_ini_section` | `high` | Scan INI file lines until matching [section] header is found |
| `0x00448AD0` | `0x00047ED0` | `cfg_find_ini_key` | `high` | Scan lines within current INI section for matching key and copy line |
| `0x00448B50` | `0x00047F50` | `cfg_get_ini_string` | `high` | Read string value for section/key from INI file with default fallback |
| `0x00448DA0` | `0x000481A0` | `cfg_get_ini_int` | `high` | Read integer value for section/key from INI file with default fallback |
| `0x00448EA0` | `0x000482A0` | `cfg_write_ini_string` | `high` | Write or update section/key=value entry in INI file via temp file |
| `0x00449100` | `0x00048500` | `cfg_write_ini_int` | `high` | Format integer as string and write section/key entry to INI file |
| `0x0044E5C0` | `0x0004D9C0` | `cfg_init_version_numbers` | `high` | Initializes client protocol and version globals (0.7.1, proto 0x19) |
| `0x0044EA60` | `0x0004DE60` | `cfg_load_three_string_tables` | `high` | Loads three 0x50-byte string tables via cfg_get_ini_string for state 9 |
| `0x0044F620` | `0x0004EA20` | `cfg_load_screen_backgrounds` | `high` | Loads menu and screen background PCX paths from main.dat |
| `0x0044F8A0` | `0x0004ECA0` | `cfg_load_constants_and_net` | `high` | Initializes gameplay constants and loads network address/port/protocol |
| `0x0044FB50` | `0x0004EF50` | `cfg_load_debug_flags` | `high` | Loads debug, highlight, invisible, and registry flags from config |

## `char` (18)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00406B00` | `0x00005F00` | `char_load_slot` | `verified_seed` | Load active character slot into g_local_char: __fastcall void(void *ctx, int slot) |
| `0x00407080` | `0x00006480` | `char_save_slot` | `high` | Saves g_local_char back into multi-user slot table and compressed CHAR.BIN file. |
| `0x00407570` | `0x00006970` | `char_delete_slot` | `high` | Clears g_local_char and slot entry, then zeros and re-saves slot in CHAR.BIN. |
| `0x00407850` | `0x00006C50` | `char_read_verify_file` | `high` | Reads/decompresses CHAR.BIN, upgrades v8 if needed, verifies checksum, or re-inits. |
| `0x00407B00` | `0x00006F00` | `char_upgrade_v8_to_v9` | `high` | Migrates 3 character slots from v8 to v9 format and clamps skills/ranks. |
| `0x00407D50` | `0x00007150` | `char_init_role_stats` | `high` | Sets g_local_char role, computes max/cur HP and breath, and scales stat caps. |
| `0x00407E80` | `0x00007280` | `char_init_role_skills` | `high` | Populates g_local_char role skill/spell IDs from DAT_0096a640 table. |
| `0x00408210` | `0x00007610` | `char_set_color_preset` | `high` | Set character color preset from DAT_00495658[idx] under lock and mark dirty |
| `0x004082A0` | `0x000076A0` | `char_reset_attributes_max` | `high` | Reset 20 g_local_char attribute fields (+0x80..+0xcf) to 100 and mark dirty |
| `0x004082F0` | `0x000076F0` | `char_set_appearance_fields` | `high` | Set five dword appearance fields (+4..+0x14) to param_2 under state lock |
| `0x00408320` | `0x00007720` | `char_check_level_up` | `high` | Checks score points vs DAT_0049577c threshold and increments rank, recalc stats. |
| `0x00408380` | `0x00007780` | `char_init_role_loadout` | `high` | Initializes default weapon/item IDs and counts per role (Soldier/Sci/Rep/Godzilla). |
| `0x00408660` | `0x00007A60` | `char_populate_role_spells` | `high` | Copy unlocked role spell IDs from DAT_0076e118 into g_local_char loadout slots |
| `0x004086D0` | `0x00007AD0` | `char_calc_rank_from_xp` | `high` | Derives g_local_char rank index from g_score_ptr+0x7c using g_xp_level_table. |
| `0x00446EE0` | `0x000462E0` | `char_get_ability_cd` | `high` | Returns cooldown for char ability slot idx (-1 if unlearned, 0 if ready) |
| `0x00446F20` | `0x00046320` | `char_get_ability_level` | `high` | Returns learned level (>0) for g_local_char ability slot idx, else 0 |
| `0x00446F40` | `0x00046340` | `char_set_ability_cd` | `high` | Sets cooldown timer for g_local_char ability slot idx under engine lock |
| `0x00446F70` | `0x00046370` | `char_tick_ability_cds` | `high` | Ticks g_local_char ability cooldowns 0..19 and resets slots 0/1 outside zone tiles |

## `combat` (7)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00433590` | `0x00032990` | `combat_is_opposing_element` | `high` | Return 1 if elemental types param_1 and param_2 form an opposing pair, else 0 |
| `0x004362F0` | `0x000356F0` | `combat_roll_scaled_dice` | `high` | Clamp level param_3 to 1..10 and call combat_roll_dice with scaled range |
| `0x00451D60` | `0x00051160` | `combat_monster_cast_spell` | `verified_seed` | Cast actor->spell_num via g_spells_table vtable[1]: __fastcall void(int shooter_actor) |
| `0x00453990` | `0x00052D90` | `combat_raycast_target` | `high` | Raycast from player context against map tiles, thin walls, and actors |
| `0x004548D0` | `0x00053CD0` | `combat_find_screen_target` | `high` | Find closest visible actor near screen reticle matching team/target filter |
| `0x00454BD0` | `0x00053FD0` | `combat_raycast_actor_bolt` | `high` | Raycast bolt from source actor against map, actors, player, and thin walls |
| `0x00458190` | `0x00057590` | `combat_roll_dice` | `verified_seed` | Roll RPG dice (dice, num_dice, base): __fastcall int(int dice, int num_dice, int base) ret 4 |

## `commeg32` (9)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00471256` | `0x00070656` | `commeg32_ordinal_3` | `ghidra_builtin` |  |
| `0x0047125C` | `0x0007065C` | `commeg32_ordinal_1` | `ghidra_builtin` |  |
| `0x00471262` | `0x00070662` | `commeg32_ordinal_7` | `ghidra_builtin` |  |
| `0x00471268` | `0x00070668` | `commeg32_ordinal_11` | `ghidra_builtin` |  |
| `0x0047126E` | `0x0007066E` | `commeg32_ordinal_10` | `ghidra_builtin` |  |
| `0x00471274` | `0x00070674` | `commeg32_ordinal_9` | `ghidra_builtin` |  |
| `0x0047127A` | `0x0007067A` | `commeg32_ordinal_2` | `ghidra_builtin` |  |
| `0x00471280` | `0x00070680` | `commeg32_ordinal_6` | `ghidra_builtin` |  |
| `0x00471286` | `0x00070686` | `commeg32_ordinal_8` | `ghidra_builtin` |  |

## `crt` (294)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00449150` | `0x00048550` | `crt_init_hud_hands` | `high` | Dynamic global initializer calling hud_hands_ctor |
| `0x00449160` | `0x00048560` | `crt_atexit_reg_9160` | `high` | Register atexit destructor stub LAB_00449170 via crt_atexit (0x00481880) |
| `0x00449190` | `0x00048590` | `crt_vec_init_9190` | `high` | Invoke eh_vector_constructor_iterator on DAT_006f85b0 (250 x 0x1d4) |
| `0x004491B0` | `0x000485B0` | `crt_atexit_reg_91b0` | `high` | Register atexit destructor stub LAB_004491c0 via crt_atexit (0x00481880) |
| `0x004491F0` | `0x000485F0` | `crt_vec_init_91f0` | `high` | Invoke eh_vector_constructor_iterator on DAT_00758d30 (250 x 0x110) |
| `0x00449210` | `0x00048610` | `crt_atexit_reg_9210` | `high` | Register atexit destructor stub LAB_00449220 via crt_atexit (0x00481880) |
| `0x00449250` | `0x00048650` | `crt_global_init_9250` | `medium` | Dynamic global initializer calling unk_identity_2980 |
| `0x00449260` | `0x00048660` | `crt_atexit_reg_9260` | `high` | Register atexit destructor stub LAB_00449270 via crt_atexit (0x00481880) |
| `0x00449290` | `0x00048690` | `crt_global_init_9290` | `medium` | Dynamic global initializer zeroing DAT_0062fa00 and DAT_0062f5f8 |
| `0x004492A0` | `0x000486A0` | `crt_atexit_reg_92a0` | `high` | Register atexit destructor stub LAB_004492b0 via crt_atexit (0x00481880) |
| `0x004492D0` | `0x000486D0` | `crt_init_player_mouse_ctrl` | `high` | Dynamic global initializer calling player_init_mouse_ctrl |
| `0x004492E0` | `0x000486E0` | `crt_atexit_reg_92e0` | `high` | Register atexit destructor stub LAB_004492f0 via crt_atexit (0x00481880) |
| `0x00449310` | `0x00048710` | `crt_global_init_9310` | `medium` | Dynamic global initializer setting DAT_0072b3c0 = -1 and _DAT_0072b57c = 0 |
| `0x00449330` | `0x00048730` | `crt_atexit_reg_9330` | `high` | Register atexit destructor stub LAB_00449340 via crt_atexit (0x00481880) |
| `0x00449370` | `0x00048770` | `crt_global_init_9370` | `medium` | Dynamic global initializer setting DAT_0072ce68 = -1 and _DAT_0072d024 = 0 |
| `0x00449390` | `0x00048790` | `crt_atexit_reg_9390` | `high` | Register atexit destructor stub LAB_00449390 via crt_atexit (0x00481880) |
| `0x004493D0` | `0x000487D0` | `crt_init_ddraw_display` | `high` | Dynamic global initializer calling ddraw_display_ctor |
| `0x004493E0` | `0x000487E0` | `crt_register_atexit_93e0` | `medium` | Registers atexit cleanup callback LAB_004493f0 via crt_atexit |
| `0x00481680` | `0x00080A80` | `__fpmath` | `ghidra_fid` | Library Function - Single Match  __fpmath  Library: Visual Studio 1998 Release |
| `0x004816A0` | `0x00080AA0` | `crt_cfltcvt_init` | `high` | MSVC 1998 CRT __cfltcvt_init: initialize float-to-string conversion pointer table |
| `0x004816E0` | `0x00080AE0` | `__ftol` | `ghidra_fid` | Library Function - Single Match  __ftol  Library: Visual Studio |
| `0x00481710` | `0x00080B10` | `crt_srand` | `high` | MSVC 1998 CRT srand: set per-thread PRNG seed at ptd+0x14 |
| `0x00481720` | `0x00080B20` | `crt_rand` | `high` | MSVC 1998 CRT rand: LCG (0x343fd * seed + 0x269ec3) returning 15-bit value |
| `0x00481750` | `0x00080B50` | `crt_ehvec_ctor` | `high` | MSVC 1998 CRT __ehvec_ctor: construct array elements with SEH unwind on exception |
| `0x004817C8` | `0x00080BC8` | `crt_ehvec_ctor_unwind` | `high` | MSVC 1998 CRT __ehvec_ctor cleanup thunk invoking __ArrayUnwind on partial construction |
| `0x004817F0` | `0x00080BF0` | `crt_onexit` | `high` | MSVC 1998 CRT _onexit: append callback to exit table, reallocating if needed |
| `0x00481880` | `0x00080C80` | `crt_atexit` | `high` | MSVC 1998 CRT atexit: register exit callback via _onexit and return 0 or -1 |
| `0x004818E0` | `0x00080CE0` | `crt_ehvec_dtor` | `high` | MSVC 1998 CRT __ehvec_dtor: destroy array elements in reverse with SEH unwind protection |
| `0x00481959` | `0x00080D59` | `crt_ehvec_dtor_unwind` | `high` | MSVC 1998 CRT __ehvec_dtor cleanup thunk invoking __ArrayUnwind on exception during dtor |
| `0x00481990` | `0x00080D90` | `crt_array_unwind` | `high` | MSVC 1998 CRT __ArrayUnwind: run destructors across remaining array elements during unwind |
| `0x00481A20` | `0x00080E20` | `crt_sprintf` | `high` | MSVC 1998 CRT sprintf: format string into memory buffer via _output and NUL-terminate |
| `0x00481A90` | `0x00080E90` | `crt_printf` | `high` | MSVC 1998 CRT printf: lock stdout, format via _output, flush temp buffer, and unlock |
| `0x00481AF0` | `0x00080EF0` | `crt_free` | `high` | MSVC 1998 CRT free: wrapper forwarding to internal heap free routine crt_free_2e50 (0x00482E50) |
| `0x00481B00` | `0x00080F00` | `crt_malloc` | `high` | MSVC 1998 CRT malloc: wrapper calling _nh_malloc(size, 1) at 0x004840D0 |
| `0x00481B10` | `0x00080F10` | `crt_fflush` | `high` | MSVC 1998 CRT fflush: flush single FILE stream with lock or all streams via flsall(0) |
| `0x00481B50` | `0x00080F50` | `crt_fflush_lk` | `high` | MSVC 1998 CRT _fflush_lk: unlocked flush and optional _commit for FILE stream |
| `0x00481B90` | `0x00080F90` | `crt_flush` | `high` | MSVC 1998 CRT _flush: write buffered FILE output via _write and reset buffer pointers |
| `0x00481C10` | `0x00081010` | `crt_flsall` | `high` | MSVC 1998 CRT flsall: iterate __piob table and flush all or write-mode FILE streams |
| `0x00481CD0` | `0x000810D0` | `crt_fprintf` | `high` | MSVC 1998 CRT fprintf: locks FILE*, buffers stdout, formats via crt_output_printf |
| `0x00481D20` | `0x00081120` | `_strncpy` | `ghidra_fid` | Library Function - Single Match  _strncpy  Libraries: Visual Studio 1998 Debug, Visual Studio 1998 Rel... |
| `0x00481E20` | `0x00081220` | `crt_eh_jump_to_continuation` | `high` | MSVC 1998 CRT _JumpToContinuation: unlink SEH frame and jump to EH continuation address |
| `0x00481E60` | `0x00081260` | `crt_eh_call_thunk_1e60` | `high` | MSVC 1998 CRT 7-byte EH indirect call trampoline used by CxxFrameHandler helpers |
| `0x00481E70` | `0x00081270` | `crt_eh_unwind_nested_frames` | `high` | MSVC 1998 CRT _UnwindNestedFrames: RtlUnwind nested SEH frames and restore flags/list |
| `0x00481ED0` | `0x000812D0` | `crt_cxx_frame_handler` | `high` | MSVC 1998 CRT __CxxFrameHandler entry wrapper forwarding to InternalCxxFrameHandler |
| `0x00481F10` | `0x00081310` | `crt_eh_call_catch_block2` | `high` | MSVC 1998 CRT _CallCatchBlock2: invoke catch block under CatchGuardHandler SEH frame |
| `0x00481F70` | `0x00081370` | `crt_eh_catch_guard_handler` | `high` | MSVC 1998 CRT CatchGuardHandler: SEH guard forwarding nested exceptions to CxxFrameHandler |
| `0x00481FA0` | `0x000813A0` | `crt_eh_call_se_translator` | `high` | MSVC 1998 CRT _CallSETranslator: invoke per-thread SEH-to-C++ translator under guard frame |
| `0x00482070` | `0x00081470` | `crt_eh_translator_guard_handler` | `high` | MSVC 1998 CRT TranslatorGuardHandler: SEH guard handling exceptions inside SE translator |
| `0x00482100` | `0x00081500` | `crt_eh_get_try_range` | `high` | MSVC 1998 CRT _GetRangeOfTrysToCheck: find TryBlockMapEntry range for EH state and depth |
| `0x00482180` | `0x00081580` | `__global_unwind2` | `ghidra_fid` | Library Function - Single Match  __global_unwind2  Library: Visual Studio |
| `0x004821C2` | `0x000815C2` | `__local_unwind2` | `ghidra_fid` | Library Function - Single Match  __local_unwind2  Libraries: Visual Studio 1998 Debug, Visual Studio 1... |
| `0x0048222A` | `0x0008162A` | `__abnormal_termination` | `ghidra_fid` | Library Function - Single Match  __abnormal_termination  Library: Visual Studio |
| `0x0048224D` | `0x0008164D` | `__NLG_Notify1` | `ghidra_fid` | Library Function - Single Match  __NLG_Notify1  Libraries: Visual Studio 2017 Debug, Visual Studio 201... |
| `0x00482256` | `0x00081656` | `crt_nlg_notify` | `high` | MSVC CRT _NLG_Notify debugger unwind notification helper called by __local_unwind2 |
| `0x00482270` | `0x00081670` | `crt_fclose` | `high` | MSVC CRT fclose: locks FILE stream, calls _fclose_lk, and unlocks |
| `0x004822B0` | `0x000816B0` | `crt_fclose_lk` | `high` | MSVC CRT _fclose_lk: flushes stream, frees buffer/tmpfname, and closes fd |
| `0x00482320` | `0x00081720` | `crt_fread` | `high` | MSVC CRT fread: locks FILE stream, calls _fread_lk, and unlocks |
| `0x00482360` | `0x00081760` | `crt_fread_lk` | `high` | MSVC CRT _fread_lk: buffered stream read using _filbuf and _read |
| `0x004824A0` | `0x000818A0` | `crt_ftell` | `high` | MSVC CRT ftell: locks FILE stream, calls _ftell_lk, and unlocks |
| `0x004824D0` | `0x000818D0` | `crt_ftell_lk` | `high` | MSVC CRT _ftell_lk: computes FILE position via _lseek and text-mode buffer delta |
| `0x00482680` | `0x00081A80` | `crt_fseek` | `high` | MSVC CRT fseek: locks FILE stream, calls _fseek_lk, and unlocks |
| `0x004826C0` | `0x00081AC0` | `crt_fseek_lk` | `high` | MSVC CRT _fseek_lk: flushes stream and seeks via _lseek |
| `0x00482760` | `0x00081B60` | `crt_fsopen` | `high` | MSVC CRT _fsopen: allocates FILE slot and opens stream with share flags via _openfile |
| `0x004827A0` | `0x00081BA0` | `crt_fopen` | `high` | MSVC CRT fopen: opens FILE stream by calling _fsopen with _SH_DENYNO (0x40) |
| `0x004827C0` | `0x00081BC0` | `crt_chkstk` | `high` | MSVC CRT _chkstk / __alloca_probe: probes stack in 4KB page steps for large frames |
| `0x004827F0` | `0x00081BF0` | `crt_fwrite` | `high` | MSVC CRT fwrite: locks FILE stream, calls _fwrite_lk, and unlocks |
| `0x00482830` | `0x00081C30` | `crt_fwrite_lk` | `high` | MSVC CRT _fwrite_lk: buffered stream write using _flsbuf and _write |
| `0x00482980` | `0x00081D80` | `crt_rewind` | `high` | MSVC CRT rewind: flushes stream, clears EOF/ERR flags, and seeks fd to 0 |
| `0x00482A00` | `0x00081E00` | `crt_isalpha` | `high` | MSVC CRT isalpha: checks _ALPHA (0x103) in _pctype or _isctype |
| `0x00482A30` | `0x00081E30` | `crt_isspace` | `high` | MSVC CRT isspace: checks _SPACE (0x08) in _pctype or _isctype |
| `0x00482A60` | `0x00081E60` | `crt_isalnum` | `high` | MSVC CRT isalnum: checks _ALPHA/_DIGIT (0x107) in _pctype or _isctype |
| `0x00482A90` | `0x00081E90` | `crt_atol` | `high` | MSVC CRT atol: skips whitespace, parses optional sign and base-10 integer digits |
| `0x00482B30` | `0x00081F30` | `crt_atoi` | `high` | MSVC CRT atoi: converts ASCII string to int by delegating to atol |
| `0x00482B40` | `0x00081F40` | `crt_cinit` | `high` | MSVC CRT _cinit: initializes floating-point support and C/C++ initializer tables |
| `0x00482B70` | `0x00081F70` | `crt_exit` | `high` | MSVC CRT exit: performs normal CRT termination via doexit(code, 0, 0) |
| `0x00482B90` | `0x00081F90` | `__exit` | `ghidra_fid` | Library Function - Single Match  __exit  Library: Visual Studio 1998 Release |
| `0x00482BB0` | `0x00081FB0` | `crt_doexit` | `high` | MSVC CRT doexit: runs atexit/terminator tables and exits via ExitProcess |
| `0x00482C70` | `0x00082070` | `crt_lockexit` | `high` | MSVC CRT _lockexit: acquires _EXIT_LOCK1 (lock 13) |
| `0x00482C80` | `0x00082080` | `crt_unlockexit` | `high` | MSVC CRT _unlockexit: releases _EXIT_LOCK1 (lock 13) |
| `0x00482C90` | `0x00082090` | `crt_initterm` | `high` | MSVC CRT _initterm: invokes non-null function pointers in [pfbegin, pfend) table |
| `0x00482CB0` | `0x000820B0` | `crt_strtok` | `high` | MSVC CRT strtok: thread-safe delimiter tokenization using 256-bit map and PTD state |
| `0x00482DA0` | `0x000821A0` | `crt_perror` | `high` | MSVC CRT perror: writes user prefix and _sys_errlist[errno] message to fd 2 |
| `0x00482E50` | `0x00082250` | `crt_free_2e50` | `high` | MSVC CRT free: frees small-block heap allocation or falls back to HeapFree |
| `0x00482EC0` | `0x000822C0` | `crt_tolower` | `high` | MSVC CRT tolower: ASCII fast-path or locked _tolower_lk using LC_CTYPE locale |
| `0x00482F50` | `0x00082350` | `crt_tolower_lk` | `high` | MSVC CRT _tolower_lk: locale-aware character lowercase conversion via LCMapStringA |
| `0x00483050` | `0x00082450` | `crt_close` | `high` | MSVC CRT _close: validates fd, locks it, calls _close_lk, and unlocks |
| `0x004830C0` | `0x000824C0` | `crt_close_lk` | `high` | MSVC CRT _close_lk: closes Win32 handle via CloseHandle and clears pioinfo slot |
| `0x00483150` | `0x00082550` | `crt_read` | `high` | MSVC CRT _read: validates fd, locks it, calls _read_lk, and unlocks |
| `0x004831D0` | `0x000825D0` | `crt_read_lk` | `high` | MSVC CRT _read_lk: ReadFile wrapper with text-mode CR/LF and Ctrl-Z EOF handling |
| `0x00483400` | `0x00082800` | `crt_lseek` | `high` | MSVC CRT _lseek: validates fd, locks it, calls _lseek_lk, and unlocks |
| `0x00483480` | `0x00082880` | `crt_lseek_lk` | `high` | MSVC CRT _lseek_lk: calls SetFilePointer and clears FEOFLAG in pioinfo |
| `0x00483500` | `0x00082900` | `crt_open` | `high` | MSVC CRT _open: opens file descriptor via _sopen with _SH_DENYNO (0x40) |
| `0x00483520` | `0x00082920` | `crt_sopen` | `high` | MSVC CRT _sopen: maps POSIX open/share flags to CreateFileA and allocates fd |
| `0x004838C0` | `0x00082CC0` | `crt_toupper` | `high` | MSVC CRT toupper: ASCII fast-path or locked _toupper_lk using LC_CTYPE locale |
| `0x00483950` | `0x00082D50` | `crt_toupper_lk` | `high` | MSVC CRT _toupper_lk: locale-aware character uppercase conversion via LCMapStringA |
| `0x00483A50` | `0x00082E50` | `crt_qsort` | `high` | MSVC CRT qsort: iterative quicksort with explicit stack and shortsort cutoff <= 8 |
| `0x00483C00` | `0x00083000` | `crt_qsort_shortsort` | `high` | MSVC CRT selection sort helper (shortsort) called by qsort for small subarrays |
| `0x00483C60` | `0x00083060` | `crt_qsort_swap` | `high` | MSVC CRT byte-by-byte element swap helper used by qsort and shortsort |
| `0x00483CA0` | `0x000830A0` | `_strchr` | `ghidra_fid` | Library Function - Single Match  _strchr  Libraries: Visual Studio 1998 Debug, Visual Studio 1998 Release |
| `0x00483D60` | `0x00083160` | `crt_fgets` | `high` | MSVC CRT fgets: thread-safe line read from FILE* stream with _filbuf on underflow |
| `0x00483DF0` | `0x000831F0` | `crt_fputs` | `high` | MSVC CRT fputs: thread-safe string write to FILE* stream using _stbuf/_fwrite_lk/_ftbuf |
| `0x00483E50` | `0x00083250` | `crt_tmpnam` | `high` | MSVC CRT tmpnam: generates unique temporary filename using _access and per-thread buffer |
| `0x00483F70` | `0x00083370` | `crt_tmpnam_init_buf` | `high` | MSVC CRT temp name buffer initializer using _P_tmpdir and GetCurrentProcessId in base 32 |
| `0x00483FF0` | `0x000833F0` | `crt_tmpnam_next` | `high` | MSVC CRT gentname: increments base-32 extension in temp filename up to TMP_MAX (0x7fff) |
| `0x00484060` | `0x00083460` | `crt_access` | `high` | MSVC CRT _access: checks file existence and read-only mode via GetFileAttributesA |
| `0x004840B0` | `0x000834B0` | `crt_malloc_40b0` | `high` | MSVC CRT malloc: forwards allocation size and _newmode flag to _nh_malloc |
| `0x004840D0` | `0x000834D0` | `crt_nh_malloc` | `high` | MSVC CRT _nh_malloc: calls _heap_alloc and optional new-handler retry loop |
| `0x00484120` | `0x00083520` | `crt_heap_alloc` | `high` | MSVC CRT _heap_alloc: allocates from small-block heap under threshold or HeapAlloc |
| `0x00484180` | `0x00083580` | `_strstr` | `ghidra_fid` | Library Function - Single Match  _strstr  Libraries: Visual Studio 1998 Debug, Visual Studio 1998 Release |
| `0x00484200` | `0x00083600` | `crt_strlwr` | `high` | MSVC CRT _strlwr: lowercases string in-place for C locale or via __crtLCMapStringA |
| `0x00484530` | `0x00083930` | `__amsg_exit` | `ghidra_fid` | Library Function - Single Match  __amsg_exit  Library: Visual Studio 1998 Release |
| `0x00484560` | `0x00083960` | `crt_fast_error_exit` | `high` | MSVC CRT fast_error_exit: prints runtime error message and terminates via ExitProcess(0xff) |
| `0x00484590` | `0x00083990` | `crt_memmove` | `high` | MSVC CRT memmove: overlap-safe block copy with backward path and dword alignment |
| `0x004848D0` | `0x00083CD0` | `crt_ci_acos` | `high` | MSVC CRT _CIacos intrinsic: loads ST0 double and delegates to acos implementation |
| `0x004848ED` | `0x00083CED` | `crt_acos_impl` | `high` | MSVC CRT acos core: computes atan2(sqrt((1-x)*(1+x)), x) with +/-1 and domain handling |
| `0x004849A0` | `0x00083DA0` | `__setdefaultprecision` | `ghidra_fid` | Library Function - Single Match  __setdefaultprecision  Library: Visual Studio 1998 Release |
| `0x004849C0` | `0x00083DC0` | `crt_check_fp_errata_fallback` | `high` | MSVC CRT fallback Pentium FDIV errata check called by crt_check_fp_errata |
| `0x00484A10` | `0x00083E10` | `crt_check_fp_errata` | `high` | MSVC CRT FPU errata check: queries IsProcessorFeaturePresent(0) or calls fallback |
| `0x00484A40` | `0x00083E40` | `crt_flt_force_decpt` | `high` | MSVC CRT cvt.c _forcdecpt: inserts decimal point in formatted float string |
| `0x00484B90` | `0x00083F90` | `crt_cftoe` | `high` | MSVC CRT _cftoe: formats double into scientific notation (%e/%E) string |
| `0x00484C10` | `0x00084010` | `crt_cftoe2` | `high` | MSVC CRT _cftoe2: formats exponent and decimal point for %e/%g float output |
| `0x00484D10` | `0x00084110` | `crt_cftof` | `high` | MSVC CRT _cftof: formats double into fixed-point decimal (%f) string |
| `0x00484D80` | `0x00084180` | `crt_cftof2` | `high` | MSVC CRT _cftof2: inserts decimal point and zero-padding for %f/%g float output |
| `0x00484E40` | `0x00084240` | `crt_cftog` | `high` | MSVC CRT _cftog: formats double as %f or %e (%g/%G) depending on exponent range |
| `0x00484F70` | `0x00084370` | `crt_flt_shift_str` | `high` | MSVC CRT _shift: shifts float format string right by N bytes via memmove |
| `0x00484FA0` | `0x000843A0` | `crt_mtinit` | `high` | MSVC CRT _mtinit: initializes CRT locks, TLS slot, and main thread _tiddata |
| `0x00485000` | `0x00084400` | `crt_initptd` | `high` | MSVC CRT _initptd: initializes per-thread data signal table pointer and rand seed |
| `0x00485020` | `0x00084420` | `crt_getptd` | `high` | MSVC CRT _getptd: returns or lazily allocates per-thread _tiddata preserving LastError |
| `0x00485165` | `0x00084565` | `crt_seh_longjmp_unwind` | `high` | MSVC CRT _seh_longjmp_unwind: calls __local_unwind2 with jmp_buf Registration and TryLevel |
| `0x00485180` | `0x00084580` | `crt_realloc` | `high` | MSVC CRT realloc: resizes small-block heap or Win32 HeapReAlloc/HeapAlloc block |
| `0x00485330` | `0x00084730` | `crt_msize` | `high` | MSVC CRT _msize: returns allocated block size from small-block heap or HeapSize |
| `0x004853A0` | `0x000847A0` | `crt_terminate` | `high` | MSVC CRT terminate(): invokes per-thread terminate handler then calls abort() |
| `0x00485430` | `0x00084830` | `crt_unexpected` | `high` | MSVC CRT unexpected(): invokes global unexpected handler then falls into terminate() |
| `0x0048549E` | `0x0008489E` | `crt_unexpected_to_terminate` | `high` | Thunk from unexpected() into terminate() after unexpected handler returns |
| `0x004854C0` | `0x000848C0` | `crt_flsbuf` | `high` | MSVC CRT _flsbuf: flushes FILE* write buffer via _write and stores next byte |
| `0x004855F0` | `0x000849F0` | `crt_output_printf` | `high` | MSVC CRT _output: core printf/fprintf/sprintf format parser and output engine |
| `0x00485F80` | `0x00085380` | `crt_output_write_char` | `high` | MSVC CRT _output write_char helper: writes byte to FILE* buffer or calls _flsbuf |
| `0x00485FD0` | `0x000853D0` | `crt_output_write_multi_char` | `high` | MSVC CRT _output write_multi_char helper: emits repeated padding char to FILE* |
| `0x00486010` | `0x00085410` | `crt_output_write_string` | `high` | MSVC CRT _output write_string helper: emits char buffer of length N to FILE* |
| `0x00486050` | `0x00085450` | `crt_va_arg_dword` | `high` | MSVC CRT get_int_arg: reads 32-bit va_arg from arg pointer and advances by 4 |
| `0x00486070` | `0x00085470` | `crt_va_arg_qword` | `high` | MSVC CRT get_int64_arg: reads 64-bit va_arg from arg pointer and advances by 8 |
| `0x00486090` | `0x00085490` | `crt_va_arg_word` | `high` | MSVC CRT get_short_arg: reads 16-bit va_arg from arg pointer and advances by 4 |
| `0x004860B0` | `0x000854B0` | `crt_mt_init_locks` | `high` | MSVC CRT _mtinitlocks: initializes the 4 core runtime critical sections |
| `0x004860E0` | `0x000854E0` | `crt_lock` | `high` | MSVC CRT _lock: lazily allocates and enters critical section by CRT lock index |
| `0x00486160` | `0x00085560` | `crt_unlock` | `high` | MSVC CRT _unlock: leaves critical section for given CRT lock index |
| `0x00486180` | `0x00085580` | `crt_lock_file` | `high` | MSVC CRT _lock_file: locks FILE stream via _iob table index or _FILEX critical section |
| `0x004861C0` | `0x000855C0` | `crt_lock_file2` | `high` | MSVC CRT _lock_file2: locks FILE stream by _iob index (<20) or _FILEX critical section |
| `0x004861F0` | `0x000855F0` | `crt_unlock_file` | `high` | MSVC CRT _unlock_file: unlocks FILE stream via _iob table index or _FILEX critical section |
| `0x00486230` | `0x00085630` | `crt_unlock_file2` | `high` | MSVC CRT _unlock_file2: unlocks FILE stream by _iob index (<20) or _FILEX critical section |
| `0x00486260` | `0x00085660` | `crt_stbuf_temp_stdout` | `high` | MSVC CRT _stbuf: sets up temporary 4KB buffer on stdout/stderr if TTY |
| `0x00486320` | `0x00085720` | `crt_ftbuf_flush_temp` | `high` | MSVC CRT _ftbuf: flushes and detaches temporary stdout/stderr buffer set by _stbuf |
| `0x00486440` | `0x00085840` | `crt_commit_fd` | `high` | MSVC CRT _commit: locks fd and calls Win32 FlushFileBuffers, setting errno on failure |
| `0x004864E0` | `0x000858E0` | `crt_write_fd` | `high` | MSVC CRT _write: validates and locks fd, delegates to crt_write_fd_lk, unlocks fd |
| `0x00486560` | `0x00085960` | `crt_write_fd_lk` | `high` | MSVC CRT _write_lk: handles append seek, text LF->CRLF expansion, and WriteFile |
| `0x00486770` | `0x00085B70` | `crt_cxx_frame_handler_6770` | `high` | MSVC CRT __InternalCxxFrameHandler: C++ EH frame dispatcher for throw/unwind |
| `0x00486840` | `0x00085C40` | `crt_eh_find_handler` | `high` | MSVC CRT FindHandler: matches C++ exception (0xe06d7363) against catch type descriptors |
| `0x00486B00` | `0x00085F00` | `crt_eh_find_foreign_handler` | `high` | MSVC CRT FindHandlerForForeignException: SE translator or catch(...) match for SEH |
| `0x00486BE0` | `0x00085FE0` | `crt_eh_unwind_to_state` | `high` | MSVC CRT __FrameUnwindToState: executes frame unwind funclets down to target state |
| `0x00486CA0` | `0x000860A0` | `crt_eh_catch_it` | `high` | MSVC CRT CatchIt: constructs catch object, unwinds frame, invokes catch block |
| `0x00486D30` | `0x00086130` | `crt_eh_call_catch_block` | `high` | MSVC CRT CallCatchBlock: updates TLS current exception/context and runs catch block |
| `0x00486E28` | `0x00086228` | `crt_eh_catch_cleanup` | `high` | MSVC CRT CallCatchBlock cleanup: restores TLS exception state and destroys object |
| `0x00486EC0` | `0x000862C0` | `crt_eh_build_catch_obj` | `high` | MSVC CRT BuildCatchObject: copies or binds thrown C++ object into catch variable |
| `0x004870D0` | `0x000864D0` | `crt_eh_destruct_exc_obj` | `high` | MSVC CRT __DestructExceptionObject: invokes throw info destructor on exception object |
| `0x00487150` | `0x00086550` | `crt_eh_adjust_pointer` | `high` | MSVC CRT __AdjustPointer: applies PMD (mdisp/pdisp/vdisp) adjustment to base this ptr |
| `0x00487180` | `0x00086580` | `__CallSettingFrame@12` | `ghidra_fid` | Library Function - Single Match  __CallSettingFrame@12  Libraries: Visual Studio 2017 Debug, Visual St... |
| `0x004871D0` | `0x000865D0` | `crt_freebuf` | `high` | MSVC CRT _freebuf: frees heap-allocated stdio buffer if _IOMYBUF flag is set |
| `0x00487210` | `0x00086610` | `crt_filbuf` | `high` | MSVC CRT _filbuf: refills FILE input buffer via _read and returns next byte or EOF |
| `0x00487300` | `0x00086700` | `crt_dosmaperr` | `high` | MSVC CRT _dosmaperr: stores Win32 error in _doserrno and maps it to POSIX errno |
| `0x00487380` | `0x00086780` | `crt_errno_ptr` | `high` | MSVC CRT _errno: returns pointer to per-thread errno at TLS+8 |
| `0x00487390` | `0x00086790` | `crt_doserrno_ptr` | `high` | MSVC CRT __doserrno: returns pointer to per-thread _doserrno at TLS+0xc |
| `0x004873A0` | `0x000867A0` | `crt_ioinit` | `high` | MSVC CRT _ioinit: initializes __pioinfo fd tables, inherited handles, and stdio fds |
| `0x004875B0` | `0x000869B0` | `crt_openfile` | `high` | MSVC CRT _openfile: parses fopen mode flags, calls _sopen, initializes FILE struct |
| `0x00487780` | `0x00086B80` | `crt_getstream` | `high` | MSVC CRT _getstream: finds or allocates and locks an unused FILE slot in __piob |
| `0x00487860` | `0x00086C60` | `crt_isctype` | `high` | MSVC CRT _isctype: checks char classification mask via _pctype or GetStringTypeA |
| `0x00487940` | `0x00086D40` | `crt_alloc_osfhnd` | `high` | MSVC CRT _alloc_osfhnd: allocates and locks a free fd entry in __pioinfo tables |
| `0x00487AB0` | `0x00086EB0` | `crt_set_osfhnd` | `high` | MSVC CRT _set_osfhnd: stores Win32 HANDLE in __pioinfo and updates std handle if 0..2 |
| `0x00487B60` | `0x00086F60` | `crt_free_osfhnd` | `high` | MSVC CRT _free_osfhnd: resets Win32 HANDLE to -1 in __pioinfo and clears std handle 0..2 |
| `0x00487C00` | `0x00087000` | `crt_get_osfhandle` | `high` | MSVC CRT _get_osfhandle: returns Win32 HANDLE for open CRT fd or -1 with EBADF |
| `0x00487C50` | `0x00087050` | `crt_lock_fhandle` | `high` | MSVC CRT _lock_fhandle: lazily initializes and enters per-fd ioinfo critical section |
| `0x00487CC0` | `0x000870C0` | `crt_unlock_fhandle` | `high` | MSVC CRT _unlock_fhandle: leaves per-fd ioinfo critical section |
| `0x00487CF0` | `0x000870F0` | `crt_heap_init` | `high` | MSVC CRT _heap_init: creates Win32 heap and initializes small-block heap region |
| `0x00487D30` | `0x00087130` | `crt_sbh_new_region` | `high` | MSVC CRT __sbh_new_region: reserves 4MB, commits 64KB, initializes SBH region struct |
| `0x00487EA0` | `0x000872A0` | `crt_sbh_release_region` | `high` | MSVC CRT __sbh_release_region: releases SBH 4MB VirtualAlloc region and unlinks node |
| `0x00487F00` | `0x00087300` | `crt_sbh_decommit_pages` | `high` | MSVC CRT __sbh_decommit_pages: decommits free 4KB SBH pages and frees empty regions |
| `0x00487FD0` | `0x000873D0` | `crt_sbh_find_block` | `high` | MSVC6 small-block heap __sbh_find_block: locate region, page, and map entry for pointer |
| `0x00488030` | `0x00087430` | `crt_sbh_free_block` | `high` | MSVC6 small-block heap __sbh_free_block: free block in page map and trigger page decommit |
| `0x00488090` | `0x00087490` | `crt_sbh_alloc_block` | `high` | MSVC6 small-block heap __sbh_alloc_block: allocate paragraphs from SBH regions or commit pages |
| `0x004882D0` | `0x000876D0` | `crt_sbh_alloc_block_from_page` | `high` | MSVC6 small-block heap __sbh_alloc_block_from_page: scan page map for contiguous free paragraphs |
| `0x00488450` | `0x00087850` | `crt_sbh_resize_block` | `high` | MSVC6 small-block heap __sbh_resize_block: shrink or extend SBH block in-place |
| `0x00488520` | `0x00087920` | `crt_lcmapstring_a` | `high` | MSVC6 CRT __crtLCMapStringA: locale string mapping wrapper with ANSI/Unicode fallback |
| `0x00488750` | `0x00087B50` | `crt_strncnt` | `high` | MSVC6 CRT strncnt helper: bounded strlen up to max count for __crtLCMapStringA |
| `0x00488780` | `0x00087B80` | `crt_chsize_lk` | `high` | MSVC6 CRT _chsize_lk: extend with zero-fill or truncate file handle via SetEndOfFile |
| `0x004888D0` | `0x00087CD0` | `crt_strdup` | `high` | MSVC6 CRT _strdup: allocate and duplicate null-terminated string |
| `0x00488920` | `0x00087D20` | `crt_itoa` | `high` | MSVC6 CRT _itoa: convert signed integer to ASCII string in given radix |
| `0x00488960` | `0x00087D60` | `crt_xtoa` | `high` | MSVC6 CRT xtoa helper: integer-to-ASCII conversion in arbitrary radix with optional sign |
| `0x004889D0` | `0x00087DD0` | `crt_ultoa` | `high` | MSVC6 CRT _ultoa: convert unsigned long integer to ASCII string in given radix |
| `0x00488A00` | `0x00087E00` | `crt_strtoxl` | `high` | MSVC6 CRT strtoxl: shared signed/unsigned string-to-long parser with base and overflow |
| `0x00488C90` | `0x00088090` | `crt_strtoul` | `high` | MSVC6 CRT strtoul: parse unsigned long from string via strtoxl |
| `0x00488CB0` | `0x000880B0` | `crt_mbsrchr` | `high` | MSVC6 CRT _mbsrchr: MBCS-aware reverse character search in string |
| `0x00488DC0` | `0x000881C0` | `crt_callnewh` | `high` | MSVC6 CRT _callnewh: invoke registered C++ new_handler callback |
| `0x00489030` | `0x00088430` | `crt_ismbblead` | `high` | MSVC6 CRT _ismbblead: check if byte is a multibyte lead byte |
| `0x00489050` | `0x00088450` | `crt_x_ismbbtype` | `high` | MSVC6 CRT x_ismbbtype: test byte against _mbctype and _pctype masks |
| `0x00489090` | `0x00088490` | `crt_setenvp` | `high` | MSVC6 CRT _setenvp: parse environment block into _environ pointer array |
| `0x00489180` | `0x00088580` | `crt_setargv` | `high` | MSVC6 CRT _setargv: build __argc and __argv from module path and command line |
| `0x00489220` | `0x00088620` | `crt_parse_cmdline` | `high` | MSVC6 CRT parse_cmdline: tokenize Windows command line with quote/backslash rules |
| `0x00489430` | `0x00088830` | `crt_get_environment_strings_a` | `high` | MSVC6 CRT __crtGetEnvironmentStringsA: fetch process environment block as ANSI |
| `0x00489590` | `0x00088990` | `crt_setmbcp` | `high` | MSVC6 CRT _setmbcp: initialize multibyte character codepage and _mbctype table |
| `0x004897C0` | `0x00088BC0` | `crt_get_system_cp` | `high` | MSVC6 CRT getSystemCP: resolve _MB_CP_OEM/_ANSI/_LOCALE constants to codepage ID |
| `0x00489810` | `0x00088C10` | `crt_cp_to_lcid` | `high` | MSVC6 CRT CPtoLCID: map CJK codepage (932/936/949/950) to Windows LCID |
| `0x00489870` | `0x00088C70` | `crt_set_sbcs` | `high` | MSVC6 CRT setSBCS: reset MBCS globals and tables to single-byte (C locale) mode |
| `0x004898B0` | `0x00088CB0` | `crt_set_sb_up_low` | `high` | MSVC6 CRT setSBUpLow: populate single-byte upper/lower flags and _mbcasemap |
| `0x00489A90` | `0x00088E90` | `crt_init_mbc_table` | `high` | MSVC6 CRT __initmbctable: initialize MBCS tables to system ANSI codepage |
| `0x00489AA0` | `0x00088EA0` | `crt_ff_msgbanner` | `high` | MSVC6 CRT _FF_MSGBANNER: emit console runtime error banner and invoke exit callback |
| `0x00489AE0` | `0x00088EE0` | `crt_nmsg_write` | `high` | MSVC6 CRT _NMSG_WRITE: output runtime error message to stderr or MessageBox |
| `0x00489E90` | `0x00089290` | `crt_start_two_arg_err_handling` | `high` | MSVC6 CRT __startTwoArgErrorHandling: FPU two-arg exception wrapper |
| `0x00489EA7` | `0x000892A7` | `__startOneArgErrorHandling` | `ghidra_fid` | Library Function - Single Match  __startOneArgErrorHandling  Library: Visual Studio |
| `0x00489F05` | `0x00089305` | `crt_acos_fpu_helper_9f05` | `low` | MSVC6 CRT FPU helper called by crt_acos_impl (x87/register effects elided) |
| `0x00489F1C` | `0x0008931C` | `crt_fp_classify_nan_9f1c` | `medium` | MSVC6 CRT FPU helper for crt_acos_impl: test QNaN bit 0x80000 in EAX, return 7 or 1 |
| `0x00489F78` | `0x00089378` | `crt_fp_check_inf_nan_9f78` | `medium` | MSVC6 CRT helper for crt_ci_acos: mask double exponent 0x7ff00000 for Inf/NaN check |
| `0x00489F9B` | `0x0008939B` | `__math_exit` | `ghidra_fid` | Library Function - Single Match  __math_exit  Library: Visual Studio |
| `0x0048A080` | `0x00089480` | `crt_control87` | `high` | MSVC6 CRT _control87: get and update x87 FPU control word bits |
| `0x0048A0C0` | `0x000894C0` | `crt_controlfp` | `high` | MSVC6 CRT _controlfp: portable wrapper around _control87 masking _EM_DENORMAL |
| `0x0048A0E0` | `0x000894E0` | `crt_abstract_cw` | `high` | MSVC6 CRT __abstract_cw: convert x87 FPU control word to abstract _MCW flags |
| `0x0048A180` | `0x00089580` | `crt_hw_cw` | `medium` | MSVC6 CRT __hw_cw called by crt_control87; converts _MCW flags to x87 CW (elided) |
| `0x0048A210` | `0x00089610` | `crt_mantissa_tail_zero_a210` | `high` | MSVC6 CRT 96-bit float helper for crt_mantissa_round_a2f0: check lower bits == 0 |
| `0x0048A280` | `0x00089680` | `crt_mantissa_round_up_a280` | `high` | MSVC6 CRT 96-bit float helper: add bit at index and carry via crt_u32_add_carry |
| `0x0048A2F0` | `0x000896F0` | `crt_mantissa_round_a2f0` | `high` | MSVC6 CRT helper for crt_ld12_cvt: round 96-bit mantissa at bit index and zero tail |
| `0x0048A390` | `0x00089790` | `crt_copy_12bytes_a390` | `high` | MSVC6 CRT helper for crt_ld12_cvt: copy 12-byte (3-dword) _LDBL12 structure |
| `0x0048A3B0` | `0x000897B0` | `crt_mantissa96_zero` | `high` | Zero 96-bit (3-dword) float mantissa buffer |
| `0x0048A3C0` | `0x000897C0` | `crt_mantissa96_is_zero` | `high` | Return 1 if 96-bit (3-dword) mantissa is zero, else 0 |
| `0x0048A3E0` | `0x000897E0` | `crt_mantissa96_shr` | `high` | Right-shift 96-bit (3-dword) mantissa by param_2 bits |
| `0x0048A4A0` | `0x000898A0` | `crt_ld12_cvt` | `high` | Convert 12-byte _LDBL12 to IEEE float or double per format descriptor |
| `0x0048A670` | `0x00089A70` | `crt_ld12_cvt_a670` | `high` | MSVC6 CRT wrapper calling crt_ld12_cvt with format descriptor DAT_004bb800 |
| `0x0048A690` | `0x00089A90` | `crt_ld12_cvt_a690` | `high` | MSVC6 CRT wrapper calling crt_ld12_cvt with format descriptor DAT_004bb818 |
| `0x0048A6B0` | `0x00089AB0` | `crt_str_to_ieee_a6b0` | `high` | MSVC6 CRT helper: parse float string via crt_strgtold12, convert via crt_ld12_cvt_a670 |
| `0x0048A6F0` | `0x00089AF0` | `crt_str_to_ieee_a6f0` | `high` | MSVC6 CRT helper: parse float string via crt_strgtold12, convert via crt_ld12_cvt_a690 |
| `0x0048A730` | `0x00089B30` | `crt_fptostr` | `high` | Format and round converted float digit string (_fptostr) |
| `0x0048A7D0` | `0x00089BD0` | `crt_fltout` | `high` | Convert IEEE double to decimal digit struct via extended float (_fltout) |
| `0x0048A860` | `0x00089C60` | `crt_double_to_ext80` | `high` | Convert 64-bit IEEE double to 80-bit extended float |
| `0x0048A920` | `0x00089D20` | `crt_fp_not_loaded_exit` | `high` | Call __amsg_exit(2) for floating-point not loaded error |
| `0x0048A930` | `0x00089D30` | `crt_calloc` | `high` | CRT zero-initialized allocator (_calloc) via SBH or HeapAlloc |
| `0x0048A9E0` | `0x00089DE0` | `crt_abort` | `high` | MSVC6 CRT _abort: write R6010 via crt_nmsg_write, raise SIGABRT (0x16), __exit(3) |
| `0x0048AA00` | `0x00089E00` | `crt_stdio_getbuf` | `high` | Allocate 4KB stdio stream buffer or fallback charbuf (_getbuf) |
| `0x0048AA60` | `0x00089E60` | `crt_isatty` | `high` | Check if CRT file descriptor is a character device (_isatty) |
| `0x0048AA90` | `0x00089E90` | `crt_wctomb` | `high` | Thread-safe wrapper for wide-char to multibyte conversion (_wctomb) |
| `0x0048AB00` | `0x00089F00` | `crt_wctomb_lk` | `high` | Convert wide character to multibyte sequence under lock (_wctomb_lk) |
| `0x0048AB80` | `0x00089F80` | `__aulldiv` | `ghidra_fid` | Library Function - Single Match  __aulldiv  Library: Visual Studio |
| `0x0048ABF0` | `0x00089FF0` | `__aullrem` | `ghidra_fid` | Library Function - Single Match  __aullrem  Library: Visual Studio |
| `0x0048ADA0` | `0x0008A1A0` | `crt_validate_read_ptr` | `high` | Return true if memory range is readable via IsBadReadPtr |
| `0x0048ADC0` | `0x0008A1C0` | `crt_validate_write_ptr` | `high` | Return true if memory range is writable via IsBadWritePtr |
| `0x0048ADE0` | `0x0008A1E0` | `crt_validate_code_ptr` | `high` | Return true if function pointer is executable via IsBadCodePtr |
| `0x0048AE00` | `0x0008A200` | `crt_get_string_type_w` | `high` | CRT GetStringTypeW wrapper with Win9x ANSI fallback (__crtGetStringTypeW) |
| `0x0048AF90` | `0x0008A390` | `crt_get_string_type_a` | `high` | CRT GetStringTypeA wrapper with Unicode fallback (__crtGetStringTypeA) |
| `0x0048B180` | `0x0008A580` | `crt_init_lc_time` | `high` | Populate CRT __lc_time_data struct from locale info (__init_time) |
| `0x0048B500` | `0x0008A900` | `crt_free_lc_time` | `high` | Free allocated string fields of CRT __lc_time_data struct |
| `0x0048B740` | `0x0008AB40` | `crt_build_lc_time_fmt` | `high` | Build time format pattern string for __lc_time_data+0xa8 |
| `0x0048BB30` | `0x0008AF30` | `crt_init_lc_numeric` | `high` | Populate CRT lconv numeric fields from locale info (__init_numeric) |
| `0x0048BC80` | `0x0008B080` | `crt_fix_lconv_grouping` | `high` | Convert lconv grouping digits from ASCII and strip semicolons |
| `0x0048BCC0` | `0x0008B0C0` | `crt_free_lconv_num` | `high` | Free allocated numeric string pointers in CRT lconv struct |
| `0x0048BFF0` | `0x0008B3F0` | `_strcspn` | `ghidra_fid` | Library Function - Single Match  _strcspn  Libraries: Visual Studio 1998 Debug, Visual Studio 1998 Rel... |
| `0x0048C030` | `0x0008B430` | `_strncmp` | `ghidra_fid` | Library Function - Single Match  _strncmp  Libraries: Visual Studio 1998 Debug, Visual Studio 1998 Rel... |
| `0x0048C070` | `0x0008B470` | `_strpbrk` | `ghidra_fid` | Library Function - Single Match  _strpbrk  Libraries: Visual Studio 1998 Debug, Visual Studio 1998 Rel... |
| `0x0048C0B0` | `0x0008B4B0` | `crt_setmode_lk` | `high` | Set CRT file descriptor text/binary mode under lock (_setmode_lk) |
| `0x0048C120` | `0x0008B520` | `_strrchr` | `ghidra_fid` | Library Function - Single Match  _strrchr  Libraries: Visual Studio 1998 Debug, Visual Studio 1998 Rel... |
| `0x0048C150` | `0x0008B550` | `crt_message_box_a` | `high` | Dynamically load user32.dll and show MessageBoxA (__crtMessageBoxA) |
| `0x0048C1E0` | `0x0008B5E0` | `crt_fp_math_error_handler` | `high` | Handle x87 FP math error, invoke _matherr or raise FP exception |
| `0x0048C300` | `0x0008B700` | `crt_raise` | `high` | Dispatch CRT signal handler or default exit (_raise) |
| `0x0048C510` | `0x0008B910` | `crt_siglookup` | `high` | Look up signal entry by signal number in per-thread sigtable |
| `0x0048C550` | `0x0008B950` | `crt_u32_add_carry` | `high` | Add two uint32 values and return 1 on unsigned overflow carry |
| `0x0048C580` | `0x0008B980` | `crt_u96_add` | `high` | Add 96-bit (3-dword) unsigned integer param_2 into param_1 |
| `0x0048C5F0` | `0x0008B9F0` | `crt_u96_shl1` | `high` | Shift 96-bit (3-dword) unsigned integer left by 1 bit |
| `0x0048C620` | `0x0008BA20` | `crt_u96_shr1` | `high` | Shift 96-bit (3-dword) unsigned integer right by 1 bit |
| `0x0048C650` | `0x0008BA50` | `crt_mtold12` | `high` | Convert decimal digit array to normalized 12-byte _LDBL12 (__mtold12) |
| `0x0048C750` | `0x0008BB50` | `crt_strgtold12` | `high` | MSVC CRT __strgtold12: parse float string into 12-byte extended float (_LDBL12) |
| `0x0048CEE0` | `0x0008C2E0` | `crt_i10_output` | `high` | MSVC CRT $I10_OUTPUT: convert extended float to decimal digits struct (STRFLT) |
| `0x0048D270` | `0x0008C670` | `crt_getlocaleinfo` | `high` | MSVC CRT __getlocaleinfo: query Win32 locale info as int or allocated string |
| `0x0048D420` | `0x0008C820` | `crt_stricmp` | `high` | MSVC CRT _stricmp: locale-aware case-insensitive string comparison |
| `0x0048D4F0` | `0x0008C8F0` | `crt_strnicmp` | `high` | MSVC CRT _strnicmp: locale-aware case-insensitive bounded string compare |
| `0x0048D600` | `0x0008CA00` | `crt_raise_fp_exc` | `high` | MSVC CRT _raise_exc: build _FPIEEE_RECORD and call RaiseException for FP fault |
| `0x0048D940` | `0x0008CD40` | `crt_handle_fp_exc` | `high` | MSVC CRT _handle_exc: handle masked x87 FP exceptions and adjust result |
| `0x0048DC70` | `0x0008D070` | `crt_set_fp_errno` | `high` | MSVC CRT _set_errno: set errno to EDOM (33) or ERANGE (34) for FP errors |
| `0x0048DCA0` | `0x0008D0A0` | `crt_statfp` | `high` | MSVC CRT _statfp: read and return x87 FPU status word |
| `0x0048DCB0` | `0x0008D0B0` | `crt_clrfp` | `medium` | MSVC6 CRT _clrfp called by crt_raise_fp_exc: read x87 status word and clear exceptions |
| `0x0048DCD0` | `0x0008D0D0` | `crt_ctrlfp` | `medium` | MSVC6 CRT _ctrlfp called by crt_fp_math_error_handler: read/update x87 control word |
| `0x0048DD00` | `0x0008D100` | `crt_set_statfp` | `medium` | MSVC6 CRT _set_statfp called by crt_handle_fp_exc: set x87 status bits (x87 elided) |
| `0x0048DD60` | `0x0008D160` | `crt_ld12mul` | `high` | MSVC CRT __ld12mul: multiply two 12-byte extended floats (_LDBL12) |
| `0x0048E020` | `0x0008D420` | `crt_multtenpow12` | `high` | MSVC CRT __multtenpow12: multiply _LDBL12 by 10^n using power tables |
| `0x0048E0B0` | `0x0008D4B0` | `crt_get_locale_info_w` | `high` | MSVC CRT __crtGetLocaleInfoW: GetLocaleInfoW wrapper with ANSI fallback |
| `0x0048E1E0` | `0x0008D5E0` | `crt_get_locale_info_a` | `high` | MSVC CRT __crtGetLocaleInfoA: GetLocaleInfoA wrapper with Unicode fallback |
| `0x0048E320` | `0x0008D720` | `crt_set_exp` | `high` | MSVC CRT _set_exp: set IEEE-754 double exponent field and return float |
| `0x0048E360` | `0x0008D760` | `crt_decomp_double` | `high` | MSVC CRT _decomp: split IEEE-754 double into normalized mantissa and exp |
| `0x0048E480` | `0x0008D880` | `crt_unlink` | `high` | MSVC CRT _unlink: delete file via DeleteFileA and map Win32 error |
| `0x0048E4B0` | `0x0008D8B0` | `crt_remove` | `high` | MSVC CRT remove: wrapper calling _unlink to delete a file |
| `0x0048E4C0` | `0x0008D8C0` | `crt_tell` | `high` | MSVC6 CRT _tell: wrapper calling crt_lseek(fd, 0, SEEK_CUR=1) to query file position |

## `ddraw` (12)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00402D20` | `0x00002120` | `ddraw_pack_rgb` | `high` | Pack 8-bit R,G,B components into DirectDraw 16-bit pixel format |
| `0x0041AFC0` | `0x0001A3C0` | `ddraw_save_screen_buffer` | `high` | Allocates 640x480x16bpp backup buffer at +0x874 and copies +0x764 |
| `0x00461820` | `0x00060C20` | `ddraw_display_ctor` | `high` | Constructs display manager with embedded surface arrays and dirty-rect list. |
| `0x00461A90` | `0x00060E90` | `ddraw_display_dtor` | `high` | Releases DirectDraw interfaces, restores display mode, destroys surface arrays. |
| `0x00461D60` | `0x00061160` | `ddraw_init_640x480` | `high` | Creates DirectDraw, sets 640x480x16 mode, creates primary and offscreen surfaces. |
| `0x00461F90` | `0x00061390` | `ddraw_noop_1f90` | `medium` | Empty no-op stub called in DirectDraw setup, game loop, and render paths |
| `0x00461FA0` | `0x000613A0` | `ddraw_wipe_transition` | `high` | Animated expanding center-out Blt wipe from offscreen surface to primary surface. |
| `0x004620B0` | `0x000614B0` | `ddraw_queue_dirty_rect` | `high` | Appends an (x, y, w, h) dirty rectangle node to display manager linked list. |
| `0x00462150` | `0x00061550` | `ddraw_flush_dirty_rects` | `high` | Blts queued dirty rects to primary surface, handles surface loss and GWS cursor. |
| `0x00462330` | `0x00061730` | `ddraw_fill_backbuf_rect` | `high` | Color-fills a rectangle on offscreen surface DAT_007c4620 via DDBLT_COLORFILL. |
| `0x004623B0` | `0x000617B0` | `ddraw_winmain` | `high` | WinMain entry: creates 640x480 Godzilla window, inits DirectDraw, runs match_game_main_loop (0x00449400). |
| `0x00462DE0` | `0x000621E0` | `ddraw_pump_messages` | `high` | Drains Win32 message queue via PeekMessage/DispatchMessage and returns GetTickCount. |

## `eng` (4)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00412790` | `0x00011B90` | `eng_lock_state` | `verified_seed` | Lock checksummed game state (1=score, 2=char): __fastcall void(int id) |
| `0x004128F0` | `0x00011CF0` | `eng_unlock_state` | `verified_seed` | Unlock checksummed game state: __fastcall void(int id) |
| `0x00412980` | `0x00011D80` | `eng_identity_stub_2980` | `low` | Trivial 3-byte identity stub returning ECX (this) for global init |
| `0x00413920` | `0x00012D20` | `eng_get_time` | `verified_seed` | Return GetTickCount()*10 (10 kHz deci-ms): __cdecl uint32(void) |

## `engine` (1)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00447380` | `0x00046780` | `engine_noop_7380` | `low` | Empty 1-byte no-op stub called across engine, render, net, and game loops |

## `file` (1)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00448E10` | `0x00048210` | `file_copy` | `high` | Copy file contents from param_2 to param_1 in 1KB chunks |

## `game` (1)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00447370` | `0x00046770` | `game_noop_7370` | `low` | Empty 3-byte no-op stub called from match and menu loops |

## `gws` (40)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x0043CBA0` | `0x0003BFA0` | `gws_button_dtor` | `high` | Sets button vtable 0x00492230 and calls base gws_widget_dtor |
| `0x0047E8B0` | `0x0007DCB0` | `gws_widget_ctor` | `high` | Base GWS widget constructor; sets vtable, bounds, surface, and registers in g_ui_widgets |
| `0x0047E910` | `0x0007DD10` | `gws_widget_dtor` | `high` | Base GWS widget destructor; unregisters from g_ui_widgets and frees tooltip string |
| `0x0047E940` | `0x0007DD40` | `gws_widget_noop_resize` | `high` | No-op GWS widget resize/layout callback called by gws_control_ctor and bounds setter |
| `0x0047E950` | `0x0007DD50` | `gws_widget_set_tooltip` | `high` | Allocates and copies tooltip text and sets tooltip color/style fields on a GWS widget |
| `0x0047E9E0` | `0x0007DDE0` | `gws_widget_set_tooltip_delay` | `high` | Sets widget tooltip hover delay in ms, clamped to [0, 10000] |
| `0x0047EA70` | `0x0007DE70` | `gws_alloc_widget_slot` | `high` | Allocates a slot in g_ui_widgets (max 50) and copies staging entry DAT_00a061f8 |
| `0x0047EAF0` | `0x0007DEF0` | `gws_find_widget_slot` | `high` | Finds widget pointer in g_ui_widgets and returns slot index or -1 |
| `0x0047EB30` | `0x0007DF30` | `gws_register_widget` | `high` | Populates staging widget entry and registers widget in g_ui_widgets |
| `0x0047EB90` | `0x0007DF90` | `gws_unregister_widget` | `high` | Unregisters widget from g_ui_widgets, clears focus/capture if active, and zeroes slot |
| `0x0047EC10` | `0x0007E010` | `gws_set_widget_bounds` | `high` | Updates widget position/size in g_ui_widgets and optionally moves it to front slot 0 |
| `0x0047ECF0` | `0x0007E0F0` | `gws_add_dirty_rect` | `high` | Allocates a 20-byte dirty-rect list node via SetRect and appends it to DAT_004b8908/0c |
| `0x0047ED60` | `0x0007E160` | `gws_stub_return_zero_ed60` | `low` | Tiny 5-byte GWS stub returning 0 with no direct callers |
| `0x0047ED70` | `0x0007E170` | `gws_set_active_widget` | `medium` | Sets global active GWS widget pointer DAT_004b891c (or 0 if null) and returns it |
| `0x0047ED90` | `0x0007E190` | `gws_clear_active_widget` | `medium` | Clears global active GWS widget pointer DAT_004b891c to 0 |
| `0x0047EDA0` | `0x0007E1A0` | `gws_init` | `high` | Initializes GWS UI system, clears g_ui_widgets, sets DirectDraw surface ptrs, and init state |
| `0x0047EE60` | `0x0007E260` | `gws_shutdown` | `high` | Shuts down GWS UI system, frees font bitmaps, destroys widgets, and releases DD surfaces |
| `0x0047EF40` | `0x0007E340` | `gws_dispatch_mouse_event` | `high` | Dispatches mouse/hover events to GWS widgets, manages focus, tooltip timer 0xc9, and vtable calls |
| `0x0047F3E0` | `0x0007E7E0` | `gws_show_tooltip` | `high` | Handles tooltip timer 0xc9 expiry: kills timer, gets cursor pos, and draws widget tooltip |
| `0x0047F4A0` | `0x0007E8A0` | `gws_control_ctor` | `high` | Derived GWS control/button ctor (vtable 0x004925d0) wrapping gws_widget_ctor |
| `0x0047F540` | `0x0007E940` | `gws_control_dtor` | `high` | Derived GWS control/button dtor (vtable 0x004925d0) unwinding to base widget dtor |
| `0x0047F7B0` | `0x0007EBB0` | `gws_menu_ctor` | `high` | GWS popup/menu widget constructor (vtable 0x00492608) with 20 item slots and surface reset |
| `0x0047F8A0` | `0x0007ECA0` | `gws_menu_dtor` | `high` | GWS popup/menu widget destructor (vtable 0x00492608); releases DAT_004b8af8 and unregisters |
| `0x0047F92E` | `0x0007ED2E` | `gws_menu_draw` | `high` | Draws GWS popup/menu widget to offscreen DD surface DAT_004b8af8 and highlights hovered item |
| `0x0047FF00` | `0x0007F300` | `gws_menu_add_item` | `high` | Appends a labeled item (up to 20) with user value and bounding RECT to a GWS menu widget |
| `0x0047FFC0` | `0x0007F3C0` | `gws_report_error` | `high` | Formats GWS error string into 256-byte stack buffer via crt_sprintf |
| `0x0047FFE0` | `0x0007F3E0` | `gws_init_hook_stub` | `medium` | 3-byte stub returning 0 called during gws_init |
| `0x0047FFF0` | `0x0007F3F0` | `gws_draw_glyph_16bpp` | `high` | Rasterizes a 1-bpp font glyph onto a 16-bpp surface with optional drop-shadow and underline |
| `0x004805C0` | `0x0007F9C0` | `gws_draw_text` | `high` | GWS draw text string onto DirectDraw surface via glyph blitter gws_draw_glyph_16bpp (0x0047FFF0) |
| `0x00480720` | `0x0007FB20` | `gws_snapshot_surface_region` | `medium` | Creates offscreen DirectDraw surface DAT_004b8af0 and copies PCX/screen region |
| `0x00480930` | `0x0007FD30` | `gws_tooltip_create` | `high` | Create double-height tooltip surface DAT_004b8af4 with optional shadow passes and text |
| `0x00480C70` | `0x00080070` | `gws_tooltip_restore_bg` | `high` | Restore saved tooltip background from bottom half of DAT_004b8af4 onto primary surface |
| `0x00480D70` | `0x00080170` | `gws_overlay_restore_bg` | `high` | Restores saved overlay background from panel 3 of DAT_004b8af8 to primary surface |
| `0x00480E50` | `0x00080250` | `gws_tooltip_draw` | `high` | Save primary background and blit tooltip DAT_004b8af4 clamped to 640x480 near cursor |
| `0x004810A0` | `0x000804A0` | `gws_overlay_draw` | `high` | Updates overlay bounds from DAT_004b8928, saves bg, and blits panel 0 with colorkey |
| `0x00481290` | `0x00080690` | `gws_tooltip_release` | `high` | Release GWS tooltip DirectDraw surface DAT_004b8af4 and clear pointer |
| `0x004812B0` | `0x000806B0` | `gws_fill_rect` | `verified_seed` | GWS DirectDraw surface FillRect |
| `0x004813C0` | `0x000807C0` | `gws_set_bounds_rect` | `high` | Sets GWS bounding RECT at DAT_004b8aa0 from (x, y, width, height) |
| `0x004813E0` | `0x000807E0` | `gws_load_fonts` | `high` | Parse font00..N descriptors from config and load font files into DAT_00a069a8 table |
| `0x00481620` | `0x00080A20` | `gws_load_font_file` | `high` | Allocate buffer and read entire GWS font file into memory using fopen/fseek/fread/fclose |

## `hud` (70)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00402BF0` | `0x00001FF0` | `hud_draw_nametag_glyph` | `high` | Rasterize 1bpp font glyph into rotated 16x48 nametag sprite buffer |
| `0x00402C90` | `0x00002090` | `hud_render_nametag_buf` | `high` | Clear 768-byte nametag buffer and render centered 6-char label |
| `0x00402D70` | `0x00002170` | `hud_make_nametag` | `verified_seed` | Allocate floating nametag sprite: __fastcall int16(const char *name, int color_idx) |
| `0x00402DF0` | `0x000021F0` | `hud_free_nametag` | `verified_seed` | Free floating nametag slot (0..63): __fastcall void(int slot) |
| `0x00402E20` | `0x00002220` | `hud_update_nametag` | `high` | Redraw an existing floating nametag slot buffer with new text |
| `0x00412C40` | `0x00012040` | `hud_load_play_pcxs` | `high` | Loads in-game play HUD PCX assets for current char role |
| `0x00412E90` | `0x00012290` | `hud_unload_play_pcxs` | `high` | Unloads the 11 in-game play HUD PCX assets |
| `0x004167B0` | `0x00015BB0` | `hud_hands_ctor` | `high` | Constructs first-person hands overlay manager and 70 sprite slots |
| `0x00416830` | `0x00015C30` | `hud_hands_dtor` | `high` | Destroys hands overlay manager, freeing mask buffers and 70 sprites |
| `0x004168F0` | `0x00015CF0` | `hud_hands_raise` | `high` | Starts raise-in animation for hands overlay state param_2 |
| `0x00416960` | `0x00015D60` | `hud_hands_lower` | `high` | Starts 400-tick lower-out animation for active hands overlay |
| `0x00416980` | `0x00015D80` | `hud_hands_switch` | `high` | Switches hands overlay to param_2 immediately or after lowering |
| `0x004169C0` | `0x00015DC0` | `hud_hands_trigger_action` | `high` | Starts attack/action frame sequence param_2 on hands overlay |
| `0x004169F0` | `0x00015DF0` | `hud_hands_tick` | `high` | Advances hands overlay action, raise, and lower timers by dt |
| `0x00416BA0` | `0x00015FA0` | `hud_hands_load` | `high` | Loads overlays/hands0..3.pcx and builds column skip/run masks |
| `0x00416E30` | `0x00016230` | `hud_hands_clear_buf` | `high` | Zeroes 160-dword scratch buffer at hands +0x4adc |
| `0x0041AD20` | `0x0001A120` | `hud_load_layout_config` | `high` | Sets 640x480 screen size and loads HUD element coordinates from config |
| `0x0041BA90` | `0x0001AE90` | `hud_draw_progress_bar` | `high` | Draws a filled progress bar with clamped value, background fill, and 1px outline |
| `0x0041BB20` | `0x0001AF20` | `hud_draw_sprite_bar` | `high` | Draws a sprite-based progress bar with clamped value and bg/rtl remaining fill |
| `0x0041BF60` | `0x0001B360` | `hud_clear_msg_slots` | `high` | Clears 3 HUD message/status slots at +0x4e0..+0x5ac in screen context |
| `0x004256F0` | `0x00024AF0` | `hud_submit_chat_input` | `high` | Parse and dispatch submitted HUD chat line (/whisper, *cmd, team, all) |
| `0x00425FB0` | `0x000253B0` | `hud_add_message` | `verified_seed` | Append HUD chat/status message: __fastcall void(int chan, const char *msg, int color, int flag) |
| `0x00426540` | `0x00025940` | `hud_clear_messages` | `high` | Clear all 100 entries in HUD message ring buffer and reset head/tail |
| `0x0042A810` | `0x00029C10` | `hud_save_chat_log` | `high` | Writes 100-entry circular chat buffer to chat.log |
| `0x0042A8B0` | `0x00029CB0` | `hud_enable_chat_log` | `high` | Enables chat logging, opens chat.log, and flushes existing chat history |
| `0x0042A990` | `0x00029D90` | `hud_disable_chat_log` | `high` | Disables chat logging and closes chat.log file handle |
| `0x0043C530` | `0x0003B930` | `hud_reset_panel_widgets` | `high` | Zeroes 10-slot HUD panel widget table DAT_006f72e0 and DAT_006f71c8 dialog ptr |
| `0x0043C550` | `0x0003B950` | `hud_create_panel_button` | `high` | Allocates 0xac-byte widget at DAT_006f72e0[idx] and sets optional GWS tooltip |
| `0x0043C630` | `0x0003BA30` | `hud_free_panel_button` | `high` | Destroys and frees HUD panel widget at DAT_006f72e0[idx] |
| `0x0043C660` | `0x0003BA60` | `hud_poll_panel_buttons` | `high` | Polls HUD panel button triggers (DAT_006f72e4/e8/ec) and dispatches action |
| `0x0043C700` | `0x0003BB00` | `hud_handle_panel_action` | `high` | Dispatches HUD panel action (mode 9 reporter cam, 10 hotspots, else side panels) |
| `0x0043C7A0` | `0x0003BBA0` | `hud_set_mode_and_notify` | `medium` | Stores mode in DAT_0049ce74, posts two 0xde HUD messages, and calls noop stub 7370 |
| `0x0043C820` | `0x0003BC20` | `hud_init_panel_buttons` | `high` | Creates 3 HUD panel buttons (actions 4, 9, 10) when g_local_char->role != 3 |
| `0x0043C8A0` | `0x0003BCA0` | `hud_free_all_panel_buttons` | `high` | Loops slots 0..9 calling hud_free_panel_button from match_play_game |
| `0x0043C8E0` | `0x0003BCE0` | `hud_open_arena_setup_dialog` | `high` | Opens centered GWS dialog (DAT_006f71c8) with 2 buttons and calls match_enter_arena_setup(1) |
| `0x0043CA40` | `0x0003BE40` | `hud_qmatch_poll` | `high` | Polls quick-match/quit dialog state DAT_006f7418, frees GWS menu, returns 1 on confirm |
| `0x0043CA90` | `0x0003BE90` | `hud_qmatch_reset` | `high` | Resets quick-match/quit dialog state flags and handle when DAT_006f741c is active |
| `0x0043CAB0` | `0x0003BEB0` | `hud_qmatch_load_assets` | `high` | Loads screens/play/qmatch0.pcx and qmatch1.pcx and clears dialog state flags |
| `0x0043CB10` | `0x0003BF10` | `hud_qmatch_cleanup` | `high` | Frees quick-match overlay PCX slots via sprite_pcx_free and GWS handle DAT_006f71c8 |
| `0x0043CB50` | `0x0003BF50` | `hud_init_rect_slot` | `medium` | Writes 4-dword rect bounds and clears state dword at 0x006F7178 table slot |
| `0x0043CB90` | `0x0003BF90` | `hud_clear_rect_slot_state` | `medium` | Clears state dword at offset +0x10 in 0x006F7178 HUD rect table slot |
| `0x0043CBB0` | `0x0003BFB0` | `hud_draw_radar_minimap` | `high` | Draws zoomed local radar minimap at (0x1B9,0x15A) with actor dots and facing arrow |
| `0x0043D2A0` | `0x0003C6A0` | `hud_draw_full_minimap` | `high` | Draws full-arena minimap overlay with solid wall tiles and colored actor markers |
| `0x0043D430` | `0x0003C830` | `hud_draw_debug_overlay` | `high` | Draws debug stats overlay and corner counter via hud_draw_debug_stats and hud_draw_corner_counter |
| `0x0043D450` | `0x0003C850` | `hud_draw_debug_stats` | `high` | Formats and renders player pos/vel, FPS, camera, or profiler timing debug lines |
| `0x0043D850` | `0x0003CC50` | `hud_draw_match_timer` | `high` | Draws match countdown timer readout when DAT_00634C64 updates or forced |
| `0x0043D9C0` | `0x0003CDC0` | `hud_draw_status_and_weapons` | `high` | Draws bottom-left HP bar, score/kills/deaths, and role weapon/spell HUD |
| `0x0043E330` | `0x0003D730` | `hud_draw_corner_counter` | `medium` | Clears (0x26E,0x14A) box and renders DAT_007158C8 numeric counter |
| `0x0043E3C0` | `0x0003D7C0` | `hud_invalidate_panel` | `high` | Sets HUD side-panel dirty flag at +0x5AC to trigger redraw |
| `0x0043E3D0` | `0x0003D7D0` | `hud_update_side_panels` | `high` | Updates HUD roster/controls panel, radar/spell tabs, and multiplayer timer |
| `0x0043E600` | `0x0003DA00` | `hud_draw_player_roster` | `high` | Draws live player roster list on right HUD panel with scores and role icons |
| `0x0043EBE0` | `0x0003DFE0` | `hud_draw_controls_help` | `high` | Draws keybinding reference list on right HUD panel from keyboard bindings table |
| `0x0043EE50` | `0x0003E250` | `hud_draw_radar_box` | `high` | Clears bottom-right radar box, draws local radar minimap, and blits dirty rect |
| `0x0043EEB0` | `0x0003E2B0` | `hud_draw_weapon_slots` | `high` | Draws 7-slot weapon/spell list with ammo counts and icons in bottom-right box |
| `0x00440100` | `0x0003F500` | `hud_draw_player_title` | `high` | Draws local player name and role banner above bottom-left status box |
| `0x004401A0` | `0x0003F5A0` | `hud_draw_aim_pitch` | `high` | Draws weapon aiming pitch indicator (Level/Up/Down Aiming) when pitch changes |
| `0x00440460` | `0x0003F860` | `hud_draw_gameplay_hud` | `high` | Redraws gameplay HUD panels (status/weapons, side roster/radar, corner counter) |
| `0x004404A0` | `0x0003F8A0` | `hud_clear_chat_input` | `high` | Clears bottom chat input line region and marks dirty rect |
| `0x00440510` | `0x0003F910` | `hud_draw_chat_input` | `high` | Draws or clears in-game chat input box with scrolling text and '_' cursor |
| `0x004407C0` | `0x0003FBC0` | `hud_draw_chat_log` | `high` | Draws scrollable in-game chat message log from 100-entry ring buffer |
| `0x00440C00` | `0x00040000` | `hud_draw_match_objectives` | `high` | Draws respawn countdown, mode objectives, Baby Godzilla rank, and viewer count |
| `0x00441370` | `0x00040770` | `hud_set_banner_message` | `high` | Sets or clears HUD banner message (+0x4A4), length (+0x49C), and param (+0x4A0) |
| `0x004413D0` | `0x000407D0` | `hud_draw_banner_message` | `high` | Draws active HUD banner message at +0x4A4 when length at +0x49C is nonzero |
| `0x00441420` | `0x00040820` | `hud_push_toast_message` | `high` | Pushes message into 3-slot timed HUD notification queue (+0x4F8) with 50s TTL |
| `0x00441510` | `0x00040910` | `hud_draw_toast_messages` | `high` | Ticks TTL and renders up to 3 active HUD notification messages at +0x4F8 |
| `0x004415C0` | `0x000409C0` | `hud_set_minimap_dot_color` | `high` | Packs palette color via ddraw_pack_rgb (0xFF or 0) for radar minimap marker |
| `0x00441610` | `0x00040A10` | `hud_get_team_text_color` | `high` | Maps team index (0, 1, 2) to HUD text color code (0, 5, 2) |
| `0x00444300` | `0x00043700` | `hud_update_status_banner` | `high` | Formats and updates HUD status banner (base, filming, camera, mode, ladder) |
| `0x0044FDF0` | `0x0004F1F0` | `hud_load_chat_background` | `high` | Loads class-specific chat background PCX (*chatbackfile) from main.dat |
| `0x0044FF40` | `0x0004F340` | `hud_load_play_background` | `verified_seed` | Load class-specific HUD background (*gamebackfile): __cdecl void(void) |

## `imports_and_entry` (4)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00471250` | `0x00070650` | `DirectDrawCreate` | `ghidra_builtin` |  |
| `0x00484380` | `0x00083780` | `entry` | `ghidra_builtin` |  |
| `0x004889F0` | `0x00087DF0` | `GetCurrentProcessId` | `ghidra_builtin` |  |
| `0x0048E470` | `0x0008D870` | `RtlUnwind` | `ghidra_builtin` |  |

## `initar` (1)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x0047128C` | `0x0007068C` | `initar_ordinal_8` | `ghidra_builtin` |  |

## `map` (60)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00443830` | `0x00042C30` | `map_get_floor_z` | `verified_seed` | Query floor Z height at (x,y,cur_z,flag): __fastcall int(int x, int y, int cur_z, int flag) |
| `0x00443910` | `0x00042D10` | `map_get_eye_z` | `high` | Queries floor Z at (x,y,cur_z) plus g_player_ctx->eye_height |
| `0x00443A10` | `0x00042E10` | `map_get_ceil_z` | `verified_seed` | Query ceiling Z height at (x,y): __fastcall int(int x, int y) |
| `0x00447040` | `0x00046440` | `map_adjust_pool_bias` | `high` | Adjusts pool bias [0..100] at DAT_0096e7d8[idx*11]; returns 0 if hit limit |
| `0x00447090` | `0x00046490` | `map_adjust_zone_val` | `high` | Clamps DAT_0094e650[idx*10] + delta to 0..100 and calls actor_update_linked_state |
| `0x00447510` | `0x00046910` | `map_thin_los` | `verified_seed` | THIN wall/door line-of-sight test: __fastcall int(int px, int py, int pz_eye, int tx, int ty, int tz_m... |
| `0x0044D1A0` | `0x0004C5A0` | `map_load_grid_level` | `high` | Loads level grid, world/objects/misc/trigger data, and textures |
| `0x0044D5E0` | `0x0004C9E0` | `map_unload_level_data` | `high` | Clears actors, thin walls, triggers, sprites, and level effect tables |
| `0x00459240` | `0x00058640` | `map_init_triggers` | `high` | Initialize all triggers in g_trigger_table (elevators, doors, thin wall states) |
| `0x00459460` | `0x00058860` | `map_tick_triggers` | `high` | Per-frame tick for g_trigger_table reset timers, elevators, and doors |
| `0x00459830` | `0x00058C30` | `map_set_elevator_z` | `high` | Update floor/ceiling Z heights across elevator trigger tile rect and sync entities |
| `0x00459950` | `0x00058D50` | `map_sync_tile_entities_z` | `high` | Adjust local player eye_z and actor Z coords when standing on moving elevator tile |
| `0x00459A40` | `0x00058E40` | `map_toggle_trigger` | `verified_seed` | Toggle door/map trigger state: __fastcall int(int trig_id, int new_state, int flag) |
| `0x00459B80` | `0x00058F80` | `map_chain_trigger` | `high` | Propagate trigger state along linked chain in g_trigger_table while avoiding cycles |
| `0x00459C20` | `0x00059020` | `map_null_trigger_on` | `high` | Null Trigger On vtable handler: sets active state and plays optional trigger sound |
| `0x00459CB0` | `0x000590B0` | `map_null_trigger_off` | `high` | Null Trigger Off vtable handler: clears active state and plays optional trigger sound |
| `0x00459D20` | `0x00059120` | `map_elevator_trigger_on` | `high` | Elevator Trigger On vtable handler: starts upward/forward motion with sound |
| `0x00459E00` | `0x00059200` | `map_elevator_trigger_off` | `high` | Elevator Trigger Off vtable handler: reverses elevator speed/delta with sound |
| `0x00459EE0` | `0x000592E0` | `map_door_trigger_on` | `high` | Door/thin trigger On handler: sets rotating or sliding delta and plays spatial SFX |
| `0x00459FC0` | `0x000593C0` | `map_door_trigger_off` | `high` | Door/thin trigger Off handler: reverses rotating or sliding delta and plays spatial SFX |
| `0x0045A5D0` | `0x000599D0` | `map_clone_trigger_on` | `high` | Create Clone Trigger On vtable handler: activates trigger and spawns clone slot (0..6) |
| `0x0045A6A0` | `0x00059AA0` | `map_clone_trigger_off` | `high` | Create Clone Trigger Off vtable handler: clears trigger state with optional sound |
| `0x0045A710` | `0x00059B10` | `map_delete_trigger_on` | `high` | Delete Object Trigger On handler: removes matching mtype actors within tile radius |
| `0x0045A810` | `0x00059C10` | `map_delete_trigger_off` | `high` | Delete Object Trigger Off vtable handler: clears trigger state with optional sound |
| `0x0045A880` | `0x00059C80` | `map_score_trigger_on` | `high` | Score Trigger On handler: registers trigger ID and text into 20-slot score table |
| `0x0045A980` | `0x00059D80` | `map_score_trigger_off` | `high` | Score Trigger Off vtable handler: clears trigger state with optional sound |
| `0x0045A9F0` | `0x00059DF0` | `map_enable_trigger_on` | `high` | Enable Trigger On handler: sets enabled flag (offset 0x14) on target g_trigger_table entry |
| `0x0045AA80` | `0x00059E80` | `map_enable_trigger_off` | `high` | Enable Trigger Off vtable handler: clears trigger state with optional sound |
| `0x0045AAF0` | `0x00059EF0` | `map_endgame_trigger_on` | `high` | EndGame Trigger On handler: sets g_end_match_flag = 1 and plays optional sound |
| `0x0045AB70` | `0x00059F70` | `map_endgame_trigger_off` | `high` | EndGame Trigger Off vtable handler: clears trigger state with optional sound |
| `0x0045ABE0` | `0x00059FE0` | `map_point_in_trigger_box` | `high` | Check if world point (x, y) lies inside any type-1 trigger tile bounding box |
| `0x00463460` | `0x00062860` | `map_load_tiles` | `high` | Load 100 8x8 tile definitions from map file at offset 49000 |
| `0x00463530` | `0x00062930` | `map_load_slopedefs` | `high` | Load slope definitions from map file at offset 0x1397A |
| `0x00463680` | `0x00062A80` | `map_load_olist` | `high` | Load object list (Olist) templates from file into 0x00970308 |
| `0x004637E0` | `0x00062BE0` | `map_place_olist_objects` | `high` | Read map object placements and spawn/register up to 1000 actors |
| `0x00464140` | `0x00063540` | `map_load_level` | `high` | Master map loader: grid layers, objects, thins, shrines, transports |
| `0x00468870` | `0x00067C70` | `map_load_textures` | `high` | Load 250 wall/floor texture records and PCX frames from map file |
| `0x00469300` | `0x00068700` | `map_unpack_grid_u16` | `high` | Unpack 128x128 16-bit layer param_3 from interleaved map GridBuffer |
| `0x00469380` | `0x00068780` | `map_unpack_grid_u8` | `high` | Unpack 128x128 8-bit layer param_3 from interleaved map GridBuffer |
| `0x00469400` | `0x00068800` | `map_load_grid_buffer` | `high` | Load raw interleaved map GridBuffer and detect 16/19-layer format |
| `0x00469560` | `0x00068960` | `map_build_subtile_grid` | `high` | Expand 128x128 height grid 0x940D48 to smoothed 512x512 subgrid 0x8C0D48 |
| `0x00469CD0` | `0x000690D0` | `map_load_patterns` | `high` | Load tile/effect patterns from INI into 0x009F5E68 |
| `0x0046AAC0` | `0x00069EC0` | `map_load_droppoints` | `high` | Load map spawn/drop points from INI into droppoint arrays |
| `0x0046B070` | `0x0006A470` | `map_load_mongens` | `high` | Load monster generator (mongen) spawner entries from INI |
| `0x0046B2C0` | `0x0006A6C0` | `map_load_effects` | `high` | Load map effect spawner entries from INI into 0x0096ECF8 |
| `0x0046B540` | `0x0006A940` | `map_init_earthbloods` | `high` | Load earthblood pools from INI and locate centers via g_tile_flags |
| `0x0046B710` | `0x0006AB10` | `map_init_shrines` | `high` | Load shrines from INI and bind g_tile_flags regions and actors |
| `0x0046BA00` | `0x0006AE00` | `map_init_transports` | `high` | Load map teleporter/transport entries from INI into 0x0094E968 |
| `0x0046BB90` | `0x0006AF90` | `map_init_sound_regions` | `high` | Load ambient sound region rectangles and sample IDs into 0x00952360 |
| `0x0046BD50` | `0x0006B150` | `map_init_damage_regions` | `high` | Initializes map damage regions from config (bounds, min/max damage, sound, effect) |
| `0x0046BF90` | `0x0006B390` | `map_init_homebases` | `high` | Initializes homebase rectangles in g_tile_flags from map config |
| `0x0046C180` | `0x0006B580` | `map_init_safezones` | `high` | Initializes safezone trigger entries from map config |
| `0x0046C250` | `0x0006B650` | `map_decode_tile_markers` | `high` | Decode 128x128 raw marker grid into g_solid_grid and g_tile_flags |
| `0x0046C350` | `0x0006B750` | `map_build_cell_adjacency_flags` | `high` | Build 128x128 tile collision and wall/height adjacency bitflags |
| `0x0046C850` | `0x0006BC50` | `map_build_block_edge_flags` | `high` | Compute 4-directional 8x8 block boundary flags from tile grid |
| `0x0046CA50` | `0x0006BE50` | `map_build_tile_diff_masks` | `high` | Build 4-directional 128x128 edge masks where adjacent tile shorts differ |
| `0x0046CB60` | `0x0006BF60` | `map_fill_default_tile_layer` | `medium` | Fill zero entries in 128x128 grid 0x948d48 from fallback grid 0x7ed818 |
| `0x0046CBA0` | `0x0006BFA0` | `map_parse_special_tile_markers` | `high` | Map ASCII '!'..'(' markers in 128x128 grids to layer IDs 1..8 and clear src |
| `0x0046CDC0` | `0x0006C1C0` | `map_clear_grid_cdc0` | `medium` | Clears 16KB map grid buffer at g_actors[0x3ff].active when DAT_007ccef8 == 0x10 |
| `0x0046D400` | `0x0006C800` | `map_load_triggers` | `high` | Loads map trigger objects and vtables by type into trigger table |

## `match` (5)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x0042C470` | `0x0002B870` | `match_enter_arena_setup` | `verified_seed` | Match start cursor/arena setup: __fastcall void(void *this, int unused, int arg) |
| `0x00449400` | `0x00048800` | `match_game_main_loop` | `high` | Top-level game init, screen/match state loop, and shutdown cleanup |
| `0x0044A7D0` | `0x00049BD0` | `match_play_game` | `high` | Main match/gameplay loop (PlayGame): loads arena, runs play, cleans up |
| `0x0044CCF0` | `0x0004C0F0` | `match_handle_timer_event` | `high` | Dispatches Win32 WM_TIMER IDs (10..0xf, 0xc9) for net, UI, and timeouts |
| `0x0044ED10` | `0x0004E110` | `match_apply_win_bonus` | `verified_seed` | Apply match-end winner bonus XP: __fastcall void(void *ctx) |

## `math` (17)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x004015D0` | `0x000009D0` | `math_angle_to` | `verified_seed` | Compute 0..4095 heading angle: forward=(-sin, +cos) |
| `0x00413A70` | `0x00012E70` | `math_fix16_mul` | `high` | 16.16 fixed-point signed multiplication |
| `0x00413A86` | `0x00012E86` | `math_fix16_mul3_globals` | `high` | 3-operand 16.16 fixed-point multiply of DAT_004d5774/78/7c |
| `0x00413AAC` | `0x00012EAC` | `math_helper_3aac` | `low` | Register-only 3-arg fixed-point kernel called by math_fix16_op3 |
| `0x00413ACE` | `0x00012ECE` | `math_helper_3ace` | `low` | Register-only 2-arg fixed-point kernel called by math_fix16_op2 |
| `0x00413B00` | `0x00012F00` | `math_fix16_op2` | `medium` | Stores 2 args to DAT_004d5774/78 and invokes math_helper_3ace |
| `0x00413B20` | `0x00012F20` | `math_fix16_op3` | `medium` | Stores 3 args to DAT_004d5774/78/7c and invokes math_helper_3aac |
| `0x00456E80` | `0x00056280` | `math_sin_angle` | `verified_seed` | Lookup sin_table[angle & 0xFFF] |
| `0x00456ED0` | `0x000562D0` | `math_cos_angle` | `verified_seed` | Lookup cos_table[angle & 0xFFF] |
| `0x004712A0` | `0x000706A0` | `math_euler_to_mat3` | `high` | Converts 3 Euler angles in radians to a 3x3 float rotation matrix |
| `0x00471350` | `0x00070750` | `math_mat3_mul` | `high` | Multiplies two 3x3 float matrices (C = A * B) |
| `0x004713E0` | `0x000707E0` | `math_mat3_invert` | `high` | Computes inverse of a 3x3 float matrix via cofactors and determinant |
| `0x00471500` | `0x00070900` | `math_mat3_mul_vec3` | `high` | Transforms 3D float vector by 3x3 float matrix |
| `0x00471560` | `0x00070960` | `math_vec3_add` | `high` | Adds two 3D float vectors |
| `0x00471590` | `0x00070990` | `math_vec3_sub` | `high` | Subtracts two 3D float vectors (out = a - b) |
| `0x004715C0` | `0x000709C0` | `math_vec3_scale` | `high` | Scales a 3D float vector by a float scalar |
| `0x004715F0` | `0x000709F0` | `math_vec3_normalize` | `high` | Normalizes a 3D float vector to unit length |

## `menu` (143)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x004045C0` | `0x000039C0` | `menu_charman_screen_loop` | `high` | Main event loop for Character Manager screen (loads char slot, polls UI, cleans up). |
| `0x00404CD0` | `0x000040D0` | `menu_charman_handle_input` | `high` | Handles keyboard/nav input on Character Manager sub-pages (role, appearance). |
| `0x00404F50` | `0x00004350` | `menu_charman_create_hotspot` | `high` | Allocates 0x54-byte GWS button widget (gws_control_ctor (0x0047F4A0)) for charman slot 0..19. |
| `0x00406300` | `0x00005700` | `menu_charman_poll_button` | `high` | Finds and clears clicked charman button matching action ID param_1. |
| `0x00406340` | `0x00005740` | `menu_charman_destroy_button` | `high` | Destroys GWS widget and clears 0x50-byte charman button slot param_1. |
| `0x00406390` | `0x00005790` | `menu_charman_add_button` | `high` | Populates charman button slot struct (rect, action ID, label) and creates widget. |
| `0x00406420` | `0x00005820` | `menu_charman_render` | `high` | Draws Character Manager buttons, error prompts, portrait, and character stats. |
| `0x00407F30` | `0x00007330` | `menu_charman_input_name` | `high` | Modal name text input loop on charman screen; validates length/chars and stores name. |
| `0x00408250` | `0x00007650` | `menu_charman_init_random_bars` | `high` | Populate 10 random stat bar pairs (40..100) in DAT_004d3808/DAT_004d35b8 |
| `0x00408730` | `0x00007B30` | `menu_charman_set_page` | `high` | Switches charman sub-page (2=name, 3=role, 5=create, 0=main) and loads PCX/buttons. |
| `0x00408C80` | `0x00008080` | `menu_charman_apply_role` | `high` | Apply role skills, reload PCX sprites, reset charman page, and redraw screen |
| `0x00408D00` | `0x00008100` | `menu_charman_open_delete_dlg` | `high` | Creates GWS delete confirmation dialog (DAT_004d35e0) with buttons 0x65/0x66. |
| `0x00408E60` | `0x00008260` | `menu_charman_poll_delete_dlg` | `high` | Polls DAT_004d4108 delete dialog result (1/2) and frees GWS dialog when closed. |
| `0x00408EC0` | `0x000082C0` | `menu_charman_load_delete_gfx` | `high` | Loads screens/charman/delete0.pcx and delete1.pcx and clears dialog state. |
| `0x00408F20` | `0x00008320` | `menu_charman_free_delete_dlg` | `high` | Frees delete dialog sprites and destroys GWS dialog DAT_004d35e0 if active. |
| `0x00408F60` | `0x00008360` | `menu_charman_check_net_name` | `high` | Polls multiplayer name check and shows Duplicate/Illegal/Timeout error message. |
| `0x00409020` | `0x00008420` | `menu_lobby_handle_input` | `high` | Lobby screen input handler (arena/roster/mode selection and level/capacity checks). |
| `0x0040B480` | `0x0000A880` | `menu_find_joinable_chat_table` | `high` | Find Nth active chat table index if local player can enter, else -1 |
| `0x0040B4D0` | `0x0000A8D0` | `menu_next_accessible_arena` | `high` | Find next active and accessible arena index after param_1 |
| `0x0040B510` | `0x0000A910` | `menu_prev_accessible_arena` | `high` | Find previous active and accessible arena index before param_1 |
| `0x0040B550` | `0x0000A950` | `menu_next_accessible_table` | `high` | Find next active and joinable chat table index after param_1 |
| `0x0040B590` | `0x0000A990` | `menu_prev_accessible_table` | `high` | Find previous active and joinable chat table index before param_1 |
| `0x0040B5D0` | `0x0000A9D0` | `menu_set_maproom_panel` | `high` | Switch MapRoom panel state, rebuild click regions, and redraw |
| `0x0040C1A0` | `0x0000B5A0` | `menu_is_chat_table_active` | `high` | Return 1 if private chat table slot param_1 is valid and active |
| `0x0040C240` | `0x0000B640` | `menu_count_local_chat_tables` | `high` | Count active chat tables moderated by local character |
| `0x0040C290` | `0x0000B690` | `menu_can_player_join_table` | `high` | Check if player_id meets chat table access rules (public/invite/role/team) |
| `0x0040C450` | `0x0000B850` | `menu_enter_chat_table` | `high` | Sit at private chat table param_2 or return to Maproom if 0 |
| `0x0040C500` | `0x0000B900` | `menu_clear_player_table_invites` | `high` | Clear player_id bit across all private chat table invite masks (1..19) |
| `0x0040C730` | `0x0000BB30` | `menu_can_local_enter_table` | `high` | Check if local player can enter chat table param_1 |
| `0x0040C7B0` | `0x0000BBB0` | `menu_can_local_close_table` | `high` | Return 1 if local player can close selected chat table DAT_004d4190 |
| `0x0040C810` | `0x0000BC10` | `menu_can_local_create_table` | `high` | Check if local player can create a new private chat table |
| `0x0040C840` | `0x0000BC40` | `menu_can_local_create_team` | `high` | Check if local player can create a new team (teamless and rank > 1) |
| `0x0040C860` | `0x0000BC60` | `menu_has_selected_team` | `high` | Return true if a team short name is selected in DAT_004d4180 |
| `0x0040C870` | `0x0000BC70` | `menu_find_team_slot_by_row` | `high` | Map visible team list row param_1 (with scroll offset) to 1-based team slot |
| `0x0040C8A0` | `0x0000BCA0` | `menu_is_local_team_leader` | `high` | Return 1 if local player matches selected guild tag with rank >= 2 |
| `0x0040C900` | `0x0000BD00` | `menu_is_local_in_selected_team` | `high` | Return 1 if local player belongs to selected team (rank > 0) |
| `0x0040C960` | `0x0000BD60` | `menu_can_local_join_team` | `high` | Return true if local player has no guild and matches team role/tag |
| `0x0040C9F0` | `0x0000BDF0` | `menu_is_local_in_other_team` | `high` | Return true if local player has a guild tag different from g_guild_tag_str |
| `0x0040CA50` | `0x0000BE50` | `menu_draw_maproom_ui` | `high` | Render MapRoom UI: player list, active right-hand panel, and tab bar |
| `0x0040CCC0` | `0x0000C0C0` | `menu_draw_maproom_tabs` | `high` | Render the 4 MapRoom navigation tabs with active and hover states |
| `0x0040CEA0` | `0x0000C2A0` | `menu_draw_player_list` | `high` | Render MapRoom left-hand player roster panel with pagination |
| `0x0040D5E0` | `0x0000C9E0` | `menu_draw_match_listing` | `high` | Render MapRoom Match Listing panel and action buttons |
| `0x0040DD60` | `0x0000D160` | `menu_draw_maproom_help` | `high` | Render MapRoom Help panel text and bottom buttons |
| `0x0040E270` | `0x0000D670` | `menu_draw_chat_tables` | `high` | Render MapRoom Private Chat Tables listing and action buttons |
| `0x0040E850` | `0x0000DC50` | `menu_draw_match_details` | `high` | Render MapRoom Match Description panel and Enter/Greenroom buttons |
| `0x0040F440` | `0x0000E840` | `menu_draw_team_listing` | `high` | Render MapRoom Team Listing panel and action buttons |
| `0x0040F910` | `0x0000ED10` | `menu_draw_team_details` | `high` | Render MapRoom Team Details panel, members, and team action buttons |
| `0x0040FF30` | `0x0000F330` | `menu_draw_greenroom` | `high` | Render MapRoom Greenroom header and action buttons |
| `0x004100E0` | `0x0000F4E0` | `menu_draw_chat_table_info` | `high` | Render MapRoom Private Chat Table detail panel and player list |
| `0x004104B0` | `0x0000F8B0` | `menu_draw_new_match_all` | `high` | Render combined New Match setup panel (arena, type, settings) |
| `0x00410CA0` | `0x000100A0` | `menu_draw_new_match_arena` | `high` | Render New Match wizard step 1: Select Arena |
| `0x00410EE0` | `0x000102E0` | `menu_draw_new_match_type` | `high` | Render New Match wizard step 2: Select Match Type |
| `0x004112D0` | `0x000106D0` | `menu_draw_new_match_settings` | `high` | Render New Match wizard step 3: Side, growth, and goal settings |
| `0x00411A30` | `0x00010E30` | `menu_draw_new_team_name` | `high` | Render Creating New Team panel with full-name text input |
| `0x00411BC0` | `0x00010FC0` | `menu_draw_create_team_abbrev` | `high` | Draws team creation abbreviation input dialog and buttons |
| `0x00411D50` | `0x00011150` | `menu_draw_create_team_status` | `high` | Draws team/guild creation validation status and nav buttons |
| `0x004120C0` | `0x000114C0` | `menu_draw_new_table_dialog` | `high` | Draws Start New Table menu dialog with visibility options |
| `0x00412740` | `0x00011B40` | `menu_has_new_match_fields` | `medium` | Return 1 if new-match fields DAT_004d4148 and DAT_004d4140 are non-empty |
| `0x00412A10` | `0x00011E10` | `menu_load_chat_pcxs` | `high` | Loads chat/lobby screen PCX assets and role tabs |
| `0x00412B40` | `0x00011F40` | `menu_load_loadbar_pcxs` | `high` | Loads loading progress bar PCX assets |
| `0x00412BC0` | `0x00011FC0` | `menu_unload_chat_pcxs` | `high` | Unloads the 5 chat/lobby screen PCX assets |
| `0x00412C10` | `0x00012010` | `menu_unload_loadbar_pcxs` | `high` | Unloads the 3 loading progress bar PCX assets |
| `0x004182A0` | `0x000176A0` | `menu_controls_screen` | `high` | Runs keybinding configuration menu for player controls |
| `0x00418990` | `0x00017D90` | `menu_controls_create_widget` | `high` | Allocates and initializes GWS widget slot 0..39 for controls menu |
| `0x0041A700` | `0x00019B00` | `menu_controls_poll_button` | `high` | Polls 5-slot button table at DAT_00630ec0 and clears hit flag |
| `0x0041A740` | `0x00019B40` | `menu_free_keybind_slot` | `high` | Frees key-config slot in g_keycfg_slots via gws_control_dtor and crt_free |
| `0x0041A770` | `0x00019B70` | `menu_free_keybind_button` | `high` | Frees key-config button at DAT_006310d0[idx] via gws_control_dtor and crt_free |
| `0x0041A7A0` | `0x00019BA0` | `menu_init_keybind_entry` | `high` | Initializes 0x50-byte keybind entry in DAT_00630220 and creates widget |
| `0x0041A840` | `0x00019C40` | `menu_draw_key_config_screen` | `high` | Draws CONFIGURE KEYBOARD screen, 40 keybind rows, and 5 action buttons |
| `0x0041ABC0` | `0x00019FC0` | `menu_assign_key_binding` | `high` | Assigns key code to keybind slot, clearing any duplicate binding first |
| `0x0041C000` | `0x0001B400` | `menu_list_init` | `high` | Initializes menu list widget, loads saved itemXX choices, computes item dimensions |
| `0x0041C200` | `0x0001B600` | `menu_list_destroy` | `high` | Saves menu list itemXX choices to config and frees config path strings |
| `0x0041C280` | `0x0001B680` | `menu_list_draw` | `high` | Draws menu list box, items, selection highlight, and optional 128x128 preview bitmap |
| `0x0041C670` | `0x0001BA70` | `menu_list_invalidate` | `high` | Invalidates menu list bounding rect (or full screen in layout-edit mode) |
| `0x0041C6D0` | `0x0001BAD0` | `menu_list_commit_values` | `high` | Writes each menu list item's currently selected value into its output pointer |
| `0x0041C710` | `0x0001BB10` | `menu_list_handle_input` | `high` | Handles mouse and keyboard navigation/selection for menu list widget |
| `0x0041CA80` | `0x0001BE80` | `menu_list_register_hitboxes` | `high` | Registers clickable hitboxes for all items in a menu list widget |
| `0x0043F050` | `0x0003E450` | `menu_draw_match_summary` | `high` | Draws end-of-match summary screen with winner, stats, XP, and top-10 leaderboard |
| `0x0043F990` | `0x0003ED90` | `menu_draw_rank_up` | `high` | Draws rank-up screen showing old/new rank titles and experience progress |
| `0x0043FC30` | `0x0003F030` | `menu_draw_main_help` | `high` | Draws Main Menu help screen explaining Zone, Character, Settings, and Exit buttons |
| `0x004402B0` | `0x0003F6B0` | `menu_draw_loading_bars` | `high` | Draws centered loading screen background bar and progress bar at (x, y) |
| `0x00440360` | `0x0003F760` | `menu_draw_loading_screen` | `high` | Draws loading progress overlay (graphic bars or fallback 'Loading...' bar) |
| `0x00440B10` | `0x0003FF10` | `menu_draw_lobby_chat` | `high` | Draws last 7 chat lines in framed (0x5A,0x14A) lobby/menu chat box |
| `0x00441630` | `0x00040A30` | `menu_draw_info_preview` | `high` | Draws text block (0x7696D0) and framed 200x200 preview image at (0x185, 0x45) |
| `0x0044BAB0` | `0x0004AEB0` | `menu_run_chat_lobby` | `high` | Runs multiplayer/chat lobby screen loop and session setup |
| `0x0044C670` | `0x0004BA70` | `menu_run_summary_screen` | `high` | Runs post-match summary screen loop using summarybackfile and chatbtns.pcx |
| `0x0044C960` | `0x0004BD60` | `menu_run_credits_screen` | `high` | Displays credits screen (screens/init/credits.pcx) until dismissed |
| `0x0044CAE0` | `0x0004BEE0` | `menu_run_state_0d_screen` | `high` | Runs menu state 0x0d screen loop with kbdcfgbackfile background and net polling |
| `0x0044E690` | `0x0004DA90` | `menu_run_state_09_screen` | `high` | Runs menu state 9 screen with smallmap.pcx and menu_draw_info_preview |
| `0x0044E890` | `0x0004DC90` | `menu_run_state_0c_screen` | `high` | Runs menu state 0x0c help screen loop using menu_draw_main_help until dismissed |
| `0x0044EF60` | `0x0004E360` | `menu_show_company_intros` | `high` | Displays up to three company splash/animation screens from main.dat |
| `0x004502A0` | `0x0004F6A0` | `menu_halt_poll_loop` | `medium` | Flushes HUD messages (0xde), draws lobby chat, and loops polling net/nav keys |
| `0x0045AC50` | `0x0005A050` | `menu_init_pcx_ac50` | `medium` | Static initializer calling sprite_pcx_init before lobby screen |
| `0x0045AC60` | `0x0005A060` | `menu_atexit_ac60` | `medium` | Static initializer registering atexit destructor LAB_0045ac70 via crt_atexit |
| `0x0045AC80` | `0x0005A080` | `menu_zone_lobby_screen` | `high` | Online zone lobby screen loop: tabs, zone list, chat, account find, returns zone ID or -1 |
| `0x0045B4C0` | `0x0005A8C0` | `menu_lobby_handle_input_b4c0` | `high` | Process lobby keyboard input: Enter chat submit, PgUp/PgDn scroll, F5 save chat buffer |
| `0x0045B5E0` | `0x0005A9E0` | `menu_lobby_poll_btn_click` | `high` | Poll and clear primary click flag (offset 0x64) for lobby button ID in 20-slot array |
| `0x0045B620` | `0x0005AA20` | `menu_lobby_poll_btn_event` | `high` | Poll and clear secondary state flag (0x68) for lobby button ID in 20-slot array |
| `0x0045B660` | `0x0005AA60` | `menu_lobby_free_btn` | `high` | Destroy and free lobby button widget at slot param_1 in 20-slot button array |
| `0x0045B690` | `0x0005AA90` | `menu_lobby_create_btn` | `high` | Allocate and construct 0xAC-byte lobby button widget into 20-slot button array |
| `0x0045B760` | `0x0005AB60` | `menu_lobby_draw_screen` | `high` | Redraw zone lobby UI: tab buttons, zone list, highscores/find info, or chat view |
| `0x0045C490` | `0x0005B890` | `menu_lobby_set_tab` | `high` | Switch active zone lobby tab (1=Zones, 2=Highscores, 3=Find, 5=Sysop/Chat) and rebuild buttons |
| `0x0045C6F0` | `0x0005BAF0` | `menu_lobby_load_buttons_pcx` | `high` | Load screens\\init\\uberbtns.pcx button sheet for the online zone lobby screen |
| `0x0045C720` | `0x0005BB20` | `menu_lobby_free_buttons_pcx` | `high` | Release uberbtns.pcx button sheet resources when exiting zone lobby screen |
| `0x0045C730` | `0x0005BB30` | `menu_lobby_poll_zone_changes` | `high` | Detect changes in zone active flags or player counts and update cached lobby state |
| `0x0045C780` | `0x0005BB80` | `menu_lobby_prompt_account` | `high` | Modal 'Enter Account:' input prompt with length/space/'noname' validation and lookup |
| `0x0045CAA0` | `0x0005BEA0` | `menu_lobby_is_zone_joinable` | `high` | Return 1 if lobby zone param_1 is active and current players < max capacity |
| `0x0045CAD0` | `0x0005BED0` | `menu_lobby_draw_chat_log` | `high` | Draw scrollable 100-line lobby chat history box with scroll offset indicator footer |
| `0x0045CCC0` | `0x0005C0C0` | `menu_lobby_draw_chat_input` | `high` | Draw lobby text/chat input box with cursor glyph 0x7F and optional surface blit |
| `0x0045CE40` | `0x0005C240` | `menu_init_two_pcx_ce40` | `medium` | Static initializer calling sprite_pcx_init twice in zone lobby TU |
| `0x0045CE60` | `0x0005C260` | `menu_atexit_ce60` | `medium` | Static initializer registering atexit destructor LAB_0045ce70 via crt_atexit |
| `0x0045CEA0` | `0x0005C2A0` | `menu_init_pcx_array_cea0` | `high` | Static initializer constructing 3-element sprite_pcx array at DAT_00779880 |
| `0x0045CEC0` | `0x0005C2C0` | `menu_atexit_cec0` | `medium` | Static initializer registering atexit destructor LAB_0045ced0 via crt_atexit |
| `0x0045CF00` | `0x0005C300` | `menu_init_pcx_cf00` | `medium` | Static initializer calling sprite_pcx_init in lobby TU |
| `0x0045CF10` | `0x0005C310` | `menu_atexit_cf10` | `medium` | Static initializer registering atexit destructor LAB_0045cf20 via crt_atexit |
| `0x0045CF40` | `0x0005C340` | `menu_init_pcx_cf40` | `medium` | Static initializer calling sprite_pcx_init in lobby TU |
| `0x0045CF50` | `0x0005C350` | `menu_atexit_cf50` | `medium` | Static initializer registering atexit destructor LAB_0045cf60 via crt_atexit |
| `0x0045CF70` | `0x0005C370` | `menu_char_select_screen` | `high` | Main character/statue select screen loading menu.dat dialogs and running menu loop. |
| `0x0045D7B0` | `0x0005CBB0` | `menu_init_hotspot_btn` | `high` | Configures one of 10 statue screen hotspot buttons and creates its GWS widget. |
| `0x0045D820` | `0x0005CC20` | `menu_load_statue_pcx` | `high` | Loads statue screen PCX backdrops including screens/init/qmage0.pcx and qmage1.pcx. |
| `0x0045D8B0` | `0x0005CCB0` | `menu_blit_bg_to_screen` | `high` | Copies full 640x480 16bpp menu background to backbuffer and flushes dirty rect. |
| `0x0045D900` | `0x0005CD00` | `menu_redraw_dirty_hotspots` | `high` | Redraws dirty hotspot button rects from offscreen surface and queues screen blits. |
| `0x0045DA20` | `0x0005CE20` | `menu_poll_statue_input` | `high` | Polls 10 hotspot buttons for statue clicks (0xc..0xe), popup exits, or escape. |
| `0x0045DB80` | `0x0005CF80` | `menu_account_login_dialog` | `high` | Runs menu.dat account/password dialog and saves updated password via INI helper. |
| `0x0045E380` | `0x0005D780` | `menu_refresh_statue_slots` | `high` | Updates the 3 character statue slots, copies names, and blits slot portraits. |
| `0x0045E9D0` | `0x0005DDD0` | `menu_free_3_surfaces` | `high` | Calls sprite_pcx_free three times to release char select statue/portrait surfaces |
| `0x0045E9F0` | `0x0005DDF0` | `menu_load_charpics_pcx` | `high` | Loads screens/init/charpics.pcx three times via PCX loader sprite_pcx_load (0x0043BD40). |
| `0x0045EA60` | `0x0005DE60` | `menu_blit_statue_portrait` | `high` | Blits 50x50 16bpp color-keyed character portrait onto statue slot 0, 1, or 2. |
| `0x0045ECB0` | `0x0005E0B0` | `menu_press_statue` | `high` | Handles PressStatue selection for slot 0..2, updates View buttons and name bar. |
| `0x0045F0B0` | `0x0005E4B0` | `menu_destroy_hotspot_btn` | `high` | Destroys GWS hotspot widget in DAT_0077a0d0[idx] and marks button inactive. |
| `0x0045F0F0` | `0x0005E4F0` | `menu_set_hotspot_tooltip` | `high` | Set GWS tooltip and delay on active char-select hotspot widget |
| `0x0045F130` | `0x0005E530` | `menu_alloc_hotspot_gws` | `high` | Allocates 0x54-byte GWS hotspot widget and callback for button slot 0..9. |
| `0x0045FA50` | `0x0005EE50` | `menu_set_hotspot_hover` | `high` | Clears prior hotspot hover and marks button param_1 hovered and dirty. |
| `0x0045FA80` | `0x0005EE80` | `menu_clear_hotspot_hover` | `high` | Clears hover flag on all 10 hotspot buttons, marks dirty, resets _DAT_004a8694. |
| `0x0045FAB0` | `0x0005EEB0` | `menu_hotspot_set_state1` | `medium` | Set hotspot state DAT_00779bcc[idx*9] = 1 and play menu SFX 0 |
| `0x0045FAD0` | `0x0005EED0` | `menu_hotspot_set_state2` | `medium` | Set hotspot state DAT_00779bcc[idx*9] = 2 (confirm) and play menu SFX 0 |
| `0x0045FAF0` | `0x0005EEF0` | `menu_setup_statue_screen` | `high` | Initializes 4 statue buttons, blits background, refreshes slots and PressStatue. |
| `0x0045FBA0` | `0x0005EFA0` | `menu_teardown_statues` | `high` | Pumps messages, updates cursor/hotspots, and destroys all 10 statue hotspots. |
| `0x0045FC00` | `0x0005F000` | `menu_statue_event_loop` | `high` | Main loop polling statue input, redrawing dirty rects, and checking slot changes. |
| `0x0045FCB0` | `0x0005F0B0` | `menu_configure_dialog` | `high` | Runs menu.dat configure/multi_user dialog and launches account dialog on option 0x14. |
| `0x00460510` | `0x0005F910` | `menu_show_overlay_dialog` | `high` | Build centered GWS overlay menu DAT_00779e88 with 3 items and play SFX |
| `0x004606C0` | `0x0005FAC0` | `menu_check_char_slots_changed` | `high` | Compares 3 character slots against cached states and returns 1 if any changed. |
| `0x00460710` | `0x0005FB10` | `menu_has_any_char_slot` | `high` | Returns 1 if any of the 3 character slots at DAT_0072d078 is non-empty. |

## `net` (203)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00412990` | `0x00011D90` | `net_noop_return_zero_2990` | `low` | 5-byte no-op stub returning 0 called during net_connect_to_server |
| `0x0041CAF0` | `0x0001BEF0` | `net_dispatch_packet` | `high` | Dispatches incoming network message packet by opcode (param_1 & 0xff) |
| `0x0041EEF0` | `0x0001E2F0` | `net_find_lobby_entry` | `high` | Finds index by short ID in 20-entry lobby table at 0x007412D8 (stride 0x60) |
| `0x0041EF10` | `0x0001E310` | `net_find_fireteam_entry` | `high` | Finds index by short ID in 100-entry fireteam table at 0x00752E0C (stride 0xF0) |
| `0x0041EF80` | `0x0001E380` | `net_create_remote_player_actor` | `high` | Allocate and initialize remote player actor from net packet |
| `0x0041F1B0` | `0x0001E5B0` | `net_recv_player_state` | `high` | Unpack F_PLAYER_STATE packet into g_actors[] and g_live_roster[] |
| `0x0041F5A0` | `0x0001E9A0` | `net_recv_player_stats` | `high` | Update g_live_roster[] stats, role, filming notice from net packet |
| `0x0041F7D0` | `0x0001EBD0` | `net_recv_player_quick_state` | `high` | Unpack compact player orientation/velocity update into g_actors[] |
| `0x0041F940` | `0x0001ED40` | `net_sync_local_player_state` | `high` | Sends state or orientation net packet when local player fields change |
| `0x0041FA00` | `0x0001EE00` | `net_send_player_sync_fa00` | `medium` | Packs via net_hton_pkt_8460 and sends 0x14-byte packet when connected |
| `0x0041FB10` | `0x0001EF10` | `net_recv_validate_player_list` | `high` | Handle F_VALIDATE_PLAYER_LIST packet and notify invite on HUD |
| `0x0041FC10` | `0x0001F010` | `net_send_lobby_pkt_0x24` | `medium` | Copies 32-byte payload and sends 0x24-byte reliable packet from lobby |
| `0x0041FC60` | `0x0001F060` | `net_send_account_str_0x50` | `medium` | Copies string to 0x50-byte buffer and sends packet for account prompt |
| `0x0041FCB0` | `0x0001F0B0` | `net_send_request_character` | `high` | Send F_REQUEST_CHARACTER packet for account/slot and start 5s timer |
| `0x0041FDB0` | `0x0001F1B0` | `net_send_query_name` | `high` | Normalize local char name and send F_QUERY_NAME packet |
| `0x0041FEE0` | `0x0001F2E0` | `net_wait_query_name_reply` | `high` | Wait with 8s timer for F_QUERY_NAME response flags (0x634C54/58) |
| `0x0041FF70` | `0x0001F370` | `net_send_lobby_name_check` | `medium` | Normalizes 4D4118/4D4158 strings, checks mismatch, sends two 0x36 packets |
| `0x004201E0` | `0x0001F5E0` | `net_send_add_name` | `high` | Normalize g_local_char->name and send F_ADD_NAME packet |
| `0x004202F0` | `0x0001F6F0` | `net_send_add_alt_names` | `high` | Normalize char fields 0x28 and 0x48 and send two F_ADD_NAME packets |
| `0x004204F0` | `0x0001F8F0` | `net_send_delete_alt_names` | `high` | Normalize char fields 0x48 and 0x28 and send F_DELETE_NAME packets |
| `0x004206F0` | `0x0001FAF0` | `net_send_delete_name` | `high` | Normalize given name string and send F_DELETE_NAME packet |
| `0x00420800` | `0x0001FC00` | `net_send_character` | `high` | Serialize character slot and send F_SEND_CHARACTER packet with 5s timer |
| `0x00420A60` | `0x0001FE60` | `net_send_player_state_0x0c` | `high` | Packs 5 words via net_hton_words5_84a0 and sends 0x0C-byte state packet |
| `0x00420C10` | `0x00020010` | `net_send_player_orient_0x08` | `high` | Packs word via net_hton_word_8600 and sends 8-byte orientation packet |
| `0x00420CE0` | `0x000200E0` | `net_send_player_effect` | `high` | Send F_PLAYER_EFFECT packet with effect index and duration |
| `0x00420DA0` | `0x000201A0` | `net_recv_play_sound` | `high` | Handle F_PLAY_SOUND packet and trigger sound playback via snd_play_spatial_sfx (0x004632B0) |
| `0x00420E10` | `0x00020210` | `net_recv_send_account` | `high` | Handle F_SEND_ACCOUNT packet and display account info on HUD |
| `0x00420EB0` | `0x000202B0` | `net_send_bias_earthblood` | `high` | Send 4-byte Earthblood pool bias request packet |
| `0x00420F40` | `0x00020340` | `net_send_bias_shrine` | `high` | Send 4-byte Shrine bias request packet |
| `0x00420FD0` | `0x000203D0` | `net_recv_earthblood_state` | `high` | Handle EARTHBLOOD_STATE packet, update pool state and show HUD status |
| `0x00421380` | `0x00020780` | `net_recv_shrine_state` | `high` | Handle SHRINE_STATE packet, update shrine state and show HUD status |
| `0x00421700` | `0x00020B00` | `net_send_create_effect` | `high` | Pack target actor info and send 0x10-byte F_CREATE_EFFECT packet |
| `0x004218B0` | `0x00020CB0` | `net_send_dispell` | `high` | Send 0x10-byte F_DISPELL packet when connected |
| `0x00421960` | `0x00020D60` | `net_send_targetted` | `high` | Send F_TARGETTED spell packet and show affect/resist HUD message |
| `0x00421B50` | `0x00020F50` | `net_send_yank_response` | `high` | Send 8-byte reliable F_YANK_RESPONSE packet |
| `0x00421BE0` | `0x00020FE0` | `net_send_teleport` | `high` | Send 8-byte F_TELEPORT packet with target and caster |
| `0x00421C70` | `0x00021070` | `net_send_invite_guild` | `high` | Send 0x2C-byte F_INVITE_GUILD packet to target player ID |
| `0x00421D50` | `0x00021150` | `net_send_switch_camera` | `high` | Send 4-byte F_SWITCH_CAMERA packet to target player ID |
| `0x00421DD0` | `0x000211D0` | `net_send_leave_guild` | `high` | Send F_LEAVE_GUILD packet using guild strings at 0x004d4160/0x004d4180 |
| `0x00421EB0` | `0x000212B0` | `net_send_join_guild` | `high` | Send F_JOIN_GUILD packet with guild/squad strings to network |
| `0x00421F80` | `0x00021380` | `net_recv_dispell` | `high` | Handle F_DISPELL packet: locate thin wall target and play spell sound |
| `0x00422180` | `0x00021580` | `net_recv_experience` | `high` | Handle F_EXPERIENCE packet and award score points if amount nonzero |
| `0x004221D0` | `0x000215D0` | `net_send_experience` | `high` | Send F_EXPERIENCE packet with positive amount to target player |
| `0x00422290` | `0x00021690` | `net_recv_targeted_spell` | `high` | Handle targeted spell packet: apply vtable effect, damage, drain, sound |
| `0x00422760` | `0x00021B60` | `net_recv_yank` | `high` | Handle F_YANK packet: snap local g_player_ctx position for lag adjustment |
| `0x00422820` | `0x00021C20` | `net_recv_teleport_spell` | `high` | Handle teleport/ghost-call spell packet and warp ghost player to caster |
| `0x00422A00` | `0x00021E00` | `net_recv_invite_guild` | `high` | Handle F_INVITE_GUILD packet: store invite and show team invite HUD msg |
| `0x00422AD0` | `0x00021ED0` | `net_recv_switch_camera` | `high` | Handle F_SWITCH_CAMERA packet: update g_reporter_cam_active_flag for player |
| `0x00422B40` | `0x00021F40` | `net_recv_join_guild` | `high` | Handle F_JOIN_GUILD packet and update player squad in live roster |
| `0x00422C20` | `0x00022020` | `net_recv_leave_guild` | `high` | Handle guild-leave packet: clear roster squad and notify teammates |
| `0x00422D40` | `0x00022140` | `net_send_pkt_0x10_2d40` | `low` | Packs 7 words via net_hton_words7_8560 and sends 0x10-byte packet when online |
| `0x00422ED0` | `0x000222D0` | `net_send_thin_state` | `medium` | Packs g_thin_array[idx] fields via net_hton_words14_8670 and sends 36B pkt |
| `0x00423010` | `0x00022410` | `net_send_ping` | `high` | Send ping packet with current eng_get_time timestamp |
| `0x00423090` | `0x00022490` | `net_send_zero_pkt_3090` | `medium` | Send 1-byte zero packet to 0xfffd when online (called on match timer) |
| `0x004230C0` | `0x000224C0` | `net_recv_create_effect` | `high` | Handle F_CREATE_EFFECT packet: allocate world effect slot and sound |
| `0x00423540` | `0x00022940` | `net_recv_create_object` | `high` | Handle F_CREATE_OBJECT packet: spawn and register actor by type |
| `0x00423910` | `0x00022D10` | `net_recv_create_thin` | `high` | Handle thin wall creation packet: populate g_thin_array entry |
| `0x00423AB0` | `0x00022EB0` | `net_recv_actor_state` | `high` | Unpack network pos, vel, and angle into g_actors[idx] and update light |
| `0x00423C20` | `0x00023020` | `net_send_open_game` | `high` | Send F_OPEN_GAME packet when connected |
| `0x00423C80` | `0x00023080` | `net_send_request_world` | `high` | Send world state request packet to host port 0xffff |
| `0x00423CF0` | `0x000230F0` | `net_send_request_objects` | `high` | Send objects request packet to host port 0xffff |
| `0x00423D60` | `0x00023160` | `net_send_request_players` | `high` | Send players request packet to broadcast port 0xfffd |
| `0x00423DD0` | `0x000231D0` | `net_send_request_arena` | `high` | Send arena request packet to broadcast port 0xfffd |
| `0x00423E40` | `0x00023240` | `net_send_player_enter` | `high` | Send F_PLAYER_ENTER packet with local char name, role, and team/guild info |
| `0x00423FC0` | `0x000233C0` | `net_send_player_u16` | `medium` | Pack player ID (+0x1c) and uint16 value via hton and send 4-byte packet |
| `0x00424000` | `0x00023400` | `net_send_grow_godzilla` | `high` | Send F_GROW_GODZILLA packet with growth stage byte |
| `0x00424060` | `0x00023460` | `net_send_register_score` | `high` | Send score registration packet when g_score_ptr points/1000 changes |
| `0x00424210` | `0x00023610` | `net_send_dwords2_fffe` | `medium` | Pack two uint32s via net_hton_dwords2_8650 and send 8-byte packet to 0xfffe |
| `0x00424250` | `0x00023650` | `net_send_zero_pkt_4250` | `medium` | Send 1-byte zero packet to 0xfffd when online (from zone lobby) |
| `0x00424280` | `0x00023680` | `net_send_reliable_byte_4280` | `medium` | Send 1-byte packet reliably to 0xfffd when online |
| `0x004242B0` | `0x000236B0` | `net_send_reliable_byte_42b0` | `medium` | Send 1-byte packet reliably to 0xfffd when online |
| `0x004242E0` | `0x000236E0` | `net_send_get_flag` | `high` | Send F_GET_FLAG packet with player ID, egg/flag UID, and position |
| `0x00424390` | `0x00023790` | `net_send_drop_flag` | `high` | Drop carried egg/flag, notify HUD, and send F_DROP_FLAG packet |
| `0x004244B0` | `0x000238B0` | `net_send_reliable_zero_44b0` | `medium` | Send 1-byte zero packet reliably to 0xfffd when online (chat lobby) |
| `0x004244E0` | `0x000238E0` | `net_send_reliable_zero_44e0` | `medium` | Send 1-byte zero packet reliably to 0xfffd when online (chat lobby) |
| `0x00424510` | `0x00023910` | `net_send_connect_port` | `high` | Send F_CONNECT_PORT packet with local player_id and target port |
| `0x00424590` | `0x00023990` | `net_send_reconnect_byte` | `medium` | Send 1-byte packet to 0xfffd and clear DAT_00634c3c before reconnect wait |
| `0x004245D0` | `0x000239D0` | `net_wait_reconnect_flag` | `high` | Poll packets via net_poll_and_dispatch_packets until DAT_00634c3c or 3s timer |
| `0x00424630` | `0x00023A30` | `net_send_connect` | `high` | Send F_CONNECT packet with connection and player/arena strings |
| `0x00424740` | `0x00023B40` | `net_send_disconnect` | `high` | Send F_DISCONNECT packet when connected |
| `0x004247A0` | `0x00023BA0` | `net_send_player_exit` | `high` | Send F_PLAYER_EXIT packet with player ID and exit flag |
| `0x00424820` | `0x00023C20` | `net_send_switch_table` | `high` | Send F_SWITCH_TABLE packet to target table/port ID |
| `0x004248A0` | `0x00023CA0` | `net_send_player_death` | `high` | Send F_PLAYER_DEATH network packet with killer/player IDs and score |
| `0x00424940` | `0x00023D40` | `net_wait_connect_flag` | `medium` | Poll packets up to 3.5s waiting for DAT_0076ca34 or abort flag DAT_0076ca3c |
| `0x004249D0` | `0x00023DD0` | `net_wait_flag_49d0` | `medium` | Poll packets up to 10s waiting for DAT_00634c38 flag to become nonzero |
| `0x00424A40` | `0x00023E40` | `net_wait_flag_4a40` | `medium` | Poll packets up to 4s for chat lobby waiting on DAT_00634c40/c38 |
| `0x00424AB0` | `0x00023EB0` | `net_wait_flag_4ab0` | `medium` | Poll packets up to 10s in match_play_game waiting for DAT_00634c44 |
| `0x00425C80` | `0x00025080` | `net_send_chat_message` | `high` | Pack and send chat message packet over network via net_send_packet (0x0042CC10) |
| `0x00425D50` | `0x00025150` | `net_send_complaint` | `high` | Format and send player complaint packet to server via net_send_packet (0x0042CC10) |
| `0x00426570` | `0x00025970` | `net_recv_object_death` | `high` | Handle incoming F_OBJECT_DEATH packet and kill matching actor |
| `0x004265D0` | `0x000259D0` | `net_send_object_death` | `high` | Send object death notification packet for actor slot param_1 |
| `0x00426660` | `0x00025A60` | `net_recv_fireteam_member_info` | `high` | Handle F_FIRETEAM_MEMBER_INFO packet and populate fireteam member slot |
| `0x00426760` | `0x00025B60` | `net_recv_fireteam_member_state` | `medium` | Update fireteam member status byte in table 0x752eb8 via record lookup |
| `0x00426B40` | `0x00025F40` | `net_recv_arena_info` | `high` | Unpack arena state packet into g_arenas[] and snapshot summary roster |
| `0x00426D90` | `0x00026190` | `net_recv_get_flag_response` | `high` | Handle RCV_GET_FLAG_RESPONSE packet and remove grabbed egg actor |
| `0x00426F50` | `0x00026350` | `net_recv_drop_flag_response` | `high` | Handle RCV_DROP_FLAG_RESPONSE packet and clear egg carrier state |
| `0x00427030` | `0x00026430` | `net_send_new_arena` | `high` | Pack and send F_NEW_ARENA creation packet via net_send_packet (0x0042CC10) |
| `0x00427190` | `0x00026590` | `net_send_new_table` | `high` | Pack and send F_NEW_TABLE creation packet via net_send_packet (0x0042CC10) |
| `0x00427260` | `0x00026660` | `net_send_byte_7260` | `medium` | Send 1-byte lobby packet to 0xfffd via net_send_packet when online |
| `0x00427290` | `0x00026690` | `net_send_byte_7290` | `medium` | Send 1-byte lobby packet to 0xfffd via net_send_packet when online |
| `0x004272C0` | `0x000266C0` | `net_send_rename_player` | `high` | Send F_RENAME_PLAYER admin command packet via net_send_packet (0x0042CC10) |
| `0x00427360` | `0x00026760` | `net_send_yank_player` | `high` | Send F_YANK_PLAYER admin command packet via net_send_packet (0x0042CC10) |
| `0x004273D0` | `0x000267D0` | `net_send_kill_player` | `high` | Send F_KILL_PLAYER admin command packet via net_send_packet (0x0042CC10) |
| `0x00427440` | `0x00026840` | `net_send_remove_player` | `high` | Send F_REMOVE_PLAYER admin command packet via net_send_packet (0x0042CC10) |
| `0x00427500` | `0x00026900` | `net_send_boot_player` | `high` | Send F_BOOT_PLAYER admin command packet via net_send_packet (0x0042CC10) |
| `0x004275C0` | `0x000269C0` | `net_send_ban_player` | `high` | Send F_BAN_PLAYER admin command packet via net_send_packet (0x0042CC10) |
| `0x00427680` | `0x00026A80` | `net_send_unban_player` | `high` | Send F_UNBAN_PLAYER admin command packet via net_send_packet (0x0042CC10) |
| `0x00427720` | `0x00026B20` | `net_send_show_account` | `high` | Pack and send F_SHOW_ACCOUNT packet with target index and name via net_send_packet (0x0042CC10) |
| `0x004277E0` | `0x00026BE0` | `net_send_make_sysop` | `high` | Pack and send F_MAKE_SYSOP command packet (byte-swapping 16-bit field via net_hton_word_8600 (0x004286... |
| `0x00427860` | `0x00026C60` | `net_handle_yank_player` | `high` | Handle F_YANK_PLAYER packet: notify local player and snap g_player_ctx to actor position |
| `0x00427970` | `0x00026D70` | `net_handle_rename_player` | `high` | Handle F_RENAME_PLAYER packet: update roster or g_local_char name and nametag color |
| `0x00427AC0` | `0x00026EC0` | `net_handle_kill_player` | `high` | Handle F_KILL_PLAYER packet: notify local player of Guru Kill and trigger death handler |
| `0x00427B60` | `0x00026F60` | `net_unpack_char_slot` | `high` | Unpack received character slot (stride 0xa8 at 0x72d084) under state lock |
| `0x00427D00` | `0x00027100` | `net_ntoh_words4_7d00` | `high` | Byte-swap 4 uint16 fields ([2],[3],[0],[1]) via ntohs ptr DAT_0076caec |
| `0x00427D40` | `0x00027140` | `net_ntoh_pkt_7d40` | `high` | Byte-swap uint16 (+0) and uint32s (+0x20,+0x24) for inbound packet |
| `0x00427D70` | `0x00027170` | `net_ntoh_words5_7d70` | `high` | Byte-swap 5 uint16 fields (offsets +0..+8) via ntohs ptr DAT_0076caec |
| `0x00427DC0` | `0x000271C0` | `net_ntoh_dword_off4` | `high` | Byte-swap uint32 at offset +4 via ntohl ptr DAT_0076cae8 |
| `0x00427DE0` | `0x000271E0` | `net_ntoh_words4_off4` | `high` | Byte-swap 4 uint16 fields at +6,+8,+10,+4 via ntohs ptr DAT_0076caec |
| `0x00427E30` | `0x00027230` | `net_ntoh_words7_7e30` | `high` | Byte-swap 7 uint16 fields (+0..+0xc) via ntohs ptr DAT_0076caec |
| `0x00427EA0` | `0x000272A0` | `net_ntoh_words14_7ea0` | `high` | Byte-swap 14 uint16 fields (+0..+0x1a) via ntohs ptr DAT_0076caec |
| `0x00427F80` | `0x00027380` | `net_ntoh_word_pairs8_7f80` | `high` | Byte-swap 8 uint16 pairs at +0x108 and +0x118 via DAT_0076caec |
| `0x00427FC0` | `0x000273C0` | `net_ntoh_pkt_7fc0` | `high` | Byte-swap uint16 (+0,+0xc,+0xe) and uint32 (+0x10) for inbound packet |
| `0x00428000` | `0x00027400` | `net_ntoh_pkt_8000` | `high` | Byte-swap packet uint32s and uint16s at +0x18..+0x4c for inbound packet |
| `0x004280C0` | `0x000274C0` | `net_ntoh_dwords4_80c0` | `high` | Byte-swap 4 uint32 fields (+0..+0xc) via ntohl ptr DAT_0076cae8 |
| `0x00428100` | `0x00027500` | `net_ntoh_words6_8100` | `high` | Byte-swap 6 uint16 fields (+0..+0xa) via ntohs ptr DAT_0076caec |
| `0x00428160` | `0x00027560` | `net_ntoh_list_8160` | `high` | Byte-swap header uint32s (+0,+4 count) and entry pairs (stride 0x44) |
| `0x004281B0` | `0x000275B0` | `net_ntoh_dword_word_81b0` | `high` | Byte-swap uint32 at +0 and uint16 at +4 for inbound packet |
| `0x004281D0` | `0x000275D0` | `net_ntoh_dword_81d0` | `high` | Byte-swap single uint32 at offset +0 via ntohl ptr DAT_0076cae8 |
| `0x004281E0` | `0x000275E0` | `net_ntoh_pkt_81e0` | `high` | Byte-swap uint16s (+2,+4,+6) and uint32s (+0x14,+0x18) for inbound pkt |
| `0x00428230` | `0x00027630` | `net_ntoh_words4_8230` | `high` | Byte-swap 4 uint16 fields (+0..+6) via ntohs ptr DAT_0076caec |
| `0x00428270` | `0x00027670` | `net_hton_words4_8270` | `high` | Byte-swap 4 uint16 fields (+0..+6) via htons ptr DAT_0076cabc for yank resp |
| `0x004282B0` | `0x000276B0` | `net_ntoh_words2_82b0` | `high` | Byte-swap 2 uint16 fields (+0,+2) via ntohs ptr DAT_0076caec |
| `0x004282E0` | `0x000276E0` | `net_ntoh_word_off0c` | `high` | Byte-swap single uint16 at offset +0xc via ntohs ptr DAT_0076caec |
| `0x00428300` | `0x00027700` | `net_ntoh_word_off6` | `high` | Byte-swap single uint16 at offset +6 via ntohs ptr DAT_0076caec |
| `0x00428320` | `0x00027720` | `net_ntoh_char_slot_8320` | `high` | Byte-swap char-slot packet u32 (+0x4c) and 10 u16s (+0x50) via ntohl/ntohs pointers. |
| `0x00428350` | `0x00027750` | `net_ntoh_word_off2c` | `high` | Byte-swap inbound packet uint16 at +0x2c via DAT_0076caec (ntohs). |
| `0x00428370` | `0x00027770` | `net_ntoh_words4_8370` | `high` | Byte-swap 4 inbound packet uint16s at +4,+6,+8,+10 via DAT_0076caec. |
| `0x004283C0` | `0x000277C0` | `net_ntoh_words5_83c0` | `high` | Byte-swap 5 inbound packet uint16s at +0x2c,+0x30..+0x36 via DAT_0076caec. |
| `0x00428410` | `0x00027810` | `net_hton_char_slot_8410` | `high` | Byte-swap outbound char-slot u32 (+0x4c) and 10 u16s (+0x50) via htonl/htons. |
| `0x00428440` | `0x00027840` | `net_ntoh_word_8440` | `high` | Byte-swap inbound packet uint16 at +0 via DAT_0076caec (ntohs). |
| `0x00428460` | `0x00027860` | `net_hton_pkt_8460` | `high` | Byte-swap outbound player-sync u16 (+0,+0xc,+0xe) and u32 (+0x10) via hton. |
| `0x004284A0` | `0x000278A0` | `net_hton_words5_84a0` | `high` | Byte-swap 5 outbound state packet uint16s at +0..+8 via DAT_0076cabc. |
| `0x004284F0` | `0x000278F0` | `net_hton_dword_off4` | `high` | Byte-swap outbound player-effect uint32 at +4 via DAT_0076cab8 (htonl). |
| `0x00428510` | `0x00027910` | `net_hton_words4_off4` | `high` | Byte-swap 4 outbound create-effect uint16s at +4,+6,+8,+10 via htons. |
| `0x00428560` | `0x00027960` | `net_hton_words7_8560` | `high` | Byte-swap 7 outbound packet uint16s at +0..+0xc via DAT_0076cabc. |
| `0x004285D0` | `0x000279D0` | `net_hton_words2_85d0` | `high` | Byte-swap 2 outbound packet uint16s at +0,+2 via DAT_0076cabc (htons). |
| `0x00428600` | `0x00027A00` | `net_hton_word_8600` | `high` | Byte-swap single outbound packet uint16 at +0 via DAT_0076cabc (htons). |
| `0x00428620` | `0x00027A20` | `net_hton_dwords3_8620` | `high` | Byte-swap 3 outbound register-score uint32s at +0..+8 via htonl. |
| `0x00428650` | `0x00027A50` | `net_hton_dwords2_8650` | `high` | Byte-swap 2 outbound packet uint32s at +0,+4 via DAT_0076cab8 (htonl). |
| `0x00428670` | `0x00027A70` | `net_hton_words14_8670` | `high` | Byte-swap 14 outbound thin-state uint16s at +0..+0x1a via htons. |
| `0x00428750` | `0x00027B50` | `net_hton_pkt_8750` | `high` | Byte-swap outbound get-flag u32s (+0,+4) and u16s (+8,+10) via hton. |
| `0x00428790` | `0x00027B90` | `net_hton_pkt_8790` | `high` | Byte-swap outbound drop-flag u32s (+0..+8) and u16s (+0xc,+0xe) via hton. |
| `0x004287E0` | `0x00027BE0` | `net_swap_packet_6u16` | `high` | Byte-swap 6 outbound dispell uint16 fields via DAT_0076cabc (htons). |
| `0x00428840` | `0x00027C40` | `net_swap_u32_u16` | `high` | Byte-swap outbound thin-wall u32 (+0) and u16 (+4) via htonl/htons. |
| `0x00428860` | `0x00027C60` | `net_swap_packet_fields_8860` | `high` | Byte-swap outbound targetted packet u16s (+2,+4,+6) and u32s (+0x14,+0x18). |
| `0x004288B0` | `0x00027CB0` | `net_swap_u32` | `high` | Byte-swap single outbound packet uint32 at +0 via DAT_0076cab8 (htonl). |
| `0x004288C0` | `0x00027CC0` | `net_recv_thin_death` | `high` | Handles Thin Death packet, logs debug message, and removes thin via thin_free (0x00458FA0) |
| `0x00428910` | `0x00027D10` | `net_recv_thin_damage` | `high` | Handles F_THIN_DAMAGE packet, logs debug message, and applies via thin_apply_damage (0x00458FE0) |
| `0x00428970` | `0x00027D70` | `net_recv_open_door` | `high` | Handles F_OPEN_DOOR packet and calls map_toggle_trigger for valid trigger IDs |
| `0x004289D0` | `0x00027DD0` | `net_send_thin_state_89d0` | `high` | Pack and send thin wall UID/state packet (type 8) via net_send_packet when mode == 2. |
| `0x00428A20` | `0x00027E20` | `net_send_open_door` | `high` | Sends F_OPEN_DOOR packet via net_send_packet (0x0042CC10) and logs debug HUD message |
| `0x00428AA0` | `0x00027EA0` | `net_recv_system_message` | `high` | Dispatches incoming system/status messages to HUD or System Message dialog box |
| `0x00428E80` | `0x00028280` | `net_parse_admin_command` | `high` | Tokenizes and executes admin/GM chat commands (account, ban, boot, yank, etc.) |
| `0x0042A9E0` | `0x00029DE0` | `net_recv_player_killed` | `high` | Handles player kill/death packet, awards score/reporter points, and clears actor |
| `0x0042ACB0` | `0x0002A0B0` | `net_poll_and_dispatch_packets` | `high` | Polls incoming network packets via net_pop_packet (0x0042CB70) and dispatches via net_dispatch_packet ... |
| `0x0042AE30` | `0x0002A230` | `net_recv_fireteam_update` | `high` | Handles fireteam update packet, updates 0x752e10 table and local fireteam state |
| `0x0042B0D0` | `0x0002A4D0` | `net_recv_highscore_list` | `high` | Handles F_HIGHSCORE_LIST packet and populates highscore table at DAT_0072996c |
| `0x0042B180` | `0x0002A580` | `net_recv_list_b180` | `medium` | Unpack 8-entry active/name/2x-u16 packet list into table at 0x758bc8. |
| `0x0042B220` | `0x0002A620` | `net_recv_hit_notify` | `high` | Handles hit/kill notification packet for NPC/monster targets and displays HUD text |
| `0x0042B310` | `0x0002A710` | `net_recv_damage` | `high` | Handles F_DAMAGE packet and applies damage/hit feedback via player_damage_hp (0x00432BB0) |
| `0x0042B370` | `0x0002A770` | `net_recv_player_clear_splat` | `high` | Handles F_PLAYER_CLEAR_SPLAT packet, clears death state, and announces restart |
| `0x0042B440` | `0x0002A840` | `net_recv_player_state_b440` | `high` | Handles player/monster stage packet (scales voxel on 0..2, handles escape on 10) |
| `0x0042B510` | `0x0002A910` | `net_recv_squad_list` | `high` | Unpack count-prefixed squad string pairs from packet and pass to roster_set_squad. |
| `0x0042C990` | `0x0002BD90` | `net_reset_recv_ring` | `high` | Checks recv ring occupancy and resets recv ring head/tail (DAT_00646688/8c). |
| `0x0042C9B0` | `0x0002BDB0` | `net_reset_send_ring` | `high` | Checks recv ring occupancy and resets send ring head/tail (DAT_00646690/94). |
| `0x0042C9D0` | `0x0002BDD0` | `net_recv_ring_read_packet` | `high` | Reads framed packet (len+5 bytes, max 0x808) from 32KB recv ring into DAT_00645e80. |
| `0x0042CA70` | `0x0002BE70` | `net_recv_ring_avail` | `high` | Returns unread byte count in 32KB network recv ring buffer. |
| `0x0042CA90` | `0x0002BE90` | `net_send_ring_write_byte` | `high` | Appends one byte to 32KB send ring buffer (DAT_00634d38) with 0x8000 wrap. |
| `0x0042CAC0` | `0x0002BEC0` | `net_send_ring_flush` | `high` | Writes framing bytes and flushes send ring via commeg32_ordinal_3 or transport handler. |
| `0x0042CB70` | `0x0002BF70` | `net_pop_packet` | `high` | Pops framed packet via net_recv_ring_read_packet and extracts header/payload. |
| `0x0042CC10` | `0x0002C010` | `net_send_packet` | `high` | Frames and sends network packet (max 0x800) with guaranteed-message retry queue. |
| `0x0042CF10` | `0x0002C310` | `net_send_ring_write_pad2` | `high` | Append 2 bytes to outgoing send ring buffer via net_send_ring_write_byte. |
| `0x0042CF30` | `0x0002C330` | `net_guaranteed_queue_reset` | `high` | Resets guaranteed-message counters and clears all queue entries (0x63CD40..0x63DE80). |
| `0x0044C050` | `0x0004B450` | `net_connect_to_server` | `high` | Connects to server (UDP/stream/Aries) and verifies client version |
| `0x0044CED0` | `0x0004C2D0` | `net_disconnect_session` | `high` | Closes active network session across transport modes and resets state |
| `0x0044E5E0` | `0x0004D9E0` | `net_check_client_version` | `high` | Validates client protocol and version (0.7.1) against server range |
| `0x0044EE50` | `0x0004E250` | `net_wait_connection_ack` | `high` | Polls up to 9 iterations for server connection acknowledgment |
| `0x0044F860` | `0x0004EC60` | `net_set_aries_launch_arg` | `high` | Stores command-line Aries launch path/arg into DAT_006f8308 |
| `0x00450090` | `0x0004F490` | `net_connect_with_fallback` | `high` | Connects to server with automatic stream fallback on datagram failure |
| `0x00450120` | `0x0004F520` | `net_transfer_reconnect` | `high` | Reconnect and transfer between Uberlobby and Zone with HUD status updates |
| `0x00450770` | `0x0004FB70` | `net_request_empty_char_slots` | `medium` | Iterates 3-entry table at 0x72d078 and calls net_send_request_character if -1 |
| `0x00450D70` | `0x00050170` | `net_dgram_socket_event` | `high` | Handle async Winsock FD_READ/FD_CLOSE events for UDP datagram socket |
| `0x00450E90` | `0x00050290` | `net_dgram_socket_init` | `high` | Load Winsock, open UDP datagram socket, and register async events |
| `0x004511C0` | `0x000505C0` | `net_dgram_send` | `high` | Flush outgoing ring buffer via sendto on UDP datagram socket |
| `0x00451230` | `0x00050630` | `net_dgram_recv` | `high` | Poll recvfrom on UDP datagram socket into incoming ring buffer |
| `0x004512B0` | `0x000506B0` | `net_dgram_post_close` | `high` | Post WM_USER+1 (0x401) FD_CLOSE event for UDP datagram socket |
| `0x004512D0` | `0x000506D0` | `net_stream_socket_event` | `high` | Handle async Winsock FD_READ/FD_CONNECT/FD_CLOSE events for TCP stream socket |
| `0x00451440` | `0x00050840` | `net_stream_socket_init` | `high` | Load Winsock, open non-blocking TCP stream socket, and start connect |
| `0x00451630` | `0x00050A30` | `net_stream_send` | `high` | Flush outgoing ring buffer via send on TCP stream socket |
| `0x004516B0` | `0x00050AB0` | `net_stream_recv` | `high` | Poll recv on TCP stream socket into incoming ring buffer |
| `0x00451740` | `0x00050B40` | `net_stream_post_close` | `high` | Post WM_USER+2 (0x402) FD_CLOSE event for TCP stream socket |
| `0x00451760` | `0x00050B60` | `net_load_winsock` | `high` | Load aoltcp32 or wsock32 DLL and resolve Winsock function pointers |
| `0x00451B90` | `0x00050F90` | `net_unload_winsock` | `high` | Unload Winsock/aoltcp32 DLL via FreeLibrary if loaded |

## `player` (67)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00413190` | `0x00012590` | `player_poll_game_input` | `high` | Polls keyboard and mouse into in-game player input struct |
| `0x00413940` | `0x00012D40` | `player_poll_bind_state` | `high` | Polls bound key via ui_consume_key_press or mouse button 4/5 |
| `0x004139A0` | `0x00012DA0` | `player_poll_bind_hold_time` | `high` | Polls bound key hold time via ui_get_key_hold_time or mouse 4/5 |
| `0x00413A00` | `0x00012E00` | `player_poll_bind_vk` | `high` | Polls bound key via MapVirtualKeyA and ui_poll_async_key_hold or mouse 4/5 |
| `0x00426A30` | `0x00025E30` | `player_report_killed_by` | `high` | Display kill message and update score on local player death |
| `0x0042C040` | `0x0002B440` | `player_handle_mouse_input` | `high` | Handles mouse button/move input for gameplay timers or forwards to GWS (0x0047EF40) |
| `0x0042C2F0` | `0x0002B6F0` | `player_init_mouse_ctrl` | `high` | Initializes mouse/cursor controller struct with 640x480 bounds and default state |
| `0x0042C340` | `0x0002B740` | `player_shutdown_mouse_ctrl` | `high` | Shuts down mouse/cursor controller and releases ClipCursor rect |
| `0x0042C360` | `0x0002B760` | `player_consume_mouse_hold` | `high` | Consumes accumulated mouse hold/axis duration and recenters cursor for indices 0..1 |
| `0x0042C3F0` | `0x0002B7F0` | `player_clear_mouse_active_flags` | `medium` | Clear 10-entry active mouse state array at DAT_00634c70. |
| `0x0042C410` | `0x0002B810` | `player_reset_mouse_timers` | `high` | Resets all 5 10-entry mouse button/axis state and timer arrays at DAT_00634c70..d37 |
| `0x0042C460` | `0x0002B860` | `player_is_mouse_enabled` | `high` | Return whether mouse controller is enabled (*(int *)(this + 0xc) != 0). |
| `0x0042C560` | `0x0002B960` | `player_hide_cursor` | `high` | Hides Win32 cursor via ShowCursor(0) loop when cursor mode (*(this + 0x10)) is 1 |
| `0x0042C590` | `0x0002B990` | `player_show_cursor` | `high` | Shows Win32 cursor via ShowCursor(1) loop when cursor mode (*(this + 0x10)) is 1 |
| `0x0042C5C0` | `0x0002B9C0` | `player_toggle_cursor_mode` | `high` | Toggles cursor mode (*(this + 0x10)) between 0 and 1 via match_enter_arena_setup |
| `0x0042C5E0` | `0x0002B9E0` | `player_get_cursor_mode` | `high` | Returns current cursor mode flag (*(this + 0x10)) |
| `0x0042C5F0` | `0x0002B9F0` | `player_set_cursor_pos` | `high` | Sets Win32 cursor position via SetCursorPos(x, y) and returns 0 |
| `0x0042FA80` | `0x0002EE80` | `player_handle_death` | `verified_seed` | Handle local player death |
| `0x00432BB0` | `0x00031FB0` | `player_damage_hp` | `high` | Apply HP damage (param_2 * 100) to g_local_char and trigger player_handle_death if <= 0 |
| `0x00432C50` | `0x00032050` | `player_drain_breath` | `high` | Drain breath (param_2 * 100) from g_local_char->cur_breath clamped at 0 |
| `0x00433500` | `0x00032900` | `player_apply_elemental_shield` | `high` | Reduce incoming player damage by elemental shield level via player_get_status_effect (0x00456A60) |
| `0x004337D0` | `0x00032BD0` | `player_spawn_actor` | `high` | Allocate and register local player actor from g_player_ctx |
| `0x00435A50` | `0x00034E50` | `player_godzilla_grow` | `verified_seed` | Grow local Baby Godzilla to next stage (+50 HP, full heal/breath, scale) |
| `0x00435D90` | `0x00035190` | `player_godzilla_escape` | `verified_seed` | Trigger local Stage 3 Baby Godzilla Escape NYC: __cdecl int(void) |
| `0x004420D0` | `0x000414D0` | `player_update` | `high` | Per-frame local player update: movement, camera, regen, triggers, and actions |
| `0x004435E0` | `0x000429E0` | `player_update_motion_sync` | `high` | Updates player motion flags, runs tile pushout, and syncs actor state |
| `0x00443AC0` | `0x00042EC0` | `player_pushout_tiles` | `high` | Nudges player XY by +/-8 units out of overlapping floor/ceiling tiles |
| `0x00443B70` | `0x00042F70` | `player_check_tile_fit` | `high` | Checks if player fits vertically at (x,y): 1=floor hit, 4=ceil hit, 0=ok |
| `0x00443CB0` | `0x000430B0` | `player_sub_grid_stamp` | `medium` | Subtracts 32x32 kernel DAT_008b8138 from 512x512 grid DAT_008c0d48 |
| `0x00443DB0` | `0x000431B0` | `player_add_grid_stamp` | `medium` | Adds 32x32 kernel DAT_008b8138 to 512x512 grid DAT_008c0d48 |
| `0x00443EA0` | `0x000432A0` | `player_update_env_zones` | `high` | Finds nearest actor/tile/box zone for player and updates loop/region sounds |
| `0x00444190` | `0x00043590` | `player_select_spell_slot` | `high` | Selects spell/weapon slot 0..9 (or clears if <0) in player_ctx |
| `0x00444280` | `0x00043680` | `player_reset_vitals` | `high` | Clears player dead flag and resets cur_hp, max_hp, cur_breath, cur_stamina |
| `0x00444570` | `0x00043970` | `player_assign_slot_spell` | `high` | Assigns selected category spell to active player hotbar slot and equips it |
| `0x00444650` | `0x00043A50` | `player_update_move_params` | `high` | Computes player movement mode, speed limits, eye height, and terrain slowdown |
| `0x00444D50` | `0x00044150` | `player_update_fwd_vel` | `high` | Updates player forward/backward velocity and ladder-top dismount |
| `0x00444FF0` | `0x000443F0` | `player_move_forward` | `high` | Substeps player forward/back motion with thin, map, actor, and ladder hits |
| `0x004452C0` | `0x000446C0` | `player_move_strafe` | `high` | Substeps player lateral strafe movement with thin, map, and actor collisions |
| `0x00445500` | `0x00044900` | `player_update_vertical` | `high` | Updates player Z velocity, jump, ladder climb, gravity, landing, and ceil clamp |
| `0x00445AA0` | `0x00044EA0` | `player_update_turn_vel` | `high` | Updates player yaw angular velocity from turn inputs or target angle |
| `0x00445C30` | `0x00045030` | `player_apply_yaw` | `high` | Applies yaw angular velocity to player_ctx+0x38 wrapped to 0..4095 |
| `0x00445C90` | `0x00045090` | `player_move_detached_cam` | `high` | Updates detached camera position, yaw, pitch, and zoom from debug inputs |
| `0x00445FE0` | `0x000453E0` | `player_rotate_detached_cam` | `high` | Updates detached camera pitch and height/zoom from input offsets 0xfc..0x108 |
| `0x00446160` | `0x00045560` | `player_update_cam_angle` | `high` | Adjusts camera angle offset DAT_006f7480 (0..4095) from turn inputs +0xec/+0xf0 |
| `0x004461E0` | `0x000455E0` | `player_collide_thins` | `high` | Tests player against all g_thin_array entries; handles triggers and ladders |
| `0x004463D0` | `0x000457D0` | `player_collide_x` | `high` | Resolves player X-axis movement against map and actor collisions |
| `0x00446540` | `0x00045940` | `player_collide_y` | `high` | Resolves player Y-axis movement against map and actor collisions |
| `0x004466B0` | `0x00045AB0` | `player_collide_xy_diag` | `high` | Checks diagonal/joint XY clearance via 0x00441b50 and updates player_ctx XY |
| `0x004466F0` | `0x00045AF0` | `player_check_zones_and_pools` | `high` | Handles player actor touch hazards, bias pool capture, and zone spell triggers |
| `0x00446E70` | `0x00046270` | `player_sync_to_actor` | `high` | Copies local player_ctx position and yaw to linked g_actors[] entry |
| `0x004470D0` | `0x000464D0` | `player_regen_stats` | `verified_seed` | Per-frame stamina/breath/HP regeneration: __fastcall void(void *pctx, int dt_ms) |
| `0x00447250` | `0x00046650` | `player_get_breath_regen_div` | `high` | Getter returning g_regen_breath_div_sec |
| `0x00447260` | `0x00046660` | `player_respawn` | `high` | Respawns local player (checks EFNY death limit, resets vitals, syncs net) |
| `0x00447390` | `0x00046790` | `player_probe_thin_ahead` | `high` | Ray-probes 16 units ahead of player; returns thin index if hit type == 3 |
| `0x00447410` | `0x00046810` | `player_probe_actor_ahead` | `high` | Ray-probes 16 units ahead of player; returns actor idx if hit & flag 0x1ca |
| `0x00447F00` | `0x00047300` | `player_collect_pickup` | `high` | Process local player picking up item/ammo/fish actor and update char inventory |
| `0x004483E0` | `0x000477E0` | `player_check_fish_growth` | `verified_seed` | Check if local Baby Godzilla has enough colored fish to grow/escape |
| `0x00448430` | `0x00047830` | `player_check_surface_tile` | `high` | Checks if player stepped onto new surface tile in DAT_009e6c68 and plays SFX |
| `0x004484A0` | `0x000478A0` | `player_check_special_tile` | `high` | Handle player entering transport, pool, or shrine tiles in g_tile_flags |
| `0x004486B0` | `0x00047AB0` | `player_update_head_bob` | `high` | Updates player camera head-bob offset (+0x34) and surface footstep loop sound |
| `0x0044A2A0` | `0x000496A0` | `player_reset_local_state` | `high` | Resets local player context, char stats ("noname"), and score fields |
| `0x0044CF80` | `0x0004C380` | `player_spawn_at_droppoint` | `high` | Spawns player ctx at forced coords or random arena droppoint |
| `0x0044D690` | `0x0004CA90` | `player_assign_team` | `high` | Assigns local player team index (offset 0xd4) from role and arena rules |
| `0x004568E0` | `0x00055CE0` | `player_tick_status_effects` | `high` | Tick 30 player status effect timers, apply slot 5 bleeding damage, update overlay state |
| `0x00456A60` | `0x00055E60` | `player_get_status_effect` | `high` | Returns active status effect value on PlayerCtx with optional subtype filter |
| `0x00456AA0` | `0x00055EA0` | `player_clear_status_effect` | `high` | Clear a single status effect slot on player context and notify dependent state |
| `0x00456B50` | `0x00055F50` | `player_clear_all_effects` | `high` | Clear all 30 status effect slots on player context (called on death/reset) |

## `raycast` (2)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00454280` | `0x00053680` | `raycast_look_target` | `verified_seed` | Center-screen look raycast: __fastcall int(void *pctx, int *max_dist, int *out_hit_type, int a2, int a... |
| `0x00455080` | `0x00054480` | `raycast_fpu_to_int_5080` | `medium` | Computes FPU raycast value via x87 ops and converts to int with __ftol |

## `render` (149)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x004036B0` | `0x00002AB0` | `render_raycast_col_8bpp` | `high` | Raycast heightmap/terrain column rasterizer writing 8bpp pixels (stride 640) |
| `0x004039F0` | `0x00002DF0` | `render_raycast_col_16bpp` | `high` | Raycast heightmap/terrain column rasterizer writing 16bpp pixels (stride 640B) |
| `0x00403D35` | `0x00003135` | `render_raycast_col_16bpp_2row` | `high` | Raycast terrain column rasterizer writing 2 vertical 16bpp pixels per step |
| `0x004040DE` | `0x000034DE` | `render_raycast_col_40de` | `medium` | Raycast terrain column rasterizer variant writing 16-bit and 8-bit pixels |
| `0x00413B40` | `0x00012F40` | `render_draw_col_8bpp_3b40` | `high` | Software renderer 8bpp column rasterizer with lightmap LUT |
| `0x00413DDE` | `0x000131DE` | `render_flat_col_2b` | `medium` | Flat-plane raycast column blitter, 2B/px write, 4x unrolled |
| `0x00414080` | `0x00013480` | `render_flat_col_2b_2x` | `medium` | Flat-plane raycast column blitter, 2B/px doubled vertically |
| `0x00414258` | `0x00013658` | `render_flat_col_3b` | `medium` | Flat-plane raycast column blitter, 3B/px write, 2x unrolled |
| `0x0041440E` | `0x0001380E` | `render_terrain_col_2b` | `medium` | Heightmap raycast column blitter, 2B/px write, 4x unrolled |
| `0x00414850` | `0x00013C50` | `render_terrain_col_4b_4850` | `medium` | Heightmap raycast column blitter, 4B/px write (variant A) |
| `0x00414C86` | `0x00014086` | `render_terrain_col_4b_4c86` | `high` | Heightmap raycast column blitter, 4B/px write (called by render_draw_heightmap_col) |
| `0x004150C4` | `0x000144C4` | `render_terrain_col_1b` | `medium` | Heightmap raycast column blitter, 1B/px write |
| `0x004155F0` | `0x000149F0` | `render_terrain_col_2b_2x` | `medium` | Heightmap raycast column blitter, 2B/px doubled vertically |
| `0x00415BA8` | `0x00014FA8` | `render_terrain_col_3b` | `medium` | Heightmap raycast column blitter, 3B/px write |
| `0x00416E50` | `0x00016250` | `render_load_color_tables` | `high` | Loads color_tables lighting palettes and tran555/565.tra tables |
| `0x00417480` | `0x00016880` | `render_init_light_ptrs` | `high` | Populates DAT_005a3788 light-level row pointer table |
| `0x00417500` | `0x00016900` | `render_init_trig_tables` | `high` | Populates 4096-entry renderer trig and reciprocal lookup tables |
| `0x00417610` | `0x00016A10` | `render_init_viewport_tables` | `high` | Builds viewport pitch projection and ray-angle lookup tables |
| `0x004178F0` | `0x00016CF0` | `render_init_col_angles` | `high` | Builds 640-column atan ray angle table at viewport +0x54 |
| `0x00417960` | `0x00016D60` | `render_init_inv_trig_tables` | `high` | Builds reciprocal tables DAT_007753a8/7713a8 from g_cos/g_sin_table |
| `0x004179C0` | `0x00016DC0` | `render_load_grid_color_tables` | `high` | Loads grid color_tables entries 16+ into DAT_00559788 |
| `0x0042E920` | `0x0002DD20` | `render_collect_visible_actors` | `high` | Projects, frustum-culls, and depth-sorts visible actors into DAT_006b7df8 list. |
| `0x00433E20` | `0x00033220` | `render_check_actor_frustum` | `high` | Check fixed-point view-space coordinates against frustum bounds |
| `0x00433E60` | `0x00033260` | `render_calc_actor_floor_offset` | `high` | Compute actor height-above-floor sprite offsets field_0x1f8 and field_0x148 |
| `0x00434030` | `0x00033430` | `render_project_actor_bounds` | `high` | Project actor screen width, height, and X span (left/right) |
| `0x004341E0` | `0x000335E0` | `render_project_actor_attachments` | `high` | Project screen width and X bounds for up to 3 actor attachments |
| `0x00434370` | `0x00033770` | `render_project_actor_bar_span` | `high` | Project 36-unit wide screen X span for actor status bar at +0x7f584c |
| `0x004343D0` | `0x000337D0` | `render_project_actor_shadow_x` | `high` | Check actor floor shadow eligibility (0x98) and project field_0x96 X span |
| `0x004344A0` | `0x000338A0` | `render_project_actor_overlay_x` | `high` | Project field_0x9a overhead sprite width and screen X span at +0x7f5864 |
| `0x00434510` | `0x00033910` | `render_project_actor_subsprite_x` | `high` | Project secondary status sprite (0x60/0x66) screen X span and dimensions |
| `0x00434660` | `0x00033A60` | `render_project_actor_y` | `high` | Project actor main voxel or sprite screen Y bounds and step |
| `0x00434860` | `0x00033C60` | `render_project_attachments_y` | `high` | Project screen Y bounds and vertical steps for actor attachments |
| `0x00434A20` | `0x00033E20` | `render_init_actor_bar_y` | `high` | Set actor bar overlay vertical scale (0x10000) and height (10) at +0xf8/+0xfc |
| `0x00434A50` | `0x00033E50` | `render_project_actor_shadow_y` | `high` | Project field_0x96 ground shadow sprite screen Y at +0x100..0x108 |
| `0x00434B00` | `0x00033F00` | `render_project_actor_overlay_y` | `high` | Project field_0x9a overhead sprite Y above actor top (+0x10c..0x114) |
| `0x00434B50` | `0x00033F50` | `render_project_actor_subsprite_y` | `high` | Project secondary status sprite (0x60/0x66) screen Y coords at +0x128..0x144 |
| `0x00436340` | `0x00035740` | `render_scene_frame` | `high` | Main 3D software renderer/raycaster frame pass for viewport ctx |
| `0x00436820` | `0x00035C20` | `render_fix16_abs_mul` | `medium` | Multiply fixed-point values via math_fix16_mul and return absolute value |
| `0x00436860` | `0x00035C60` | `render_calc_col_ray_param` | `medium` | Compute per-column ray parameter via math_fix16_mul based on ray octant |
| `0x004368D0` | `0x00035CD0` | `render_lookup_top_y` | `high` | Lookup clamped screen Y above horizon from viewport LUT (+0xfb74) |
| `0x00436910` | `0x00035D10` | `render_lookup_top_y_alt` | `medium` | Lookup clamped screen Y above horizon from viewport LUT (+0xfb74) for transitions |
| `0x00436950` | `0x00035D50` | `render_lookup_bottom_y` | `high` | Lookup clamped screen Y below horizon from viewport LUT (+0x1fb74) |
| `0x00436990` | `0x00035D90` | `render_lookup_proj_y` | `high` | Lookup clamped projected screen Y from 16384-entry LUT at render_ctx+0x1fb74 |
| `0x004369D0` | `0x00035DD0` | `render_calc_pitch_horizon` | `high` | Computes horizon screen Y offset via fptan of camera pitch at ctx+0x24 |
| `0x00436A10` | `0x00035E10` | `render_queue_actors_for_col` | `high` | Queues visible actor body, aux, nametag, and overlay slices for ray column |
| `0x00436D30` | `0x00036130` | `render_queue_thins_for_col` | `high` | Collects, depth-sorts (up to 20), and queues thin walls along ray column |
| `0x00437290` | `0x00036690` | `render_get_tex_col_offset` | `high` | Computes texture column byte offset using u_mask and height_shift in 0x7c table |
| `0x004372B0` | `0x000366B0` | `render_get_thin_tex_col_offset` | `high` | Computes thin-wall texture column offset with scroll and optional horizontal flip |
| `0x00437310` | `0x00036710` | `render_get_tex_anim_frame` | `high` | Returns active animation frame texture index from texture descriptor table |
| `0x00437330` | `0x00036730` | `render_get_tex_frame_lod` | `high` | Return texture frame index with distance LOD check (>= 0x200) for alt frame |
| `0x00437390` | `0x00036790` | `render_init_map_table_ptrs` | `high` | Initializes 14 static map and render grid pointers in global render state |
| `0x00437420` | `0x00036820` | `render_draw_heightmap_col` | `high` | Draws heightmap vertical slice via render_terrain_col_4b_4c86 and returns pixel count |
| `0x004375C0` | `0x000369C0` | `render_emit_sloped_floor_span` | `high` | Clips sloped floor screen-Y span against DAT_006a7750 and enqueues to col list2 |
| `0x00437630` | `0x00036A30` | `render_emit_flat_span` | `high` | Clips flat floor/ceiling span against DAT_006a7750 and enqueues to col list1 |
| `0x00437670` | `0x00036A70` | `render_noop_7670` | `medium` | No-op stub returning 0 in floor/ceiling transition branch |
| `0x00437680` | `0x00036A80` | `render_draw_portal_ceiling` | `high` | Sets portal ceiling palette/LUT and draws column via render_draw_ceiling_col |
| `0x00437700` | `0x00036B00` | `render_blit_tex_col_d878` | `high` | Calls render_blit_wall_col_2x_d878 and advances pixel counter DAT_006dee70 |
| `0x00437720` | `0x00036B20` | `render_draw_wall_col` | `high` | Computes scaled V-step and draws solid wall column via render_enqueue_span_list (0x0043B520) |
| `0x00437790` | `0x00036B90` | `render_blit_shaded_col` | `high` | Dispatches 2x/1x masked column blitter and adds DAT_006bae24 to pixel count |
| `0x004377D0` | `0x00036BD0` | `render_blit_pitched_shaded_col` | `high` | Adjusts V-step via math_fix16_mul and invokes render_blit_shaded_col |
| `0x00437830` | `0x00036C30` | `render_blit_pitched_trans_col` | `high` | Adjusts V-step via math_fix16_mul and invokes render_blit_trans_col |
| `0x00437890` | `0x00036C90` | `render_blit_trans_col` | `high` | Dispatches 2x/1x alpha-blended column blitter (fd69 or fe0e) |
| `0x004378A0` | `0x00036CA0` | `render_draw_flat_col_d82` | `high` | Draws flat floor/ceil column upward in 64-px chunks via render_blit_ceil_col_7d82 |
| `0x00437AE0` | `0x00036EE0` | `render_draw_flat_col_e49` | `high` | Draws 256px-plane column upward in 64-px chunks via render_blit_plane256_col_7e49 |
| `0x00437D20` | `0x00037120` | `render_draw_sloped_floor_col` | `high` | Draws sloped floor column upward in 16-px chunks interpolating Z via render_blit_ceil_col_7d82 (0x0049... |
| `0x00438000` | `0x00037400` | `render_draw_ceiling_col` | `high` | Draws ceiling column downward in 16-px chunks via blitter render_blit_floor_col_52fc (0x004952FC) |
| `0x00438260` | `0x00037660` | `render_flush_col_draw_queue` | `high` | Flushes deferred 0x24-byte column draw queue back-to-front (sprites, thins, voxels) |
| `0x004386C0` | `0x00037AC0` | `render_dda_step_next_edge` | `high` | Steps 2D DDA ray to next X and Y grid edges (full-tile or 1/8th sub-tile mode) |
| `0x004388F0` | `0x00037CF0` | `render_queue_actor_body_col` | `high` | Queues actor primary sprite or scaled voxel column slice into draw queue |
| `0x00438D00` | `0x00038100` | `render_queue_actor_aux_col` | `high` | Queues actor secondary sprite (field_0x60/0x94) column slice into draw queue |
| `0x00438FB0` | `0x000383B0` | `render_queue_actor_nametag_col` | `high` | Queues actor floating nametag column slice (type 2, team tint) into draw queue |
| `0x004390E0` | `0x000384E0` | `render_queue_actor_overlay4_col` | `high` | Queues actor overlay sprite (field_0x96/0x98, type 4) column slice into draw queue |
| `0x00439250` | `0x00038650` | `render_queue_actor_overlay5_col` | `high` | Queues actor overlay sprite (field_0x9a, type 5) column slice into draw queue |
| `0x004393B0` | `0x000387B0` | `render_unproject_screen_y_to_z` | `high` | Unprojects clipped screen Y back to 16.16 fixed-point world Z relative to cam Z |
| `0x004393E0` | `0x000387E0` | `render_calc_span_dist_at_y` | `medium` | Computes span distance/UV step at screen Y via math_fix16_mul |
| `0x00439410` | `0x00038810` | `render_copy_draw_queue_entry` | `high` | Copies a 0x24-byte draw queue entry from slot param_1-1 to slot param_1 |
| `0x00439430` | `0x00038830` | `render_step_floor_transition` | `high` | Handles floor height transitions, step-up lower walls, and floor span emission |
| `0x004397C0` | `0x00038BC0` | `render_step_ceiling_transition` | `high` | Handles ceiling transitions, upper walls, and queues up to 8 portal openings |
| `0x00439D00` | `0x00039100` | `render_advance_ray_x_edge` | `high` | Advances ray state across an X-grid tile edge and updates tile lighting/U coords |
| `0x00439E20` | `0x00039220` | `render_advance_ray_y_edge` | `high` | Advances ray state across a Y-grid tile edge and updates tile lighting/U coords |
| `0x00439F40` | `0x00039340` | `render_draw_tile_heightmap` | `high` | Renders tile heightmap slice via render_draw_heightmap_col and updates floor clip |
| `0x0043A000` | `0x00039400` | `render_cast_ray_col` | `high` | Main per-column raycaster loop traversing map tiles, actors, thins, and walls |
| `0x0043A5C0` | `0x000399C0` | `render_cast_portal_col` | `high` | Renders a queued upper-level portal opening for the current screen column |
| `0x0043A740` | `0x00039B40` | `render_dda_step_portal_edge` | `high` | Steps DDA ray to next X and Y edges in portal/upper-level pass |
| `0x0043A840` | `0x00039C40` | `render_step_portal_transition` | `high` | Processes portal floor/ceiling transitions, step walls, and portal ceiling spans |
| `0x0043AF60` | `0x0003A360` | `render_emit_portal_span` | `high` | Clips portal span against DAT_006a7750 and enqueues DAT_00692df0 to col list1 |
| `0x0043AFA0` | `0x0003A3A0` | `render_sample_grid1_z` | `high` | Samples 128x128 g_floor_height_grid at current ray tile and computes Z height |
| `0x0043B020` | `0x0003A420` | `render_sample_grid1_step_z` | `high` | Steps ray X by +/-0x10000 and samples g_floor_height_grid Z height |
| `0x0043B0E0` | `0x0003A4E0` | `render_sample_grid2_z` | `high` | Samples 128x128 grid DAT_009f1e68 at current ray tile and computes Z height |
| `0x0043B160` | `0x0003A560` | `render_sample_grid2_step_z` | `high` | Steps ray X/Y by +/-0x10000 and samples 128x128 grid DAT_009f1e68 Z height |
| `0x0043B220` | `0x0003A620` | `render_set_ray_origin` | `high` | Initializes ray origin DAT_006bae58/DAT_006dee74 using math_fix16_op2 and cam pos |
| `0x0043B290` | `0x0003A690` | `render_enqueue_col_list1` | `high` | Enqueues 20-byte column draw entry into DAT_00693718 list (max 4095) |
| `0x0043B310` | `0x0003A710` | `render_enqueue_col_list2` | `high` | Enqueues 32-byte sloped-floor entry into DAT_006a7de8 list (count DAT_006f7144) |
| `0x0043B3B0` | `0x0003A7B0` | `render_flush_col_list1` | `high` | Flushes DAT_00693718 column queue via render_draw_flat_col_d82 or _e49 |
| `0x0043B470` | `0x0003A870` | `render_flush_col_list2` | `high` | Flushes DAT_006a7de8 draw queue via render_draw_sloped_floor_col |
| `0x0043B520` | `0x0003A920` | `render_enqueue_span_list` | `high` | Enqueues 32-byte wall/span draw entry into DAT_006df130 list (max 0xbff) |
| `0x0043B5C0` | `0x0003A9C0` | `render_flush_span_list` | `high` | Flushes DAT_006df130 draw queue via render_blit_tex_col_d878 |
| `0x0043B630` | `0x0003AA30` | `render_set_player_tile_flags` | `high` | Sets bit 0x80 on nearby 128x128 tile flag arrays when player z < ceil_z |
| `0x0043B840` | `0x0003AC40` | `render_clear_player_tile_flags` | `high` | Clears bit 0x80 on nearby 128x128 tile flag arrays when player z < ceil_z |
| `0x0043BA70` | `0x0003AE70` | `render_enqueue_pixel_pair` | `high` | Enqueues (y, x) coordinate pair into DAT_00693570 list (max 99) |
| `0x0043BAA0` | `0x0003AEA0` | `render_enqueue_blit_span` | `high` | Enqueues 3-short blit span entry into DAT_006deed0 list (max 99) |
| `0x0043BAE0` | `0x0003AEE0` | `render_flush_blit_spans` | `high` | Flushes DAT_006deed0 span list to 640px buffer via render_shade_col_2x_fca2 |
| `0x0043BB50` | `0x0003AF50` | `render_flush_pixel_pairs` | `high` | Writes 2-pixel markers from DAT_00693570 list into 640px buffer DAT_006a7dbc |
| `0x0043BBC0` | `0x0003AFC0` | `render_clip_span_list` | `high` | Trims or drops trailing entries in DAT_006df130 queue matching X above Y |
| `0x0043BC20` | `0x0003B020` | `render_clip_col_list1` | `high` | Trims or drops trailing entries in DAT_00693718 queue matching X above Y |
| `0x0043BC70` | `0x0003B070` | `render_clip_and_queue_edge` | `high` | Clips column/span queues to viewport bounds and enqueues edge spans |
| `0x0044A4B0` | `0x000498B0` | `render_init_viewport_bounds` | `high` | Initializes default 640x320 main 3D viewport dimension globals |
| `0x0044A570` | `0x00049970` | `render_update_viewport_frame` | `high` | Updates 3D viewport bounds from border setting and redraws frame |
| `0x0044D740` | `0x0004CB40` | `render_reset_column_clip_bounds` | `high` | Resets 640-entry per-column top/bottom render clip arrays to viewport |
| `0x0044D770` | `0x0004CB70` | `render_update_camera_view` | `high` | Updates camera/viewport position and orientation for view modes 0,1,5,6,7 |
| `0x0044E350` | `0x0004D750` | `render_set_camera_viewport` | `high` | Sets viewport rect, dimensions, and center on a camera/view struct |
| `0x0044E3B0` | `0x0004D7B0` | `render_init_pip_camera` | `high` | Initializes secondary/PiP camera viewport (slot 1 or 2) and activates it |
| `0x0044E560` | `0x0004D960` | `render_alloc_camera_views` | `high` | Allocates and zeroes camera/view state structs in 0x006f82e8..0x006f8300 |
| `0x0044E590` | `0x0004D990` | `render_free_camera_views` | `high` | Frees camera/view state structs in 0x006f82e8..0x006f8300 |
| `0x00450C18` | `0x00050018` | `render_blit_col_dword` | `high` | Blit vertical 4-byte column from 512-stride texture to framebuffer |
| `0x00450C59` | `0x00050059` | `render_blit_col_dword_2x` | `high` | Blit vertically doubled 4-byte column from 512-stride texture to framebuffer |
| `0x00450CA0` | `0x000500A0` | `render_blit_col_word_wrap` | `high` | Blit vertical 2-byte column with 0x3ffff wrapping mask to framebuffer |
| `0x00450CE3` | `0x000500E3` | `render_blit_col_dword_wrap` | `high` | Blit vertical 4-byte column with 0x7ffff wrapping mask to framebuffer |
| `0x00450D24` | `0x00050124` | `render_blit_col_3byte` | `medium` | Blits vertical 3-byte column from 512-stride texture to 320-short framebuffer |
| `0x00458470` | `0x00057870` | `render_cull_thin_walls` | `high` | Transform, frustum-cull, and collect visible g_thin_array indices for 3D renderer |
| `0x004588E0` | `0x00057CE0` | `render_thin_calc_depth` | `high` | Computes clamped 16.16 depth/step for projected thin wall column |
| `0x00458970` | `0x00057D70` | `render_project_x_ftol` | `medium` | Projects X coordinate via x87 FPU and __ftol for actor/thin-wall culling |
| `0x00458A30` | `0x00057E30` | `render_thin_delta_ftol` | `medium` | Computes thin wall delta (0x1c - 0x14) via x87 FPU and __ftol for col queue |
| `0x00469C20` | `0x00069020` | `render_build_light_falloff_lut` | `high` | Build 32x32 radial light intensity LUT (0..32) at 0x008B7D28 |
| `0x00469EB0` | `0x000692B0` | `render_init_lookup_tables` | `high` | Precompute 64x64 renderer and projection lookup tables at 0x00972408 |
| `0x0046CDE0` | `0x0006C1E0` | `render_load_system_textures` | `high` | Loads world textures (wbits, hbits) from system.dat into texture table |
| `0x004711C0` | `0x000705C0` | `render_walk_tex_pages_11c0` | `low` | Walks active texture entries by 4KB page count and pushes to 0x00a06190 ring |
| `0x00471220` | `0x00070620` | `render_push_ring_slot_1220` | `medium` | Pushes ECX value into 17-slot ring buffer at 0x00a06190 (index DAT_00a061d4) |
| `0x0048F000` | `0x0008E200` | `render_smc_blit_clipped_f000` | `medium` | SMC rasterizer dispatcher (slot 9000) with rect clip and z-step; patches 00a0a000..00a0a329 |
| `0x0048F3B4` | `0x0008E5B4` | `render_smc_blit_fp_clipped_f3b4` | `medium` | SMC rasterizer dispatcher (slot 9000) with 8.8 fixed-pt rect clip; patches 00a0a3a4..00a0a642 |
| `0x0048F6F0` | `0x0008E8F0` | `render_smc_blit_f6f0` | `medium` | Unclipped SMC rasterizer dispatcher (slot 9010) with param_5<<8; patches 00a0a6b0..00a0a905 |
| `0x0048F9C4` | `0x0008EBC4` | `render_smc_blit_alt_f9c4` | `medium` | Unclipped SMC rasterizer dispatcher (slot 9010) using DAT_004abf60; patches 00a0a951..00a0ab2e |
| `0x0048FBD0` | `0x0008EDD0` | `render_smc_blit_clipped_fbd0` | `medium` | SMC rasterizer dispatcher (slot 9020) with rect clip and z-step; patches 00a0ab70..00a0ae99 |
| `0x004952FC` | `0x000940FC` | `render_blit_floor_col_52fc` | `high` | Downward 2x-wide column blitter sampling 128x128 tiles on 512x512 map with +0x400 light table |
| `0x00497D82` | `0x00096B82` | `render_blit_ceil_col_7d82` | `high` | Upward 2x-wide column blitter sampling 64x64 tiles (+0x100 ID offset) on 512x512 map with light table |
| `0x00497E49` | `0x00096C49` | `render_blit_plane256_col_7e49` | `high` | Upward 2x-wide column blitter sampling 256x256 texture plane with constant light level DAT_006bae14 |
| `0x0049D878` | `0x0009C678` | `render_blit_wall_col_2x_d878` | `high` | Opaque 2x-wide textured wall column blitter stepping upward with 16.16 V-coord and light table |
| `0x0049DA71` | `0x0009C871` | `render_blit_masked_col_1x_da71` | `high` | Masked (index 0 transparent) 1x-wide textured column blitter stepping upward with light table |
| `0x0049DBCC` | `0x0009C9CC` | `render_blit_masked_col_2x_dbcc` | `high` | Masked (index 0 transparent) 2x-wide textured column blitter stepping upward with light table |
| `0x0049DC78` | `0x0009CA78` | `render_blit_raw16_col_dc78` | `high` | Unscaled 1:1 masked (-1 transparent) 16bpp pixel column blitter stepping upward |
| `0x0049DCC6` | `0x0009CAC6` | `render_dda_subgrid_x_dcc6` | `high` | X-axis DDA raymarch on 8x8 sub-grid DAT_00693700 outputting hit coords to DAT_006a7740/44 |
| `0x0049DD48` | `0x0009CB48` | `render_dda_subgrid_y_dd48` | `high` | Y-axis DDA raymarch on 8x8 sub-grid DAT_00693700 outputting hit coords to DAT_006dee8c/90 |
| `0x0049DDCA` | `0x0009CBCA` | `render_dda_map_x_ddca` | `high` | X-axis DDA raymarch on 128x128 map grid DAT_00692608 outputting hit to DAT_006a7740/44 |
| `0x0049DE49` | `0x0009CC49` | `render_dda_map_y_de49` | `high` | Y-axis DDA raymarch on 128x128 map grid DAT_00692608 outputting hit to DAT_006dee8c/90 |
| `0x0049DEC8` | `0x0009CCC8` | `render_dda_map_x_dec8` | `high` | X-axis DDA raymarch on 128x128 map grid DAT_00692608 (called by render_dda_step_portal_edge (0x0043A740)) |
| `0x0049DF47` | `0x0009CD47` | `render_dda_map_y_df47` | `high` | Y-axis DDA raymarch on 128x128 map grid DAT_00692608 (called by render_dda_step_portal_edge (0x0043A740)) |
| `0x0049FCA2` | `0x0009EAA2` | `render_shade_col_2x_fca2` | `high` | Remap existing 16bpp column pixels via 64KB LUT DAT_00693710 and light level _DAT_006a7ddc (2x wide) |
| `0x0049FD69` | `0x0009EB69` | `render_alpha_col_2x_fd69` | `high` | Translucent/shadow-mapped 2x-wide column blitter modulating framebuffer pixels by (0x20 - tex&0x1f) |
| `0x0049FE0E` | `0x0009EC0E` | `render_alpha_col_1x_fe0e` | `high` | Translucent/shadow-mapped 1x-wide column blitter modulating framebuffer pixels by (0x20 - tex&0x1f) |

## `reporter` (8)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00447860` | `0x00046C60` | `reporter_acquire_target` | `verified_seed` | Reporter Acquire Target raycast & lock-on: __cdecl int(void) |
| `0x00447940` | `0x00046D40` | `reporter_cam_update` | `verified_seed` | Update ReporterCam target tracking |
| `0x00447C10` | `0x00047010` | `reporter_update_cam_targets` | `high` | Update camera/filmed actor indices in viewport struct and validate Reporter target |
| `0x00447D20` | `0x00047120` | `reporter_validate_target` | `verified_seed` | Per-frame validation of Reporter filmed target (<=512 Chebyshev) |
| `0x00450580` | `0x0004F980` | `reporter_draw_cam_status` | `high` | Draw active ReporterCam and filming target status text on HUD |
| `0x004507A0` | `0x0004FBA0` | `reporter_preview_init` | `high` | Initializes ReporterCam arena preview, grid level, PIP camera, and viewport rect |
| `0x004508C0` | `0x0004FCC0` | `reporter_preview_update` | `high` | Update ReporterCam preview frame and render camera/target label |
| `0x00450A40` | `0x0004FE40` | `reporter_preview_shutdown` | `high` | Shuts down ReporterCam preview actor, camera views, and level data |

## `roster` (20)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x0040B430` | `0x0000A830` | `roster_get_active_by_row` | `high` | Maps lobby player list row index to active g_live_roster index or -1. |
| `0x0040C3E0` | `0x0000B7E0` | `roster_build_id_bitmask` | `high` | Build 256-bit mask of active roster player IDs (field_0x42 != 0) |
| `0x00412560` | `0x00011960` | `roster_build_squad_list` | `high` | Builds active squad/team list at 0x004d41b8 from g_live_roster |
| `0x004126E0` | `0x00011AE0` | `roster_find_squad` | `high` | Finds 1-based index of squad name in 0x004d41b8 list, or 0 |
| `0x0041EE60` | `0x0001E260` | `roster_find_by_player_id` | `verified_seed` | Look up player_id in g_live_roster[] |
| `0x0041EE90` | `0x0001E290` | `roster_find_summary_by_id` | `high` | Look up player_id in g_summary_roster[] (returns slot or 0) |
| `0x0041EF40` | `0x0001E340` | `roster_has_player_id` | `high` | Return 1 if player_id exists in g_live_roster[], else 0 |
| `0x00422BA0` | `0x00021FA0` | `roster_set_squad` | `high` | Update g_live_roster[slot].squad and field_0x78 for a player ID |
| `0x00424B20` | `0x00023F20` | `roster_clear_all` | `high` | Clear g_live_roster[] entries (id = -1) and reset g_max_player_idx |
| `0x00424C70` | `0x00024070` | `roster_add_or_update_player` | `high` | Add or re-add player to g_live_roster[] and update g_max_player_idx |
| `0x004251B0` | `0x000245B0` | `roster_add_lobby_table` | `high` | Add or replace lobby table entry in table list (0x7412d8) |
| `0x00425320` | `0x00024720` | `roster_add_fireteam` | `high` | Add or replace fireteam entry in fireteam table (0x752e08) |
| `0x004254E0` | `0x000248E0` | `roster_remove_player` | `high` | Remove player by ID from g_live_roster[] and recompute g_max_player_idx |
| `0x004255C0` | `0x000249C0` | `roster_remove_lobby_table` | `high` | Remove lobby table entry by ID from table list (0x7412d8) |
| `0x00425600` | `0x00024A00` | `roster_remove_fireteam` | `high` | Clear and remove fireteam entry by ID from fireteam table (0x752e08) |
| `0x004256B0` | `0x00024AB0` | `roster_set_player_field_2a` | `high` | Set 16-bit field_0x2a for matching player ID in g_live_roster[] |
| `0x004268E0` | `0x00025CE0` | `roster_prune_timed_out_players` | `high` | Remove players and actors inactive for >30s from roster and world |
| `0x00428D40` | `0x00028140` | `roster_count_enemies_zone_14` | `high` | Count alive non-team players in earthblood zone (g_tile_flags == param_2 + 0x14). |
| `0x00428DE0` | `0x000281E0` | `roster_count_enemies_zone_32` | `high` | Count alive non-team players in shrine zone (g_tile_flags == param_2 + 0x32). |
| `0x0042AD30` | `0x0002A130` | `roster_find_by_name_or_id` | `high` | Resolves '#id' or player name prefix against g_live_roster[1..g_max_player_idx] |

## `score` (3)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00426AE0` | `0x00025EE0` | `score_award_points` | `verified_seed` | Award session score/XP points to local player: __fastcall void(int pts) |
| `0x0044EC30` | `0x0004E030` | `score_reset_match_stats` | `high` | Resets per-match player/score counters in g_player_ctx and g_score_ptr |
| `0x0044ECE0` | `0x0004E0E0` | `score_commit_match_xp` | `high` | Adds match XP (g_score_ptr+0x84) into total XP (g_score_ptr+0x7c) |

## `snd` (30)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x0042CF60` | `0x0002C360` | `snd_miles_init` | `high` | Initializes Miles Sound System, opens waveOut (22050Hz), allocates sample handles. |
| `0x0042D150` | `0x0002C550` | `snd_miles_shutdown` | `high` | Frees loaded sound/music buffers via AIL_mem_free_lock, releases handles, shuts down AIL. |
| `0x0042D250` | `0x0002C650` | `snd_load_sound` | `high` | Loads sound slot (<500) using winsound%02d config lookup and AIL_file_read. |
| `0x0042D3A0` | `0x0002C7A0` | `snd_load_music` | `high` | Loads music slot (<20) using music%02d config lookup and AIL_file_read. |
| `0x0042D4E0` | `0x0002C8E0` | `snd_load_all_sounds` | `high` | Reads numsounds config value and loads each sound slot via snd_load_sound. |
| `0x0042D560` | `0x0002C960` | `snd_unload_music` | `high` | Frees AIL_mem_free_lock buffer for music slot and clears loaded state. |
| `0x0042D5D0` | `0x0002C9D0` | `snd_find_free_sample` | `high` | Scans Miles sample handles for an idle slot (AIL_sample_status == 2). |
| `0x0042D610` | `0x0002CA10` | `snd_find_playing_sound` | `high` | Finds active Miles sample handle currently playing sound index param_1. |
| `0x0042D680` | `0x0002CA80` | `snd_play_sound` | `high` | Plays Miles sound with volume, pan, optional duplicate stop, and EOS callback. |
| `0x0042D7D0` | `0x0002CBD0` | `snd_change_volume` | `high` | Updates volume user_data slot (2) for active Miles sound index param_1. |
| `0x0042D860` | `0x0002CC60` | `snd_play_music` | `high` | Plays Miles music slot on handle DAT_006483d0 at volume 0x28 with optional EOS loop. |
| `0x0042DA20` | `0x0002CE20` | `snd_is_music_playing` | `high` | Queries DAT_006483d0 status and returns true if music sample is not stopped. |
| `0x0042DA90` | `0x0002CE90` | `snd_play_sound_unique` | `high` | Wrapper calling snd_play_sound with duplicate-stop flag enabled. |
| `0x0042DAA0` | `0x0002CEA0` | `snd_stop_sound` | `high` | Stops all active Miles sample handles playing sound index param_1. |
| `0x0042DB80` | `0x0002CF80` | `snd_stop_music` | `high` | Stops Miles music sample DAT_006483d0 if its user_data slot 1 matches param_1. |
| `0x0042DC50` | `0x0002D050` | `snd_set_state` | `medium` | Set global Miles audio state variable _DAT_006484e4. |
| `0x00462F40` | `0x00062340` | `snd_update_music_playlist` | `high` | Load, cycle, or unload 3-track random MSS32 music playlist |
| `0x004630F0` | `0x000624F0` | `snd_set_music_track` | `high` | Switch active MSS32 music track if audio enabled and track ID changed |
| `0x00463140` | `0x00062540` | `snd_stop_music_track` | `high` | Stop active MSS32 music track if playing and clear DAT_007c4ecc |
| `0x00463160` | `0x00062560` | `snd_init_audio` | `high` | Initialize MSS32 Miles audio, load sounds, and set audio state to 2 |
| `0x00463190` | `0x00062590` | `snd_stub_return_one_3190` | `low` | Audio wrapper stub unconditionally returning 1 |
| `0x004631B0` | `0x000625B0` | `snd_set_loop_sound` | `high` | Start, switch, or stop looping MSS32 sound slot DAT_007c4ec4 |
| `0x00463220` | `0x00062620` | `snd_play_sound_region` | `high` | Start or update ambient soundregion[param_1] playback |
| `0x00463270` | `0x00062670` | `snd_stop_sound_region` | `high` | Stop ambient soundregion[param_1] playback and clear active flag |
| `0x004632B0` | `0x000626B0` | `snd_play_spatial_sfx` | `high` | Play positional SFX attenuated by Chebyshev distance to g_player_ctx |
| `0x00463330` | `0x00062730` | `snd_play_sfx` | `high` | Play sound effect sample via snd_play_sound if audio active |
| `0x00463350` | `0x00062750` | `snd_play_channel_loop` | `high` | Play looping sound on channel slot param_3 if sample ID changed |
| `0x004633A0` | `0x000627A0` | `snd_stop_channel_loop` | `high` | Stop looping sound channel slot param_1 (or all 10 slots if -1) |
| `0x004633F0` | `0x000627F0` | `snd_stop_all_loops` | `high` | Stop all active looping sounds and channel slots when audio is active |
| `0x00463440` | `0x00062840` | `snd_set_audio_state` | `high` | Set audio state flag if already initialized (nonzero), returning 0 or 1 |

## `spell` (24)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00451BC0` | `0x00050FC0` | `spell_player_cast` | `high` | Check spell cost, invoke g_spells_table vtable[0], deduct breath/mana, set cooldown |
| `0x00451D90` | `0x00051190` | `spell_load_data` | `high` | Load spell data from spell.dat or fallback binary loader |
| `0x00451E10` | `0x00051210` | `spell_init_player_proj` | `medium` | Initializes projectile actor position, velocity, and clamped Z from player ctx |
| `0x00452020` | `0x00051420` | `spell_init_actor_proj` | `medium` | Initializes projectile actor position and velocity relative to source actor |
| `0x00452FF0` | `0x000523F0` | `spell_roll_saving_throw` | `high` | Roll saving throw against spell using range, role, and level modifiers |
| `0x00453430` | `0x00052830` | `spell_add_player_effect` | `high` | Allocate world-effect slot from spell and player context and sync in net mode |
| `0x00453780` | `0x00052B80` | `spell_add_actor_effect` | `high` | Allocate world-effect slot from spell and source actor |
| `0x00456110` | `0x00055510` | `spell_apply_player_effect` | `high` | Apply spell effect slot to player context (resurrect, heal, callback) |
| `0x00456400` | `0x00055800` | `spell_apply_chain_effect` | `high` | Apply chain spell effect slot to player context (effect 5, heal, resurrect) |
| `0x00456B70` | `0x00055F70` | `spell_heal_local_player_6b70` | `medium` | Spell method: rolls heal in [0x60..0x64]*100 and adds to g_local_char->cur_hp |
| `0x00456DA0` | `0x000561A0` | `spell_heal_local_player_6da0` | `medium` | Spell method: rolls heal in [0x60..0x64]*100 and adds to g_local_char->cur_hp |
| `0x00456E20` | `0x00056220` | `spell_heal_actor` | `medium` | Spell method: rolls heal in [0x60..0x64] and adds to g_actors[idx].cur_hits |
| `0x00457000` | `0x00056400` | `spell_tick_bolt_effects` | `high` | Tick active bolt world effects (type 1): move source, spawn segments, apply hits |
| `0x00457270` | `0x00056670` | `spell_end_bolt_effect` | `high` | Finish active bolt effect and clear player/actor leap-bolt movement state |
| `0x004572E0` | `0x000566E0` | `spell_spawn_bolt_segment` | `high` | Allocate and register an interpolated bolt segment actor along active bolt path |
| `0x00457580` | `0x00056980` | `spell_move_bolt_source` | `high` | MoveBoltSourceObject: move caster actor/player along parabolic bolt leap trajectory |
| `0x00457850` | `0x00056C50` | `spell_apply_bolt_hit` | `high` | Apply bolt spell hit damage to player, actor, or thin wall and run death/hit effects |
| `0x00457CA0` | `0x000570A0` | `spell_do_object_hit_effect` | `high` | DoObjectHitEffect: trigger impact visual/status effect between bolt source and target |
| `0x00457DB0` | `0x000571B0` | `spell_check_cast_collision` | `high` | Ray-step cast distance check against map Z, actor hitboxes, and thin walls |
| `0x00458310` | `0x00057710` | `spell_validate_bolt_effect` | `high` | Validate bolt world effect entry (null ptr, type==6 BOLT, period>0, max_range>0) |
| `0x00465E40` | `0x00065240` | `spell_load_spells` | `high` | Load spell definitions from INI into g_spells_table[] with vtables |
| `0x00468DE0` | `0x000681E0` | `spell_dump_spells_txt` | `high` | Dump loaded g_spells_table[] entries by category to spells.txt |
| `0x0046E2D0` | `0x0006D6D0` | `spell_load_spellfile` | `high` | Loads SpellObj entries from spell file with checksum and version checks |
| `0x0046FBC0` | `0x0006EFC0` | `spell_io_spellfile_fbc0` | `medium` | Reads or writes SpellObj entries and checksum via file I/O in spell_load_data |

## `sprite` (70)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00401CF0` | `0x000010F0` | `sprite_font_array_ctor` | `high` | Static ctor for 10-element PCX font sprite array at 0x004c6830 |
| `0x00401D10` | `0x00001110` | `sprite_font_array_atexit` | `high` | Register atexit destructor 0x00401d20 for font sprite array |
| `0x00404450` | `0x00003850` | `sprite_global_ctor_4450` | `high` | Static initializer constructing global PCX sprite via sprite_pcx_init |
| `0x00404460` | `0x00003860` | `sprite_global_atexit_4460` | `high` | Register atexit destructor 0x00404470 for global PCX sprite |
| `0x00404490` | `0x00003890` | `sprite_global_ctor_4490` | `high` | Static initializer constructing global PCX sprite via sprite_pcx_init |
| `0x004044A0` | `0x000038A0` | `sprite_global_atexit_44a0` | `high` | Register atexit destructor 0x004044b0 for global PCX sprite |
| `0x004044D0` | `0x000038D0` | `sprite_global_ctor_44d0` | `high` | Static initializer constructing global PCX sprite via sprite_pcx_init |
| `0x004044E0` | `0x000038E0` | `sprite_global_atexit_44e0` | `high` | Register atexit destructor 0x004044f0 for global PCX sprite |
| `0x00404510` | `0x00003910` | `sprite_global_ctor_4510` | `high` | Static initializer constructing global PCX sprite via sprite_pcx_init |
| `0x00404520` | `0x00003920` | `sprite_global_atexit_4520` | `high` | Register atexit destructor 0x00404530 for global PCX sprite |
| `0x00404550` | `0x00003950` | `sprite_global_ctor_4550` | `high` | Static initializer constructing global PCX sprite via sprite_pcx_init |
| `0x00404560` | `0x00003960` | `sprite_global_atexit_4560` | `high` | Register atexit destructor 0x00404570 for global PCX sprite |
| `0x00404590` | `0x00003990` | `sprite_global_ctor_4590` | `high` | Static initializer constructing global PCX sprite via sprite_pcx_init |
| `0x004045A0` | `0x000039A0` | `sprite_global_atexit_45a0` | `high` | Register atexit destructor 0x004045b0 for global PCX sprite |
| `0x004129A0` | `0x00011DA0` | `sprite_load_map_pcx` | `high` | Loads %s_map.pcx sprite asset |
| `0x00412F20` | `0x00012320` | `sprite_load_charport_pcx` | `high` | Loads charport.pcx character portrait asset |
| `0x00412F50` | `0x00012350` | `sprite_unload_charport_pcx` | `high` | Unloads charport.pcx character portrait asset |
| `0x00412F60` | `0x00012360` | `sprite_load_play_tiles_pcx` | `high` | Loads screens\\play\\tile0.pcx 3 times |
| `0x00412FB0` | `0x000123B0` | `sprite_unload_play_tiles_pcx` | `high` | Unloads 3 play tile PCX assets |
| `0x00412FE0` | `0x000123E0` | `sprite_blit_button_64x17` | `high` | Blits 64x17 two-state button sprite to 16bpp surface |
| `0x00413060` | `0x00012460` | `sprite_blit_keyed_64x16` | `high` | Blits color-keyed 64x16 sprite from 192px sheet to 16bpp surface |
| `0x004130E0` | `0x000124E0` | `sprite_blit_icon_20x8` | `high` | Blits 20x8 icon sprite (slots 0-5, keyed on 5) to 16bpp surface |
| `0x004160F0` | `0x000154F0` | `sprite_get_frame_width` | `high` | Returns frame width byte from sprite +0x1b8 array |
| `0x00416110` | `0x00015510` | `sprite_get_frame_offset` | `high` | Returns signed char frame offset from sprite +0x1bc array |
| `0x00416130` | `0x00015530` | `sprite_get_frame_col_base` | `high` | Returns starting column index from sprite +0x1b0 array |
| `0x00416140` | `0x00015540` | `sprite_get_col_offset` | `high` | Returns packed column byte offset (+0x1ac u16 or +0x1a8 u32) |
| `0x00416180` | `0x00015580` | `sprite_get_col_len` | `high` | Returns packed column pixel run length (next minus current offset) |
| `0x004161D0` | `0x000155D0` | `sprite_draw_directional` | `high` | Draws 5- or 8-angle directional sprite frame to DAT_00742190 |
| `0x004164C0` | `0x000158C0` | `sprite_draw_col_packed` | `high` | Draws column-packed sprite with optional alpha blend to DAT_00742190 |
| `0x004166B0` | `0x00015AB0` | `sprite_packed_ctor` | `medium` | Derived packed-sprite constructor calling sprite_pcx_init |
| `0x004166C0` | `0x00015AC0` | `sprite_packed_dtor` | `high` | Packed-sprite destructor freeing +0x19c..+0x1bc buffers and base dtor |
| `0x0041AF90` | `0x0001A390` | `sprite_load_pcx_mode2` | `high` | Loads PCX image with mode 2 via sprite_pcx_load, exiting on failure |
| `0x0041B010` | `0x0001A410` | `sprite_load_pcx_mode0` | `high` | Loads PCX image with mode 0 and resets palette via sprite_pcx_to_hicolor |
| `0x0041B050` | `0x0001A450` | `sprite_release_pcx` | `high` | Calls sprite_pcx_free and returns 1 |
| `0x0041B070` | `0x0001A470` | `sprite_load_backgrnd_pcx` | `high` | Loads %sbackgrnd.pcx with mode 0 and applies palette/fade parameters |
| `0x0041B0D0` | `0x0001A4D0` | `sprite_save_screen_rect` | `high` | Allocates +0x484 buffer and saves a (x,y,w,h) 16bpp rect from +0x5b8 backbuffer |
| `0x0041B190` | `0x0001A590` | `sprite_free_saved_rect` | `high` | Frees saved screen rect buffer at +0x484 and clears pointer |
| `0x0041B1B0` | `0x0001A5B0` | `sprite_restore_screen_rect` | `high` | Restores saved 16bpp rect from +0x484 back into +0x5b8 backbuffer |
| `0x0041B220` | `0x0001A620` | `sprite_draw_hline_band` | `high` | Draws a horizontal 16bpp color band from x1 to x2 of given thickness into +0x5b8 |
| `0x0041B290` | `0x0001A690` | `sprite_draw_vline_band` | `high` | Draws a vertical 16bpp color band from y1 to y2 of given width into +0x5b8 |
| `0x0041B300` | `0x0001A700` | `sprite_fill_rect` | `high` | Fills a solid 16bpp rectangle (x,y,w,h) in +0x5b8 backbuffer |
| `0x0041B370` | `0x0001A770` | `sprite_or_rect_mask` | `high` | Bitwise-ORs a 16bpp mask over a rect in +0x5b8 backbuffer |
| `0x0041B3C0` | `0x0001A7C0` | `sprite_blit_rect_keyed` | `high` | Blits a (w,h) 16bpp sprite rect left-to-right with color-key 0 transparency |
| `0x0041B460` | `0x0001A860` | `sprite_blit_rect_keyed_rtl` | `high` | Blits a (w,h) 16bpp sprite rect right-to-left with color-key 0 transparency |
| `0x0041B520` | `0x0001A920` | `sprite_tile_pattern_128` | `high` | Tiles a 128x128 8-bit or 16-bit pattern into a (x,y,w,h) rect in +0x5b8 |
| `0x0041B660` | `0x0001AA60` | `sprite_blit_bg_region` | `high` | Copies a (x,y,w,h) region from loaded background image into +0x5b8 backbuffer |
| `0x0041BA00` | `0x0001AE00` | `sprite_draw_rect_outline` | `high` | Draws a 16bpp rectangular outline of given border thickness around (x,y,w,h) |
| `0x0041BBB0` | `0x0001AFB0` | `sprite_blit` | `high` | Blits full loaded 16bpp sprite to (x,y) in +0x5b8, opaque or color-key 0 |
| `0x0041BCE0` | `0x0001B0E0` | `sprite_blit_tile_col` | `high` | Blits one column cell from a multi-column sprite sheet to (x,y) in +0x5b8 |
| `0x0041BE20` | `0x0001B220` | `sprite_blit_grid_cell` | `high` | Blits one (col,row) cell from a 2D sprite grid sheet to (x,y) in +0x5b8 |
| `0x0042ED10` | `0x0002E110` | `sprite_tick_anim_table` | `medium` | Tick DAT_00714ebc PCX sprite anim timers and refresh DAT_0076b7a8 pixel pointers. |
| `0x0043BD40` | `0x0003B140` | `sprite_pcx_load` | `high` | Opens and loads a 256-color PCX image file with optional palette and RLE decode |
| `0x0043BE90` | `0x0003B290` | `sprite_pcx_decode_rle` | `high` | RLE-decodes PCX pixel stream into 8-bit indexed or 16-bit hicolor buffer |
| `0x0043C140` | `0x0003B540` | `sprite_pcx_load_palette` | `high` | Reads 768-byte VGA palette from end of PCX file into struct+0x108 |
| `0x0043C1B0` | `0x0003B5B0` | `sprite_pcx_free` | `high` | Frees PCX pixel buffer, palette, and auxiliary memory and resets flags |
| `0x0043C260` | `0x0003B660` | `sprite_pcx_init` | `high` | Initializes PCX sprite object fields and allocates 100-byte scratch buffer once |
| `0x0043C2C0` | `0x0003B6C0` | `sprite_pcx_destroy` | `high` | PCX sprite destructor (frees pixel buffer, palette, and auxiliary memory) |
| `0x0043C2D0` | `0x0003B6D0` | `sprite_pcx_get_pixels` | `high` | Returns PCX pixel buffer pointer at struct+0x84 |
| `0x0043C2E0` | `0x0003B6E0` | `sprite_pcx_get_width` | `high` | Returns PCX image width (xmax - xmin + 1) from header at struct+0x8c/0x90 |
| `0x0043C300` | `0x0003B700` | `sprite_pcx_get_height` | `high` | Returns PCX image height (ymax - ymin + 1) from header at struct+0x8e/0x92 |
| `0x0043C320` | `0x0003B720` | `sprite_pcx_free_scratch` | `high` | Frees global 100-byte PCX scratch buffer DAT_006f7164 |
| `0x0043C340` | `0x0003B740` | `sprite_pcx_to_hicolor` | `high` | Converts 8-bit indexed PCX pixels to 16-bit hicolor using loaded palette |
| `0x0043C4C0` | `0x0003B8C0` | `sprite_pcx_static_init_c4c0` | `high` | Static initializer calling sprite_pcx_init on global PCX object |
| `0x0043C4D0` | `0x0003B8D0` | `sprite_pcx_atexit_c4d0` | `high` | Registers atexit destructor LAB_0043c4e0 for global PCX object |
| `0x0043C500` | `0x0003B900` | `sprite_pcx_static_init_c500` | `high` | Static initializer calling sprite_pcx_init on global PCX object |
| `0x0043C510` | `0x0003B910` | `sprite_pcx_atexit_c510` | `high` | Registers atexit destructor LAB_0043c520 for global PCX object |
| `0x004645B0` | `0x000639B0` | `sprite_load_images` | `high` | Parse image INI entries and load sprite/object images via PCX/CIM |
| `0x00464D10` | `0x00064110` | `sprite_load_pcx_or_cim` | `high` | Load object/sprite sheet from PCX or cached CIM and build column data |
| `0x00465810` | `0x00064C10` | `sprite_save_cim` | `high` | Serialize compiled sprite/image buffers to cached .cim file |
| `0x00465A50` | `0x00064E50` | `sprite_load_cim` | `high` | Load precompiled sprite/image buffers from cached .cim file |

## `thin` (19)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x0041ED60` | `0x0001E160` | `thin_find_by_id` | `high` | Look up active entry in g_thin_array[] by thin ID |
| `0x0041ED90` | `0x0001E190` | `thin_alloc_id` | `high` | Allocate unused thin ID in range ((param_1+10)<<8)..+255 in g_thin_array[] |
| `0x0042EE60` | `0x0002E260` | `thin_check_actor_collision` | `high` | Check actor bounds and projected segment collision against g_thin_array[param_4] |
| `0x00443650` | `0x00042A50` | `thin_check_collision` | `high` | Tests and resolves player XY/Z collision against g_thin_array[idx] |
| `0x004475A0` | `0x000469A0` | `thin_check_player_collision` | `high` | Detect illegal THIN wall crossing by player and reset XY to last valid pos |
| `0x00455F90` | `0x00055390` | `thin_init_from_template` | `medium` | Initializes g_thin_array[idx] fields and clamps Z heights using map_get_ceil_z |
| `0x004580D0` | `0x000574D0` | `thin_find_ahead_type2` | `medium` | Finds first active thin wall (thin_type == 2) hit ahead of player context |
| `0x004581D0` | `0x000575D0` | `thin_check_player_limit` | `medium` | Checks if active thin walls matching spell/type reach local char role limit |
| `0x004583C0` | `0x000577C0` | `thin_init_bounds` | `high` | Initialize AABB min/max X/Y bounds and cached vectors for all g_thin_array entries |
| `0x00458AD0` | `0x00057ED0` | `thin_tick_all` | `high` | Per-frame tick for g_thin_array timers, expiration cleanup, and HP regeneration |
| `0x00458BC0` | `0x00057FC0` | `thin_test_segment_hit` | `high` | Test 2D segment/point intersection against thin wall Z span and padded endpoints |
| `0x00458D60` | `0x00058160` | `thin_alloc` | `high` | Allocate and zero-init a free g_thin_array slot and set its thin_type |
| `0x00458DC0` | `0x000581C0` | `thin_register` | `high` | Validate thin wall coords, update g_thin_count, compute bounds and normals |
| `0x00458FA0` | `0x000583A0` | `thin_free` | `high` | Deactivate a thin wall slot and shrink g_thin_count to highest active index + 1 |
| `0x00458FE0` | `0x000583E0` | `thin_apply_damage` | `high` | Apply damage to thin wall and up to 4 linked group thin walls, freeing at <= 0 HP |
| `0x00459A00` | `0x00058E00` | `thin_set_trigger_state` | `high` | Update state field on active type-3 thin walls matching trigger ID param_1 |
| `0x0045A0A0` | `0x000594A0` | `thin_find_door_by_trigger` | `high` | Find active door index (thin_type == 1) in g_thin_array matching trigger ID |
| `0x0045A0E0` | `0x000594E0` | `thin_update_door_geom` | `high` | Update thin door geometry, sub-thin segments, AABB, and normals from trigger state |
| `0x00463A50` | `0x00062E50` | `thin_load_map_thins` | `high` | Load up to 250 thin walls and door groups into g_thin_array |

## `thunks` (7)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x004256E0` | `0x00024AE0` | `thunk_hud_clear_chat_input` | `high` | Thin wrapper calling hud_clear_chat_input on chat submit or transitions |
| `0x00437780` | `0x00036B80` | `thunk_render_blit_raw16_col_dc78` | `high` | Thunk jumping directly to render_blit_raw16_col_dc78 (0x0049DC78) |
| `0x0043BA50` | `0x0003AE50` | `thunk_render_lookup_bottom_y` | `medium` | Wrapper calling render_lookup_bottom_y for render_clip_and_queue_edge |
| `0x00462F30` | `0x00062330` | `thunk_snd_load_music` | `high` | Thunk jumping directly to snd_load_music (0x0042D3A0) |
| `0x004631A0` | `0x000625A0` | `thunk_snd_miles_shutdown` | `high` | Thunk jumping directly to snd_miles_shutdown (0x0042D150) |
| `0x00463430` | `0x00062830` | `thunk_snd_unload_music` | `high` | Thunk jumping directly to snd_unload_music (0x0042D560) |
| `0x00485417` | `0x00084817` | `thunk_crt_abort` | `high` | 5-byte CRT thunk jumping directly to abort at 0x0048A9E0 from crt_terminate |

## `ui` (48)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00401D40` | `0x00001140` | `ui_draw_bitmap_glyph` | `high` | Render 1bpp bitmap font glyph with optional outline and underline to 16bpp buffer |
| `0x004021F0` | `0x000015F0` | `ui_draw_pcx_glyph` | `high` | Blit proportional PCX font glyph pixels to 16-bit 640-wide framebuffer |
| `0x004022F0` | `0x000016F0` | `ui_draw_text` | `high` | Draw string using bitmap or PCX font at (x,y) with color and style flags |
| `0x00402520` | `0x00001920` | `ui_measure_text_width` | `high` | Calculate pixel width of string for bitmap or proportional PCX font |
| `0x004025A0` | `0x000019A0` | `ui_truncate_text_to_width` | `high` | Truncate string in-place from end until pixel width fits max_width |
| `0x004025E0` | `0x000019E0` | `ui_load_fonts` | `high` | Parse font config entries and load bitmap and PCX font assets |
| `0x00402870` | `0x00001C70` | `ui_free_fonts` | `high` | Free all loaded bitmap font buffers and PCX font sprite surfaces |
| `0x004028C0` | `0x00001CC0` | `ui_load_raw_font` | `high` | Allocate buffer and read raw bitmap font file from disk |
| `0x00402920` | `0x00001D20` | `ui_load_pcx_font` | `high` | Load PCX font sheet and scan column boundaries for proportional glyphs |
| `0x00402E60` | `0x00002260` | `ui_button_widget_ctor` | `high` | Construct GWS button widget (vtable 0x00492230) with bounds, text, callbacks |
| `0x00402FE0` | `0x000023E0` | `ui_activate_panel` | `high` | Activate UI panel slot, clear/rebuild panel buttons, and play SFX |
| `0x00403060` | `0x00002460` | `ui_init_panel_buttons` | `high` | Register Close, Resize, and third control button for active UI panel |
| `0x00403100` | `0x00002500` | `ui_set_panel_button` | `high` | Populate panel button slot in 0x0074c9d8 table and create GWS widget |
| `0x00403180` | `0x00002580` | `ui_set_panel_button_tooltip` | `medium` | Configure GWS tooltip and delay for panel button if slot is active |
| `0x004031C0` | `0x000025C0` | `ui_destroy_panel_button` | `high` | Destroy and free GWS panel button widget at slot index |
| `0x004031F0` | `0x000025F0` | `ui_create_panel_button` | `high` | Allocate and construct GWS button widget (0..2) for active panel |
| `0x00403500` | `0x00002900` | `ui_clear_panel_buttons` | `high` | Destroy and clear all three panel button slots at 0x0074c9d8 |
| `0x004035E0` | `0x000029E0` | `ui_update_panel_viewport` | `medium` | Set GWS widget bounds and update camera viewport tables for panel slot |
| `0x00403640` | `0x00002A40` | `ui_move_panel_button` | `high` | Reposition panel button rect in 0x0074c9e0 preserving dimensions |
| `0x00413740` | `0x00012B40` | `ui_poll_nav_keys` | `high` | Polls UI navigation, arrow, Enter, Esc, and F1-F12 keys |
| `0x004138F0` | `0x00012CF0` | `ui_lock_and_clear_keys` | `high` | Push key lock and clear pending key states via ui_push_key_lock |
| `0x00413910` | `0x00012D10` | `ui_unlock_keys` | `high` | Wrapper calling ui_pop_key_lock to release key input lock |
| `0x00417D80` | `0x00017180` | `ui_on_key_event` | `high` | Handles scancode press/release, hold timers, and chat text input |
| `0x00417F80` | `0x00017380` | `ui_get_key_hold_time` | `high` | Returns and resets accumulated hold duration for scancode |
| `0x00418090` | `0x00017490` | `ui_poll_async_key_hold` | `high` | Polls GetAsyncKeyState and accumulates key hold duration |
| `0x00418170` | `0x00017570` | `ui_consume_key_press` | `high` | Checks and clears latched key-press flag in DAT_0062fa08 |
| `0x004181D0` | `0x000175D0` | `ui_push_key_lock` | `high` | Clears key-down array and increments input lock count DAT_00630214 |
| `0x004181F0` | `0x000175F0` | `ui_pop_key_lock` | `high` | Decrements input lock count DAT_00630214 if positive |
| `0x00418210` | `0x00017610` | `ui_consume_last_scancode` | `high` | Waits on input guard and clears last scancode DAT_0063020c |
| `0x00418240` | `0x00017640` | `ui_clear_key_states` | `high` | Zeroes all keyboard press, hold, and timestamp arrays |
| `0x0041B700` | `0x0001AB00` | `ui_draw_bevel_raised` | `high` | Draws a 2-layer raised 3D bevel box border around (x,y,w,h) |
| `0x0041B880` | `0x0001AC80` | `ui_draw_bevel_sunken` | `high` | Draws a 2-layer sunken 3D bevel box border around (x,y,w,h) |
| `0x0042C610` | `0x0002BA10` | `ui_mouse_clip_and_center` | `high` | Clips cursor to 638x478 screen rect, stores bounds, centers cursor via SetCursorPos. |
| `0x0042C690` | `0x0002BA90` | `ui_mouse_get_enabled` | `high` | Return mouse/cursor enabled flag at this+0x14. |
| `0x0042C6A0` | `0x0002BAA0` | `ui_mouse_set_enabled` | `high` | Set mouse/cursor enabled flag at this+0x14 (0/1) and reset mouse or sound state. |
| `0x0042C6D0` | `0x0002BAD0` | `ui_mouse_set_mode` | `medium` | Set mouse/cursor mode field at this+0x18. |
| `0x0042C6E0` | `0x0002BAE0` | `ui_mouse_get_mode` | `medium` | Return mouse/cursor mode field at this+0x18. |
| `0x0042C6F0` | `0x0002BAF0` | `ui_hotspot_add` | `high` | Adds clickable UI hotspot (x,y,w,h,id,tag) to 100-slot table; returns index or -1. |
| `0x0042C760` | `0x0002BB60` | `ui_hotspot_clear` | `high` | Clears UI hotspot slots matching id (or all 100 slots if id is 0). |
| `0x0042C790` | `0x0002BB90` | `ui_hotspot_hit_test` | `high` | Tests (x,y) against active UI hotspots and records hit via ui_hotspot_record_click. |
| `0x0042C7F0` | `0x0002BBF0` | `ui_hotspot_record_click` | `high` | Records left (0) or right (2) click event (id,tag,btn,x,y) for matched hotspot slot. |
| `0x0042C870` | `0x0002BC70` | `ui_mouse_pop_left_click` | `high` | Reads pending left-click event from this+0x2c..0x3c and clears slot to -1. |
| `0x0042C8B0` | `0x0002BCB0` | `ui_mouse_pop_right_click` | `high` | Reads pending right-click event from this+0x40..0x50 and clears slot to -1. |
| `0x0042C8F0` | `0x0002BCF0` | `ui_hotspot_hover_test` | `high` | Queries GetCursorPos and returns id (and optional tag) of hovered UI hotspot. |
| `0x004406B0` | `0x0003FAB0` | `ui_draw_text_input_box` | `high` | Draws framed text input box with buffered string and '_' cursor |
| `0x00441710` | `0x00040B10` | `ui_draw_popup_box` | `high` | Draws auto-sized framed popup text box with background fill and dirty rect |
| `0x00444140` | `0x00043540` | `ui_poll_menu_click_0b` | `medium` | Pops left click via ui_mouse_pop_left_click; on id 0xb sets +0xd0=1 and plays SFX |
| `0x0044FDB0` | `0x0004F1B0` | `ui_clear_input_state` | `high` | Clears chat/input globals and flushes key states via ui_clear_key_states |

## `util` (14)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00408710` | `0x00007B10` | `util_memcpy_fast` | `high` | Fastcall memcpy(src, size, dst) using dword then byte copy loops. |
| `0x00409010` | `0x00008410` | `util_stub_return_zero_9010` | `medium` | Shared 3-byte no-op stub returning 0 across match, net, and render callers |
| `0x00412760` | `0x00011B60` | `util_calc_checksum` | `high` | Computes 16-bit Fletcher-style checksum over byte buffer |
| `0x0041BF9F` | `0x0001B39F` | `util_prof_start_a` | `high` | Captures 64-bit RDTSC timestamp into profiler slot A (_DAT_006a7db4/_006a7dc0) |
| `0x0041BFAF` | `0x0001B3AF` | `util_prof_stop_a` | `high` | Computes 64-bit RDTSC elapsed cycles for profiler slot A |
| `0x0041BFCB` | `0x0001B3CB` | `util_prof_start_b` | `high` | Captures 64-bit RDTSC timestamp into profiler slot B (_DAT_006badbc/_006baddc) |
| `0x0041BFDB` | `0x0001B3DB` | `util_prof_stop_b` | `high` | Computes 64-bit RDTSC elapsed cycles for profiler slot B |
| `0x00459100` | `0x00058500` | `util_zero_strided_col_9100` | `medium` | Zeroes a byte buffer column-by-column using row stride param_7 (repeat param_8) |
| `0x0045913D` | `0x0005853D` | `util_copy_rect_dword_913d` | `medium` | Copies a 2D dword-aligned rect with dst pitch param_7 (repeat param_8) |
| `0x00459180` | `0x00058580` | `util_copy_rect_byte_9180` | `medium` | Copy 2D byte rect with dst pitch param_7 (repeat param_8) |
| `0x004591BD` | `0x000585BD` | `util_zero_rect_dword_91bd` | `medium` | Zero 2D dword-aligned rect with dst pitch param_7 (repeat param_8) |
| `0x00459200` | `0x00058600` | `util_zero_rect_byte_9200` | `medium` | Zero 2D byte rect with dst pitch param_7 (repeat param_8) |
| `0x00462E60` | `0x00062260` | `util_pump_user_msgs` | `high` | Pump Win32 messages 0x638 and 0x401..0x402 and return GetTickCount |
| `0x00477E10` | `0x00077210` | `util_detect_cpu_mmx` | `high` | Detects x86 CPU family (486/Pentium/P6) and MMX support via EFLAGS/CPUID into DAT_00a07030 |

## `voxel` (141)
| VA | File Offset | Name | Conf | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `0x00434CC0` | `0x000340C0` | `voxel_render_actor` | `high` | Rasterize actor voxel model into scratch buf and copy to actor |
| `0x00434FD0` | `0x000343D0` | `voxel_update_player_anim` | `high` | Update local player voxel animation frame and scale interpolation |
| `0x004352D0` | `0x000346D0` | `voxel_set_player_anim` | `high` | Set override voxel animation (0x24e) and timer (0x250) on player |
| `0x00435310` | `0x00034710` | `voxel_set_actor_anim` | `high` | Set override voxel animation (0x24e) and timer (0x250) on actor |
| `0x00435340` | `0x00034740` | `voxel_update_actor_anim` | `high` | Update non-local actor voxel animation frame and scale interp |
| `0x00435750` | `0x00034B50` | `voxel_tint_red_buf` | `high` | Mask non-transparent RGB565 pixels in scaled_voxel_buf with 0xf800 |
| `0x00436150` | `0x00035550` | `voxel_switch_alt_model` | `high` | Switch actor voxel_model_id to alternate/damaged model at DAT_007c27d0 |
| `0x004361A0` | `0x000355A0` | `voxel_clear_scratch_rect` | `high` | Fill 384x384 voxel scratch buffer rect (0x0049b8f0) with 0xffff |
| `0x00436220` | `0x00035620` | `voxel_copy_from_scratch` | `high` | Copy rendered 16-bit pixels from voxel scratch buf to actor buf |
| `0x004503F0` | `0x0004F7F0` | `voxel_blit_scaled_debug` | `high` | Blit actor scaled_voxel_buf to screen buffer with debug xp/xo coords |
| `0x00460800` | `0x0005FC00` | `voxel_init_system` | `high` | Initializes voxel subsystem, allocates model/anim tables, sets 384x384 viewport. |
| `0x00460A90` | `0x0005FE90` | `voxel_shutdown_system` | `high` | Frees all loaded voxel models, animations, instances, and shuts down voxel engine. |
| `0x00460B80` | `0x0005FF80` | `voxel_load_model_file` | `high` | Opens and loads a voxel model file into DAT_007c45b4[idx] and prepares instance. |
| `0x00460BF0` | `0x0005FFF0` | `voxel_load_anim_file` | `high` | Opens and loads a voxel animation file into DAT_007c278c[idx]. |
| `0x00460C50` | `0x00060050` | `voxel_render_to_buffer` | `high` | Rasterizes a voxel model into 384x384 16bpp scratch buffer and outputs bounds rect. |
| `0x004610B0` | `0x000604B0` | `voxel_fill_buffer` | `high` | Fills voxel scratch buffer with 8-bit or 16-bit value depending on DAT_007c45cc. |
| `0x00461120` | `0x00060520` | `voxel_load_voxels_dat` | `high` | Parses voxels.dat to load all voxel models, animations, and effect metadata. |
| `0x004617B0` | `0x00060BB0` | `voxel_prepare_instance` | `high` | Creates cached renderer voxel instance in DAT_007c45b8[idx] if not yet built. |
| `0x00471630` | `0x00070A30` | `voxel_cull_point_frustum` | `high` | Tests projected voxel point against Z near/far and padded X/Y viewport bounds |
| `0x00471740` | `0x00070B40` | `voxel_init_engine` | `high` | Initializes voxel engine allocator callbacks and validates CPU support |
| `0x004717E0` | `0x00070BE0` | `voxel_shutdown_engine` | `high` | Frees global voxel internal render buffer DAT_004abf40 |
| `0x00471800` | `0x00070C00` | `voxel_create_context` | `high` | Creates 0x84-byte voxel render handler with color table, viewport, and CPU dispatch |
| `0x00471AF0` | `0x00070EF0` | `voxel_destroy_context` | `high` | Frees voxel render handler, lookup tables, and global buffer on refcount 0 |
| `0x00471B80` | `0x00070F80` | `voxel_render_model` | `high` | Transforms, LOD-selects, culls, and rasterizes a voxel model into handler buffer |
| `0x00472780` | `0x00071B80` | `voxel_draw_node` | `high` | Transforms and rasterizes voxel node parts with mode-based scale and blit dispatch |
| `0x00472DA0` | `0x000721A0` | `voxel_draw_node_lod` | `high` | Selects LOD via voxel_select_lod and rasterizes unlit/shadowed voxel node |
| `0x00473210` | `0x00072610` | `voxel_transform_scaled_xy` | `high` | Subtracts origin, rotates by 3x3 matrix, and scales X/Y by factor |
| `0x00473260` | `0x00072660` | `voxel_transform_and_project` | `high` | Subtracts origin, rotates by 3x3 matrix, and applies perspective Z scale |
| `0x004732F0` | `0x000726F0` | `voxel_set_error_msg` | `high` | Copies voxel error message string into global error buffer DAT_00a073a0 |
| `0x00473320` | `0x00072720` | `voxel_normalize_mat3_scale` | `high` | Normalizes 3x3 matrix by max row norm sqrt if > 1.01 and returns scale factor |
| `0x00473430` | `0x00072830` | `voxel_setup_rast_table_3430` | `high` | Populates voxel rasterizer vtable (mode A) by color depth (8/16bpp) and flags |
| `0x004735C0` | `0x000729C0` | `voxel_setup_rast_table_35c0` | `high` | Populates voxel rasterizer vtable (mode B) by color depth (8/16bpp) and flags |
| `0x00473750` | `0x00072B50` | `voxel_load_model_file_3750` | `high` | Loads chunked CVR voxel model file (header, palette, objects, user data) |
| `0x004739D0` | `0x00072DD0` | `voxel_free_model` | `high` | Frees voxel model struct and all per-object buffers via DAT_00a07384 callback |
| `0x00473B60` | `0x00072F60` | `voxel_select_lod` | `high` | Walks voxel object LOD chain to select mesh matching projected scale threshold |
| `0x00473BC0` | `0x00072FC0` | `voxel_convert_clut_555_to_565` | `high` | Converts 0x1800-entry 16bpp voxel shade table from RGB555 to RGB565 |
| `0x00473C10` | `0x00073010` | `voxel_zalloc` | `high` | Allocates and zero-initializes memory via DAT_00a07380; sets 'No room' on fail |
| `0x00473C60` | `0x00073060` | `voxel_read_exact` | `high` | Reads exact byte count from voxel stream via DAT_00a07388; sets 'Reading file' on fail |
| `0x00473CC0` | `0x000730C0` | `voxel_read_version_chunk` | `high` | Reads 4-byte 0x1000000 version/flags chunk into model+8 |
| `0x00473CF0` | `0x000730F0` | `voxel_read_name_chunk` | `high` | Reads 0x2000000 NUL-terminated string chunk into model+0xc |
| `0x00473D50` | `0x00073150` | `voxel_read_palette_chunk` | `high` | Reads 0x3000000 palette/shade chunk (0x1010000..0x1030000) into model+0x10..0x18 |
| `0x00473F60` | `0x00073360` | `voxel_read_objects_chunk` | `high` | Reads 0x4000000 object list, frame count, and per-object/LOD subchunks |
| `0x004741F0` | `0x000735F0` | `voxel_read_object_chunk` | `high` | Reads 0x4040000 per-object subchunks (name, voxel data, frames, extra info) |
| `0x00474430` | `0x00073830` | `voxel_read_obj_data_chunk` | `high` | Reads 0x4040200 voxel payload subchunks (0x4040201 data, 0x4040202 size/header) |
| `0x00474570` | `0x00073970` | `voxel_read_obj_frames_chunk` | `high` | Reads 0x4040300 animation frame arrays (flags, vec3 offsets, 3x3 rotations) |
| `0x00474720` | `0x00073B20` | `voxel_read_obj_extra_chunk` | `high` | Reads 0x4040401-0x4040403 object descriptor subchunks into model+0x34 |
| `0x004748C0` | `0x00073CC0` | `voxel_read_lod_chunk` | `high` | Reads 0x4050000 LOD voxel chunk, prepends 0x2a header, and links/shifts payload |
| `0x00474A50` | `0x00073E50` | `voxel_read_legacy_palette` | `high` | Reads legacy 16-level shade table and expands it to 24 shade rows (0x18*256) |
| `0x00474B60` | `0x00073F60` | `voxel_draw_model` | `high` | Renders all visible objects of a voxel model (plus planar shadow if enabled) and updates dirty rect |
| `0x00475000` | `0x00074400` | `voxel_compute_obj_world_xform` | `high` | Computes scaled world translation and 3x3 rotation matrix for one object at frame N |
| `0x004750A0` | `0x000744A0` | `voxel_project_obj_basis` | `high` | Projects object origin and 3 scaled axes via projection callback to build screen basis |
| `0x00475290` | `0x00074690` | `voxel_normalize_proj_basis` | `high` | Normalizes projected basis rows and returns horizontal pixel scale factor |
| `0x00475410` | `0x00074810` | `voxel_union_screen_rect` | `high` | Expands int16 screen bounding rect (min/max/w/h) to include another rect |
| `0x00475480` | `0x00074880` | `voxel_is_in_viewport` | `high` | Tests whether a projected bounding sphere overlaps the render viewport |
| `0x00475510` | `0x00074910` | `voxel_project_planar_shadow` | `high` | Projects object origin and 3 basis vectors onto ground plane Z for planar shadow |
| `0x004755B0` | `0x000749B0` | `voxel_project_shadow_axis` | `high` | Projects one basis vector from origin onto target Z plane along shadow ray |
| `0x00475650` | `0x00074A50` | `voxel_render_object_lit` | `high` | Prepares basis, light LUT, octant mask, 26-neighbor table, and bbox for lit voxel object draw |
| `0x00475F90` | `0x00075390` | `voxel_render_object_shadow` | `high` | Prepares basis, octant mask, 26-neighbor table, and bbox for shadow voxel object draw |
| `0x004768B0` | `0x00075CB0` | `voxel_init_scanline_tables` | `high` | Allocates and populates color and depth scanline pointer tables at ctx+0x38/0x3c |
| `0x00476990` | `0x00075D90` | `voxel_setup_fixed_basis` | `high` | Converts scaled 3x3 screen basis floats into fixed-point table DAT_00a07200..14 |
| `0x00476BC0` | `0x00075FC0` | `voxel_setup_light_lut` | `high` | Transforms light vector to object space and selects directional shade LUT DAT_004abf3c |
| `0x00476CE0` | `0x000760E0` | `voxel_compute_view_octant_mask` | `high` | Computes view-direction octant visibility bitmask _DAT_00a0728c for voxel culling |
| `0x00476ED0` | `0x000762D0` | `voxel_compute_shadow_octant_mask` | `high` | Computes octant visibility bitmask _DAT_00a0728c from transposed shadow basis |
| `0x004770B0` | `0x000764B0` | `voxel_project_bbox_2d` | `high` | Projects 8 corners of local AABB via fixed-point basis into padded int16 screen bbox |
| `0x00477400` | `0x00076800` | `voxel_build_26neighbor_table` | `high` | Precomputes 26-neighbor screen/depth delta table DAT_00a07040..DAT_00a071d8 from fixed basis |
| `0x00477A70` | `0x00076E70` | `voxel_tint_clut_555` | `high` | Applies RGB color tint to 16bpp voxel CLUT in RGB555 (0x22b) format |
| `0x00477A90` | `0x00076E90` | `voxel_tint_clut_16bpp` | `high` | Tints 256x24 16bpp voxel shade/color lookup table using RGB888 tint vector |
| `0x00477D20` | `0x00077120` | `voxel_pack_rgb16` | `high` | Packs 3-byte RGB888 color into RGB565 (0x235) or RGB555 16-bit pixel |
| `0x00477D90` | `0x00077190` | `voxel_unpack_rgb16` | `high` | Unpacks 16-bit RGB565 (0x235) or RGB555 pixel into 3-byte RGB888 color |
| `0x00477DF0` | `0x000771F0` | `voxel_tint_clut_565` | `high` | Applies RGB color tint to 16bpp voxel CLUT in RGB565 (0x235) format |
| `0x00477ED0` | `0x000772D0` | `voxel_rast_splat_2x2` | `high` | Fastcall voxel octant-culled 2x2 splat rasterizer writing color+depth into DAT_004abf40 |
| `0x004780B5` | `0x000774B5` | `voxel_rasterize_octree_runs` | `high` | Traverse compressed voxel octree runs with octant culling into 256x256 scratch buffer |
| `0x004781D2` | `0x000775D2` | `voxel_rasterize_span_3pt_lit` | `high` | Rasterize lit voxel span with 3-point splatting and Z-test into 256x256 scratch buffer |
| `0x004782BA` | `0x000776BA` | `voxel_rasterize_span_1pt_lit` | `high` | Rasterize lit voxel span with 1-point Z-test and early occlusion break into scratch buffer |
| `0x00478358` | `0x00077758` | `voxel_rasterize_span_flat` | `high` | Rasterize flat-colored voxel span along step table into 256x256 scratch buffer without Z-test |
| `0x004783B4` | `0x000777B4` | `voxel_clear_scratch_rect_83b4` | `high` | Clear rectangle in 256x256 voxel scratch buffer DAT_004abf40 to 0xffff0000 |
| `0x0047840B` | `0x0007780B` | `voxel_resolve_scratch_pal8` | `high` | Resolve active bbox of 256x256 voxel scratch buffer in-place via 8-bit LUT DAT_004abf5c |
| `0x004784A7` | `0x000778A7` | `voxel_resolve_scratch_pal16` | `high` | Resolve active bbox of 256x256 voxel scratch buffer in-place via 16-bit LUT DAT_004abf5c |
| `0x00478550` | `0x00077950` | `voxel_clip_blit_1x` | `high` | Clip 1x voxel scratch bbox to viewport, invoke vtable+0x54 blit, and reset scratch bbox |
| `0x00478970` | `0x00077D70` | `voxel_clip_blit_scaled` | `high` | Clip float-scaled voxel scratch bbox to viewport, invoke resolve/blit+0x58, clear and reset |
| `0x00478EF0` | `0x000782F0` | `voxel_clip_blit_2x` | `high` | Clip 2x-scaled voxel scratch bbox to viewport, invoke vtable+0x5c blit, and reset bbox |
| `0x00479380` | `0x00078780` | `voxel_clip_tint_blit_1x` | `high` | Clip 1x voxel scratch bbox to viewport with tint LUT DAT_004abf60 and invoke vtable+0x60 blit |
| `0x004797A0` | `0x00078BA0` | `voxel_clip_tint_blit_scaled` | `high` | Clip scaled voxel scratch bbox to viewport with tint LUT DAT_004abf60 and invoke vtable+0x64 |
| `0x00479D20` | `0x00079120` | `voxel_clip_tint_blit_2x` | `high` | Clip 2x voxel scratch bbox to viewport with tint LUT DAT_004abf60 and invoke vtable+0x68 blit |
| `0x0047A180` | `0x00079580` | `voxel_draw_part_a_lit` | `high` | Transforms/lights voxel part A, projects bbox, and dispatches via +0x6c/+0x44 |
| `0x0047A400` | `0x00079800` | `voxel_draw_part_a_splat` | `high` | Transforms/lights voxel part A with 3-pt splat and dispatches via +0x40/+0x44/+0x6c |
| `0x0047A680` | `0x00079A80` | `voxel_draw_part_a_fixed` | `high` | Transforms/lights voxel part A at fixed scale and dispatches via +0x6c/+0x44 |
| `0x0047A8D0` | `0x00079CD0` | `voxel_draw_part_b_lit` | `high` | Transforms/lights voxel part B, projects bbox, and dispatches via +0x6c/+0x44 |
| `0x0047AB60` | `0x00079F60` | `voxel_draw_part_b_splat` | `high` | Transforms/lights voxel part B with 3-pt splat and dispatches via +0x40/+0x44/+0x6c |
| `0x0047ADE0` | `0x0007A1E0` | `voxel_draw_part_b_fixed` | `high` | Transforms/lights voxel part B at fixed scale and dispatches via +0x6c/+0x44 |
| `0x0047B030` | `0x0007A430` | `voxel_draw_part_a_unlit` | `high` | Transforms unlit voxel part A, projects bbox, and dispatches via +0x70/+0x48 |
| `0x0047B2A0` | `0x0007A6A0` | `voxel_draw_part_b_unlit` | `high` | Transforms unlit voxel part B, projects bbox, and dispatches via +0x70/+0x48 |
| `0x0047B510` | `0x0007A910` | `voxel_setup_xform_and_light` | `high` | Build fixed-point 3x3 voxel matrix, lighting LUT pointer DAT_004abf3c, and view vector |
| `0x0047B9A0` | `0x0007ADA0` | `voxel_setup_xform_unlit` | `high` | Build fixed-point 3x3 voxel matrix and view vector without lighting lookup |
| `0x0047BCC0` | `0x0007B0C0` | `voxel_pack_step_table` | `high` | Pack 26 neighbor step vectors in DAT_00a072a0 to packed XY dword and shifted Z |
| `0x0047BCF0` | `0x0007B0F0` | `voxel_project_bbox` | `high` | Project 8 corners of 3D voxel bounding box to clamped 2D scratch bbox at DAT_004abf40+0x40000 |
| `0x0047C250` | `0x0007B650` | `voxel_setup_3pt_splat_offsets` | `high` | Select two spread step vectors from DAT_004abf80 and set 3-pt splat base coordinates |
| `0x0047C3A0` | `0x0007B7A0` | `voxel_pack_xy` | `high` | Pack two 16-bit coordinates into (param_2 << 16) / param_1 |
| `0x0047C3B0` | `0x0007B7B0` | `voxel_calc_octant_mask` | `high` | Compute octant visibility bitmask from camera view direction DAT_00a07230..38 |
| `0x0047C4A0` | `0x0007B8A0` | `voxel_build_step_table` | `high` | Precompute 26 neighbor (-1/0/+1)^3 step vectors in DAT_00a072a0..00a0736c from 3x3 matrix |
| `0x0047CA90` | `0x0007BE90` | `voxel_blit_16bpp_z_1x` | `high` | Blit 1x1 voxel scratch buffer to 16bpp framebuffer with standard Z-test (z < *zb) and clear |
| `0x0047CB7E` | `0x0007BF7E` | `voxel_blit_16bpp_z_scaled` | `high` | Blit DDA-scaled resolved voxel scratch buffer to 16bpp framebuffer with standard Z-test |
| `0x0047CCAF` | `0x0007C0AF` | `voxel_blit_16bpp_z_2x` | `high` | Blit 2x2 doubled voxel scratch buffer to 16bpp framebuffer with standard Z-test and clear |
| `0x0047CDEA` | `0x0007C1EA` | `voxel_blit_16bpp_tint_1x` | `high` | Blit 1x1 voxel silhouette to 16bpp framebuffer via tint LUT where *zb == -1 (marks -2) |
| `0x0047CEDC` | `0x0007C2DC` | `voxel_blit_16bpp_tint_scaled` | `high` | Blit DDA-scaled voxel silhouette to 16bpp framebuffer via tint LUT where *zb == -1 (marks -2) |
| `0x0047CFE9` | `0x0007C3E9` | `voxel_blit_16bpp_tint_2x` | `high` | Blit 2x2 doubled voxel silhouette to 16bpp framebuffer via tint LUT where *zb == -1 (marks -2) |
| `0x0047D150` | `0x0007C550` | `voxel_blit_16bpp_invz_1x` | `high` | Blit 1x1 voxel scratch buffer to 16bpp framebuffer with inverted Z-test (*zb < z^0xffff) and clear |
| `0x0047D249` | `0x0007C649` | `voxel_blit_16bpp_invz_scaled` | `high` | Blit DDA-scaled resolved voxel scratch buffer to 16bpp framebuffer with inverted Z-test |
| `0x0047D366` | `0x0007C766` | `voxel_blit_16bpp_invz_2x` | `high` | Blit 2x2 doubled voxel scratch buffer to 16bpp framebuffer with inverted Z-test and clear |
| `0x0047D4AC` | `0x0007C8AC` | `voxel_blit_16bpp_tint0_1x` | `high` | Blit 1x1 voxel silhouette to 16bpp framebuffer via tint LUT where *zb == 0 (marks 1) |
| `0x0047D5A4` | `0x0007C9A4` | `voxel_blit_16bpp_tint0_scaled` | `high` | Blit DDA-scaled voxel silhouette to 16bpp framebuffer via tint LUT where *zb == 0 (marks 1) |
| `0x0047D6B6` | `0x0007CAB6` | `voxel_blit_16bpp_tint0_2x` | `high` | Blit 2x2 doubled voxel silhouette to 16bpp framebuffer via tint LUT where *zb == 0 (marks 1) |
| `0x0047D820` | `0x0007CC20` | `voxel_blit_8bpp_z_1x` | `high` | Blit 1x1 voxel scratch buffer to 8bpp framebuffer with standard Z-test (z < *zb) and clear |
| `0x0047D90B` | `0x0007CD0B` | `voxel_blit_8bpp_z_scaled` | `high` | Blit DDA-scaled resolved voxel scratch buffer to 8bpp framebuffer with standard Z-test |
| `0x0047DA14` | `0x0007CE14` | `voxel_blit_8bpp_z_2x` | `high` | Blit 2x2 doubled voxel scratch buffer to 8bpp framebuffer with standard Z-test and clear |
| `0x0047DB4B` | `0x0007CF4B` | `voxel_blit_8bpp_tint_1x` | `high` | Blit 1x1 voxel silhouette to 8bpp framebuffer via tint LUT where *zb == -1 (marks -2) |
| `0x0047DC39` | `0x0007D039` | `voxel_blit_shadow_scaled` | `high` | Scaled shadow/remap blit from 256x256 voxel scratch buffer to 8-bit framebuffer and z-buffer |
| `0x0047DD47` | `0x0007D147` | `voxel_blit_shadow_2x` | `high` | 2x upscaled shadow/remap blit from voxel scratch buffer to 8-bit framebuffer and z-buffer |
| `0x0047DE90` | `0x0007D290` | `voxel_blit_zbuf` | `high` | 1x1 z-buffered blit from 256x256 voxel scratch buffer to 8-bit framebuffer and z-buffer |
| `0x0047DF80` | `0x0007D380` | `voxel_blit_zbuf_scaled` | `high` | Scaled z-buffered blit from 256x256 voxel scratch buffer to 8-bit framebuffer and z-buffer |
| `0x0047E098` | `0x0007D498` | `voxel_blit_zbuf_2x` | `high` | 2x upscaled z-buffered blit from voxel scratch buffer to 8-bit framebuffer and z-buffer |
| `0x0047E1D5` | `0x0007D5D5` | `voxel_blit_mask_remap` | `medium` | 1x1 voxel scratch blit remapping framebuffer pixels via DAT_004abf60 where Z == 0 |
| `0x0047E2C3` | `0x0007D6C3` | `voxel_blit_mask_remap_scaled` | `medium` | Scaled voxel scratch blit remapping framebuffer pixels via DAT_004abf60 where Z == 0 |
| `0x0047E3D1` | `0x0007D7D1` | `voxel_blit_mask_remap_2x` | `medium` | 2x2 voxel scratch blit remapping framebuffer pixels via DAT_004abf60 where Z == 0 |
| `0x0047E520` | `0x0007D920` | `voxel_project_span_3x` | `high` | Projects 3-byte voxel span stream into 256x256 scratch buffer at 3 sub-positions with depth test |
| `0x0047E643` | `0x0007DA43` | `voxel_project_span` | `high` | Projects 3-byte voxel span stream into 256x256 scratch buffer with z-depth comparison |
| `0x0047E6C9` | `0x0007DAC9` | `voxel_project_shadow_span` | `high` | Projects 3-byte voxel span stream into 256x256 scratch buffer as 0xfffe0000 shadow entries |
| `0x0047E71C` | `0x0007DB1C` | `voxel_clear_scratch_rect_e71c` | `high` | Clears a rectangular region in the 256x256 voxel scratch buffer to sentinel 0xffff0000 |
| `0x0047E773` | `0x0007DB73` | `voxel_resolve_scratch_8bit` | `high` | Resolves non-empty 256x256 voxel scratch entries in-place to 8-bit palette bytes via LUT |
| `0x0047E80F` | `0x0007DC0F` | `voxel_resolve_scratch_16bit` | `high` | Resolves non-empty 256x256 voxel scratch entries in-place to 16-bit palette words via LUT |
| `0x0048FF84` | `0x0008F184` | `voxel_raster_clip_8ff84` | `medium` | Patch SMC voxel renderer (slot 9020) with 8.8 clip rect and walk list if flag 0x10 set |
| `0x004902C0` | `0x0008F4C0` | `voxel_raster_z_2x_02c0` | `medium` | Patch 2x-pitch SMC voxel renderer (slot 9030) with z-step; walk list if flag 0x10 set |
| `0x00490594` | `0x0008F794` | `voxel_raster_flat_0594` | `medium` | Patch SMC voxel renderer (slot 9030, no clip/z) and walk voxel list if flag 0x10 set |
| `0x004907A0` | `0x0008F9A0` | `voxel_raster_z_clip_07a0` | `medium` | Patch SMC voxel renderer (slot 9040) with clip rect and z-step; walk list if flag 0x10 set |
| `0x00490B50` | `0x0008FD50` | `voxel_raster_clip_0b50` | `medium` | Patch SMC voxel renderer (slot 9040) with 8.8 clip rect and walk list if flag 0x10 set |
| `0x00490E80` | `0x00090080` | `voxel_raster_z_0e80` | `medium` | Patch SMC voxel renderer (slot 9050) with z-step and walk voxel list if flag 0x10 set |
| `0x00491150` | `0x00090350` | `voxel_raster_flat_1150` | `medium` | Patch SMC voxel renderer (slot 9050, no clip/z) and walk voxel list if flag 0x10 set |
| `0x00491350` | `0x00090550` | `voxel_raster_z_clip_1350` | `medium` | Patch SMC voxel renderer (slot 9060) with clip rect and z-step; walk list if flag 0x10 set |
| `0x00491700` | `0x00090900` | `voxel_raster_clip_1700` | `medium` | Patch SMC voxel renderer (slot 9060) with 8.8 clip rect and walk list if flag 0x10 set |
| `0x00491A30` | `0x00090C30` | `voxel_raster_z_1a30` | `medium` | Patch SMC voxel renderer (slot 9070) with z-step and walk voxel list if flag 0x10 set |
| `0x00491D00` | `0x00090F00` | `voxel_raster_flat_1d00` | `medium` | Patch SMC voxel renderer (slot 9070, no clip/z) and walk voxel list if flag 0x10 set |
