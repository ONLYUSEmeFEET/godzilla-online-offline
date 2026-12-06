#!/usr/bin/env python3
"""
Godzilla Online v0.71 Offline Recomp – CHAR.BIN Character & Squad Tag Editor
Standalone Tkinter GUI + optional CLI (--list, --clear <name>, --set <name> <tag>).

Verified CHAR.BIN layout (746 bytes = 0x2EA):
  0x0000..0x0003: outer version (int32 = 9)
  0x0004..0x0007: inner version (int32 = 9)
  0x0008..0x02E3: 3 x 0xF4 (244-byte) character records (0x0008, 0x00FC, 0x01F0)
    +0x00: name (null-terminated string)
    +0xE8: squad/team tag (strictly 8 bytes: max 7 chars + NUL)
  0x02E4..0x02E5: inner uint16 checksum = csum(data[0x0008:0x02E4])
  0x02E6..0x02E7: padding (0x0000)
  0x02E8..0x02E9: outer uint16 checksum = csum(data[0x0004:0x02E8])
"""
import argparse
import os
import shutil
import struct
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
DEFAULT_CHAR_BIN = os.path.normpath(os.path.join(SCRIPT_DIR, "..", "godzilla_071_offline", "CHAR.BIN"))
REC_START = 0x0008
REC_STRIDE = 0x00F4
NUM_RECS = 3
SQUAD_OFF = 0x00E8
SQUAD_LEN = 8
FILE_SIZE = 0x02EA


def calc_checksum(buf: bytes) -> int:
    """Bit-exact match of retail FUN_00412760 (VA 0x00412760 / raw 0x011B60)."""
    bl = 0x7E
    dl = 0x7E
    for b in buf:
        bl = (bl + b) & 0xFF
        dl = (dl + bl) & 0xFF
    return (dl - (((bl + dl) & 0xFFFF) << 8)) & 0xFFFF


def verify_char_bin(data: bytes):
    if len(data) != FILE_SIZE:
        raise ValueError(f"Expected {FILE_SIZE}-byte CHAR.BIN, got {len(data)} bytes")
    inner_got = struct.unpack_from("<H", data, 0x02E4)[0]
    outer_got = struct.unpack_from("<H", data, 0x02E8)[0]
    inner_exp = calc_checksum(data[0x0008:0x02E4])
    outer_exp = calc_checksum(data[0x0004:0x02E8])
    return (inner_got == inner_exp, outer_got == outer_exp, inner_got, inner_exp, outer_got, outer_exp)


def update_checksums(buf: bytearray) -> None:
    inner = calc_checksum(bytes(buf[0x0008:0x02E4]))
    struct.pack_into("<H", buf, 0x02E4, inner)
    struct.pack_into("<H", buf, 0x02E6, 0)
    outer = calc_checksum(bytes(buf[0x0004:0x02E8]))
    struct.pack_into("<H", buf, 0x02E8, outer)


def read_records(data: bytes):
    recs = []
    for i in range(NUM_RECS):
        base = REC_START + i * REC_STRIDE
        name = data[base:base + 20].split(b"\x00", 1)[0].decode("ascii", errors="replace")
        squad = data[base + SQUAD_OFF:base + SQUAD_OFF + SQUAD_LEN].split(b"\x00", 1)[0].decode("ascii", errors="replace")
        recs.append({"slot": i, "base": base, "name": name, "squad": squad})
    return recs


def write_squad_tag(path: str, slot: int, new_tag: str) -> None:
    raw = bytearray(open(path, "rb").read())
    if len(raw) != FILE_SIZE:
        raise ValueError(f"Unexpected CHAR.BIN size: {len(raw)}")
    tag_bytes = new_tag.encode("ascii", errors="ignore")[:7]
    base = REC_START + slot * REC_STRIDE + SQUAD_OFF
    raw[base:base + SQUAD_LEN] = tag_bytes.ljust(SQUAD_LEN, b"\x00")
    update_checksums(raw)
    bak = path + ".squad.bak"
    if not os.path.exists(bak):
        shutil.copy2(path, bak)
    with open(path, "wb") as f:
        f.write(raw)


def launch_gui(path: str) -> int:
    import tkinter as tk
    from tkinter import messagebox, ttk

    if not os.path.exists(path):
        root = tk.Tk()
        root.withdraw()
        messagebox.showerror("CHAR.BIN Not Found", f"Could not find CHAR.BIN at:\n{path}")
        root.destroy()
        return 1

    root = tk.Tk()
    root.title("Godzilla Online v0.71 – Character & Squad Tag Editor")
    root.geometry("520x300")
    root.resizable(False, False)

    status_var = tk.StringVar()
    entries = []

    def reload_ui():
        data = open(path, "rb").read()
        ok_in, ok_out, ig, ie, og, oe = verify_char_bin(data)
        recs = read_records(data)
        for i, rec in enumerate(recs):
            entries[i]["name_lbl"].config(text=rec["name"] or "(Empty Slot)")
            entries[i]["var"].set(rec["squad"])
        cs_str = "Checksums OK" if (ok_in and ok_out) else f"Checksum WARN (in={ig:04X}/{ie:04X}, out={og:04X}/{oe:04X})"
        status_var.set(f"Loaded {path} – {cs_str}")

    def save_slot(slot: int, clear: bool = False):
        val = "" if clear else entries[slot]["var"].get().strip()[:7]
        if clear:
            entries[slot]["var"].set("")
        try:
            write_squad_tag(path, slot, val)
            reload_ui()
            messagebox.showinfo("Saved", f"Slot {slot + 1} squad tag updated to '{val}' (dual checksums recomputed).")
        except Exception as exc:
            messagebox.showerror("Error", str(exc))

    hdr = ttk.Label(root, text="CHAR.BIN Squad / Team Tag Editor (max 7 chars; blank = No Team)", font=("Segoe UI", 10, "bold"))
    hdr.pack(pady=(12, 8), padx=12, anchor="w")

    frame = ttk.Frame(root, padding=10)
    frame.pack(fill="both", expand=True)

    ttk.Label(frame, text="Slot", width=6).grid(row=0, column=0, sticky="w", pady=4)
    ttk.Label(frame, text="Character", width=16).grid(row=0, column=1, sticky="w", pady=4)
    ttk.Label(frame, text="Squad Tag", width=14).grid(row=0, column=2, sticky="w", pady=4)

    for i in range(NUM_RECS):
        ttk.Label(frame, text=f"#{i + 1}").grid(row=i + 1, column=0, sticky="w", pady=6)
        nl = ttk.Label(frame, text="", width=16, font=("Segoe UI", 9, "bold"))
        nl.grid(row=i + 1, column=1, sticky="w", pady=6)
        var = tk.StringVar()
        ent = ttk.Entry(frame, textvariable=var, width=14)
        ent.grid(row=i + 1, column=2, sticky="w", padx=(0, 8), pady=6)
        ttk.Button(frame, text="Save", width=8, command=lambda s=i: save_slot(s, False)).grid(row=i + 1, column=3, padx=3)
        ttk.Button(frame, text="Leave Team", width=11, command=lambda s=i: save_slot(s, True)).grid(row=i + 1, column=4, padx=3)
        entries.append({"name_lbl": nl, "var": var})

    ttk.Label(root, textvariable=status_var, relief="sunken", anchor="w").pack(fill="x", side="bottom", ipady=4, padx=6, pady=6)
    reload_ui()
    root.mainloop()
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description="Godzilla Online v0.71 CHAR.BIN Squad Tag Editor")
    ap.add_argument("--file", default=None, help="Path to offline CHAR.BIN")
    ap.add_argument("--dir", default=None, help="Offline game directory containing CHAR.BIN")
    ap.add_argument("--list", action="store_true", help="List characters and squad tags (CLI)")
    ap.add_argument("--clear", metavar="NAME", help="Clear squad tag for character NAME (CLI)")
    ap.add_argument("--set", nargs=2, metavar=("NAME", "TAG"), help="Set squad tag (max 7 chars) for NAME (CLI)")
    args = ap.parse_args()

    if args.file is None:
        args.file = os.path.join(args.dir, "CHAR.BIN") if args.dir else DEFAULT_CHAR_BIN

    if not os.path.exists(args.file):
        print(f"ERROR: {args.file} not found", file=sys.stderr)
        return 1

    if args.list or args.clear or args.set:
        data = open(args.file, "rb").read()
        ok_in, ok_out, ig, ie, og, oe = verify_char_bin(data)
        recs = read_records(data)
        if args.list:
            print(f"CHAR.BIN ({args.file}): inner_csum={'OK' if ok_in else 'BAD'} (0x{ig:04X}), outer_csum={'OK' if ok_out else 'BAD'} (0x{og:04X})")
            for r in recs:
                print(f"  Slot {r['slot'] + 1}: name={r['name']!r:16s} squad={r['squad']!r}")
            return 0
        target_name = args.clear if args.clear else args.set[0]
        new_tag = "" if args.clear else args.set[1][:7]
        for r in recs:
            if r["name"].lower() == target_name.lower():
                write_squad_tag(args.file, r["slot"], new_tag)
                ok_in2, ok_out2, ig2, _, og2, _ = verify_char_bin(open(args.file, "rb").read())
                print(f"[OK] Updated {r['name']!r} squad -> {new_tag!r} (inner=0x{ig2:04X} {'OK' if ok_in2 else 'BAD'}, outer=0x{og2:04X} {'OK' if ok_out2 else 'BAD'})")
                return 0
        print(f"ERROR: Character {target_name!r} not found in {args.file}", file=sys.stderr)
        return 1

    return launch_gui(args.file)


if __name__ == "__main__":
    sys.exit(main())
