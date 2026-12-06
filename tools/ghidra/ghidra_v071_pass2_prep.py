r"""Pass 2 preparation for Godzilla Online v0.71 Ghidra project:
1. Update Actor struct with verified AI fields (+0x1D2, +0x1DC, +0x1DE, +0x1EC).
2. Apply verified calling conventions & prototypes to core engine seed functions.
3. Disambiguate auto-propagated thunk duplicates (thunk_<target>).
4. Re-decompile all low/medium/unk_/*_helper_*/FID_conflict/_abort functions with full
   Pass 1 callgraph names applied, into chunked C files under work/ghidra/v071/pass2/.

Usage:
    C:\Users\onlyu\tools\ghidra-mcp-venv\Scripts\python.exe work\tools\ghidra_v071_pass2_prep.py
"""
from __future__ import annotations

import json
import os
from pathlib import Path

TOOLS_DIR = Path.home() / "tools"
GHIDRA_DIR = TOOLS_DIR / "ghidra_12.1.4_PUBLIC"
PROJ_DIR = TOOLS_DIR / "ghidra-projects" / "godzilla98-online" / "godzilla071"
PROJ_NAME = "godzilla071"
REPO_ROOT = Path(__file__).resolve().parents[2]
EXE_PATH = REPO_ROOT / "godzilla-v0.71" / "GODZILLA.EXE"
SYM_PATH = REPO_ROOT / "work" / "ghidra" / "symbols_071.json"
PASS2_DIR = REPO_ROOT / "work" / "ghidra" / "v071" / "pass2"

# Verified exact calling conventions & signatures for core engine functions
# Format: va -> (calling_conv, return_type, [(param_type, param_name), ...])
VERIFIED_PROTOTYPES: dict[int, tuple[str, str, list[tuple[str, str]]]] = {
    0x00401000: ("__fastcall", "void", [("void*", "ctx"), ("int", "actor_idx")]),
    0x00402D70: ("__fastcall", "short", [("char*", "name"), ("int", "color_idx")]),
    0x00402DF0: ("__fastcall", "void", [("int", "slot")]),
    0x00406B00: ("__fastcall", "void", [("void*", "ctx"), ("int", "slot")]),
    0x00412790: ("__fastcall", "void", [("int", "lock_id")]),
    0x004128F0: ("__fastcall", "void", [("int", "lock_id")]),
    0x00413920: ("__cdecl", "uint", []),
    0x0041ECE0: ("__fastcall", "int", [("int", "player_id")]),
    0x0041EE60: ("__fastcall", "int", [("int", "player_id")]),
    0x00425FB0: ("__fastcall", "void", [("int", "chan"), ("char*", "msg"), ("int", "color"), ("int", "flag")]),
    0x00426790: ("__fastcall", "void", [("int", "actor_idx")]),
    0x00426AE0: ("__fastcall", "void", [("int", "points")]),
    0x0042BCF0: ("__fastcall", "void", [("int", "actor_idx"), ("int", "mtype")]),
    0x0042F580: ("__fastcall", "void", [("int", "actor_idx")]),
    0x0042F920: ("__fastcall", "void", [("int", "actor_idx")]),
    0x004301B0: ("__fastcall", "int", [("int", "actor_type")]),
    0x004357C0: ("__fastcall", "void", [("int", "actor_idx"), ("int", "item_type")]),
    0x00435C40: ("__fastcall", "int", [("int", "actor_idx"), ("int", "stage"), ("int", "play_fx"), ("int", "instant_flag")]),
    0x00435D90: ("__cdecl", "int", []),
    0x00443830: ("__fastcall", "int", [("int", "x"), ("int", "y"), ("int", "cur_z"), ("int", "flag")]),
    0x00443A10: ("__fastcall", "int", [("int", "x"), ("int", "y")]),
    0x004470D0: ("__fastcall", "void", [("PlayerCtx*", "pctx"), ("int", "dt_ms")]),
    0x00447510: ("__fastcall", "int", [("int", "px"), ("int", "py"), ("int", "pz_eye"), ("int", "tx"), ("int", "ty"), ("int", "tz_mid")]),
    0x00447860: ("__cdecl", "int", []),
    0x0044ED10: ("__fastcall", "void", [("void*", "ctx")]),
    0x0044FF40: ("__cdecl", "void", []),
    0x00451D60: ("__fastcall", "void", [("int", "shooter_actor")]),
    0x00454280: ("__fastcall", "int", [("PlayerCtx*", "pctx"), ("int*", "max_dist"), ("int*", "out_hit_type"), ("int", "a2"), ("int", "a3"), ("int", "a4")]),
    0x00458190: ("__fastcall", "int", [("int", "dice"), ("int", "num_dice"), ("int", "base")]),
    0x00459A40: ("__fastcall", "int", [("int", "trig_id"), ("int", "new_state"), ("int", "flag")]),
}

# Verified extra globals observed consistently across Pass 1
EXTRA_GLOBALS: list[tuple[int, str]] = [
    (0x0076C7D4, "g_frame_dt_deci_ms"),
    (0x004D4160, "g_guild_name_str"),
    (0x004D4180, "g_guild_tag_str"),
    (0x00631030, "g_keycfg_slots"),
    (0x00956640, "g_floor_height_grid"),
]


def find_java_home() -> str | None:
    if os.environ.get("JAVA_HOME"):
        return os.environ["JAVA_HOME"]
    for root in (TOOLS_DIR, Path(r"C:\Program Files\Eclipse Adoptium")):
        if root.is_dir():
            for d in sorted(root.glob("jdk-21*"), reverse=True):
                if (d / "bin" / "java.exe").is_file():
                    return str(d)
    return None


def main() -> None:
    java_home = find_java_home()
    if java_home:
        os.environ["JAVA_HOME"] = java_home
        os.environ["PATH"] = str(Path(java_home) / "bin") + os.pathsep + os.environ.get("PATH", "")
    os.environ.setdefault("GHIDRA_INSTALL_DIR", str(GHIDRA_DIR))

    PASS2_DIR.mkdir(parents=True, exist_ok=True)
    sym_data = json.loads(SYM_PATH.read_text(encoding="utf-8"))

    # Select all Pass 2 refinement targets
    target_vas: set[int] = set()
    for f in sym_data["functions"]:
        va_int = int(f["va"], 16)
        name = f["name"]
        conf = f["confidence"]
        if (
            conf in ("low", "medium")
            or "FID_conflict" in name
            or name.startswith("unk_")
            or "_helper_" in name
            or name.lower() == "_abort"
        ):
            target_vas.add(va_int)

    print(f"Selected {len(target_vas)} Pass 2 refinement targets.", flush=True)

    import pyghidra
    pyghidra.start()

    with pyghidra.open_program(
        str(EXE_PATH),
        project_location=str(PROJ_DIR),
        project_name=PROJ_NAME,
        analyze=False,
    ) as flat:
        from ghidra.app.decompiler import DecompInterface
        from ghidra.program.model.data import (
            CategoryPath,
            CharDataType,
            DataTypeConflictHandler,
            IntegerDataType,
            PointerDataType,
            ShortDataType,
            UnsignedIntegerDataType,
            VoidDataType,
        )
        from ghidra.program.model.listing import Function, ParameterImpl, ReturnParameterImpl
        from ghidra.program.model.symbol import SourceType
        from ghidra.util.task import ConsoleTaskMonitor

        prog = flat.getCurrentProgram()
        dtm = prog.getDataTypeManager()
        symtab = prog.getSymbolTable()
        fm = prog.getFunctionManager()
        mon = ConsoleTaskMonitor()

        def resolve_dt(tname: str):
            base = tname.rstrip("*")
            ptrs = len(tname) - len(base)
            if base == "void":
                dt = VoidDataType.dataType
            elif base == "int":
                dt = IntegerDataType.dataType
            elif base == "uint":
                dt = UnsignedIntegerDataType.dataType
            elif base == "short":
                dt = ShortDataType.dataType
            elif base == "char":
                dt = CharDataType.dataType
            else:
                dt = dtm.getDataType(CategoryPath("/Godzilla071"), base)
                if dt is None:
                    dt = VoidDataType.dataType
            for _ in range(ptrs):
                dt = PointerDataType(dt)
            return dt

        tx = prog.startTransaction("Pass 2 prep: Actor AI fields, verified prototypes, thunk disambiguation")
        ok_tx = False
        try:
            # 1. Expand Actor struct with verified AI fields
            actor_dt = dtm.getDataType(CategoryPath("/Godzilla071"), "Actor")
            if actor_dt is not None:
                i16 = ShortDataType.dataType
                for off, fname, cmt in [
                    (0x1D2, "aggro_range", "trigger/aggro range"),
                    (0x1DC, "ai_timer", "AI action countdown timer"),
                    (0x1DE, "ai_max_timer", "AI action reload timer"),
                    (0x1EC, "ai_demeanor", "AI demeanor/state 1..6"),
                ]:
                    actor_dt.replaceAtOffset(off, i16, 2, fname, cmt)
                print("Updated Actor struct with 4 verified AI fields.", flush=True)

            # 2. Extra verified globals
            eg_ok = 0
            for va, gname in EXTRA_GLOBALS:
                try:
                    symtab.createLabel(flat.toAddr(va), gname, SourceType.USER_DEFINED)
                    eg_ok += 1
                except Exception as e:
                    print(f"  [warn] global {gname}: {e}", flush=True)
            print(f"Labeled {eg_ok}/{len(EXTRA_GLOBALS)} extra globals.", flush=True)

            # 3. Apply verified prototypes
            proto_ok = 0
            for va, (cc, ret_s, params_spec) in VERIFIED_PROTOTYPES.items():
                f = fm.getFunctionAt(flat.toAddr(va))
                if f is None:
                    continue
                try:
                    ret_param = ReturnParameterImpl(resolve_dt(ret_s), prog)
                    param_objs = [
                        ParameterImpl(pname, resolve_dt(ptype), prog)
                        for ptype, pname in params_spec
                    ]
                    f.updateFunction(
                        cc,
                        ret_param,
                        param_objs,
                        Function.FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
                        True,
                        SourceType.USER_DEFINED,
                    )
                    proto_ok += 1
                except Exception as e:
                    print(f"  [warn] proto @ 0x{va:08X}: {e}", flush=True)
            print(f"Applied {proto_ok}/{len(VERIFIED_PROTOTYPES)} verified function prototypes.", flush=True)

            # 4. Disambiguate auto-propagated thunk duplicates (4 internal thunks)
            thunk_fixed = 0
            for f in fm.getFunctions(True):
                if f.isThunk():
                    t = f.getThunkedFunction(True)
                    if t is not None and not t.isExternal():
                        tname = t.getName()
                        desired = f"thunk_{tname}"
                        if f.getName() != desired:
                            f.setName(desired, SourceType.USER_DEFINED)
                            f.setComment(f"[high] Thunk jumping directly to {tname} (0x{int(t.getEntryPoint().getOffset()):08X})")
                            thunk_fixed += 1
            print(f"Disambiguated {thunk_fixed} internal thunks.", flush=True)

            ok_tx = True
        finally:
            prog.endTransaction(tx, ok_tx)

        # Re-decompile all refinement targets with full Pass 1 callgraph names!
        dec = DecompInterface()
        dec.openProgram(prog)

        targets = [f for f in fm.getFunctions(True) if int(f.getEntryPoint().getOffset()) in target_vas]
        print(f"Re-decompiling {len(targets)} Pass 2 target functions...", flush=True)

        CHUNK_SIZE = 42
        manifest = []
        chunk_idx = 0
        buf = []
        chunk_meta = []

        for idx, f in enumerate(targets):
            ep = int(f.getEntryPoint().getOffset())
            name = f.getName()
            cmt = (f.getComment() or "").replace("\r", " ").replace("\n", " ")
            sz = int(f.getBody().getNumAddresses()) if f.getBody() else 0
            callers = sorted({
                f"{c.getName()}@0x{int(c.getEntryPoint().getOffset()):08X}"
                for c in f.getCallingFunctions(mon)
            })[:12]
            callees = sorted({
                f"{c.getName()}@0x{int(c.getEntryPoint().getOffset()):08X}"
                for c in f.getCalledFunctions(mon)
            })[:15]

            res = dec.decompileFunction(f, 30, mon)
            if res and res.decompileCompleted() and res.getDecompiledFunction():
                code = res.getDecompiledFunction().getC()
            else:
                code = "// DECOMPILE FAILED"

            lines = [ln for ln in code.splitlines() if ln.strip()]
            if len(lines) > 150:
                code_compact = "\n".join(lines[:120] + [f"// ... ({len(lines) - 140} lines omitted) ..."] + lines[-20:])
            else:
                code_compact = "\n".join(lines)

            entry = (
                f"/* === FUNC 0x{ep:08X} | current={name} | size={sz} ===\n"
                f" * prev_comment: {cmt}\n"
                f" * callers: {', '.join(callers) if callers else 'none'}\n"
                f" * callees: {', '.join(callees) if callees else 'none'}\n"
                f" */\n{code_compact}\n"
            )
            buf.append(entry)
            chunk_meta.append({"va": f"0x{ep:08X}", "current_name": name, "size": sz})

            if len(buf) >= CHUNK_SIZE or idx == len(targets) - 1:
                cpath = PASS2_DIR / f"p2_chunk_{chunk_idx:03d}.c"
                cpath.write_text("\n".join(buf), encoding="utf-8")
                manifest.append({
                    "chunk_id": chunk_idx,
                    "file": str(cpath.relative_to(REPO_ROOT)),
                    "start_va": chunk_meta[0]["va"],
                    "end_va": chunk_meta[-1]["va"],
                    "count": len(chunk_meta),
                    "funcs": chunk_meta,
                })
                chunk_idx += 1
                buf = []
                chunk_meta = []

            if (idx + 1) % 100 == 0:
                print(f"  re-decompiled {idx + 1}/{len(targets)}...", flush=True)

        (PASS2_DIR / "manifest.json").write_text(json.dumps(manifest, indent=1), encoding="utf-8")
        print(f"Done! Wrote {chunk_idx} Pass 2 chunks to {PASS2_DIR}.", flush=True)


if __name__ == "__main__":
    main()
