# Contributing to Godzilla Online v0.71 Offline Edition

Contributions, bug reports, engine findings, and note-sharing with other *Godzilla Online* preservation projects are very welcome!

## Ground Rules
1. **Strict Clean-Room Discipline:** Never commit copyrighted 1998 game binaries (`GODZILLA.EXE`, `commeg32.dll`, `initar.dll`, `mss32.dll`), maps, voxels, textures, audio, or code copied from unlicensed third-party sources.
2. **Verified Addresses & Guarded Patching:**
   - Document both **Virtual Address (`0x004xxxxx`)** and **raw file offset** for every `GODZILLA.EXE` v0.71 hook or patch.
   - All runtime hooks in `src/offline_bots/hooks.c` must use `patch_verified_call()` or `patch_verified_jmp()` against verified stock bytes.
   - All static EXE patches in `src/launcher/godzilla_launcher.c` and `tools/build_godzilla_071_patched.py` must stay 100% byte-identical and use `patch_exact()`.
3. **Zero-Warning 32-Bit Builds:**
   - `src/offline_bots/build_offline_bots.ps1` must build cleanly with `-m32 -O2 -Wall -Wextra -Werror` and import strictly `KERNEL32.dll` + `msvcrt.dll`.
   - `src/launcher/build_launcher.ps1` must build cleanly with `-m32 -O2 -Wall -Wextra -Werror` and import only standard Windows system DLLs.
4. **Keep `PROJECT_CONTEXT.md` Synced:** Update `PROJECT_CONTEXT.md` whenever adding or modifying a hook, struct offset, or `BOTS.DAT` option.
