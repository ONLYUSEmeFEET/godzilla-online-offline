# Godzilla Online v0.71 Offline Edition

An offline preservation and engine-fix edition of Mythic Entertainment's 1998 *Godzilla Online* (v0.71) for Windows 10 and 11. It restores the original 1998 lobby and all 6 multiplayer modes with autonomous AI bots, gamepad support, and modern Windows stability fixes.

*AI Disclosure: Developed with AI assistance from Gemini 4 (Gemini 4 Neon) in Google Antigravity.*

<p align="center">
  <a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>
</p>

<p align="center">
  <img src="docs/screenshots/hero_splash.png" alt="Godzilla Online v0.71 Offline Edition">
</p>

## Screenshots

| Native 1998 Offline Lobby Hub (12 Rooms) | EggStatica Mode and 10-Egg Meter |
| :---: | :---: |
| ![Offline Lobby Hub](docs/screenshots/lobby_hub.png) | ![EggStatica Baby Godzilla](docs/screenshots/eggstatica_babyg.png) |

| Last Man Standing Elimination HUD | Godzilla Online (1998) Title Screen |
| :---: | :---: |
| ![Last Man Standing](docs/screenshots/lms_soldier.png) | ![Title Screen](docs/screenshots/title_logo.png) |

## What's New Over the Original Game

- **Native 1998 Offline Lobby Hub:** Clicking **Play Offline** boots straight into the original GameStorm Lobby UI. Pick from 12 quick-join arenas (including 36-player and 48-player battles) or use **Create Match** to configure maps, modes, and limits.
- **All 6 Game Modes Playable Offline:** Play **Free-for-All**, **Team Deathmatch** (with passive Channel 8 Reporters), **Escape From New York** (growing Baby Godzillas eating Grow Fish to escape), **EggStatica** (10 voxel eggs with a 15-second hold timer), **Last Man Standing** (3 lives each), and **Classic** mode.
- **Autonomous AI Bots:** Battle alongside or against 76 named bots across Soldiers, Scientists, Baby Godzillas, and Reporters. Choose Rookie, Regular, or Elite skill and Cautious, Balanced, or Reckless temperaments. Bots navigate maps, open doors, and follow mode objectives.
- **Full Reporter Gameplay Restored:** Filming bonuses, target lock, HUD map dots for live bots, and ReporterCam tracking work offline.
- **Modern Windows Stability and High FPS:** Fixes crashes on Windows 10 and 11, repairs high-FPS door freezes and regeneration rates, removes 172 invisible ghost obstacles across the maps, and ships with borderless 4:3 scaling via `cnc-ddraw`.
- **Plug-and-Play Gamepad Support:** Use an Xbox or XInput controller with automatic Keyboard and Gamepad HUD prompt switching.
- **Retail and Enhanced Profiles:** Switch between `retail` (authentic 1998 XP curves and strict mode rules) and `enhanced` (offline XP progression and sandbox options).

## Community Online Servers

This project is strictly offline-only and does not include an online multiplayer server. To play *Godzilla Online* live with other human players, visit these community revivals:

- **[FATHOM ONLINE](https://go.fathomthat.org)** (*FathomThat*): Live community online server and preservation reference for v0.71.
- **[STORMCADE](https://stormcade.com/games/gzilla)** (*STORMCADE*): Live community online revival for classic GameStorm and *Godzilla Online* play.

## How to Play

*Note: No copyrighted 1998 game files are included here. You must supply your own preserved Godzilla Online v0.71 (1998-07-29) client folder including `GODZILLA.EXE`, asset folders, and the 3 GameStorm DLLs (`commeg32.dll`, `initar.dll`, `mss32.dll`). The launcher treats your original folder as read-only.*

### Option 1: RecompLauncher
1. Add **Godzilla Online v0.71 Offline Edition** in **RecompLauncher**.
2. Select your **Godzilla Online v0.71** client folder when prompted.
3. Choose your profile, game mode, bot count, difficulty, and display mode, then click **Play**.

### Option 2: Standalone Windows Release
1. Download and extract the latest Windows release archive from [Releases](https://github.com/ONLYUSEmeFEET/godzilla-online-offline/releases).
2. Double-click `godzilla_launcher.exe` and pick your **Godzilla Online v0.71** folder when prompted.
3. The launcher validates your client, generates `godzilla_offline.exe`, links your assets, and seeds default configs without overwriting existing saves.
4. Run `Display Settings.bat` (or `godzilla_launcher.exe --display-config`) anytime to adjust fullscreen, resolution, VSync, or shaders.

## Controls, Hotkeys & Lobby Commands

Hotkeys can be remapped under `[keybinds]` in `BOTS.DAT`.

| Key | Action |
| :--- | :--- |
| `F5` | Cycle Game Mode (`FFA`, `TDM`, `EFNY`, `EggStatica`, `LMS`, `Classic`) |
| `F6` | Cycle Bot Difficulty (`Easy`, `Normal`, `Hard`) |
| `F7` | Cycle Bot Count |
| `Numpad 5` | Cycle Weapon |
| `Numpad +` | End Match and open Summary Screen |
| `Numpad -` | Back / Escape |
| `Numpad *` | Toggle God Mode and Infinite Ammo (Enhanced profile only) |
| `Numpad /` | Save a World & Bot Inspector snapshot to `inspector_dumps.log` |
| `End` / `Home` / `PgUp` / `PgDn` / `'` | Classic 1998 chat and scroll keys |

| Lobby Chat Command | Description |
| :--- | :--- |
| `/mode <ffa\|tdm\|efny\|eggs\|lms\|classic>` | Switch active game mode |
| `/bots <1..48>` | Set active bot count |
| `/diff <easy\|normal\|hard>` | Set bot difficulty |
| `/profile <retail\|enhanced>` | Switch between Retail and Enhanced rulesets |
| `/help` | List offline lobby commands |

## Building from Source

Requires 32-bit MinGW-w64 (`i686-w64-mingw32`, such as MSYS2 `MINGW32`) to match the 32-bit 1998 executable ABI.

```powershell
powershell -ExecutionPolicy Bypass -File src\offline_bots\build_offline_bots.ps1
powershell -ExecutionPolicy Bypass -File src\launcher\build_launcher.ps1
```

## Good to Know

- Only the preserved **v0.71 (`1998-07-29`)** client is supported. The original 1998 GameStorm CD shipped v0.40 and will not work.
- If you already have a v0.71 client installed for an online community server, you can point this launcher at it safely. Your original folder is never modified.
- Updates never overwrite your existing `BOTS.DAT`, `ddraw.ini`, or `CHAR.BIN` character saves.

## Technical Details

For v0.71 runtime hooks, memory maps, 128x128 A* navigation internals, Python customization tools, and Ghidra symbol links, read [`docs/internals.md`](docs/internals.md).

---

Created by [ONLYUSEmeFEET](https://github.com/ONLYUSEmeFEET) with AI assistance from Gemini 4 (Gemini 4 Neon) in Google Antigravity. Original code and tools are licensed under [LICENSE](LICENSE); see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for credits and third-party licenses.
