# Godzilla Online v0.71 Offline Edition: Technical Internals

This document covers binary verification, runtime hooks, engine fixes, bot AI navigation, power-user tools, and reverse-engineering references for `godzilla-online-offline`.

## Target Binary & Required Assets

- **Target Executable:** Stock `GODZILLA.EXE` v0.71 (`1998-07-29`), `787,968` bytes, SHA-256 `4966F9D7...`.
- **Asset Directories:** `FONTS/`, `GRID00/`-`GRID05/`, `IMAGES/`, `LIGHT/`, `SCREENS/`, `SOUNDS/`, `VOXELS/`.
- **Data Files:** `ARENA.DAT`, `CHAR.BIN`, `COLOR.DAT`, `KEYBOARD.DAT`, `MAIN.DAT`, `MENU.DAT`, `MONSTER.DAT`, `PATTERN.DAT`, `SPELL.BIN`, `SYSTEM.DAT`.
- **Runtime DLLs:** `commeg32.dll`, `initar.dll`, and `mss32.dll` (in the client folder or parent `GameStorm\` folder).

## Runtime Hooks & Windows 10/11 Engine Fixes

All 30/30 verified runtime hooks compile into `offline_bots.dll` (`-m32 -O2 -Wall -Wextra -Werror -static-libgcc`, import-verified with `objdump -p`):

- **DEP & Memory Safety:** Marks `_SELFMOD` RWX for Windows DEP compatibility. Fixes `eng_get_time()` 4.97-day signed `int32` uptime wrap. Fixes GWS UI widget dangling-pointer crashes on hover/focus teardown, `hud_free_nametag` and `gws_show_tooltip` bounds bugs, and the retail `screns/chat/chatbtns.pcx` Summary Screen path typo.
- **High-FPS Simulation Fixes:** QPC frame pacer (`60` / `120` / unlimited FPS), fractional regeneration accumulator for HP/stamina/breath, and 20 Hz fixed-step `trigger_tick` preventing base doors (`GRID01` `trigger09..12`) from freezing at 60/120 FPS.
- **World & Raycast Fixes:** Full 128x128 3D bolt raycast and restored `WORLD.DAT` `[mongenNN]` item-pool expansion eliminating 172 invisible solid ghost boxes across `GRID00`-`GRID05`.
- **Display Wrapper:** Bundles `cnc-ddraw` for borderless 4:3 rendering, custom resolutions (`800x600` to `1920x1080`), VSync, and shaders.

## Bot AI & Game Mode Architecture

- **Navigation:** Builds a 128x128 A* navigation grid directly from the live engine `VA_SOLID_GRID` and `VA_TILE_FLAGS` buffers on match start, with automatic door opening and Z-clamping.
- **Lobby & Modes:** `in_game_lobby=1` hooks the native 1998 GameStorm Lobby UI with 12 offline rooms. Implements FFA, TDM (with `-100` Channel 8 Reporter kill penalty), EFNY, EggStatica (`eggmeter.pcx` HUD bar, 15-second hold countdown, carrier fire lock), LMS (10-second staging, 3 lives), and Classic mode.
- **Reporter Gameplay:** Restores native Acquire Target raycast with verified cone fallback, filming bonuses, live bot map dots, and ReporterCam actor resolution.

## Release Packaging & Power-User Tools

```powershell
powershell -ExecutionPolicy Bypass -File tools\package_release.ps1 -Version v0.4.5
```
*(Expects `cnc-ddraw` in `third_party/cnc-ddraw/` or `work/tools/cnc-ddraw/`.)*

- `tools/sandbox_customizer.py`: Tkinter GUI for `BOTS.DAT`, `CHAR.BIN` (244-byte dual-checksum editor), Bot Pool, and Controls.
- `tools/keybind_gamepad.py`: 3-layer keyboard remapper and interactive XInput Gamepad configurator.
- `tools/edit_char_squad.py`: CLI/GUI squad tag editor for `CHAR.BIN`.

## Reverse-Engineering Notes & Symbol Map

Full v0.71 reverse-engineering documentation and the complete 1,782/1,782 Ghidra symbol map are published in this repository:
- [`docs/NOTES-godzilla-071-re.md`](NOTES-godzilla-071-re.md)
- [`ghidra/SYMBOLS_071_INDEX.md`](../ghidra/SYMBOLS_071_INDEX.md)
- [`ghidra/symbols_071.json`](../ghidra/symbols_071.json)
