r"""Apply all validated function labels and comments from proposed_labels.json to the
Godzilla Online v0.71 Ghidra project, verify 0 remaining FUN_* functions, and export
the complete repo-tracked symbol map to work/ghidra/symbols_071.json.

Usage:
    C:\Users\onlyu\tools\ghidra-mcp-venv\Scripts\python.exe work\tools\ghidra_v071_apply.py
"""
from __future__ import annotations

import json
import os
import re
from pathlib import Path

TOOLS_DIR = Path.home() / "tools"
GHIDRA_DIR = TOOLS_DIR / "ghidra_12.1.4_PUBLIC"
PROJ_DIR = TOOLS_DIR / "ghidra-projects" / "godzilla98-online" / "godzilla071"
PROJ_NAME = "godzilla071"
REPO_ROOT = Path(__file__).resolve().parents[2]
EXE_PATH = REPO_ROOT / "godzilla-v0.71" / "GODZILLA.EXE"
V071_DIR = REPO_ROOT / "work" / "ghidra" / "v071"
PROPOSED_PATH = V071_DIR / "proposed_labels.json"
SYMBOLS_OUT = REPO_ROOT / "work" / "ghidra" / "symbols_071.json"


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

    proposed_data = json.loads(PROPOSED_PATH.read_text(encoding="utf-8"))
    by_va: dict[int, dict] = {}
    for item in proposed_data.get("labels", []):
        va_int = int(item["va"], 16)
        by_va[va_int] = item

    print(f"Loaded {len(by_va)} proposed labels from {PROPOSED_PATH}", flush=True)

    import pyghidra
    pyghidra.start()

    with pyghidra.open_program(
        str(EXE_PATH),
        project_location=str(PROJ_DIR),
        project_name=PROJ_NAME,
        analyze=False,
    ) as flat:
        from ghidra.program.model.symbol import SourceType

        prog = flat.getCurrentProgram()
        fm = prog.getFunctionManager()
        mem = prog.getMemory()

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

        # Gather all currently used non-FUN_ names to prevent collisions
        used_names: set[str] = set()
        for f in fm.getFunctions(True):
            n = f.getName()
            if not n.startswith("FUN_"):
                used_names.add(n.lower())

        applied = 0
        skipped_already_named = 0
        still_unlabeled = []
        collisions = 0

        tx = prog.startTransaction("Apply full Godzilla v0.71 function labels")
        ok_tx = False
        try:
            for f in fm.getFunctions(True):
                ep_int = int(f.getEntryPoint().getOffset())
                cur_name = f.getName()
                if not cur_name.startswith("FUN_"):
                    if ep_int in by_va:
                        skipped_already_named += 1
                    continue
                if ep_int not in by_va:
                    still_unlabeled.append(f"0x{ep_int:08X}")
                    continue

                entry = by_va[ep_int]
                base_name = sanitize_name(entry.get("name", ""), ep_int)
                cand = base_name
                if cand.lower() in used_names:
                    collisions += 1
                    cand = f"{base_name}_{ep_int & 0xFFFF:04x}"
                if cand.lower() in used_names:
                    cand = f"{base_name}_{ep_int:08x}"
                used_names.add(cand.lower())

                conf = entry.get("confidence", "medium")
                cmt = sanitize_comment(entry.get("comment", ""))
                plate = f"[{conf}] {cmt}" if cmt else f"[{conf}]"

                f.setName(cand, SourceType.USER_DEFINED)
                f.setComment(plate)
                applied += 1
            ok_tx = True
        finally:
            prog.endTransaction(tx, ok_tx)

        print(
            f"Applied {applied} labels (collisions disambiguated={collisions}, "
            f"already_named_kept={skipped_already_named}, still_unlabeled={len(still_unlabeled)}).",
            flush=True,
        )
        if still_unlabeled:
            print("Remaining FUN_*:", still_unlabeled[:20], flush=True)

        # Export complete symbol table
        symbols = []
        remaining_fun = 0
        conf_totals = {"verified_seed": 0, "ghidra_builtin": 0, "high": 0, "medium": 0, "low": 0, "unlabeled": 0}

        for f in fm.getFunctions(True):
            ep = f.getEntryPoint()
            ep_int = int(ep.getOffset())
            fo = addr_to_file_offset(ep)
            blk = mem.getBlock(ep)
            sec_name = blk.getName() if blk else ""
            sz = int(f.getBody().getNumAddresses()) if f.getBody() else 0
            name = f.getName()
            cmt = f.getComment() or ""

            if name.startswith("FUN_"):
                remaining_fun += 1
                conf = "unlabeled"
            elif cmt.startswith("[high]"):
                conf = "high"
            elif cmt.startswith("[medium]"):
                conf = "medium"
            elif cmt.startswith("[low]"):
                conf = "low"
            elif cmt:
                conf = "verified_seed"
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
                "comment": cmt,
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
        print("Confidence breakdown:", json.dumps(conf_totals, indent=2), flush=True)


if __name__ == "__main__":
    main()
