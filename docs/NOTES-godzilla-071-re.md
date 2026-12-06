# Godzilla Online v0.71 – reverse-engineering notes

All addresses below are virtual addresses (with corresponding file offsets) in stock `godzilla-v0.71\GODZILLA.EXE` (`787,968 B`, PE timestamp `1998-07-29 21:18:05 UTC`, image base `0x00400000`).

## PE Section Map

| Section | Virtual Address | Virtual Size | File Offset | Raw Size | VA -> File Delta | Characteristics |
|---|---:|---:|---:|---:|---:|---|
| `.text` | `0x00401000` | `0x08ddb7` | `0x000400` | `0x08de00` | `-0x00400C00` | `0x60000020` (RX) |
| `_MAINCOD` | `0x0048f000` | `0x002eff` | `0x08e200` | `0x003000` | `-0x00400E00` | `0x60000020` (RX) |
| `.rdata` | `0x00492000` | `0x002a5e` | `0x091200` | `0x002c00` | `-0x00400E00` | `0x40000040` (R) |
| `.data` | `0x00495000` | `0x5735f0` | `0x093e00` | `0x027600` | `-0x00401200` | `0xC0000040` (RW) |
| `_TEMPDAT` | `0x00a09000` | `0x000080` | `0x0bb400` | `0x000200` | `-0x0094DC00` | `0xC0000040` (RW) |
| `_SELFMOD` | `0x00a0a000` | `0x002d53` | `0x0bb600` | `0x002e00` | `-0x0094EA00` | `0xC0000040` (RW) |
| `.rsrc` | `0x00a0d000` | `0x0021e0` | `0x0be400` | `0x002200` | `-0x0094EC00` | `0x40000040` (R) |

## Runtime DLL Dependencies

- `COMMEG32.dll` (9 ordinal imports `#1–#3, #6–#11`): 100% matched by v0.40 `commeg32.dll` (`155,136 B`).
- `INITAR.dll` (`ord#8 -> init_aries`): 100% matched by v0.40 `initar.dll` (`117,248 B`).
- `mss32.dll` (17 `_AIL_*` Miles Sound System imports, replacing DirectSound): 100% matched by `Aliens-Online_Win_EN_pack\ALIENS 212\MSS32.DLL` (`159,744 B`).

## Verified v0.40 -> v0.71 Symbol & Patch Map

| Purpose | v0.40 VA | v0.71 VA | v0.71 File Offset | Notes |
|---|---:|---:|---:|---|
| Online mode flag (`2` = online) | `0x0048eee8` | `0x0049dfe4` | `.data` | Checked in scoring, ammo, summary, mongens |
| Game state struct ptr | `0x006fdc70` | `0x007158c0` | `.data` | Session kills at `+0xCCC` (was `+0xD1C`) |
| Career / score struct ptr | `0x0072ac28` | `0x0074d7f8` | `.data` | Score `+0x84`, Deaths `+0x90`, Kills `+0x94` |
| Player object ptr | `0x00749bc4` | `0x0076c794` | `.data` | Role at `+0x7C`, weapons[0..9] at `+0xD0..+0xF4`, ammo[0..9] at `+0xF8..+0x11C` |
| Input object | `0x0070c6e8` | `0x00729928` | `.data` | Passed in `ecx` to `key_pressed` (`0x00418170`) |
| `key_pressed(scancode)` | `0x00413330` | `0x00418170` | `0x017570` | `thiscall` |
| God Mode flag | `0x00749e48` | `0x0076ca30` | `.data` | Toggled by Numpad `*` |
| Infinite Ammo / Debug flag | `0x00749e44` | `0x0076ca2c` | `.data` | Ammo check at `0x00451c82` repointed to `0x0076ca30` |
| End Match flag | `0x00749e78` | `0x0076ca60` | `.data` | Set to `1` by Numpad `+` |
| Active mongen count array | `0x00635dc8` | `0x006484f8` | `.data` | Indexed by `monster_id * 4`; max 99–100 mongens at `0x008b674c` (`56 B` stride, `mongen%02d`) |
| Monster array (stride `0x2C4`) | `0x007d1170` (`0x29C`) | `0x007f5818` (`0x2C4`) | `.data` | `type` at `+0x7F587E`, `monster_id` at `+0x7F5880`, `target/killer_id` at `+0x7F5A44` |
| Monster death handler | `0x00427af0` | `0x0042f580` | `0x02e980` | Hooked to Cave 1 (`_MAINCOD 0x00491f00`) |
| `award_score(ecx=pts)` | `0x004205c0` | `0x00426ae0` | `0x025ee0` | Adds to `[0x0074d7f8]+0x84` under lock |
| `lock_struct(ecx=id)` | `0x0040da60` | `0x00412790` | `0x011b90` | Checksum-guarded lock (`1` = career, `2` = player) |
| `unlock_struct(ecx=id)` | `0x0040dbc0` | `0x004128f0` | `0x011cf0` | Recomputes Kesmai checksum on unlock |
| Keyboard scancode hook | `0x00412f40` | `0x00417d80` | `0x017180` | Hooked to Cave 2 (`.text 0x0048edc0`) for Numpad `-` -> Esc |
| In-game input epilogue | `0x0040e915` | `0x0041371d` | `0x012b1d` | Hooked to Cave 3 (`_MAINCOD 0x00491f8a`, counter in `_TEMPDAT 0x00a09080`) |
| Chat key (`'` `0x28` -> `~` `0x29`) | `0x0040e4f5` | `0x00413295` | `0x012695` | Inline 2-byte patch |
| Offline Summary Screen return | `0x00440939` | `0x0044ba99` | `0x04ae99` | `0f 95 c0` (`setne al`) -> `b0 00 90` -> state 5 |
| Skills = 20 beta clamp | `0x00407c7f` | `0x00407e0f` | `0x00720f` | `c7 04 0e 14 00 00 00` -> 7x `0x90` |
| Attrs = 100 beta clamp loop | `0x0040813a` | `0x004082aa` | `0x0076aa` | `b8 a8` -> `eb 26` (jumps to `0x004082d2`) |
| Level clamp | `0x00407bbc` (`>=20`) | `0x00407d62` (`>=1`) | `0x007162` | Already fixed in stock v0.71 (`cmp [eax+0x6c], 1`); no patch needed |

## `CHAR.BIN` (v0.71, 746 bytes / `0x2EA`)

- Header: `outer_ver` (`u32`, `9`) + `inner_ver` (`u32`, `9`).
- 3 slots of `0xF4` (`244`) bytes each (vs `0xC8` / `200` bytes in v0.40):
  - `0x00..0xC7`: Identical layout to v0.40 (`name`, `attrs_base`, `attrs_cur`, `role`, `level`, `prev_level`, `admin/flags`, `skills[20]`, `pic_index`, `total_score`, `weapons[10]`, `ammo[10]`).
  - `0xC8..0xF3` (`44` bytes): Squad/clan metadata tail (preserved verbatim by `Godzilla Char Editor.pyw`).
- Footer: `inner_ck` (`u16`) + `0x0000` (`u16`) + `outer_ck` (`u16`), using the exact same Kesmai checksum (`c1 = c2 = 0x7E`).
- `SCORE_TABLE` (`0x00495778`): `[0, 0, 50000, 100000, 200000, 400000, 800000, 1600000, 3200000, 6400000]`.
- Derived HP/Energy (`0x00407da3`–`0x00407deb`): `HP = (level + 19) * 1000`, `Energy = 3000` for Baby Godzilla (`role == 3`) and `0` for human classes.

## 4-Class Starting Weapons (`0x00408380`) & Voxel Models (`IMAGES/IMAGE.DAT`)

| Role ID | Class | `standing_imagenum` | Default Weapon Spell IDs (`SPELL.BIN` 1..44) |
|---:|---|---|---|
| `0` | Soldier | `1–5` (`voxel 1–4, 6`) | `1` Machine Gun, `2` Rocket Launcher, `17` Mine, `18` Grenade, `4` Grenade Launcher, `35` Shotgun, `20` Medkit |
| `1` | Scientist | `11–15` (`voxel 13–17`) | `43` Cap Dart, `23` Air Taser, `24` Stun Baton, `25` Pepper Grenade, `26` Pepper Spray, `27` Foam Ball |
| `2` | Reporter | `6–10` (`voxel 7–11`) | `14` Camera |
| `3` | Baby Godzilla | `16` (`voxel 5`) | `16` Lunge, `3` Breath Burst, `15` Bite, `34` Tail |

## Post-Integration Bug Fixes (Verified)
- **Audio screeching + AppHang (`mss32.dll`)**: Miles V3.6B (`159,744 B` from `ALIENS 212`) lacked IMA ADPCM decoder support for v0.71's `SOUNDS/*.WAV`. Replaced with **Miles V6.1a (1998)** (`346,624 B`, `MPBT3025\MSS32.DLL`) which matches all 17 `_AIL_*` imports and plays all IMA ADPCM samples cleanly.
- **New character 0-attribute crash (`0x004082aa`, file `0x0076aa`)**: Replaced the stock `attrs = 100` overwrite loop with a 38-byte in-place loop that preserves non-zero custom `attrs_base[0..9]` (syncing `attrs_cur = attrs_base`) while initializing any `0` attribute to `100` for newly created characters.
- **INI parser `fseek`/`ftell` cache corruption (`0x00448ba2`, file `0x047fa2`: `75 65 -> eb 65`)**: Stock `0x00448b50` opens INI files in text mode (`"r"`), caches `ftell()` at `0x6f7680`, and calls `fseek()` on 2nd+ key lookups in the same section. On CRLF `WORLD.DAT` files this corrupts the stream position after the first map load, causing `mongen01+`, `SoundRegions`, `DamageRegions`, `Homebase`, and `droppoint` `starty` reads to fail (missing bots on subsequent maps and out-of-bounds spawns on Fish Market). Changing `jne 0x448c09` to `jmp 0x448c09` bypasses the broken cache so every lookup cleanly closes, reopens, and scans forward from byte 0.
- **Lighting bug in `GRID01`, `GRID03`, `GRID04` (`WORLD.DAT`)**: Stock `[light]` sections had bogus leading `intensity=0` and `outdoor=0` lines shadowing the real `outdoor` and `intensity=96` values below them. Removed the duplicate zero lines in all three maps.
- **Custom controls (`KEYBOARD.DAT`)**: v0.71 (`0x0041ac60`) uses the identical `[keyboard]` `key00`..`key39` loader as v0.40 (`0x00415df0`). Backed up stock v0.71 `KEYBOARD.DAT` to `KEYBOARD.DAT.orig` and ported the user's custom `work/godzilla_040_offline/KEYBOARD.DAT`.
- **Rebalanced XP / Level-Up Curve (`0x00495778`, file `0x094578`)**: Replaced stock v0.71's 50k..6.4M prestige curve with `[0, 0, 500, 1500, 3500, 7000, 12000, 20000, 35000, 60000, 0x7fffffff]` (adding the `0x7fffffff` sentinel at index 10 to fix stock v0.71's Level 9 loop bug in `0x004086d0`). Synced `SCORE_TABLE_V071` in `Godzilla Char Editor.pyw`.
- **Modular Offline Bot & GameMode Engine (`offline_bots.dll` + `BOTS.DAT`)**:
  - Compiled as a standalone 32-bit `pei-i386` DLL (`C:\msys64\mingw32\bin\gcc.exe -m32 -static-libgcc`, only `KERNEL32.dll` + `msvcrt.dll` imports) from `work/tools/offline_bots/` (`offline_bots.h`, `offline_bots.c`, `mode_ffa.c`) and loaded on startup via Cave 5 (`VA 0x00450b00`, hooked from `0x004494bd`, IAT `KERNEL32!LoadLibraryA` @ `0x00492040`).
  - Native `players[]` roster (`0x0072d288`, stride `0xa4`, capacity 500; Summary copy @ `0x007158d0` via `0x0044b965`; max index `0x0076ca64`): `+0x00 player_id`, `+0x02 name`, `+0x2c deaths`, `+0x2e kills`, `+0x32 score`, `+0x36 team`, `+0x3c role`, `+0x56 actor_idx` (ReporterCam POV), `+0x98 squad`.
  - Direct actor spawning via `0x004301b0` (`alloc_actor`) + `0x004335f0` (`next_uid`) + `0x0042bcf0` (`init_monster_actor`) + `0x00426790` (`register_actor_in_grid`) at arena droppoints (`0x006f8370[]` / `0x006f83c4[]`), completely independent of `WORLD.DAT` `[mongenNN]`.
  - Hooks: `0x0044b14a` (match start), `0x0044b178` (per-frame tick), `0x0044b9e8` (match end + winner ID `[0x729924]+0x44` + `+50%` winner XP bonus), `0x0043293b` (`[mongenNN]` gate – suppressed in `mode=ffa`, untouched in `mode=classic`), `0x0042f580` (actor death), `0x0042fa80` (local player death).
  - Supports dynamic `bot_count=1..48` from editable `BOTS.DAT` pool, full class loadouts (Baby Godzilla 6-charge `#3 Breath Burst` + `#16 Lunge` / `#15 Bite` / `#34 Tail` melee rotation; Soldier/Scientist primary+secondary), live HUD kill-feed (`0x00425fb0`), and Reporter `-100` kill penalty groundwork for TDM.
