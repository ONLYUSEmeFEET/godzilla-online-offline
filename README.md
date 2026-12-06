<div align="center">

# Godzilla Online v0.71 – Offline Edition

**An offline-only preservation, engine-fix, AI bot, and game-mode restoration project for Mythic Entertainment's *Godzilla Online* (1998, v0.71)**  
Native 1998 Lobby Hub • 6 Playable Offline Modes • A* Nav & Role-Aware Bot AI • Native XInput Gamepad • Windows 10/11 Fixes

![Platform](https://img.shields.io/badge/Platform-Windows%2010%2F11-0078D6?style=flat-square)
![Scope](https://img.shields.io/badge/Scope-Offline--Only%20(Bots%20%26%20Modes)-E3B341?style=flat-square)
![Engine](https://img.shields.io/badge/Target-v0.71%20(1998--07--29)-5586A4?style=flat-square)
![Hooks](https://img.shields.io/badge/Runtime%20Hooks-30%2F30%20Verified-2EA44F?style=flat-square)
![License](https://img.shields.io/badge/License-MIT%20(Original%20Code)-blue?style=flat-square)

<br>

<a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

<br>

![Godzilla Online v0.71 – Offline Edition](docs/screenshots/hero_splash.png)

</div>

> **Offline-Only Notice:** For now, this project is strictly an **offline-only single-player / bot experience** focused on preserving v0.71 gameplay, fixing 1998 engine bugs on modern Windows, and restoring all multiplayer game modes with autonomous bots. It does **not** include an online multiplayer server. If you are looking to play *Godzilla Online* live with other human players, please check out the awesome community online implementations linked below!

> **Legal Notice:** This repository and its releases contain **zero copyrighted 1998 game files** (no `GODZILLA.EXE`, no GameStorm/Miles DLLs, and no maps, voxels, textures, or audio). You must supply your own **ARCHIVED** **Godzilla Online v0.71** client folder (`GODZILLA.EXE` `1998-07-29`, `787,968` bytes, plus assets and `commeg32.dll`, `initar.dll`, `mss32.dll`). The native launcher **never modifies** your original folder.

---

## Community Online Implementations & Shout-Outs

A huge shout-out to the community projects keeping *Godzilla Online* alive online! Their work and documentation were invaluable references while reverse-engineering v0.71's rules, assets, and formats, and this offline project is shared in the spirit of open preservation and friendly note-sharing:

- **[FATHOM ONLINE](https://go.fathomthat.org)** (*FathomThat*) – Live community online implementation and invaluable reference for retail v0.71 behavior, asset/format verification, and preservation notes.
- **[STORMCADE](https://stormcade.com/games/gzilla)** (*STORMCADE*) – Live community online revival preserving classic GameStorm / *Godzilla Online* multiplayer rules and community play.

If you maintain or contribute to either online implementation, all of our v0.71 reverse-engineering notes (`docs/NOTES-godzilla-071-re.md`) and our complete **1,782 / 1,782** Ghidra symbol map (`ghidra/symbols_071.json`, `ghidra/SYMBOLS_071_INDEX.md`) are published right here in this repo – feel free to compare notes, cross-check offsets, or open an issue/discussion anytime!

---

## Screenshots

| Native 1998 Offline Lobby Hub (12 Rooms + 36P/48P) | EggStatica – Baby Godzilla & 10-Egg Meter |
| :---: | :---: |
| ![Offline Lobby Hub](docs/screenshots/lobby_hub.png) | ![EggStatica Baby Godzilla](docs/screenshots/eggstatica_babyg.png) |

| Last Man Standing – Elimination Feed & Soldier HUD | Godzilla Online (1998) Title Screen |
| :---: | :---: |
| ![Last Man Standing](docs/screenshots/lms_soldier.png) | ![Title Screen](docs/screenshots/title_logo.png) |

---

## Key Features

### Native 1998 Offline Lobby Hub & 6 Game Modes
- **Native In-Game Lobby Hub (`in_game_lobby=1`)** – Clicking **Play Offline** boots straight into the authentic 1998 GameStorm Lobby UI with 12 quick-join offline arenas (including 36P and 48P Big Team Battles), working **Create Match** (map/mode/limit selection), and live chat slash commands (`/mode`, `/bots`, `/diff`, `/profile`, `/help`).
- **Free-for-All (`ffa`)** – Up to 48 persistent named bots on the live leaderboard with kill feed, kill limit, and end-of-match Summary Screen.
- **Team Deathmatch (`tdm`)** – Blue vs. Yellow squads with floating team nametags, team-aware AI, and passive roaming Channel 8 Reporter bots (`-100` kill penalty).
- **Escape From New York (`efny`)** – Humans vs. growing Baby Godzillas eating Grow Fish to reach Stage 3 and escape, complete with native HUD counters and win conditions.
- **EggStatica (`eggs`)** – 10 native voxel eggs, working `eggmeter.pcx` HUD bar, 15-second hold countdown, egg-carrier fire lock, and defender/carrier bot roles.
- **Last Man Standing (`lms`)** – 10-second staging countdown, 3 lives per combatant, and elimination tracking.
- **Classic (`classic`)** – Leaves stock `WORLD.DAT` `[mongenNN]` spawns untouched while keeping all engine fixes and the offline Summary Screen.

### Phase 2–4 Autonomous Bot Brain & Navigation
- **128×128 A* Navigation Grid** – Built directly from the engine's live `VA_SOLID_GRID` and `VA_TILE_FLAGS` on match start, with automatic door opening and Z-clamping.
- **Role-Aware Combat & Traits** – 76 unique named bots across **Soldiers**, **Scientists**, **Baby Godzillas**, and **Reporters**, with configurable skill (`rookie` / `regular` / `elite`) and temperament (`cautious` / `balanced` / `reckless`).
- **Full Reporter Gameplay Restored** – Native Acquire Target raycast + verified cone fallback, filming bonuses, HUD map dots for live bots, and ReporterCam actor resolution.

### Modern Windows 10/11 Engine Fixes & Quality of Life
- **Windows 10/11 Stability & DEP Safety** – Marks `_SELFMOD` RWX for DEP, fixes `eng_get_time()` 4.97-day signed int32 uptime wrap, fixes GWS UI widget dangling-pointer crashes on hover/focus teardown, fixes `hud_free_nametag` and `gws_show_tooltip` bounds bugs, and fixes the retail `screns/chat/chatbtns.pcx` Summary Screen typo.
- **High-FPS Timing & World Fixes** – QPC frame pacer (`60` / `120` / unlimited FPS), fractional regen accumulator so breath/stamina/HP regenerate accurately at high FPS, 20 Hz fixed-step `trigger_tick` so base doors (`GRID01` `trigger09..12`) never freeze at 60/120 FPS, full 128×128 3D bolt raycast, and restored mongen item-pool expansion eliminating 172 invisible solid ghost boxes across `GRID00`–`GRID05`.
- **Native XInput Gamepad + Automatic HUD Prompt Swap** – Plug-and-play Xbox/XInput controller support with radial deadzones and automatic Keyboard ↔ Gamepad HUD prompt swapping.
- **Retail vs. Enhanced Profiles** – Choose `profile=retail` for authentic 1998 XP curves, retail bot regen, and strict EFNY rules, or `profile=enhanced` for offline XP progression and sandbox options.
- **Bundled `cnc-ddraw`** – Crisp borderless 4:3 rendering on Windows 10/11 out of the box.

---

## Getting Started

### What You Need
You need a preserved **Godzilla Online v0.71 (`1998-07-29`)** client folder containing:
- `GODZILLA.EXE` (stock v0.71, **`787,968` bytes**, SHA-256 `4966F9D7...`)
- Asset directories: `FONTS/`, `GRID00/`–`GRID05/`, `IMAGES/`, `LIGHT/`, `SCREENS/`, `SOUNDS/`, `VOXELS/`
- Data files: `ARENA.DAT`, `CHAR.BIN`, `COLOR.DAT`, `KEYBOARD.DAT`, `MAIN.DAT`, `MENU.DAT`, `MONSTER.DAT`, `PATTERN.DAT`, `SPELL.BIN`, `SYSTEM.DAT`
- The 3 GameStorm runtime DLLs: `commeg32.dll`, `initar.dll`, and `mss32.dll` (in the same folder or its parent `GameStorm\` folder)

> **Tip:** If you already have a working v0.71 install set up for one of the community online servers, you can point **RecompLauncher** or `godzilla_launcher.exe` directly at that folder – your original folder is treated as **read-only** and will never be modified.
> *(Note: The original 1998 GameStorm CD shipped v0.40, which is not supported.)*

### Option A: Launch via RecompLauncher (Recommended)
1. Add **Godzilla Online v0.71 Offline Edition** in **RecompLauncher**.
2. When prompted for your game folder, select your **Godzilla Online v0.71** directory.
3. Configure your preferred Profile, Mode, Bot Count, Difficulty, FPS, and Display Mode directly in RecompLauncher and hit **Play**!

### Option B: Standalone Windows Release ZIP
1. Download the latest `godzilla-online-offline-v*-windows-x86.zip` from [Releases](https://github.com/ONLYUSEmeFEET/godzilla-online-offline/releases) and extract it to any folder.
2. Double-click **`godzilla_launcher.exe`**.
3. Pick your **Godzilla Online v0.71** folder when prompted (saved to `launcher.ini`; or place the extracted files directly inside a v0.71 folder for drop-in mode).
4. On first launch, `godzilla_launcher.exe` validates `GODZILLA.EXE`, generates a clean patched `godzilla_offline.exe`, links your asset folders, seeds `BOTS.DAT` / `ddraw.ini` / `CHAR.BIN` (never overwriting existing saves/configs on updates), and asks if you want to launch immediately or customize settings first.
5. **Display & Window Settings:** Double-click **`Display Settings.bat`** (or run `godzilla_launcher.exe --display-config`) anytime to switch between Borderless Fullscreen, Windowed, custom resolutions (`800×600` up to `1920×1080`), 4:3 aspect ratio, VSync, and scaling shaders.

---

## Controls, Hotkeys & Lobby Slash Commands

### In-Game Hotkeys (Configurable in `BOTS.DAT` `[keybinds]`)
| Default Key | Action |
| :--- | :--- |
| `F5` | Cycle Game Mode (`FFA` / `TDM` / `EFNY` / `EggStatica` / `LMS` / `Classic`) |
| `F6` | Cycle Bot Difficulty (`Easy` / `Normal` / `Hard`) |
| `F7` | Cycle Bot Count |
| `Numpad 5` | Cycle Weapon (Role-Aware) |
| `Numpad +` | End Match (opens Summary Screen) |
| `Numpad -` | Back / Escape |
| `Numpad *` | Toggle God Mode / Infinite Ammo (Enhanced profile only) |
| `Numpad /` | Dump World & Bot Inspector snapshot (`inspector_dumps.log`) |
| `End` / `Home` / `PgUp` / `PgDn` / `'` | Retail 1998 Chat & Scroll Keys (remappable in `BOTS.DAT`) |

### Native Lobby Chat Commands
| Command | Description |
| :--- | :--- |
| `/mode <ffa\|tdm\|efny\|eggs\|lms\|classic>` | Switch active game mode |
| `/bots <1..48>` | Set managed bot count |
| `/diff <easy\|normal\|hard>` | Set bot difficulty |
| `/profile <retail\|enhanced>` | Switch Retail vs. Enhanced ruleset |
| `/help` | Display available offline lobby commands |

---

## Building from Source (Windows)

### Prerequisites
- **32-bit MinGW-w64 GCC (`i686-w64-mingw32`, e.g., MSYS2 `MINGW32`)** – required to match the 32-bit x86 MSVC 1998 ABI of `GODZILLA.EXE`.

### Build `offline_bots.dll` and `godzilla_launcher.exe` (PowerShell)
```powershell
powershell -ExecutionPolicy Bypass -File src\offline_bots\build_offline_bots.ps1
powershell -ExecutionPolicy Bypass -File src\launcher\build_launcher.ps1
```
Both scripts compile with `-m32 -O2 -Wall -Wextra -Werror -static-libgcc` and verify clean DLL imports via `objdump -p`.

### Package a Clean Release ZIP
```powershell
powershell -ExecutionPolicy Bypass -File tools\package_release.ps1 -Version v0.4.5
```
*(Expects `cnc-ddraw` in `third_party/cnc-ddraw/` or local `work/tools/cnc-ddraw/`.)*

### Optional Python Power-User Tools (`tools/`)
- `tools/sandbox_customizer.py` – Tkinter GUI for `BOTS.DAT`, `CHAR.BIN` (244-byte dual-checksum editor), Bot Pool, and Controls.
- `tools/keybind_gamepad.py` – 3-layer keyboard remapper + interactive XInput Gamepad configurator.
- `tools/edit_char_squad.py` – CLI/GUI squad tag editor for `CHAR.BIN`.
- `tools/ghidra/` & `ghidra/` – Reproducible Ghidra scripts and the complete 1,782/1,782 v0.71 symbol map.

---

## License & Attributions

All original C99 code (`src/offline_bots/`, `src/launcher/`), tools (`tools/`), documentation, and configuration templates are licensed under the **MIT License** – see [LICENSE](LICENSE).  
For full credits, community attributions, and third-party licenses (including `cnc-ddraw`), see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
