# Godzilla Online v0.71 Offline – Project Context & Memory Map

Single source of truth for verified `GODZILLA.EXE` (v0.71, `1998-07-29`) addresses, structs, code caves, and active hooks.

## 1. Build Commands & Key Paths
- **Clean retail binary (read-only, gitignored):** `godzilla-v0.71/GODZILLA.EXE`
- **Native Win32 C Launcher & Patcher:** `src/launcher/godzilla_launcher.c` -> `build/godzilla_launcher.exe`
  - Rebuild: `powershell -ExecutionPolicy Bypass -File src\launcher\build_launcher.ps1`
- **Patched offline binary (dev verification script):** `work/godzilla_071_offline/godzilla_offline.exe`
  - Rebuild: `python tools\build_godzilla_071_patched.py`
- **Companion Bot & GameMode DLL:** `build/offline_bots.dll` (pass `-DevCopy` to mirror into `work/godzilla_071_offline/offline_bots.dll`)
  - Sources: `src/offline_bots/` (`offline_bots.h`, `hooks.c`, `engine_api.c`, `crash.c`, `config.c`, `actors.c`, `reporter.c`, `mode_common.c`, `nav.c`, `perception.c`, `combat.c`, `brain.c`, `locomotion.c`, `chatter.c`, `debug.c`, `telemetry.c`, `gamepad.c`, `node_campaign.c`, `node_terminal.c`, `gz_node_adapter.c`, `lobby.c`, `mode_ffa.c`, `mode_tdm.c`, `mode_efny.c`, `mode_eggs.c`, `mode_lms.c`)
  - Rebuild: `powershell -ExecutionPolicy Bypass -File src\offline_bots\build_offline_bots.ps1`
- **Release Packager:** `powershell -ExecutionPolicy Bypass -File tools\package_release.ps1 -Version v0.4.5`
- **Factory config templates:** `config/BOTS.DAT.default`, `config/ddraw.ini.default` (runtime `BOTS.DAT` supports `[settings]` keys `profile=retail|enhanced`, `mode=ffa|tdm|efny|eggs|lms|classic`, `bot_count`, `reporter_count`, `kill_limit`, `escape_limit`, `efny_human_kill_limit`, `lms_lives`, `lms_grace_s`, `respawn_delay_ms`, `winner_xp_bonus_pct`, `kill_feed`, `difficulty=easy|normal|hard`, `bot_regen=retail|enhanced`, `chatter=0|1`, `xp_curve=offline|retail`, `god_mode_hotkey=0|1`, `squad_tag`, `max_fps=0|30..120`, `debug=0|1`; `[keybinds]` overrides; `[gamepad]` native XInput bindings & deadzones; `[bot_pool]` 7-field or 9-field CSV with optional `skill=rookie|regular|elite` and `trait=cautious|balanced|reckless`)
- **Runtime logs:** `work/godzilla_071_offline/offline_bots.log`, `work/godzilla_071_offline/error.log`

## 2. Verified Globals & Struct Offsets (`GODZILLA.EXE` v0.71)
- `0x00413920`: `eng_get_time()` – rebased by Hook #20 to `(GetTickCount() - boot_tick) * 10` (`10,000 Hz` deci-milliseconds, preventing 4.97-day signed int32 wrap); DLL timers use `bots_now_ms()` = `((uint32_t)GetTickCount() - boot_tick) + 1u`
- `0x0049DFE4`: `g_net_mode` (`int32`, `2` = online, `!= 2` = offline)
- `0x007158C0`: `g_player_ctx` (`PlayerCtx*`: `+0x1C`=player_id, `+0x20/+0x24`=x/y int, `+0x28/+0x2C`=x/y 16.16 fp, `+0x30`=z int, `+0x74`=active spell/weapon, `+0xD4`=team, `+0xDC`=is_dead, `+0xCA4`=player_actor_idx, `+0xCCC`=session_kills)
- `0x0076C794`: `g_local_char` (`CharStruct*`: `+0x00`=name, `+0x28`=title[32] -> `CHAR.BIN +0xC8`, `+0x48`=squad[8], `+0x50`=unspent, `+0x54/+0x58`=cur/max HP, `+0x5C/+0x60`=cur/max stamina, `+0x64/+0x68`=cur/max breath, `+0x6C`=level, `+0x7C`=role `0=Soldier, 1=Scientist, 2=Reporter, 3=BabyG`)
- `0x007F1818`: `VA_SOLID_GRID` (`uint8[128*128]`, indexed `(tx<<7)+ty`, `1` = solid wall, verified @ `0x0042DFC0`)
- `0x0095A640`: `VA_TILE_FLAGS` (`uint8[128*128]`, indexed `(tx<<7)+ty`, `0xFA`/`0xFB` = blocked tile, `0x0A` = no-fire safe zone)
- `0x007F5870`: `g_actors[1000]` base+`0x58` (true `g_actors[0]` starts at `0x007F5818`, cap `MAX_ACTORS = 1000`, stride `0x2C4`):
  - `+0x04` (`0x7F5874`): `uid` (`int32`, `30000 + roster_slot` for managed bots)
  - `+0x0C` (`0x7F587C`): `active` (`int16`)
  - `+0x0E` (`0x7F587E`): `type` (`int16`, `2`=monster/bot, `4`=remote player)
  - `+0x10` (`0x7F5880`): `mtype` (`int16`)
  - `+0x1C/+0x20/+0x24`: `x/y/z` 16.16 fixed-point (`int32`)
  - `+0x28/+0x2A/+0x2C` (`0x7F5898/9A/9C`): `x/y/z` int (`int16`)
  - `+0x30`: `cur_vel` (`int16`); `+0x32`: `max_vel` (`int16`); `+0x34`: `z_vel` (`int16`); `+0x36`: `angle` (`int16`, `0..4095`); `+0x3A`: `image_id` (`int16`)
  - `+0x78/+0x7A` (`0x7F58E8/EA`): `width`/`height` (`int16`)
  - `+0x7C/+0x7E` (`0x7F58EC/EE`): `cur_hits`/`max_hits` (`int16`)
  - `+0x92` (`0x7F5902`): `nametag` (`int16`)
  - `+0x1D4`: `attacker` (`int16`, `-1`=local player, `>0`=actor idx)
  - `+0x1D6` (`0x7F5A46`): `spell_num` (`int16`)
  - `+0x1E0`: `team` (`int16`, `0`=neutral/Reporter, `1`=Blue, `2`=Yellow)
  - `+0x248` (`0x7F5AB8`): `voxel_model_id` (`int16`, set by `0x00435680`)
  - `+0x258` (`0x7F5AC8`): `is_filmed` (`int16`, set by `0x00447860`)
- `0x0072D288`: `g_live_roster[500]` (stride `0xA4`): `+0x00`=id, `+0x02`=name[20], `+0x2C`=deaths, `+0x2E`=kills, `+0x32`=score, `+0x34`=arena_id, `+0x36`=team, `+0x3C`=role, `+0x56`=cam_target_id, `+0x98`=squad[12]
- `0x0072B5B8`: `g_arenas[]` (stride `168` = `0xA8`, indexed by `[0x004D418C]`)
- `0x006F748C`: `g_filmed_actor_idx` (`int32`, Reporter current target actor index)
- `0x006F7498`: `g_acquiring_target_flag` (`int32`, `1` while Acquire Target active, cleared each frame at `0x004420ED`)
- `0x006F8568`: `g_num_droppoints` (`int32`, current arena droppoint count; `0x006F8370`/`0x006F83C4` X/Y arrays are not zeroed between arena loads)
- `0x006F8570`: live THIN/door count; `0x009B1408`: THIN active flag array

## 3. Lean Patched EXE (`build_godzilla_071_patched.py` -> `godzilla_offline.exe`)
- **Source:** Clean read-only `godzilla-v0.71/GODZILLA.EXE` (`_MAINCOD` `0x00491F00..0x00492000` is 256/256 bytes free).
- **Immutable Retail Fixes:** Chat/scroll keys (`0x0041324D..0x00413295`), Offline Summary Screen (`0x0044BA99`), God Mode -> Infinite Ammo (`0x00451C82`), un-clamp skills/attrs (`0x00407E0F`, `0x004082AA`), INI `fseek/ftell` cache bypass (`0x00448BA2`), Level-9 XP sentinel (`0x004957A0` -> `0x7FFFFFFF`), PE `_SELFMOD` RWX DEP flag (`raw 0x02A4` -> `0xE0000060`), `hud_free_nametag` unsigned bounds (`0x00402DF3`: `jge -> jae`), `gws_show_tooltip` off-by-one (`0x0047F438`: `jl -> jle`), Summary Screen `screns/chat/chatbtns.pcx` typo (`0x0049E78C`), and NOP redundant `SetCursorPos` menu cursor-warp (`VA 0x00462180` / file `0x061580`, 16 B) in `ddraw_flush_dirty_rects`.
- **Cave 5 (`0x00450B00`, `.text` slack, hooked at `0x004494BD`):** Calls `LoadLibraryA("offline_bots.dll")` (`0x00492040`) + `GetProcAddress(hMod, "bots_init")` (`0x00492044`) + `bots_init()` cleanly outside `DllMain`'s OS loader lock.

## 4. Active Runtime Hooks in `offline_bots.dll` (30/30 verified – Phase 5A)
| # | Site VA | Kind | Target | Purpose |
| :- | :--- | :--- | :--- | :--- |
| 1 | `0x0044B14A` | CALL | `hook_match_start_call` | Spawn bots, build TDM/FFA/EFNY roster, build `nav.c` grid, reload `BOTS.DAT`, apply pending overrides, reset natural-win flag, start QPC frame pacer (`timeBeginPeriod(1)`), notify `gz_node_on_match_start()`, reset `arena+0x88` |
| 2 | `0x0044B178` | CALL | `hook_match_tick_call` | Per-frame perception, brain FSM, Z-clamp, door opener, Reporter tick, debug tick, 60 FPS QPC frame pacer (`max_fps`) |
| 3 | `0x0044B9E8` | CALL | `hook_match_end_call` | Winner bonus XP + `gz_node_on_match_end()` (Campaign medal/XP/Title before `FUN_00407080` at `VA 0x0044B9FB` / raw `0x04ADFB`) + clean match teardown (`bots_despawn_all`) + end QPC pacer (`timeEndPeriod(1)`) |
| 4 | `0x0043293B` | JMP (7) | `stub_mongen_gate` | Suppress stock mongen in FFA/TDM/EFNY |
| 5 | `0x0042F580` | JMP (5) | `stub_actor_death` | Bot death, nametag free, scoring, kill feed, Reporter filming bonus |
| 6 | `0x0042FA80` | JMP (6) | `stub_player_death` | Local player death tracking |
| 7 | `0x0040123C` | JMP (11) | `stub_ai_local_filter` | Reporter immunity, team filter, LOS cache vs local player (Classic) |
| 8 | `0x004012C0` | JMP (16) | `stub_ai_team_filter` | Neutral Reporter, team filter, LOS cache vs bots (Classic) |
| 9 | `0x0041ECE0` | JMP (7) | `stub_find_player_actor` | Resolve `BOT_ID_BASE+slot` -> `actor_idx` for ReporterCam |
| 10 | `0x004423D0` | CALL | `hook_reporter_acquire_target` | Reporter Acquire Target: native raycast (`0x00454280`) + verified ±25° cone fallback + THIN LOS |
| 11 | `0x0043D09B` | JMP (10) | `stub_map_dot_filter` | Native HUD map dots for live managed bots |
| 12 | `0x0047F347` | JMP (7) | `stub_ui_mouse_guard` | Defense-in-depth NULL `ecx` widget guard on mouse-out / focus loss |
| 13 | `0x0047F010` | JMP (6) | `stub_ui_focus_guard` | Defense-in-depth NULL `ecx` widget guard on post-match UI focus teardown (`0x0047F016`) |
| 14 | `0x0044AB1A` | CALL | `hook_load_char_and_bg` | Re-run `0x0044FF40` after `0x00406B00` updates role |
| 15 | `0x004421CD` | CALL | `hook_regen_stats` | High-FPS fractional accumulator for breath/stamina/HP regen |
| 16 | `0x0042E70E` | CALL | `hook_monster_ai_tick` | Sole AI ownership: bypass stock `0x00401000` for managed bots in FFA/TDM/EFNY |
| 17 | `0x004483A4` | CALL | `hook_local_escape` | EFNY local Baby Godzilla Stage 3 escape tracking, +150 score, win condition |
| 18 | `0x00417D80` | JMP (6) | `stub_numpad_minus_esc` | Relocated Numpad `-` -> `Esc` + Numpad `/` (`0x0135`) World & Bot Inspector dump |
| 19 | `0x0041371D` | JMP (7) | `stub_hotkeys_epilogue` | Relocated Numpad `5` weapon cycle (role-reset), `*` God Mode (HUD toast + config gate), `+` End Match |
| 20 | `0x00413920` | JMP (6) | `hook_eng_get_time` | Rebase `eng_get_time()` to `(GetTickCount() - boot_tick) * 10` (prevents 4.97-day signed int32 wrap) |
| 21 | `0x0047EF75` | JMP (6) | `stub_gws_hittest_null_skip` | GWS hit-test NULL slot skip (`[edx-8] == NULL -> continue` at `0x0047EFA0`) |
| 22 | `0x0047EB90` | JMP (9) | `hook_gws_unregister_widget` | GWS widget unregister root fix: clear `g_gws_hover`/`g_gws_focus`/`g_gws_capture`/`g_gws_tooltip_owner` + `KillTimer` + `gws_release_tooltip` |
| 23 | `0x004533FE` | CALL | `hook_raycast_actor_bolt` | Replace retail `<64x64` bolt raycast (`0x00454BD0`) with full `128x128` 3D Z-pitch + team/Reporter/item/spawn-protect filter |
| 24 | `0x00432915` | CALL | `hook_mongen_init_item` | Restore 1998 online-retail mongen item pool expansion (`206->201..205`, `220->221..224` Grow Fish, `230->231..233` Scientist pickups), eliminating all 172 invisible `32x20` solid ghost boxes across `GRID00`–`GRID05` |
| 25 | `0x0044B592` | CALL | `hook_trigger_tick_high_fps` | Fixed-step 50 ms (20 Hz) `dt` accumulator for `trigger_tick` (`0x00459460`), fixing `(dt * max_rate) / 10000 == 0` truncation at 60/120 FPS that froze `max_rate=60` base doors (`GRID01` `trigger09..12`) before `reset_timer` slammed them shut |
| 26 | `0x00449D1F` | CALL | `hook_main_menu_call` | Route Play Offline (`1 -> 2`) into native 1998 Lobby Hub (`FUN_0044bab0`) when `in_game_lobby=1` |
| 27 | `0x0044BDCD` | CALL | `hook_lobby_init_call` | Clear stale `VA_LIVE_ROSTER` + slot 0 `PE_OFF_ARENA=0xFF`, populate 16-row Unified Board (`g_arenas[0..15]`, or 12 pure Free Play rooms in `profile=retail`) + debrief/faction greeting |
| 28 | `0x0044BE8A` | CALL | `hook_lobby_input_call` | Clear `frame_ptr+0x98` (`0xB` hang guard), handle Create Match launch flag & Quick-Join arena map/mode sync |
| 29 | `0x0044BE6A` | CALL | `hook_lobby_chat_call` | Offline Lobby Terminal (`/all`/`/a`, `/campaign`/`/c`, `/freeplay`/`/f`, `/brief`/`/b`, `/ops`, `/rank`/`/r`, `/bots`, `/diff`, `/profile`, `/mode`, `/help`) with retail chat cleanup |
| 30 | `0x00427030` | JMP (6) | `hook_create_arena` | Intercept Create Match (`ret 0x18`) to set active `GRIDxx` (`0x00741A58`), persist mode/limits, and launch match |

### Phase 3, Phase 4 & Phase 5A Modules, Gamepad, Profiles & Standalone Tools
- **Phase 5A Portable GameStorm Offline Node Core (`node_campaign.c`, `node_terminal.c`, `gz_node_adapter.c`, `OPS.DAT`, `CAMPAIGN.DAT`):** Zero new x86 hooks (`30/30` unchanged). Data-driven C99 campaign engine bridged via `NodeHostVTable` (`profile=enhanced` only; `profile=retail` 100% isolated). Unified 16-row Lobby Server Board (`g_arenas[0..15]`, matching `FUN_0040d5e0`'s 16-row cap at `VA 0x0040DC1F` / raw `0x00D01F`), clearing stale `VA_LIVE_ROSTER` on lobby entry, clamping `bots_hud_msg()` to `<= 98` chars (preventing `FUN_00425fb0` `local_164[100]` wrap overflow), in-game Lobby Terminal commands (`/all`/`/a`, `/campaign`/`/c`, `/freeplay`/`/f`, `/brief`/`/b`, `/rank`/`/r`), Soldier Act I vertical slice (`3` ops across `GRID00`–`GRID02`), natural-win anti-abort gating, Bronze/Silver/Gold medals, additive Bonus XP, and native `CharStruct +0x28` Rank Title persistence saved via retail `FUN_00407080` (`VA 0x0044B9FB` / raw `0x04ADFB`).
- **Game Modes (`BOTS.DAT` `mode=` or configurable Mode Picker hotkey):** `ffa`, `tdm`, `efny`, `eggs` (**EggStatica** via `mode_eggs.c`, 10 native voxel eggs `0x00432DD0`, `eggmeter.pcx` `arena+0x48/4A/4C`, `15 s` hold countdown, egg-carrier fire lock, max 1 defender/team), `lms` (**Last Man Standing** via `mode_lms.c`, `10 s` staging countdown advancing `arena+0x3C -> 121`, `3` lives `arena+0x48`, `PE_OFF_IS_DEAD`), and `classic` (Summary Screen + `[monster05]` Reporter `-100` penalty).
- **Native XInput Gamepad & Auto HUD Prompt Swap (`gamepad.c`, `hooks.c`):** Zero new x86 hooks (`24/24` unchanged); dynamically loads `xinput1_4.dll`/`xinput9_1_0.dll` in `bots_init()` (static imports strictly `KERNEL32.dll` + `msvcrt.dll`), `1000 ms` disconnect backoff, radial deadzones, `dt`-scaled Left/Right sticks (clearing mouse-look override `+0x60 = -1` & `0x004978AC = -1`), and automatic Keyboard <-> Gamepad swap of the 4 writable `.data` HUD prompt strings (`0x0049C700` / raw `0x09B500`, `0x0049C6F4` / raw `0x09B4F4`, `0x0049BD84` / raw `0x09AB84`, `0x0049E4FC` / raw `0x09D2FC`).
- **Retail vs. Enhanced Profiles (`config.c`, `mode_efny.c`):** `profile=retail` enforces retail XP curve, retail bot regen, exact `3 * escape_limit` EFNY Human kill goal, and disables God Mode; `profile=enhanced` enables offline XP progression, optional `efny_human_kill_limit` override (`0..1000`), and debug hotkeys.
- **Standalone Tkinter GUIs:** `tools/sandbox_customizer.py` (Unified Power-User Sandbox Customizer with pure-Python `GODZILLA.PCX` banner, full `CHAR.BIN` 244-byte record editor, Match/Cheats/Lobby tab, Bot Pool editor, and Controls/Gamepad tab), `tools/keybind_gamepad.py` (3-layer keyboard remapper + interactive XInput Gamepad tab), and `tools/edit_char_squad.py` (`CHAR.BIN` dual-checksum `FUN_00412760` squad editor).

## 5. Ghidra v0.71 Database & Full Symbol Map
- **Ghidra Project:** `C:\Users\onlyu\tools\ghidra-projects\godzilla98-online\godzilla071` (`godzilla071`, clean `godzilla-v0.71/GODZILLA.EXE`, `x86:LE:32:default`)
- **Active `ghidra-re` MCP target:** `C:\Users\onlyu\.gemini\config\plugins\ghidra-re\target.json` points to `godzilla071`
- **Coverage (Pass 1 + Pass 2 Callgraph Refinement):** **1,782 / 1,782** functions labeled (**0** remaining `FUN_*`, **0** `FID_conflict`, **0** duplicate names, **0** stale `FUN_*` comments): `42` verified seeds (`30` with verified calling conventions & typed prototypes), `1,406` `[high]`, `131` `[medium]`, `11` `[low]` (x87/stub helpers), `21` Ghidra FID CRT, `171` Ghidra built-ins (`157` C++ EH `Unwind@*` + imports/entry)
- **Typed Structs (`/Godzilla071`):** `Actor` (`0x2C4`, incl. AI fields `+0x1D2..+0x1EC`), `PlayerEntry` (`0xA4`), `PlayerCtx` (`0xD00`), `CharStruct` (`0x100`), `ArenaEntry` (`0xA8`), `ThinObj` (`0x114`), `SpellObj` (`0x90`), plus 48 labeled globals (`38` typed)
- **Repo-Tracked Symbol Maps:** `ghidra/symbols_071.json` (full machine-readable table with VA + raw file offset) and `ghidra/SYMBOLS_071_INDEX.md` (human-readable subsystem-grouped index)
- **Reproducible Tooling:** `tools/ghidra/ghidra_v071_init.py`, `tools/ghidra/ghidra_v071_seed.py`, `tools/ghidra/ghidra_v071_apply.py`, `tools/ghidra/ghidra_v071_pass2_prep.py`, `tools/ghidra/ghidra_v071_finalize.py`, `tools/ghidra/ghidra_v071_audit.py`
