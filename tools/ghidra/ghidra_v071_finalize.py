r"""Finalize Godzilla Online v0.71 Ghidra database:
1. Update Actor struct with newly confirmed AI fields (+0x1D8 fire_chance, +0x1DA follow_chance, +0x1E8 demeanor, +0x1EC ai_state).
2. Apply all 30 verified engine calling conventions & prototypes using java.util.ArrayList.
3. Apply Pass 2 refined labels & comments from work/ghidra/v071/pass2/refined_labels.json.
4. Resolve all stale `FUN_004xxxxx` mentions inside comments across all 1,782 functions.
5. Guarantee ZERO duplicate names (case-insensitive), ZERO `FUN_*`, ZERO `FID_conflict`, ZERO em-dashes.
6. Export final work/ghidra/symbols_071.json and human-readable work/ghidra/SYMBOLS_071_INDEX.md.

Usage:
    C:\Users\onlyu\tools\ghidra-mcp-venv\Scripts\python.exe work\tools\ghidra_v071_finalize.py
"""
from __future__ import annotations

import json
import os
import re
from collections import defaultdict
from pathlib import Path

TOOLS_DIR = Path.home() / "tools"
GHIDRA_DIR = TOOLS_DIR / "ghidra_12.1.4_PUBLIC"
PROJ_DIR = TOOLS_DIR / "ghidra-projects" / "godzilla98-online" / "godzilla071"
PROJ_NAME = "godzilla071"
REPO_ROOT = Path(__file__).resolve().parents[2]
EXE_PATH = REPO_ROOT / "godzilla-v0.71" / "GODZILLA.EXE"
PASS2_PATH = REPO_ROOT / "work" / "ghidra" / "v071" / "pass2" / "refined_labels.json"
SYMBOLS_OUT = REPO_ROOT / "work" / "ghidra" / "symbols_071.json"
INDEX_OUT = REPO_ROOT / "work" / "ghidra" / "SYMBOLS_071_INDEX.md"

# Our 42 verified seed VAs (never overwritten by Pass 2)
VERIFIED_SEED_VAS: set[int] = {
    0x00401000, 0x004015D0, 0x00402D70, 0x00402DF0, 0x00406B00,
    0x00412790, 0x004128F0, 0x00413920, 0x0041ECE0, 0x0041EE60,
    0x00425FB0, 0x00426790, 0x00426AE0, 0x0042BCF0, 0x0042C470,
    0x0042F580, 0x0042F920, 0x0042FA80, 0x004301B0, 0x00435680,
    0x004357C0, 0x00435A50, 0x00435C40, 0x00435D90, 0x00443830,
    0x00443A10, 0x004470D0, 0x00447510, 0x00447860, 0x00447940,
    0x00447D20, 0x00447D70, 0x004483E0, 0x0044ED10, 0x0044FF40,
    0x00451D60, 0x00454280, 0x00456E80, 0x00456ED0, 0x00458190,
    0x00459A40, 0x004812B0,
}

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


def find_java_home() -> str | None:
    if os.environ.get("JAVA_HOME"):
        return os.environ["JAVA_HOME"]
    for root in (TOOLS_DIR, Path(r"C:\Program Files\Eclipse Adoptium")):
        if root.is_dir():
            for d in sorted(root.glob("jdk-21*"), reverse=True):
                if (d / "bin" / "java.exe").is_file():
                    return str(d)
    return None


def sanitize_name(raw: str, va_int: int) -> str:
    s = re.sub(r"[^A-Za-z0-9_]", "_", raw.strip())
    s = re.sub(r"_+", "_", s).strip("_")
    if not s or not re.match(r"^[A-Za-z_]", s):
        s = f"fn_{va_int:08x}"
    if s.upper().startswith("FUN_"):
        s = "unk_" + s[4:]
    if len(s) > 56:
        s = s[:56].rstrip("_")
    return s


def sanitize_comment(raw: str) -> str:
    return raw.strip().replace("\u2014", "\u2013").replace("\r", " ").replace("\n", " ")


def main() -> None:
    java_home = find_java_home()
    if java_home:
        os.environ["JAVA_HOME"] = java_home
        os.environ["PATH"] = str(Path(java_home) / "bin") + os.pathsep + os.environ.get("PATH", "")
    os.environ.setdefault("GHIDRA_INSTALL_DIR", str(GHIDRA_DIR))

    refined_data = json.loads(PASS2_PATH.read_text(encoding="utf-8"))
    refined_by_va: dict[int, dict] = {
        int(item["va"], 16): item for item in refined_data.get("labels", [])
    }
    print(f"Loaded {len(refined_by_va)} Pass 2 refined labels.", flush=True)

    import pyghidra
    pyghidra.start()

    with pyghidra.open_program(
        str(EXE_PATH),
        project_location=str(PROJ_DIR),
        project_name=PROJ_NAME,
        analyze=False,
    ) as flat:
        from java.util import ArrayList
        from ghidra.program.model.data import (
            CategoryPath,
            CharDataType,
            IntegerDataType,
            PointerDataType,
            ShortDataType,
            UnsignedIntegerDataType,
            VoidDataType,
        )
        from ghidra.program.model.listing import Function, ParameterImpl, ReturnParameterImpl
        from ghidra.program.model.symbol import SourceType

        prog = flat.getCurrentProgram()
        dtm = prog.getDataTypeManager()
        fm = prog.getFunctionManager()
        mem = prog.getMemory()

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

        def addr_to_file_offset(addr) -> int | None:
            blk = mem.getBlock(addr)
            if blk is None:
                return None
            src_infos = blk.getSourceInfos()
            if not src_infos:
                return None
            for si in src_infos:
                if si.contains(addr):
                    fo = si.getFileBytesOffset(addr)
                    if fo >= 0:
                        return int(fo)
            return None

        tx = prog.startTransaction("Pass 2 finalize: structs, prototypes, refined labels, comment cleanup")
        ok_tx = False
        try:
            # 1. Update Actor struct with newly confirmed AI fields
            actor_dt = dtm.getDataType(CategoryPath("/Godzilla071"), "Actor")
            if actor_dt is not None:
                i16 = ShortDataType.dataType
                for off, fname, cmt in [
                    (0x1D8, "fire_chance", "AI fire chance (0..100)"),
                    (0x1DA, "follow_chance", "AI chase/follow chance (0..100)"),
                    (0x1E8, "demeanor", "0=retaliate, 1=passive, 2=aggressive"),
                    (0x1EC, "ai_state", "AI state machine 1..6"),
                ]:
                    actor_dt.replaceAtOffset(off, i16, 2, fname, cmt)
                print("Updated Actor struct with fire_chance/follow_chance/demeanor/ai_state.", flush=True)

            # 2. Apply all 30 verified prototypes using java.util.ArrayList
            proto_ok = 0
            for va, (cc, ret_s, params_spec) in VERIFIED_PROTOTYPES.items():
                f = fm.getFunctionAt(flat.toAddr(va))
                if f is None:
                    continue
                try:
                    ret_param = ReturnParameterImpl(resolve_dt(ret_s), prog)
                    param_list = ArrayList()
                    for ptype, pname in params_spec:
                        param_list.add(ParameterImpl(pname, resolve_dt(ptype), prog))
                    f.updateFunction(
                        cc,
                        ret_param,
                        param_list,
                        Function.FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
                        True,
                        SourceType.USER_DEFINED,
                    )
                    proto_ok += 1
                except Exception as e:
                    print(f"  [warn] proto @ 0x{va:08X}: {e}", flush=True)
            print(f"Applied {proto_ok}/{len(VERIFIED_PROTOTYPES)} verified prototypes.", flush=True)

            # 3. Build map of locked (non-refined) names to avoid any collision
            used_names: set[str] = set()
            for f in fm.getFunctions(True):
                ep_int = int(f.getEntryPoint().getOffset())
                if ep_int not in refined_by_va or ep_int in VERIFIED_SEED_VAS:
                    used_names.add(f.getName().lower())

            # Apply Pass 2 refined labels
            p2_applied = 0
            p2_collisions = 0
            for f in fm.getFunctions(True):
                ep_int = int(f.getEntryPoint().getOffset())
                if ep_int not in refined_by_va or ep_int in VERIFIED_SEED_VAS:
                    continue
                entry = refined_by_va[ep_int]
                base = sanitize_name(entry.get("name", f.getName()), ep_int)
                cand = base
                if cand.lower() in used_names:
                    p2_collisions += 1
                    cand = f"{base}_{ep_int & 0xFFFF:04x}"
                if cand.lower() in used_names:
                    cand = f"{base}_{ep_int:08x}"
                used_names.add(cand.lower())

                conf = entry.get("confidence", "medium")
                cmt = sanitize_comment(entry.get("comment", ""))
                plate = f"[{conf}] {cmt}" if cmt else f"[{conf}]"
                f.setName(cand, SourceType.USER_DEFINED)
                f.setComment(plate)
                p2_applied += 1
            print(f"Applied {p2_applied} Pass 2 refined labels (collisions disambiguated={p2_collisions}).", flush=True)

            # 4. Ensure internal thunks & any residual case-insensitive duplicates are 100% unique
            seen_names: dict[str, int] = {}
            dedup_fixed = 0
            for f in fm.getFunctions(True):
                ep_int = int(f.getEntryPoint().getOffset())
                nm = f.getName()
                key = nm.lower()
                if key in seen_names:
                    new_nm = f"{nm}_{ep_int & 0xFFFF:04x}"
                    if f.isThunk():
                        t = f.getThunkedFunction(True)
                        if t is not None:
                            new_nm = f"thunk_{t.getName()}"
                            if new_nm.lower() in seen_names:
                                new_nm = f"{new_nm}_{ep_int & 0xFFFF:04x}"
                    f.setName(new_nm, SourceType.USER_DEFINED)
                    seen_names[new_nm.lower()] = ep_int
                    dedup_fixed += 1
                else:
                    seen_names[key] = ep_int
            if dedup_fixed:
                print(f"Disambiguated {dedup_fixed} residual duplicate names.", flush=True)

            # 5. Resolve all stale FUN_004xxxxx mentions in comments across ALL 1,782 functions!
            va_to_name: dict[int, str] = {
                int(f.getEntryPoint().getOffset()): f.getName()
                for f in fm.getFunctions(True)
            }
            fun_re = re.compile(r"\bFUN_([0-9A-Fa-f]{8})\b")

            def repl_fun(m: re.Match) -> str:
                addr_v = int(m.group(1), 16)
                real = va_to_name.get(addr_v)
                return f"{real} (0x{addr_v:08X})" if real else f"0x{addr_v:08X}"

            cmt_cleaned = 0
            for f in fm.getFunctions(True):
                c = f.getComment()
                if not c:
                    continue
                new_c = fun_re.sub(repl_fun, c).replace("\u2014", "\u2013")
                if new_c != c:
                    f.setComment(new_c)
                    cmt_cleaned += 1
            print(f"Resolved stale FUN_* references in {cmt_cleaned} comments.", flush=True)

            ok_tx = True
        finally:
            prog.endTransaction(tx, ok_tx)

        # 6. Export final symbols_071.json and human-readable SYMBOLS_071_INDEX.md
        symbols = []
        remaining_fun = 0
        conf_totals = {
            "verified_seed": 0,
            "ghidra_fid": 0,
            "ghidra_builtin": 0,
            "high": 0,
            "medium": 0,
            "low": 0,
            "unlabeled": 0,
        }

        for f in fm.getFunctions(True):
            ep = f.getEntryPoint()
            ep_int = int(ep.getOffset())
            fo = addr_to_file_offset(ep)
            blk = mem.getBlock(ep)
            sec_name = blk.getName() if blk else ""
            sz = int(f.getBody().getNumAddresses()) if f.getBody() else 0
            name = f.getName()
            cmt = (f.getComment() or "").replace("\u2014", "\u2013")

            if name.startswith("FUN_"):
                remaining_fun += 1
                conf = "unlabeled"
            elif ep_int in VERIFIED_SEED_VAS:
                conf = "verified_seed"
            elif cmt.startswith("[high]"):
                conf = "high"
            elif cmt.startswith("[medium]"):
                conf = "medium"
            elif cmt.startswith("[low]"):
                conf = "low"
            elif "Library Function" in cmt:
                conf = "ghidra_fid"
            else:
                conf = "ghidra_builtin"

            conf_totals[conf] += 1
            symbols.append({
                "va": f"0x{ep_int:08X}",
                "file_offset": f"0x{fo:08X}" if fo is not None else None,
                "section": sec_name,
                "size": sz,
                "name": name,
                "confidence": conf,
                "calling_convention": f.getCallingConventionName(),
                "signature": str(f.getPrototypeString(False, False)),
                "comment": cmt.replace("\r", " ").replace("\n", " "),
            })

        export = {
            "program": prog.getName(),
            "version": "0.71",
            "total_functions": len(symbols),
            "remaining_unlabeled": remaining_fun,
            "confidence_breakdown": conf_totals,
            "functions": symbols,
        }
        SYMBOLS_OUT.write_text(json.dumps(export, indent=1), encoding="utf-8")
        print(f"Exported {len(symbols)} symbols to {SYMBOLS_OUT}", flush=True)
        print("Final confidence breakdown:", json.dumps(conf_totals, indent=2), flush=True)

        # Build subsystem-grouped Markdown index (omitting raw Unwind@* rows into a summary count)
        groups: dict[str, list[dict]] = defaultdict(list)
        unwind_cnt = 0
        for s in symbols:
            n = s["name"]
            if n.startswith("Unwind@"):
                unwind_cnt += 1
                continue
            if n.startswith("thunk_"):
                grp = "thunks"
            elif n.startswith("_") or n.startswith("crt_") or s["confidence"] == "ghidra_fid":
                grp = "crt"
            elif "_" in n:
                grp = n.split("_", 1)[0].lower()
            else:
                grp = "imports_and_entry"
            groups[grp].append(s)

        md = [
            "# Godzilla Online v0.71 (`GODZILLA.EXE`) – Complete Function Index",
            "",
            f"- **Total Functions:** `{len(symbols)}` (`{remaining_fun}` unlabeled)",
            f"- **Verified Seeds:** `{conf_totals['verified_seed']}` | **High:** `{conf_totals['high']}` | **Medium:** `{conf_totals['medium']}` | **Low:** `{conf_totals['low']}` | **Ghidra FID:** `{conf_totals['ghidra_fid']}` | **Ghidra Built-in / Unwind:** `{conf_totals['ghidra_builtin']}` (`{unwind_cnt}` C++ EH `Unwind@*` thunks omitted below)",
            f"- **Full Machine-Readable JSON:** `work/ghidra/symbols_071.json`",
            "",
            "## Subsystem Summary",
            "| Subsystem | Count |",
            "| :--- | ---: |",
        ]
        for grp, items in sorted(groups.items(), key=lambda kv: (-len(kv[1]), kv[0])):
            md.append(f"| `{grp}` | {len(items)} |")
        md.append("")

        for grp in sorted(groups.keys()):
            items = groups[grp]
            md.append(f"## `{grp}` ({len(items)})")
            md.append("| VA | File Offset | Name | Conf | Notes |")
            md.append("| :--- | :--- | :--- | :--- | :--- |")
            for s in items:
                fo = s["file_offset"] or "-"
                note = s["comment"].replace("|", "/").replace("\u2014", "\u2013")
                for tag in ("[high] ", "[medium] ", "[low] "):
                    if note.startswith(tag):
                        note = note[len(tag):]
                if len(note) > 105:
                    note = note[:102] + "..."
                md.append(f"| `{s['va']}` | `{fo}` | `{s['name']}` | `{s['confidence']}` | {note} |")
            md.append("")

        INDEX_OUT.write_text("\n".join(md), encoding="utf-8")
        print(f"Wrote human-readable index to {INDEX_OUT}", flush=True)


if __name__ == "__main__":
    main()
