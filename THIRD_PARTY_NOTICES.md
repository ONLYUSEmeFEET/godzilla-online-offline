# Credits & Third-Party Notices

This project exists thanks to the original 1998 *Godzilla Online* developers, the preservationists and online server teams keeping the game alive, and open-source Windows compatibility library authors.

## Original Game Creators (1998)
- **Mythic Entertainment** – Original *Godzilla Online* (1998) design, engine, voxel art, maps, and gameplay.
- **Kesmai Corporation / GameStorm** – Original 1998 online service, lobby platform, and shared runtime architecture.
- **TriStar Pictures / Toho Co., Ltd.** – *Godzilla* (1998) film and character IP.

## Community Online Implementations & Preservationists
For now, **Godzilla Online v0.71 Offline Edition** is strictly an offline-only preservation and bot/mode project. Huge respect and thanks to the community teams running and documenting live online implementations of *Godzilla Online*:

- **[FATHOM ONLINE](https://go.fathomthat.org)** – *(FathomThat)* – Referenced for retail v0.71 behavior, asset/format verification, and preservation notes.
- **[STORMCADE](https://stormcade.com/games/gzilla)** – *(STORMCADE)* – Referenced for retail rules, gameplay behavior, and community preservation.
- **GameStorm / Godzilla Online Preservationists** – Everyone who archived the 1998 GameStorm CD-ROM and the v0.71 client update so this piece of 1990s online gaming history was not lost.

## Open-Source Libraries & Tooling

### cnc-ddraw
- **Author:** FunkyFr3sh and contributors (<https://github.com/FunkyFr3sh/cnc-ddraw>)
- **License:** MIT / BSD-style open-source license (see upstream `LICENSE` at <https://github.com/FunkyFr3sh/cnc-ddraw/blob/master/LICENSE>)
- Bundled in Windows releases (`ddraw.dll` and `Shaders/`) to provide crisp, tear-free, alt-tab-safe 8-bit DirectDraw rendering on Windows 10/11.

### MinGW-w64 / GCC (32-bit `i686-w64-mingw32`)
- Used to compile `offline_bots.dll` and `godzilla_launcher.exe` with `-static-libgcc` and ABI-faithful 32-bit x86 calling conventions matching the 1998 MSVC executable.

### Ghidra & Capstone (Development Tooling)
- **Ghidra** (National Security Agency, Apache-2.0) and **Capstone** (BSD-3-Clause) – Used during offline reverse engineering to build and verify the 1,782/1,782 v0.71 symbol map (`ghidra/symbols_071.json`) and binary patch verification scripts.
