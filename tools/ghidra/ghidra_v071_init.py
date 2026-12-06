r"""Initialize the Godzilla Online v0.71 Ghidra project and export a full function inventory.

Usage:
    C:\Users\onlyu\tools\ghidra-mcp-venv\Scripts\python.exe work\tools\ghidra_v071_init.py
"""
from __future__ import annotations

import json
import os
import sys
from pathlib import Path

TOOLS_DIR = Path.home() / "tools"
GHIDRA_DIR = TOOLS_DIR / "ghidra_12.1.4_PUBLIC"
PROJ_DIR = TOOLS_DIR / "ghidra-projects" / "godzilla98-online" / "godzilla071"
PROJ_NAME = "godzilla071"
REPO_ROOT = Path(__file__).resolve().parents[2]
EXE_PATH = REPO_ROOT / "godzilla-v0.71" / "GODZILLA.EXE"
OUT_DIR = REPO_ROOT / "work" / "ghidra" / "v071"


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

    PROJ_DIR.mkdir(parents=True, exist_ok=True)
    OUT_DIR.mkdir(parents=True, exist_ok=True)

    import pyghidra

    pyghidra.start()

    already_exists = (PROJ_DIR / f"{PROJ_NAME}.gpr").is_file()
    print(f"Opening {EXE_PATH} in {PROJ_DIR} (already_exists={already_exists})...", flush=True)

    with pyghidra.open_program(
        str(EXE_PATH),
        project_location=str(PROJ_DIR),
        project_name=PROJ_NAME,
        analyze=not already_exists,
    ) as flat:
        from ghidra.util.task import ConsoleTaskMonitor

        prog = flat.getCurrentProgram()
        mem = prog.getMemory()
        fm = prog.getFunctionManager()
        listing = prog.getListing()
        refmgr = prog.getReferenceManager()
        mon = ConsoleTaskMonitor()

        # Section map (VA <-> raw file offset)
        sections = []
        for blk in mem.getBlocks():
            src_infos = blk.getSourceInfos()
            file_off = None
            if src_infos and len(src_infos) > 0:
                fo = src_infos[0].getFileBytesOffset()
                if fo >= 0:
                    file_off = int(fo)
            sections.append({
                "name": blk.getName(),
                "start": f"0x{blk.getStart().getOffset():08X}",
                "end": f"0x{blk.getEnd().getOffset():08X}",
                "size": int(blk.getSize()),
                "file_offset": f"0x{file_off:08X}" if file_off is not None else None,
                "exec": bool(blk.isExecute()),
                "write": bool(blk.isWrite()),
                "read": bool(blk.isRead()),
            })

        # Defined strings lookup
        strings: dict[int, str] = {}
        for d in listing.getDefinedData(True):
            try:
                if d.hasStringValue():
                    v = d.getValue()
                    if v is not None:
                        s = str(v)
                        if len(s) > 120:
                            s = s[:120] + "..."
                        strings[int(d.getAddress().getOffset())] = s
            except Exception:
                continue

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

        funcs = []
        stats = {
            "total": 0,
            "thunks": 0,
            "external": 0,
            "default_fun": 0,
            "named": 0,
            "in_text": 0,
        }

        for f in fm.getFunctions(True):
            ep = f.getEntryPoint()
            ep_int = int(ep.getOffset())
            name = f.getName()
            is_thunk = bool(f.isThunk())
            is_ext = bool(f.isExternal())
            body = f.getBody()
            size = int(body.getNumAddresses()) if body else 0
            fo = addr_to_file_offset(ep)
            blk = mem.getBlock(ep)
            sec_name = blk.getName() if blk else ""

            stats["total"] += 1
            if is_thunk:
                stats["thunks"] += 1
            if is_ext:
                stats["external"] += 1
            if name.startswith("FUN_"):
                stats["default_fun"] += 1
            else:
                stats["named"] += 1
            if sec_name == ".text":
                stats["in_text"] += 1

            callers = sorted({
                f"0x{int(c.getEntryPoint().getOffset()):08X}"
                for c in f.getCallingFunctions(mon)
            })
            callees = []
            ext_calls = []
            for c in f.getCalledFunctions(mon):
                if c.isExternal() or c.isThunk():
                    target = c.getThunkedFunction(True) if c.isThunk() else c
                    if target is not None and target.isExternal():
                        ext_calls.append(f"{target.getParentNamespace().getName()}::{target.getName()}")
                        continue
                callees.append(f"0x{int(c.getEntryPoint().getOffset()):08X}")
            callees = sorted(set(callees))
            ext_calls = sorted(set(ext_calls))

            # Collect string refs & data refs inside function body
            str_refs = []
            if body is not None:
                it = refmgr.getReferenceIterator(ep)
                while it.hasNext():
                    ref = it.next()
                    if not body.contains(ref.getFromAddress()):
                        break
                    to_off = int(ref.getToAddress().getOffset())
                    if to_off in strings:
                        str_refs.append(strings[to_off])
            str_refs = list(dict.fromkeys(str_refs))[:15]

            thunk_target = None
            if is_thunk:
                t = f.getThunkedFunction(True)
                if t is not None:
                    thunk_target = f"{t.getParentNamespace().getName()}::{t.getName()}"

            funcs.append({
                "va": f"0x{ep_int:08X}",
                "file_offset": f"0x{fo:08X}" if fo is not None else None,
                "section": sec_name,
                "size": size,
                "name": name,
                "is_thunk": is_thunk,
                "thunk_target": thunk_target,
                "calling_convention": f.getCallingConventionName(),
                "signature": str(f.getPrototypeString(False, False)),
                "callers": callers,
                "callees": callees,
                "ext_calls": ext_calls,
                "strings": str_refs,
            })

        inv = {
            "program": prog.getName(),
            "exe_path": str(EXE_PATH),
            "project_dir": str(PROJ_DIR),
            "project_name": PROJ_NAME,
            "sections": sections,
            "stats": stats,
            "functions": funcs,
        }

        inv_path = OUT_DIR / "inventory.json"
        inv_path.write_text(json.dumps(inv, indent=1), encoding="utf-8")
        print(f"Wrote {inv_path}", flush=True)
        print("Stats:", json.dumps(stats, indent=2), flush=True)
        print("Sections:", json.dumps(sections, indent=2), flush=True)


if __name__ == "__main__":
    main()
