"""Audit work/ghidra/symbols_071.json for completeness, collisions, weak labels, FID conflicts,
thunk_FUN_* names, and style/hygiene issues.
"""
from __future__ import annotations

import json
import re
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SYM_PATH = ROOT / "work" / "ghidra" / "symbols_071.json"


def main() -> None:
    d = json.loads(SYM_PATH.read_text(encoding="utf-8"))
    funcs = d["functions"]

    fid_conflicts = [f for f in funcs if "FID_conflict" in f["name"]]
    thunk_funs = [f for f in funcs if "FUN_" in f["name"]]
    lows = [f for f in funcs if f["confidence"] == "low"]
    meds = [f for f in funcs if f["confidence"] == "medium"]
    unks = [f for f in funcs if f["name"].startswith("unk_") or "_helper_" in f["name"]]
    builtins = [f for f in funcs if f["confidence"] == "ghidra_builtin"]
    non_unwind_builtins = [f for f in builtins if not f["name"].startswith("Unwind@")]
    unwinds = [f for f in builtins if f["name"].startswith("Unwind@")]
    dups = [k for k, v in Counter(f["name"].lower() for f in funcs).items() if v > 1]
    em_dashes = [f for f in funcs if "\u2014" in f["comment"] or "\u2014" in f["name"]]
    stale_fun_comments = [f for f in funcs if "FUN_004" in f["comment"]]

    print(f"Total functions        : {len(funcs)}")
    print(f"Confidence breakdown   : {d['confidence_breakdown']}")
    print(f"FID_conflict names     : {len(fid_conflicts)}")
    for f in fid_conflicts:
        print(f"  FID  {f['va']} {f['name']}")
    print(f"Any 'FUN_' in name     : {len(thunk_funs)}")
    for f in thunk_funs:
        print(f"  FUN  {f['va']} {f['name']} | {f['comment']}")
    print(f"Low confidence         : {len(lows)}")
    print(f"Medium confidence      : {len(meds)}")
    print(f"unk_* or *_helper_*    : {len(unks)}")
    print(f"Duplicate names (ci)   : {len(dups)} -> {dups[:15]}")
    print(f"Em-dashes in name/cmt  : {len(em_dashes)}")
    print(f"Comments citing FUN_*  : {len(stale_fun_comments)}")
    print(f"Ghidra Unwind@*        : {len(unwinds)}")
    print(f"Other ghidra_builtin   : {len(non_unwind_builtins)}")
    for f in non_unwind_builtins:
        print(f"  BLT  {f['va']} {f['name']}")


if __name__ == "__main__":
    main()
