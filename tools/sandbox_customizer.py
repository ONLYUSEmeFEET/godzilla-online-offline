#!/usr/bin/env python3
"""
Godzilla Online v0.71 Offline Recomp - Unified Power-User Sandbox Customizer & Launcher.

Optional unrestricted sandbox tool (the native 1998 in-game Lobby Hub & Match Creator
is active directly inside godzilla_offline.exe!). Exposes full editing of:
  - Tab 1: Match Settings, Ruleset Profile, In-Game Lobby toggle & Cheats (BOTS.DAT)
  - Tab 2: Full Unrestricted Character Editor (CHAR.BIN 3 x 0xF4 records + FUN_00412760 dual checksums)
  - Tab 3: Bot Pool Roster Editor (BOTS.DAT [bot_pool])
  - Tab 4: Controls, Hotkeys & XInput Gamepad overview + 1-click Remapper launch

Usage:
  python work/tools/godzilla_launcher.py
  python work/tools/godzilla_launcher.py --check
"""
import argparse
import os
import shutil
import struct
import subprocess
import sys
import tkinter as tk
from tkinter import messagebox, ttk

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.abspath(os.path.join(SCRIPT_DIR, "..", ".."))
DEFAULT_DIR = os.path.join(REPO_ROOT, "work", "godzilla_071_offline")

# --- CHAR.BIN verified binary layout (746 bytes = 0x2EA) ---
CHAR_FILE_SIZE = 0x02EA
CHAR_REC_START = 0x0008
CHAR_REC_STRIDE = 0x00F4
CHAR_NUM_RECS = 3

ROLE_NAMES = ["0: Soldier", "1: Scientist", "2: Reporter", "3: Baby Godzilla"]

MODE_OPTIONS = [
    ("ffa",     "Free-for-All (FFA)"),
    ("tdm",     "Team Deathmatch (Blue vs. Yellow + Reporters)"),
    ("efny",    "Escape From New York (Humans vs. Growing Godzillas)"),
    ("eggs",    "EggStatica (Capture & Hold 10 Eggs)"),
    ("lms",     "Last Man Standing (Elimination)"),
    ("classic", "Classic (Stock WORLD.DAT Spawns)"),
]
MODE_LABELS = {m[0]: m[1] for m in MODE_OPTIONS}
LABEL_TO_MODE = {m[1]: m[0] for m in MODE_OPTIONS}

SETTINGS_DEFAULTS = {
    "profile": "enhanced",
    "in_game_lobby": "1",
    "mode": "eggs",
    "difficulty": "normal",
    "bot_count": "9",
    "reporter_count": "1",
    "kill_limit": "40",
    "escape_limit": "5",
    "efny_human_kill_limit": "0",
    "lms_lives": "3",
    "lms_grace_s": "10",
    "bot_regen": "retail",
    "xp_curve": "offline",
    "god_mode_hotkey": "1",
    "max_fps": "60",
    "squad_tag": "",
    "debug": "0",
}


# =============================================================================
# Pure-Python 8-bit PCX -> PPM decoder (zero external dependencies)
# =============================================================================
def decode_pcx_to_ppm(pcx_path: str, max_height: int = 115) -> bytes:
    """Decode an 8-bit 256-color PCX image into binary PPM (P6) bytes for tk.PhotoImage."""
    data = open(pcx_path, "rb").read()
    if len(data) < 128 + 769 or data[0] != 0x0A or data[3] != 8:
        raise ValueError("Unsupported PCX format (expected 8-bit 256-color PCX)")
    xmin, ymin, xmax, ymax = struct.unpack_from("<HHHH", data, 4)
    w = xmax - xmin + 1
    h = ymax - ymin + 1
    bpl = struct.unpack_from("<H", data, 66)[0]
    if data[-769] != 0x0C:
        raise ValueError("Missing 256-color VGA palette marker (0x0C)")
    pal = data[-768:]

    # RLE decode scanlines
    pos = 128
    end = len(data) - 769
    rows = []
    for _ in range(h):
        row = bytearray()
        while len(row) < bpl and pos < end:
            b = data[pos]
            pos += 1
            if (b & 0xC0) == 0xC0:
                cnt = b & 0x3F
                if pos >= end:
                    break
                val = data[pos]
                pos += 1
                row.extend([val] * cnt)
            else:
                row.append(b)
        rows.append(bytes(row[:w]))

    # Crop vertically around the title logo area (top-center band) for a crisp banner
    y0 = 0
    y1 = min(h, max_height)
    out_h = y1 - y0
    rgb = bytearray()
    for y in range(y0, y1):
        r = rows[y]
        for idx in r:
            p = idx * 3
            rgb.append(pal[p])
            rgb.append(pal[p + 1])
            rgb.append(pal[p + 2])
    hdr = f"P6\n{w} {out_h}\n255\n".encode("ascii")
    return hdr + bytes(rgb)


# =============================================================================
# CHAR.BIN Full 244-byte (0xF4) Record I/O + Bit-Exact FUN_00412760 Checksums
# =============================================================================
def calc_char_checksum(buf: bytes) -> int:
    bl = 0x7E
    dl = 0x7E
    for b in buf:
        bl = (bl + b) & 0xFF
        dl = (dl + bl) & 0xFF
    return (dl - (((bl + dl) & 0xFFFF) << 8)) & 0xFFFF


def verify_char_bin(data: bytes):
    if len(data) != CHAR_FILE_SIZE:
        raise ValueError(f"Expected {CHAR_FILE_SIZE}-byte CHAR.BIN, got {len(data)} bytes")
    ig = struct.unpack_from("<H", data, 0x02E4)[0]
    og = struct.unpack_from("<H", data, 0x02E8)[0]
    ie = calc_char_checksum(data[0x0008:0x02E4])
    oe = calc_char_checksum(data[0x0004:0x02E8])
    return (ig == ie, og == oe, ig, og)


def load_char_records(path: str) -> list:
    data = open(path, "rb").read()
    if len(data) != CHAR_FILE_SIZE:
        raise ValueError(f"Invalid CHAR.BIN size: {len(data)}")
    recs = []
    for i in range(CHAR_NUM_RECS):
        b = CHAR_REC_START + i * CHAR_REC_STRIDE
        rec = data[b:b + CHAR_REC_STRIDE]
        recs.append({
            "slot": i,
            "name": rec[0x00:0x14].split(b"\x00", 1)[0].decode("ascii", errors="replace"),
            "base_attrs": list(struct.unpack_from("<10b", rec, 0x14)),
            "bonus_attrs": list(struct.unpack_from("<10b", rec, 0x20)),
            "role": struct.unpack_from("<b", rec, 0x40)[0],
            "level": struct.unpack_from("<b", rec, 0x41)[0],
            "portrait": struct.unpack_from("<b", rec, 0x42)[0],
            "flags": rec[0x43],
            "skills": list(struct.unpack_from("<20h", rec, 0x44)),
            "state": struct.unpack_from("<i", rec, 0x6C)[0],
            "xp": struct.unpack_from("<i", rec, 0x70)[0],
            "weapons": list(struct.unpack_from("<10i", rec, 0x78)),
            "ammo": list(struct.unpack_from("<10i", rec, 0xA0)),
            "title": rec[0xC8:0xE8].split(b"\x00", 1)[0].decode("ascii", errors="replace"),
            "squad": rec[0xE8:0xF0].split(b"\x00", 1)[0].decode("ascii", errors="replace"),
            "unspent": struct.unpack_from("<b", rec, 0xF0)[0],
        })
    return recs


def save_char_record(path: str, slot: int, r: dict) -> None:
    raw = bytearray(open(path, "rb").read())
    if len(raw) != CHAR_FILE_SIZE:
        raise ValueError(f"Invalid CHAR.BIN size: {len(raw)}")
    bak = path + ".sandbox.bak"
    if not os.path.exists(bak):
        shutil.copy2(path, bak)

    b = CHAR_REC_START + slot * CHAR_REC_STRIDE
    # Name (20B)
    nm = r["name"].encode("ascii", errors="ignore")[:19]
    raw[b + 0x00:b + 0x14] = nm + b"\x00" * (20 - len(nm))
    # Base & bonus attributes
    struct.pack_into("<10b", raw, b + 0x14, *[max(-128, min(127, int(x))) for x in r["base_attrs"][:10]])
    struct.pack_into("<10b", raw, b + 0x20, *[max(-128, min(127, int(x))) for x in r["bonus_attrs"][:10]])
    # Role, Level, Portrait, Flags
    struct.pack_into("<b", raw, b + 0x40, max(0, min(3, int(r["role"]))))
    struct.pack_into("<b", raw, b + 0x41, max(1, min(127, int(r["level"]))))
    struct.pack_into("<b", raw, b + 0x42, max(0, min(127, int(r["portrait"]))))
    raw[b + 0x43] = int(r["flags"]) & 0xFF
    # 20 Skill levels
    struct.pack_into("<20h", raw, b + 0x44, *[max(0, min(32767, int(x))) for x in r["skills"][:20]])
    # XP
    struct.pack_into("<i", raw, b + 0x70, max(0, min(2000000000, int(r["xp"]))))
    # 10 Weapons & 10 Ammo
    struct.pack_into("<10i", raw, b + 0x78, *[max(0, min(999, int(x))) for x in r["weapons"][:10]])
    struct.pack_into("<10i", raw, b + 0xA0, *[max(0, min(9999, int(x))) for x in r["ammo"][:10]])
    # Title (32B) & Squad (8B)
    ti = r["title"].encode("ascii", errors="ignore")[:31]
    raw[b + 0xC8:b + 0xE8] = ti + b"\x00" * (32 - len(ti))
    sq = r["squad"].encode("ascii", errors="ignore")[:7]
    raw[b + 0xE8:b + 0xF0] = sq + b"\x00" * (8 - len(sq))
    # Unspent points
    struct.pack_into("<b", raw, b + 0xF0, max(0, min(127, int(r["unspent"]))))

    # Recompute bit-exact dual checksums (FUN_00412760)
    inner = calc_char_checksum(bytes(raw[0x0008:0x02E4]))
    struct.pack_into("<H", raw, 0x02E4, inner)
    struct.pack_into("<H", raw, 0x02E6, 0)
    outer = calc_char_checksum(bytes(raw[0x0004:0x02E8]))
    struct.pack_into("<H", raw, 0x02E8, outer)

    tmp = path + ".tmp"
    with open(tmp, "wb") as f:
        f.write(raw)
    os.replace(tmp, path)


# =============================================================================
# BOTS.DAT [settings] & [bot_pool] I/O
# =============================================================================
def load_bots_settings(bots_path: str) -> dict:
    cfg = dict(SETTINGS_DEFAULTS)
    if not os.path.exists(bots_path):
        return cfg
    in_sec = False
    with open(bots_path, "r", encoding="latin-1") as f:
        for line in f:
            s = line.strip()
            if s.startswith("["):
                in_sec = (s.lower() == "[settings]")
                continue
            if not in_sec or not s or s.startswith(";") or s.startswith("#") or "=" not in s:
                continue
            k, v = s.split("=", 1)
            kl = k.strip().lower()
            if kl in cfg:
                cfg[kl] = v.strip()
    return cfg


def save_bots_settings(bots_path: str, updates: dict) -> None:
    lines = open(bots_path, "r", encoding="latin-1").readlines() if os.path.exists(bots_path) else []
    out = []
    in_sec = False
    found_sec = False
    written = set()

    def flush_missing():
        for k, v in updates.items():
            if k not in written:
                out.append(f"{k}={v}\n")
                written.add(k)

    for line in lines:
        s = line.strip()
        if s.startswith("["):
            if in_sec:
                flush_missing()
            in_sec = (s.lower() == "[settings]")
            if in_sec:
                found_sec = True
            out.append(line)
            continue
        if in_sec and "=" in s and not s.startswith(";") and not s.startswith("#"):
            k = s.split("=", 1)[0].strip().lower()
            if k in updates:
                out.append(f"{k}={updates[k]}\n")
                written.add(k)
                continue
        out.append(line)

    if in_sec:
        flush_missing()
    if not found_sec:
        out.insert(0, "[settings]\n")
        for idx, (k, v) in enumerate(updates.items(), 1):
            out.insert(idx, f"{k}={v}\n")

    tmp = bots_path + ".tmp"
    with open(tmp, "w", encoding="latin-1", newline="\r\n") as f:
        f.writelines(out)
    os.replace(tmp, bots_path)


def load_bot_pool(bots_path: str) -> list:
    pool = []
    if not os.path.exists(bots_path):
        return pool
    in_sec = False
    with open(bots_path, "r", encoding="latin-1") as f:
        for line in f:
            s = line.strip()
            if s.startswith("["):
                in_sec = (s.lower() == "[bot_pool]")
                continue
            if not in_sec or not s or s.startswith(";") or s.startswith("#") or "=" not in s:
                continue
            k, v = s.split("=", 1)
            parts = [p.strip() for p in v.split(",")]
            if len(parts) >= 7:
                pool.append({
                    "key": k.strip(),
                    "name": parts[0],
                    "role": parts[1],
                    "pri": parts[2],
                    "sec": parts[3],
                    "img": parts[4],
                    "hp": parts[5],
                    "vel": parts[6],
                    "skill": parts[7] if len(parts) > 7 else "regular",
                    "trait": parts[8] if len(parts) > 8 else "balanced",
                })
    return pool


def save_bot_pool(bots_path: str, pool: list) -> None:
    lines = open(bots_path, "r", encoding="latin-1").readlines() if os.path.exists(bots_path) else []
    out = []
    in_sec = False
    replaced = False

    def emit_pool():
        out.append("[bot_pool]\n")
        out.append("; Format: botNN=Name,role,primary_spell,secondary_spell,image_id,max_hits,max_velocity,skill,trait\n")
        for i, b in enumerate(pool):
            out.append(
                f"bot{i:02d}={b['name']},{b['role']},{b['pri']},{b['sec']},"
                f"{b['img']},{b['hp']},{b['vel']},{b['skill']},{b['trait']}\n"
            )

    for line in lines:
        s = line.strip()
        if s.startswith("["):
            if in_sec:
                in_sec = False
            if s.lower() == "[bot_pool]":
                emit_pool()
                in_sec = True
                replaced = True
                continue
        if not in_sec:
            out.append(line)
    if not replaced:
        out.append("\n")
        emit_pool()

    tmp = bots_path + ".tmp"
    with open(tmp, "w", encoding="latin-1", newline="\r\n") as f:
        f.writelines(out)
    os.replace(tmp, bots_path)


def probe_xinput_status() -> str:
    import ctypes
    for dll in ("xinput1_4.dll", "xinput9_1_0.dll", "xinput1_3.dll"):
        try:
            lib = ctypes.WinDLL(dll)
            fn = lib.XInputGetState
            fn.argtypes = [ctypes.c_uint32, ctypes.c_void_p]
            fn.restype = ctypes.c_uint32
            buf = ctypes.create_string_buffer(16)
            return f"Controller 1 Connected ({dll})" if fn(0, buf) == 0 else f"No controller on Slot 1 ({dll} ready)"
        except OSError:
            continue
    return "XInput DLL unavailable"


# =============================================================================
# Unified Power-User Sandbox GUI
# =============================================================================
def launch_gui(game_dir: str) -> int:
    bots_path = os.path.join(game_dir, "BOTS.DAT")
    char_path = os.path.join(game_dir, "CHAR.BIN")
    exe_path = os.path.join(game_dir, "godzilla_offline.exe")
    pcx_path = os.path.join(game_dir, "SCREENS", "INIT", "GODZILLA.PCX")

    cfg = load_bots_settings(bots_path)
    char_recs = load_char_records(char_path) if os.path.exists(char_path) else []
    bot_pool = load_bot_pool(bots_path)

    root = tk.Tk()
    root.title("Godzilla Online v0.71 – Power-User Sandbox Customizer & Launcher")
    root.geometry("760x730")

    # Authentic GODZILLA.PCX header banner (pure Python decoder)
    banner_img = None
    if os.path.exists(pcx_path):
        try:
            ppm = decode_pcx_to_ppm(pcx_path, max_height=105)
            banner_img = tk.PhotoImage(data=ppm)
            lbl_img = tk.Label(root, image=banner_img, bg="#000000")
            lbl_img.image = banner_img
            lbl_img.pack(fill="x")
        except Exception:
            pass
    if banner_img is None:
        ttk.Label(root, text="Godzilla Online v0.71 – Sandbox Customizer", font=("Segoe UI", 14, "bold")).pack(pady=8)

    nb = ttk.Notebook(root)
    nb.pack(fill="both", expand=True, padx=10, pady=(6, 4))

    tab_match = ttk.Frame(nb)
    tab_char = ttk.Frame(nb)
    tab_pool = ttk.Frame(nb)
    tab_ctrl = ttk.Frame(nb)
    nb.add(tab_match, text="1. Match, Lobby & Cheats")
    nb.add(tab_char, text="2. Character Editor (CHAR.BIN)")
    nb.add(tab_pool, text="3. Bot Pool Roster")
    nb.add(tab_ctrl, text="4. Controls & Gamepad")

    # -------------------------------------------------------------------------
    # TAB 1: Match, Profile, In-Game Lobby & Cheats
    # -------------------------------------------------------------------------
    frm = ttk.LabelFrame(tab_match, text="Unrestricted Sandbox Settings (BOTS.DAT [settings])", padding=(12, 8))
    frm.pack(fill="both", expand=True, padx=10, pady=8)

    profile_var = tk.StringVar(value=cfg["profile"] if cfg["profile"] in ("retail", "enhanced") else "enhanced")
    lobby_var = tk.BooleanVar(value=(cfg["in_game_lobby"] != "0"))
    mode_var = tk.StringVar(value=MODE_LABELS.get(cfg["mode"], MODE_LABELS["ffa"]))
    diff_var = tk.StringVar(value=cfg["difficulty"] if cfg["difficulty"] in ("easy", "normal", "hard") else "normal")
    bot_count_var = tk.StringVar(value=cfg["bot_count"])
    rep_count_var = tk.StringVar(value=cfg["reporter_count"])
    kill_lim_var = tk.StringVar(value=cfg["kill_limit"])
    esc_lim_var = tk.StringVar(value=cfg["escape_limit"])
    efny_kill_var = tk.StringVar(value=cfg["efny_human_kill_limit"])
    lms_lives_var = tk.StringVar(value=cfg["lms_lives"])
    lms_grace_var = tk.StringVar(value=cfg["lms_grace_s"])
    regen_var = tk.StringVar(value=cfg["bot_regen"] if cfg["bot_regen"] in ("retail", "enhanced") else "retail")
    xp_var = tk.StringVar(value=cfg["xp_curve"] if cfg["xp_curve"] in ("offline", "retail") else "offline")
    god_var = tk.BooleanVar(value=(cfg["god_mode_hotkey"] != "0"))
    dbg_var = tk.BooleanVar(value=(cfg["debug"] != "0"))
    fps_var = tk.StringVar(value=cfg["max_fps"])
    squad_var = tk.StringVar(value=cfg["squad_tag"])

    r = 0
    ttk.Label(frm, text="Ruleset Profile:", width=24).grid(row=r, column=0, sticky="w", pady=3)
    prof_row = ttk.Frame(frm)
    prof_row.grid(row=r, column=1, columnspan=2, sticky="w", pady=3)
    ttk.Radiobutton(prof_row, text="Enhanced (Sandbox / QoL)", variable=profile_var, value="enhanced").pack(side="left", padx=(0, 12))
    ttk.Radiobutton(prof_row, text="Retail (1998 Preservation)", variable=profile_var, value="retail").pack(side="left")
    r += 1

    ttk.Checkbutton(frm, text="Use Native 1998 In-Game Lobby Hub & Match Creator on Play Offline", variable=lobby_var).grid(row=r, column=0, columnspan=3, sticky="w", pady=(2, 6))
    r += 1

    ttk.Label(frm, text="Default Game Mode:").grid(row=r, column=0, sticky="w", pady=3)
    ttk.Combobox(frm, textvariable=mode_var, values=[m[1] for m in MODE_OPTIONS], state="readonly", width=44).grid(row=r, column=1, columnspan=2, sticky="w", pady=3)
    r += 1

    ttk.Label(frm, text="Bot Difficulty:").grid(row=r, column=0, sticky="w", pady=3)
    ttk.Combobox(frm, textvariable=diff_var, values=["easy", "normal", "hard"], state="readonly", width=16).grid(row=r, column=1, sticky="w", pady=3)
    r += 1

    ttk.Label(frm, text="Bot Count (1–48) / Reporters:").grid(row=r, column=0, sticky="w", pady=3)
    bc_row = ttk.Frame(frm)
    bc_row.grid(row=r, column=1, columnspan=2, sticky="w", pady=3)
    ttk.Spinbox(bc_row, from_=1, to=48, textvariable=bot_count_var, width=6).pack(side="left")
    ttk.Label(bc_row, text=" bots   ").pack(side="left")
    ttk.Spinbox(bc_row, from_=0, to=8, textvariable=rep_count_var, width=6).pack(side="left")
    ttk.Label(bc_row, text=" reporters").pack(side="left")
    r += 1

    ttk.Label(frm, text="FFA/TDM Kill Limit / EFNY Escapes:").grid(row=r, column=0, sticky="w", pady=3)
    lim_row = ttk.Frame(frm)
    lim_row.grid(row=r, column=1, columnspan=2, sticky="w", pady=3)
    ttk.Spinbox(lim_row, from_=5, to=500, textvariable=kill_lim_var, width=6).pack(side="left")
    ttk.Label(lim_row, text=" kills   ").pack(side="left")
    ttk.Spinbox(lim_row, from_=1, to=50, textvariable=esc_lim_var, width=6).pack(side="left")
    ttk.Label(lim_row, text=" escapes   EFNY Kill Override:").pack(side="left")
    ttk.Spinbox(lim_row, from_=0, to=500, textvariable=efny_kill_var, width=6).pack(side="left", padx=(4, 0))
    r += 1

    ttk.Label(frm, text="LMS Lives / Staging Grace (s):").grid(row=r, column=0, sticky="w", pady=3)
    lms_row = ttk.Frame(frm)
    lms_row.grid(row=r, column=1, columnspan=2, sticky="w", pady=3)
    ttk.Spinbox(lms_row, from_=1, to=20, textvariable=lms_lives_var, width=6).pack(side="left")
    ttk.Label(lms_row, text=" lives   ").pack(side="left")
    ttk.Spinbox(lms_row, from_=0, to=60, textvariable=lms_grace_var, width=6).pack(side="left")
    ttk.Label(lms_row, text=" s").pack(side="left")
    r += 1

    ttk.Separator(frm, orient="horizontal").grid(row=r, column=0, columnspan=3, sticky="ew", pady=8)
    r += 1

    ttk.Label(frm, text="Bot Regen / XP Curve / Max FPS:").grid(row=r, column=0, sticky="w", pady=3)
    opt_row = ttk.Frame(frm)
    opt_row.grid(row=r, column=1, columnspan=2, sticky="w", pady=3)
    ttk.Combobox(opt_row, textvariable=regen_var, values=["retail", "enhanced"], state="readonly", width=10).pack(side="left", padx=(0, 6))
    ttk.Combobox(opt_row, textvariable=xp_var, values=["offline", "retail"], state="readonly", width=10).pack(side="left", padx=(0, 6))
    ttk.Combobox(opt_row, textvariable=fps_var, values=["0", "30", "60", "120"], state="readonly", width=8).pack(side="left")
    ttk.Label(opt_row, text=" FPS (0=Uncapped)").pack(side="left")
    r += 1

    ttk.Label(frm, text="Squad Tag Override (optional):").grid(row=r, column=0, sticky="w", pady=3)
    ttk.Entry(frm, textvariable=squad_var, width=16).grid(row=r, column=1, sticky="w", pady=3)
    chk_box = ttk.Frame(frm)
    chk_box.grid(row=r, column=2, sticky="w")
    ttk.Checkbutton(chk_box, text="God Mode Hotkey", variable=god_var).pack(side="left", padx=(0, 8))
    ttk.Checkbutton(chk_box, text="Debug Log", variable=dbg_var).pack(side="left")

    def save_match_settings(silent=False) -> bool:
        def ci(s, lo, hi, d):
            try:
                v = int(s)
            except ValueError:
                v = d
            return str(max(lo, min(hi, v)))
        try:
            save_bots_settings(bots_path, {
                "profile": profile_var.get(),
                "in_game_lobby": "1" if lobby_var.get() else "0",
                "mode": LABEL_TO_MODE.get(mode_var.get(), "ffa"),
                "difficulty": diff_var.get(),
                "bot_count": ci(bot_count_var.get(), 1, 48, 9),
                "reporter_count": ci(rep_count_var.get(), 0, 8, 1),
                "kill_limit": ci(kill_lim_var.get(), 5, 500, 40),
                "escape_limit": ci(esc_lim_var.get(), 1, 50, 5),
                "efny_human_kill_limit": ci(efny_kill_var.get(), 0, 500, 0),
                "lms_lives": ci(lms_lives_var.get(), 1, 20, 3),
                "lms_grace_s": ci(lms_grace_var.get(), 0, 60, 10),
                "bot_regen": regen_var.get(),
                "xp_curve": xp_var.get(),
                "god_mode_hotkey": "1" if god_var.get() else "0",
                "max_fps": ci(fps_var.get(), 0, 120, 60),
                "squad_tag": squad_var.get().strip()[:7],
                "debug": "1" if dbg_var.get() else "0",
            })
            if not silent:
                messagebox.showinfo("Saved", f"Saved match & sandbox settings to:\n{bots_path}")
            return True
        except Exception as exc:
            messagebox.showerror("Save Failed", str(exc))
            return False

    # -------------------------------------------------------------------------
    # TAB 2: Full Unrestricted Character Editor (CHAR.BIN)
    # -------------------------------------------------------------------------
    cfrm = ttk.Frame(tab_char, padding=8)
    cfrm.pack(fill="both", expand=True)

    slot_var = tk.IntVar(value=0)
    c_name = tk.StringVar()
    c_squad = tk.StringVar()
    c_title = tk.StringVar()
    c_role = tk.StringVar()
    c_portrait = tk.StringVar()
    c_level = tk.StringVar()
    c_xp = tk.StringVar()
    c_unspent = tk.StringVar()
    c_admin = tk.BooleanVar()
    c_skills = tk.StringVar()
    c_battrs = tk.StringVar()
    c_weapons = tk.StringVar()
    c_ammo = tk.StringVar()

    top_c = ttk.Frame(cfrm)
    top_c.pack(fill="x", pady=(0, 6))
    ttk.Label(top_c, text="Character Slot:").pack(side="left", padx=(0, 6))

    def load_slot_into_ui():
        if not char_recs:
            return
        r0 = char_recs[slot_var.get()]
        c_name.set(r0["name"])
        c_squad.set(r0["squad"])
        c_title.set(r0["title"])
        role_i = max(0, min(3, r0["role"]))
        c_role.set(ROLE_NAMES[role_i])
        c_portrait.set(str(r0["portrait"]))
        c_level.set(str(r0["level"]))
        c_xp.set(str(r0["xp"]))
        c_unspent.set(str(r0["unspent"]))
        c_admin.set(bool((r0["flags"] >> 4) & 1))
        c_skills.set(", ".join(str(x) for x in r0["skills"]))
        c_battrs.set(", ".join(str(x) for x in r0["base_attrs"]))
        c_weapons.set(", ".join(str(x) for x in r0["weapons"]))
        c_ammo.set(", ".join(str(x) for x in r0["ammo"]))

    for idx in range(CHAR_NUM_RECS):
        nm = char_recs[idx]["name"] if idx < len(char_recs) and char_recs[idx]["name"] else f"Slot {idx + 1}"
        ttk.Radiobutton(top_c, text=f"Slot {idx + 1}: {nm}", variable=slot_var, value=idx, command=load_slot_into_ui).pack(side="left", padx=6)

    cgrid = ttk.LabelFrame(cfrm, text="Unrestricted Character Fields (Dual Checksums Auto-Recomputed)", padding=10)
    cgrid.pack(fill="both", expand=True)

    cr = 0
    ttk.Label(cgrid, text="Name (max 11 shown):", width=22).grid(row=cr, column=0, sticky="w", pady=2)
    ttk.Entry(cgrid, textvariable=c_name, width=22).grid(row=cr, column=1, sticky="w", pady=2)
    ttk.Label(cgrid, text="Squad Tag (max 7):").grid(row=cr, column=2, sticky="w", padx=(12, 4))
    ttk.Entry(cgrid, textvariable=c_squad, width=14).grid(row=cr, column=3, sticky="w", pady=2)
    cr += 1

    ttk.Label(cgrid, text="Role / Class:").grid(row=cr, column=0, sticky="w", pady=2)
    ttk.Combobox(cgrid, textvariable=c_role, values=ROLE_NAMES, state="readonly", width=20).grid(row=cr, column=1, sticky="w", pady=2)
    ttk.Label(cgrid, text="Portrait ID:").grid(row=cr, column=2, sticky="w", padx=(12, 4))
    ttk.Spinbox(cgrid, from_=0, to=20, textvariable=c_portrait, width=8).grid(row=cr, column=3, sticky="w", pady=2)
    cr += 1

    ttk.Label(cgrid, text="Level (1–9+):").grid(row=cr, column=0, sticky="w", pady=2)
    ttk.Spinbox(cgrid, from_=1, to=99, textvariable=c_level, width=8).grid(row=cr, column=1, sticky="w", pady=2)
    ttk.Label(cgrid, text="Total XP:").grid(row=cr, column=2, sticky="w", padx=(12, 4))
    ttk.Entry(cgrid, textvariable=c_xp, width=14).grid(row=cr, column=3, sticky="w", pady=2)
    cr += 1

    ttk.Label(cgrid, text="Unspent Skill Points:").grid(row=cr, column=0, sticky="w", pady=2)
    ttk.Spinbox(cgrid, from_=0, to=127, textvariable=c_unspent, width=8).grid(row=cr, column=1, sticky="w", pady=2)
    ttk.Checkbutton(cgrid, text="Sysop / Admin Flag", variable=c_admin).grid(row=cr, column=2, columnspan=2, sticky="w", padx=(12, 0))
    cr += 1

    ttk.Label(cgrid, text="Title / Bio (max 31):").grid(row=cr, column=0, sticky="w", pady=2)
    ttk.Entry(cgrid, textvariable=c_title, width=48).grid(row=cr, column=1, columnspan=3, sticky="w", pady=2)
    cr += 1

    ttk.Label(cgrid, text="Base Attributes (10 CSV):").grid(row=cr, column=0, sticky="w", pady=2)
    ttk.Entry(cgrid, textvariable=c_battrs, width=56).grid(row=cr, column=1, columnspan=3, sticky="w", pady=2)
    cr += 1

    ttk.Label(cgrid, text="20 Skill Levels (CSV):").grid(row=cr, column=0, sticky="w", pady=2)
    ttk.Entry(cgrid, textvariable=c_skills, width=56).grid(row=cr, column=1, columnspan=3, sticky="w", pady=2)
    cr += 1

    ttk.Label(cgrid, text="10 Weapon IDs (CSV):").grid(row=cr, column=0, sticky="w", pady=2)
    ttk.Entry(cgrid, textvariable=c_weapons, width=56).grid(row=cr, column=1, columnspan=3, sticky="w", pady=2)
    cr += 1

    ttk.Label(cgrid, text="10 Weapon Ammo (CSV):").grid(row=cr, column=0, sticky="w", pady=2)
    ttk.Entry(cgrid, textvariable=c_ammo, width=56).grid(row=cr, column=1, columnspan=3, sticky="w", pady=2)
    cr += 1

    def parse_csv_ints(text: str, count: int, fallback: list) -> list:
        parts = [p.strip() for p in text.split(",") if p.strip()]
        out = []
        for i in range(count):
            try:
                out.append(int(parts[i]))
            except (IndexError, ValueError):
                out.append(fallback[i] if i < len(fallback) else 0)
        return out

    def preset_max_char():
        c_level.set("9")
        c_xp.set("999999")
        c_unspent.set("50")
        c_skills.set(", ".join(["100"] * 20))
        c_battrs.set(", ".join(["20"] * 10))

    def preset_lvl1_char():
        c_level.set("1")
        c_xp.set("0")
        c_unspent.set("5")
        c_skills.set(", ".join(["10"] * 20))

    def do_save_char():
        if not char_recs:
            messagebox.showerror("Missing CHAR.BIN", f"CHAR.BIN not found at:\n{char_path}")
            return
        idx = slot_var.get()
        cur = char_recs[idx]
        try:
            role_num = int(c_role.get().split(":")[0])
            flags = cur["flags"] & 0xEF
            if c_admin.get():
                flags |= 0x10
            updated = {
                "slot": idx,
                "name": c_name.get().strip() or cur["name"],
                "squad": c_squad.get().strip()[:7],
                "title": c_title.get().strip()[:31],
                "role": role_num,
                "portrait": int(c_portrait.get()),
                "level": int(c_level.get()),
                "xp": int(c_xp.get()),
                "unspent": int(c_unspent.get()),
                "flags": flags,
                "base_attrs": parse_csv_ints(c_battrs.get(), 10, cur["base_attrs"]),
                "bonus_attrs": cur["bonus_attrs"],
                "skills": parse_csv_ints(c_skills.get(), 20, cur["skills"]),
                "weapons": parse_csv_ints(c_weapons.get(), 10, cur["weapons"]),
                "ammo": parse_csv_ints(c_ammo.get(), 10, cur["ammo"]),
                "state": cur["state"],
            }
            save_char_record(char_path, idx, updated)
            char_recs[idx] = updated
            ok_in, ok_out, ig, og = verify_char_bin(open(char_path, "rb").read())
            messagebox.showinfo(
                "Character Saved",
                f"Saved Slot {idx + 1} ({updated['name']}) to CHAR.BIN!\n"
                f"Checksums: inner=0x{ig:04X} ({'OK' if ok_in else 'BAD'}), outer=0x{og:04X} ({'OK' if ok_out else 'BAD'})",
            )
        except Exception as exc:
            messagebox.showerror("Save Character Failed", str(exc))

    cbtns = ttk.Frame(cfrm)
    cbtns.pack(fill="x", pady=(8, 0))
    ttk.Button(cbtns, text="Preset: Max Level 9 / All Skills 100", command=preset_max_char).pack(side="left", padx=(0, 6))
    ttk.Button(cbtns, text="Preset: Reset Level 1", command=preset_lvl1_char).pack(side="left", padx=(0, 6))
    ttk.Button(cbtns, text="Save Character Slot to CHAR.BIN", command=do_save_char).pack(side="right")

    if char_recs:
        load_slot_into_ui()

    # -------------------------------------------------------------------------
    # TAB 3: Bot Pool Roster Editor (BOTS.DAT [bot_pool])
    # -------------------------------------------------------------------------
    pfrm = ttk.Frame(tab_pool, padding=8)
    pfrm.pack(fill="both", expand=True)

    cols = ("name", "role", "pri", "sec", "hp", "vel", "skill", "trait")
    tree = ttk.Treeview(pfrm, columns=cols, show="headings", height=12)
    for col, hdr, w in [
        ("name", "Bot Name", 130), ("role", "Role", 55), ("pri", "Pri", 45), ("sec", "Sec", 45),
        ("hp", "HP", 55), ("vel", "Vel", 55), ("skill", "Skill", 75), ("trait", "Trait", 80),
    ]:
        tree.heading(col, text=hdr)
        tree.column(col, width=w, anchor="center" if col != "name" else "w")
    tree.pack(fill="both", expand=True)

    def refresh_pool_tree():
        tree.delete(*tree.get_children())
        for i, b in enumerate(bot_pool):
            tree.insert("", "end", iid=str(i), values=(b["name"], b["role"], b["pri"], b["sec"], b["hp"], b["vel"], b["skill"], b["trait"]))

    refresh_pool_tree()

    pe = ttk.Frame(pfrm)
    pe.pack(fill="x", pady=(6, 0))
    p_name = tk.StringVar()
    p_role = tk.StringVar(value="0")
    p_hp = tk.StringVar(value="100")
    p_vel = tk.StringVar(value="110")
    p_skill = tk.StringVar(value="regular")
    p_trait = tk.StringVar(value="balanced")

    ttk.Label(pe, text="Name:").pack(side="left")
    ttk.Entry(pe, textvariable=p_name, width=14).pack(side="left", padx=3)
    ttk.Label(pe, text="Role:").pack(side="left")
    ttk.Combobox(pe, textvariable=p_role, values=["0", "1", "2", "3"], state="readonly", width=3).pack(side="left", padx=3)
    ttk.Label(pe, text="HP:").pack(side="left")
    ttk.Entry(pe, textvariable=p_hp, width=5).pack(side="left", padx=3)
    ttk.Label(pe, text="Vel:").pack(side="left")
    ttk.Entry(pe, textvariable=p_vel, width=5).pack(side="left", padx=3)
    ttk.Combobox(pe, textvariable=p_skill, values=["rookie", "regular", "elite"], state="readonly", width=8).pack(side="left", padx=3)
    ttk.Combobox(pe, textvariable=p_trait, values=["cautious", "balanced", "reckless"], state="readonly", width=9).pack(side="left", padx=3)

    def on_pool_select(_ev):
        sel = tree.selection()
        if not sel:
            return
        b = bot_pool[int(sel[0])]
        p_name.set(b["name"])
        p_role.set(b["role"])
        p_hp.set(b["hp"])
        p_vel.set(b["vel"])
        p_skill.set(b["skill"])
        p_trait.set(b["trait"])

    tree.bind("<<TreeviewSelect>>", on_pool_select)

    def apply_pool_edit():
        sel = tree.selection()
        if not sel:
            return
        idx = int(sel[0])
        b = bot_pool[idx]
        b["name"] = p_name.get().strip() or b["name"]
        b["role"] = p_role.get()
        b["hp"] = p_hp.get().strip() or b["hp"]
        b["vel"] = p_vel.get().strip() or b["vel"]
        b["skill"] = p_skill.get()
        b["trait"] = p_trait.get()
        refresh_pool_tree()

    def do_save_pool():
        try:
            save_bot_pool(bots_path, bot_pool)
            messagebox.showinfo("Bot Pool Saved", f"Saved {len(bot_pool)} bots to BOTS.DAT [bot_pool].")
        except Exception as exc:
            messagebox.showerror("Save Bot Pool Failed", str(exc))

    pbtns = ttk.Frame(pfrm)
    pbtns.pack(fill="x", pady=(6, 0))
    ttk.Button(pbtns, text="Update Selected Bot", command=apply_pool_edit).pack(side="left", padx=(0, 6))
    ttk.Button(pbtns, text="Save Bot Pool to BOTS.DAT", command=do_save_pool).pack(side="right")

    # -------------------------------------------------------------------------
    # TAB 4: Controls, Hotkeys & XInput Gamepad
    # -------------------------------------------------------------------------
    kfrm = ttk.Frame(tab_ctrl, padding=14)
    kfrm.pack(fill="both", expand=True)
    ttk.Label(kfrm, text="Keyboard (All 3 Layers) & Native XInput Gamepad", font=("Segoe UI", 11, "bold")).pack(anchor="w", pady=(0, 6))
    gp_lbl = tk.StringVar(value="XInput Status: " + probe_xinput_status())
    ttk.Label(kfrm, textvariable=gp_lbl, foreground="#1a5fb4", font=("Segoe UI", 9, "bold")).pack(anchor="w", pady=(0, 10))
    ttk.Label(
        kfrm,
        text=(
            "Use the interactive Controls & Gamepad Remapper to rebind:\n"
            "  • Layer 1: All gameplay keys (KEYBOARD.DAT)\n"
            "  • Layer 2: HUD scroll & chat keys (auto-syncs in-game HUD text)\n"
            "  • Layer 3: God Mode, Weapon Cycle, End Match, Inspector & Mode Picker hotkeys\n"
            "  • XInput Gamepad: Left/Right deadzones, sensitivity, Invert Y, and all 11 buttons"
        ),
        justify="left",
    ).pack(anchor="w", pady=(0, 12))

    def open_tool(script_name: str, extra_args=None):
        sp = os.path.join(SCRIPT_DIR, script_name)
        if not os.path.exists(sp):
            messagebox.showerror("Missing Tool", f"Tool not found:\n{sp}")
            return
        subprocess.Popen([sys.executable, sp] + (extra_args or []))

    krow = ttk.Frame(kfrm)
    krow.pack(anchor="w")
    ttk.Button(krow, text="Open Interactive Keyboard & Gamepad Remapper...", command=lambda: open_tool("keybind_gamepad.py", ["--dir", game_dir])).pack(side="left", padx=(0, 8))
    ttk.Button(krow, text="Refresh Controller", command=lambda: gp_lbl.set("XInput Status: " + probe_xinput_status())).pack(side="left")

    # -------------------------------------------------------------------------
    # Bottom Action Bar
    # -------------------------------------------------------------------------
    bar = ttk.Frame(root, padding=(12, 6, 12, 10))
    bar.pack(fill="x")

    def do_play():
        if not save_match_settings(silent=True):
            return
        if not os.path.exists(exe_path):
            messagebox.showerror("Executable Missing", f"Cannot find:\n{exe_path}")
            return
        subprocess.Popen([exe_path], cwd=game_dir)

    ttk.Button(bar, text="Save Match & Cheats", command=lambda: save_match_settings(False)).pack(side="left", padx=(0, 6))
    ttk.Button(bar, text="Controls & Gamepad...", command=lambda: open_tool("keybind_gamepad.py", ["--dir", game_dir])).pack(side="left", padx=(0, 6))
    ttk.Button(bar, text="Play Godzilla Online", command=do_play).pack(side="right")

    root.mainloop()
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description="Godzilla Online v0.71 Power-User Sandbox Customizer & Launcher")
    ap.add_argument("--dir", default=DEFAULT_DIR, help="Offline game directory")
    ap.add_argument("--check", action="store_true", help="Non-interactive check of BOTS.DAT, CHAR.BIN, GODZILLA.PCX, and EXE")
    args = ap.parse_args()

    bots_path = os.path.join(args.dir, "BOTS.DAT")
    char_path = os.path.join(args.dir, "CHAR.BIN")
    exe_path = os.path.join(args.dir, "godzilla_offline.exe")
    pcx_path = os.path.join(args.dir, "SCREENS", "INIT", "GODZILLA.PCX")

    if args.check:
        cfg = load_bots_settings(bots_path)
        pool = load_bot_pool(bots_path)
        exe_ok = os.path.exists(exe_path)
        char_ok = False
        if os.path.exists(char_path):
            ok_in, ok_out, _, _ = verify_char_bin(open(char_path, "rb").read())
            recs = load_char_records(char_path)
            char_ok = ok_in and ok_out and len(recs) == 3
        pcx_bytes = len(decode_pcx_to_ppm(pcx_path, max_height=105)) if os.path.exists(pcx_path) else 0
        print(
            f"[OK] Sandbox Customizer check: exe={'FOUND' if exe_ok else 'MISSING'}, "
            f"lobby={cfg['in_game_lobby']}, profile={cfg['profile']}, mode={cfg['mode']}, "
            f"pool={len(pool)}, CHAR.BIN={'OK' if char_ok else 'BAD'}, GODZILLA.PCX={pcx_bytes}B PPM"
        )
        return 0 if (exe_ok and char_ok and pcx_bytes > 0) else 1
    return launch_gui(args.dir)


if __name__ == "__main__":
    sys.exit(main())
