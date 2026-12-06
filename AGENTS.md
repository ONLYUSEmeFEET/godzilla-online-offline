# Godzilla Online v0.71 Offline Recomp – Project Rules

These rules apply to all C, x86 assembly/hook, Python patcher, Ghidra reverse-engineering, bot AI, and game-mode work in `godzilla98-online-recomp`.

## 1. Read Ground Truth First (Binary RE & Asset Discipline)
- Before proposing or writing any hook, code cave, struct offset, or engine call, verify ground truth directly against clean `godzilla-v0.71/GODZILLA.EXE` and built `work/godzilla_071_offline/godzilla_offline.exe`.
- **Virtual Address + File Offset Rule:** Always convert and state **both** virtual address (`0x004xxxxx`) and raw file offset when documenting or patching `GODZILLA.EXE` locations.
- **Corroborate Ghidra / Disassembly Output:** Verify original bytes, calling conventions (`__cdecl`, `__stdcall`, `__fastcall`, stack cleanup `ret N`), live registers, and `EFLAGS` dependencies against the actual binary before patching.
- **Guarded Patching Only:** Every EXE patch in `tools/build_godzilla_071_patched.py` and `src/launcher/godzilla_launcher.c` must use `patch_exact()`, and every runtime DLL hook in `src/offline_bots/hooks.c` must use `patch_verified_call()` or `patch_verified_jmp()` against verified expected bytes.
- **Read-Only Archive & Reference Rules:**
  - Never modify `godzilla-v0.71/` or `work/godzilla_040_offline/`.
  - Never copy code from `godzilla-dump/` (no license – reference facts, formats, and retail rules only).
- **Verified vs. Hypothesis Discipline:** Explicitly separate **confirmed facts** (with `file:line`, VA + file offset, and hex bytes) from **hypotheses** to verify at runtime.

## 2. Keep Documentation Synced
- Keep `PROJECT_CONTEXT.md` updated whenever adding or changing a hook, code cave, struct offset, or `BOTS.DAT` option.
- **Use en-dashes (`–`), never em-dashes (`—`):** Avoid em-dashes in READMEs, specs, plans, and comments/docstrings; use en-dashes (`–`) or standard hyphens instead.

## 3. Quality Pipeline (`recomp-egm-review`, `x86-asm-hooks`, `recomp-qa-hunter`, `recomp-visual-scout`) & Global Skills
- **Upstream Design & Specs (`egm` plugin):** Use `/egm:egm-brainstorm` and `/egm:egm-draft` for upstream ideation/design docs, and `/egm:egm-drift-report` to catch spec drift.
- **Global Recomp & Release Skills:** Follow global `recomp-pipeline`, `windows-recomp-release`, and `windows-powershell-cli` for C99 lifting, MinGW builds, DLL bundling, and `gh` releases.
- **Elephant-Goldfish Gate (`recomp-egm-review`):** Any non-trivial hook, code cave, Reporter/HUD fix, or Bot Brain phase needs a self-contained spec (`specs/<feature>.md`) that has passed a **Goldfish Spec Review** before implementation, and a **Goldfish Diff Review** after building and testing.
- A Goldfish review only counts if it ran in **fresh read-only subagents** (`ground_truth`, `engine_safety`, `regression`) that saw only the spec/diff, cited files, `AGENTS.md`, `PROJECT_CONTEXT.md`, and read-only binary inspection. Read-only reviewers must never edit workspace files, compile, or call Ghidra mutation tools.
- **x86 Hook Safety (`x86-asm-hooks`):** Follow strict displaced-instruction, register-liveness, `EFLAGS`, stack-balance, and calling-convention checks for every naked stub and code cave.
- **QA & Visual Verification (`recomp-qa-hunter`, `recomp-visual-scout`):** Run hook/log/telemetry checks after builds and visually inspect screenshots whenever modifying HUD frames, map dots, nametags, or rendering.

## 4. Build & ABI Invariants
- **32-Bit x86 Toolchain:** `GODZILLA.EXE` is a 32-bit x86 Windows PE binary (MSVC 1998 ABI). `offline_bots.dll` compiles via `powershell -ExecutionPolicy Bypass -File src\offline_bots\build_offline_bots.ps1` (`C:\msys64\mingw32\bin\gcc.exe`, `-Wall -Wextra -Werror -static-libgcc`, zero warnings, only `KERNEL32.dll` + `msvcrt.dll`), and `godzilla_launcher.exe` compiles via `powershell -ExecutionPolicy Bypass -File src\launcher\build_launcher.ps1`.
- **Patched EXE Builder (Dev Verification):** `python tools\build_godzilla_071_patched.py` rebuilds `work\godzilla_071_offline\godzilla_offline.exe` from clean `godzilla-v0.71\GODZILLA.EXE` (must remain 100% byte-identical to `src/launcher/godzilla_launcher.c`).
- **Dedicated Bot ID Space:** All managed bots use `BOT_ID_BASE = 30000` (`30000 + roster_slot`, fits `int16_t`) for both `PE_OFF_ID` and `ACT_OFF_UID` so bot IDs never collide with local/engine UIDs.
