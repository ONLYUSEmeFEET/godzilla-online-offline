#!/usr/bin/env python3
"""
Godzilla Online v0.71 Offline Recomp – Keyboard & Gamepad Remapper
Standalone Tkinter GUI managing all 3 keyboard layers:
  1. KEYBOARD.DAT (40 retail gameplay bindings key00..key39)
  2. BOTS.DAT [keybinds] HUD/Chat scroll keys (auto-updates in-game HUD prompts!)
  3. BOTS.DAT [keybinds] Offline Recomp hotkeys (Esc, Weapon, God, End Match, Inspector)
Plus a Gamepad tab stubbed with a Phase 4 forward-compatible [gamepad] schema.
"""
import argparse
import os
import shutil
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
DEFAULT_DIR = os.path.normpath(os.path.join(SCRIPT_DIR, "..", "godzilla_071_offline"))

# Verified KEYBOARD.DAT action table (VA 0x004986A0, stride 10)
KEYBOARD_ACTIONS = [
    (0, "Move Forward"), (1, "Move Backward"), (2, "Turn Left"), (3, "Turn Right"),
    (4, "Jump / Up"), (5, "Crawl / Down"), (6, "Strafe Modifier"), (7, "Fast / Run"),
    (8, "Strafe Left"), (9, "Strafe Right"), (10, "Fire"), (11, "Open / Action"),
    (12, "Look Up"), (13, "Look Down"), (14, "Look Center"), (15, "AutoRun"),
    (18, "Mouse Toggle"), (19, "Fire (Alt)"), (20, "Forward (Alt)"), (21, "Grab/Drop Egg"),
    (22, "Torch"), (23, "Chat"), (24, "PgUp1"), (25, "PgDn1"),
    (26, "PgUp2"), (27, "PgDn2"), (28, "Viewport Larger"), (29, "Viewport Smaller"),
    (30, "Next Weapon"), (31, "Toggle RepCam"), (32, "Medkit / DNA"), (33, "Inventory"),
    (34, "Use Item"), (35, "Transfer"), (36, "Scream / Roar"), (37, "Scroll Up"),
    (38, "Scroll Down"), (39, "Fire 3"),
]

# PC Set-1 scancode <-> symbolic label (strictly %-free for safe .data HUD formatting)
SCANCODE_TO_LABEL = {
    0: "(Unbound)", 0x01: "Esc", 0x02: "1", 0x03: "2", 0x04: "3", 0x05: "4",
    0x06: "5", 0x07: "6", 0x08: "7", 0x09: "8", 0x0A: "9", 0x0B: "0",
    0x0C: "-", 0x0D: "=", 0x0E: "Bksp", 0x0F: "Tab", 0x10: "Q", 0x11: "W",
    0x12: "E", 0x13: "R", 0x14: "T", 0x15: "Y", 0x16: "U", 0x17: "I",
    0x18: "O", 0x19: "P", 0x1A: "[", 0x1B: "]", 0x1C: "Enter", 0x1D: "Ctrl",
    0x1E: "A", 0x1F: "S", 0x20: "D", 0x21: "F", 0x22: "G", 0x23: "H",
    0x24: "J", 0x25: "K", 0x26: "L", 0x27: ";", 0x28: "'", 0x29: "~",
    0x2A: "LShift", 0x2B: "\\", 0x2C: "Z", 0x2D: "X", 0x2E: "C", 0x2F: "V",
    0x30: "B", 0x31: "N", 0x32: "M", 0x33: ",", 0x34: ".", 0x35: "/",
    0x36: "RShift", 0x37: "Num*", 0x38: "Alt", 0x39: "Space",
    0x3B: "F1", 0x3C: "F2", 0x3D: "F3", 0x3E: "F4", 0x3F: "F5", 0x40: "F6",
    0x41: "F7", 0x42: "F8", 0x43: "F9", 0x44: "F10", 0x47: "Home", 0x48: "Up",
    0x49: "PgUp", 0x4A: "Num-", 0x4B: "Left", 0x4C: "Num5", 0x4D: "Right",
    0x4E: "Num+", 0x4F: "End", 0x50: "Down", 0x51: "PgDn", 0x52: "Ins",
    0x53: "Del", 0x57: "F11", 0x58: "F12", 0x64: "Mouse1", 0x65: "Mouse2",
    0x0135: "Num/",
}
LABEL_TO_SCANCODE = {v.lower(): k for k, v in SCANCODE_TO_LABEL.items() if k != 0}

TK_KEYSYM_TO_SC = {
    "Escape": 0x01, "1": 0x02, "2": 0x03, "3": 0x04, "4": 0x05, "5": 0x06,
    "6": 0x07, "7": 0x08, "8": 0x09, "9": 0x0A, "0": 0x0B, "minus": 0x0C,
    "equal": 0x0D, "BackSpace": 0x0E, "Tab": 0x0F, "q": 0x10, "w": 0x11,
    "e": 0x12, "r": 0x13, "t": 0x14, "y": 0x15, "u": 0x16, "i": 0x17,
    "o": 0x18, "p": 0x19, "bracketleft": 0x1A, "bracketright": 0x1B,
    "Return": 0x1C, "Control_L": 0x1D, "Control_R": 0x1D, "a": 0x1E, "s": 0x1F,
    "d": 0x20, "f": 0x21, "g": 0x22, "h": 0x23, "j": 0x24, "k": 0x25,
    "l": 0x26, "semicolon": 0x27, "apostrophe": 0x28, "grave": 0x29,
    "asciitilde": 0x29, "Shift_L": 0x2A, "backslash": 0x2B, "z": 0x2C,
    "x": 0x2D, "c": 0x2E, "v": 0x2F, "b": 0x30, "n": 0x31, "m": 0x32,
    "comma": 0x33, "period": 0x34, "slash": 0x35, "Shift_R": 0x36,
    "KP_Multiply": 0x37, "Alt_L": 0x38, "Alt_R": 0x38, "space": 0x39,
    "F1": 0x3B, "F2": 0x3C, "F3": 0x3D, "F4": 0x3E, "F5": 0x3F, "F6": 0x40,
    "F7": 0x41, "F8": 0x42, "F9": 0x43, "F10": 0x44, "Home": 0x47, "Up": 0x48,
    "Prior": 0x49, "KP_Subtract": 0x4A, "Left": 0x4B, "KP_5": 0x4C,
    "KP_Begin": 0x4C, "Right": 0x4D, "KP_Add": 0x4E, "End": 0x4F, "Down": 0x50,
    "Next": 0x51, "Insert": 0x52, "Delete": 0x53, "F11": 0x57, "F12": 0x58,
    "KP_Divide": 0x0135,
}

# Windows VK fallback (ev.keycode on Windows Tkinter) for keys whose keysym varies
WIN_VK_TO_SC = {
    0x21: 0x49,  # VK_PRIOR (Page Up)
    0x22: 0x51,  # VK_NEXT  (Page Down)
    0x23: 0x4F,  # VK_END
    0x24: 0x47,  # VK_HOME
    0x2D: 0x52,  # VK_INSERT
    0x2E: 0x53,  # VK_DELETE
    0x6A: 0x37,  # VK_MULTIPLY (Num*)
    0x6B: 0x4E,  # VK_ADD      (Num+)
    0x6D: 0x4A,  # VK_SUBTRACT (Num-)
    0x6F: 0x0135,# VK_DIVIDE   (Num/)
    0x65: 0x4C,  # VK_NUMPAD5
    0x70: 0x3B, 0x71: 0x3C, 0x72: 0x3D, 0x73: 0x3E, 0x74: 0x3F, 0x75: 0x40,
    0x76: 0x41, 0x77: 0x42, 0x78: 0x43, 0x79: 0x44, 0x7A: 0x57, 0x7B: 0x58,
    0xC0: 0x29,  # VK_OEM_3 (~ / `)
    0xDE: 0x28,  # VK_OEM_7 (')
}

HUD_KEYS_DEF = [
    ("scroll_end", "Chat Scroll End", "End", 0x4F),
    ("scroll_home", "Chat Scroll Home", "Home", 0x47),
    ("scroll_pgup", "Player List Scroll Up", "PgUp", 0x49),
    ("scroll_pgdn", "Player List Scroll Down", "PgDn", 0x51),
    ("chat", "Open Chat", "'", 0x28),
]

HOTKEYS_DEF = [
    ("hotkey_esc", "Offline Escape / Menu", "Num-", 0x4A),
    ("hotkey_weapon", "Cycle Weapon", "Num5", 0x4C),
    ("hotkey_god", "Toggle God Mode", "Num*", 0x37),
    ("hotkey_end_match", "End Match Early", "Num+", 0x4E),
    ("hotkey_inspector", "World & Bot Inspector Dump", "Num/", 0x0135),
    ("hotkey_mode", "Cycle Next Match Mode", "F5", 0x3F),
    ("hotkey_difficulty", "Cycle Bot Difficulty", "F6", 0x40),
    ("hotkey_bot_count", "Cycle Next Match Bot Count", "F7", 0x41),
]

RETAIL_KB_PRESET = {
    0: 72, 1: 80, 2: 75, 3: 77, 4: 57, 5: 29, 6: 56, 7: 42,
    8: 51, 9: 52, 10: 100, 11: 18, 12: 73, 13: 81, 14: 71, 15: 19,
    18: 50, 19: 28, 20: 101, 21: 34, 30: 15, 31: 46, 32: 37,
}

MODERN_KB_PRESET = {
    0: 0x11, 1: 0x1F, 2: 0x4B, 3: 0x4D, 4: 0x39, 5: 0x1D, 6: 0x38, 7: 0x2A,
    8: 0x1E, 9: 0x20, 10: 100, 11: 0x12, 12: 0x49, 13: 0x51, 14: 0x47, 15: 0x0F,
    18: 0x32, 19: 101, 20: 0, 21: 0x21, 30: 0x10, 31: 0x2E, 32: 0x22,
}


def load_keyboard_dat(path: str) -> dict:
    res = {i: 0 for i in range(40)}
    if not os.path.exists(path):
        return res
    for line in open(path, "r", errors="ignore"):
        line = line.strip()
        if line.lower().startswith("key") and "=" in line:
            k, v = line.split("=", 1)
            try:
                res[int(k[3:])] = int(v.strip())
            except ValueError:
                pass
    return res


def save_keyboard_dat(path: str, mapping: dict) -> None:
    if os.path.exists(path) and not os.path.exists(path + ".kb.bak"):
        shutil.copy2(path, path + ".kb.bak")
    lines = ["[keyboard]"]
    for i in range(39, -1, -1):
        lines.append(f"key{i:02d}={int(mapping.get(i, 0))}")
    with open(path, "w", newline="\r\n") as f:
        f.write("\n".join(lines) + "\n")


def load_bots_keybinds(path: str) -> dict:
    res = {}
    if not os.path.exists(path):
        return res
    sec = ""
    for line in open(path, "r", errors="ignore"):
        s = line.strip()
        if not s or s.startswith(";") or s.startswith("#"):
            continue
        if s.startswith("[") and "]" in s:
            sec = s[1:s.index("]")].strip().lower()
            continue
        if sec == "keybinds" and "=" in s:
            k, v = s.split("=", 1)
            res[k.strip().lower()] = v.strip()
    return res


def save_bots_keybinds(path: str, kb_map: dict) -> None:
    if not os.path.exists(path):
        return
    if not os.path.exists(path + ".kb.bak"):
        shutil.copy2(path, path + ".kb.bak")
    lines = open(path, "r", errors="ignore").read().splitlines()
    out = []
    in_kb = False
    replaced = False

    def emit_kb():
        out.append("[keybinds]")
        out.append("; Managed by work/tools/keybind_gamepad.py (retail = stock key)")
        for k, _, _, _ in HUD_KEYS_DEF + HOTKEYS_DEF:
            if k in kb_map and kb_map[k]:
                out.append(f"{k}={kb_map[k]}")

    for line in lines:
        s = line.strip()
        if s.startswith("[") and "]" in s:
            sec = s[1:s.index("]")].strip().lower()
            if in_kb:
                in_kb = False
            if sec == "keybinds":
                emit_kb()
                in_kb = True
                replaced = True
                continue
        if not in_kb:
            out.append(line)
    if not replaced:
        out.append("")
        emit_kb()
    with open(path, "w", newline="\r\n") as f:
        f.write("\n".join(out) + "\n")


GAMEPAD_BTN_CHOICES = [
    "A", "B", "X", "Y", "LB", "RB", "LT", "RT",
    "Back", "Start", "L3", "R3",
    "DPadUp", "DPadDown", "DPadLeft", "DPadRight", "None",
]

GAMEPAD_DEFAULTS = {
    "enabled": "1",
    "deadzone_left": "7849",
    "deadzone_right": "8689",
    "look_sensitivity": "100",
    "invert_y": "0",
    "btn_fire": "RT",
    "btn_alt_fire": "LT",
    "btn_jump": "A",
    "btn_action": "X",
    "btn_egg": "B",
    "btn_medkit": "Y",
    "btn_weapon_next": "RB",
    "btn_weapon_prev": "LB",
    "btn_menu": "Start",
    "btn_scroll_up": "DPadUp",
    "btn_scroll_down": "DPadDown",
}

GAMEPAD_BTN_DEFS = [
    ("btn_fire",        "Fire Weapon"),
    ("btn_alt_fire",    "Crawl / Crouch"),
    ("btn_jump",        "Jump"),
    ("btn_action",      "Open Door / Action"),
    ("btn_egg",         "Grab / Drop Egg"),
    ("btn_medkit",      "Use Medkit"),
    ("btn_weapon_next", "Next Weapon"),
    ("btn_weapon_prev", "Previous Weapon"),
    ("btn_menu",        "Toggle Viewport / HUD"),
    ("btn_scroll_up",   "Roster Page Up"),
    ("btn_scroll_down", "Roster Page Down"),
]


def load_bots_gamepad(path: str) -> dict:
    res = dict(GAMEPAD_DEFAULTS)
    if not os.path.exists(path):
        return res
    in_gp = False
    with open(path, "r", errors="ignore") as f:
        for line in f:
            s = line.strip()
            if s.startswith("[") and "]" in s:
                in_gp = (s[1:s.index("]")].strip().lower() == "gamepad")
                continue
            if not in_gp or not s or s.startswith(";") or s.startswith("#") or "=" not in s:
                continue
            k, v = [p.strip() for p in s.split("=", 1)]
            kl = k.lower()
            if kl in res:
                res[kl] = v
    return res


def save_bots_gamepad(path: str, gp_map: dict) -> None:
    if not os.path.exists(path):
        return
    lines = open(path, "r", errors="ignore").read().splitlines()
    out = []
    in_gp = False
    replaced = False

    def emit_gp():
        out.append("[gamepad]")
        out.append("; Native XInput Gamepad (Controller 1) - managed by work/tools/keybind_gamepad.py")
        for k in GAMEPAD_DEFAULTS:
            out.append(f"{k}={gp_map.get(k, GAMEPAD_DEFAULTS[k])}")

    for line in lines:
        s = line.strip()
        if s.startswith("[") and "]" in s:
            sec = s[1:s.index("]")].strip().lower()
            if in_gp:
                in_gp = False
            if sec == "gamepad":
                emit_gp()
                in_gp = True
                replaced = True
                continue
        if not in_gp:
            out.append(line)
    if not replaced:
        out.append("")
        emit_gp()
    tmp_path = path + ".tmp"
    with open(tmp_path, "w", newline="\r\n") as f:
        f.write("\n".join(out) + "\n")
    os.replace(tmp_path, path)


def probe_xinput_status() -> str:
    import ctypes
    for dll_name in ("xinput1_4.dll", "xinput9_1_0.dll", "xinput1_3.dll"):
        try:
            lib = ctypes.WinDLL(dll_name)
            fn = lib.XInputGetState
            fn.argtypes = [ctypes.c_uint32, ctypes.c_void_p]
            fn.restype = ctypes.c_uint32
            buf = ctypes.create_string_buffer(16)
            rc = fn(0, buf)
            if rc == 0:
                return f"Controller 1 Connected ({dll_name})"
            return f"No XInput controller detected on Slot 1 ({dll_name} ready)"
        except OSError:
            continue
    return "XInput DLL not available on this system"


def launch_gui(game_dir: str) -> int:
    import tkinter as tk
    from tkinter import messagebox, ttk

    kb_path = os.path.join(game_dir, "KEYBOARD.DAT")
    bots_path = os.path.join(game_dir, "BOTS.DAT")

    kb_data = load_keyboard_dat(kb_path)
    bots_kb = load_bots_keybinds(bots_path)
    bots_gp = load_bots_gamepad(bots_path)

    root = tk.Tk()
    root.title("Godzilla Online v0.71 – Keyboard & Gamepad Remapper")
    root.geometry("760x640")

    nb = ttk.Notebook(root)
    nb.pack(fill="both", expand=True, padx=8, pady=8)

    tab_kb = ttk.Frame(nb)
    tab_gp = ttk.Frame(nb)
    nb.add(tab_kb, text="Keyboard (All 3 Layers)")
    nb.add(tab_gp, text="Gamepad (XInput)")

    hud_preview_var = tk.StringVar()
    conflict_var = tk.StringVar()
    hud_vars = {}
    kb_vars = {}

    def refresh_preview():
        pgup = hud_vars["scroll_pgup"].get() or "PgUp"
        pgdn = hud_vars["scroll_pgdn"].get() or "PgDn"
        home = hud_vars["scroll_home"].get() or "Home"
        end  = hud_vars["scroll_end"].get() or "End"
        chat = hud_vars["chat"].get() or "'"
        if pgup.lower() == "retail": pgup = "PgUp"
        if pgdn.lower() == "retail": pgdn = "PgDn"
        if home.lower() == "retail": home = "Home"
        if end.lower() == "retail":  end = "End"
        if chat.lower() == "retail": chat = "'"
        hud_preview_var.set(
            f"Live HUD Preview:  *{pgup} More*  |  *{pgdn} More*  |  Press {chat} to chat, {home}/{end} to scroll."
        )
        # Conflict check across HUD + Hotkeys
        seen = {}
        dups = []
        for k, var in hud_vars.items():
            v = var.get().strip().lower()
            if not v or v == "retail": continue
            if v in seen: dups.append(f"{seen[v]} & {k} ({v})")
            else: seen[v] = k
        conflict_var.set("Conflicts: " + (", ".join(dups) if dups else "None"))

    def capture_key(target_var, is_gameplay=False):
        dlg = tk.Toplevel(root)
        dlg.title("Press a Key")
        dlg.geometry("300x105")
        dlg.resizable(False, False)
        dlg.transient(root)
        ttk.Label(dlg, text="Press any key to bind...\n(Esc to cancel)", justify="center").pack(expand=True)

        # Center over parent and immediately grab keyboard focus (no manual click needed)
        dlg.update_idletasks()
        px = root.winfo_rootx() + (root.winfo_width() - 300) // 2
        py = root.winfo_rooty() + (root.winfo_height() - 105) // 2
        dlg.geometry(f"+{max(0, px)}+{max(0, py)}")
        dlg.lift()
        dlg.grab_set()
        dlg.focus_force()

        def on_key(ev):
            ks = ev.keysym
            if ks == "Escape":
                dlg.destroy()
                return
            sc = TK_KEYSYM_TO_SC.get(ks, TK_KEYSYM_TO_SC.get(ks.lower(), 0))
            if sc == 0:
                sc = WIN_VK_TO_SC.get(getattr(ev, "keycode", 0), 0)
            if sc > 0:
                if is_gameplay:
                    target_var.set(f"{SCANCODE_TO_LABEL.get(sc, hex(sc))} ({sc})")
                else:
                    target_var.set(SCANCODE_TO_LABEL.get(sc, hex(sc)))
                    refresh_preview()
            dlg.destroy()

        dlg.bind("<Key>", on_key)

    # Top bar: Presets + Save
    top = ttk.Frame(tab_kb)
    top.pack(fill="x", padx=8, pady=6)

    def apply_preset(kind: str):
        if kind == "retail":
            for idx, _ in KEYBOARD_ACTIONS:
                sc = RETAIL_KB_PRESET.get(idx, 0)
                kb_vars[idx].set(f"{SCANCODE_TO_LABEL.get(sc, str(sc))} ({sc})")
            for k, _, def_lbl, _ in HUD_KEYS_DEF:
                hud_vars[k].set(def_lbl)
        elif kind == "modern":
            for idx, _ in KEYBOARD_ACTIONS:
                sc = MODERN_KB_PRESET.get(idx, 0)
                kb_vars[idx].set(f"{SCANCODE_TO_LABEL.get(sc, str(sc))} ({sc})")
            hud_vars["scroll_end"].set("F9")
            hud_vars["scroll_home"].set("F10")
            hud_vars["scroll_pgup"].set("F11")
            hud_vars["scroll_pgdn"].set("F12")
            hud_vars["chat"].set("~")
        refresh_preview()

    def do_save():
        try:
            if not os.path.isdir(game_dir):
                raise FileNotFoundError(f"Game folder not found:\n{game_dir}")
            new_kb = dict(kb_data)
            for idx, var in kb_vars.items():
                txt = var.get()
                if "(" in txt and ")" in txt:
                    try:
                        new_kb[idx] = int(txt[txt.rfind("(") + 1:txt.rfind(")")])
                    except ValueError:
                        pass
            new_bots_kb = {k: var.get().strip() for k, var in hud_vars.items()}
            new_bots_gp = {
                "enabled": "1" if gp_enabled_var.get() else "0",
                "deadzone_left": str(int(gp_dz_l_var.get())),
                "deadzone_right": str(int(gp_dz_r_var.get())),
                "look_sensitivity": str(int(gp_sens_var.get())),
                "invert_y": "1" if gp_inv_y_var.get() else "0",
            }
            for bk, bvar in gp_btn_vars.items():
                new_bots_gp[bk] = bvar.get().strip()
            save_keyboard_dat(kb_path, new_kb)
            save_bots_keybinds(bots_path, new_bots_kb)
            save_bots_gamepad(bots_path, new_bots_gp)
            messagebox.showinfo("Saved", f"Saved:\n{kb_path}\n{bots_path} ([keybinds] & [gamepad])\n\nRelaunch godzilla_offline.exe to apply.")
        except Exception as exc:
            messagebox.showerror("Save Failed", str(exc))

    ttk.Button(top, text="Preset: Retail Default", command=lambda: apply_preset("retail")).pack(side="left", padx=4)
    ttk.Button(top, text="Preset: Modern WASD + F9–F12", command=lambda: apply_preset("modern")).pack(side="left", padx=4)
    ttk.Button(top, text="Save All", command=do_save).pack(side="right", padx=4)

    ttk.Label(tab_kb, textvariable=hud_preview_var, foreground="#1a5fb4", font=("Segoe UI", 9, "bold")).pack(anchor="w", padx=12, pady=(2, 2))
    ttk.Label(tab_kb, textvariable=conflict_var, foreground="#a51d2d").pack(anchor="w", padx=12, pady=(0, 6))

    # Scrollable binding canvas
    canvas = tk.Canvas(tab_kb, borderwidth=0)
    vsb = ttk.Scrollbar(tab_kb, orient="vertical", command=canvas.yview)
    inner = ttk.Frame(canvas)
    inner.bind("<Configure>", lambda e: canvas.configure(scrollregion=canvas.bbox("all")))
    canvas.create_window((0, 0), window=inner, anchor="nw")
    canvas.configure(yscrollcommand=vsb.set)
    canvas.pack(side="left", fill="both", expand=True, padx=(8, 0), pady=4)
    vsb.pack(side="right", fill="y", pady=4)

    row = 0
    ttk.Label(inner, text="Layer 2 & 3: HUD Scroll, Chat & Offline Recomp Hotkeys (BOTS.DAT [keybinds])", font=("Segoe UI", 9, "bold")).grid(row=row, column=0, columnspan=3, sticky="w", pady=(4, 4))
    row += 1
    for key, label, def_lbl, _ in HUD_KEYS_DEF + HOTKEYS_DEF:
        cur = bots_kb.get(key, def_lbl)
        var = tk.StringVar(value=cur)
        hud_vars[key] = var
        ttk.Label(inner, text=label, width=32).grid(row=row, column=0, sticky="w", pady=2)
        ttk.Entry(inner, textvariable=var, width=16).grid(row=row, column=1, padx=6, pady=2)
        ttk.Button(inner, text="Bind Key", command=lambda v=var: capture_key(v, False)).grid(row=row, column=2, padx=4, pady=2)
        row += 1

    ttk.Separator(inner, orient="horizontal").grid(row=row, column=0, columnspan=3, sticky="ew", pady=10)
    row += 1
    ttk.Label(inner, text="Layer 1: Gameplay Controls (KEYBOARD.DAT key00..key39)", font=("Segoe UI", 9, "bold")).grid(row=row, column=0, columnspan=3, sticky="w", pady=(2, 4))
    row += 1
    for idx, label in KEYBOARD_ACTIONS:
        sc = kb_data.get(idx, 0)
        var = tk.StringVar(value=f"{SCANCODE_TO_LABEL.get(sc, str(sc))} ({sc})")
        kb_vars[idx] = var
        ttk.Label(inner, text=f"key{idx:02d} – {label}", width=32).grid(row=row, column=0, sticky="w", pady=2)
        ttk.Entry(inner, textvariable=var, width=16).grid(row=row, column=1, padx=6, pady=2)
        ttk.Button(inner, text="Bind Key", command=lambda v=var: capture_key(v, True)).grid(row=row, column=2, padx=4, pady=2)
        row += 1

    # Interactive XInput Gamepad Tab
    gp_top = ttk.Frame(tab_gp, padding=(12, 8))
    gp_top.pack(fill="x")

    gp_status_var = tk.StringVar(value=probe_xinput_status())
    ttk.Label(gp_top, textvariable=gp_status_var, foreground="#1a5fb4", font=("Segoe UI", 9, "bold")).pack(side="left")
    ttk.Button(gp_top, text="Refresh Controller", command=lambda: gp_status_var.set(probe_xinput_status())).pack(side="right", padx=4)
    ttk.Button(gp_top, text="Save All", command=do_save).pack(side="right", padx=4)

    gp_enabled_var = tk.BooleanVar(value=(bots_gp.get("enabled", "1") != "0"))
    gp_inv_y_var = tk.BooleanVar(value=(bots_gp.get("invert_y", "0") == "1"))
    try:
        dz_l_init = max(0, min(30000, int(bots_gp.get("deadzone_left", "7849"))))
    except ValueError:
        dz_l_init = 7849
    try:
        dz_r_init = max(0, min(30000, int(bots_gp.get("deadzone_right", "8689"))))
    except ValueError:
        dz_r_init = 8689
    try:
        sens_init = max(20, min(300, int(bots_gp.get("look_sensitivity", "100"))))
    except ValueError:
        sens_init = 100

    gp_dz_l_var = tk.IntVar(value=dz_l_init)
    gp_dz_r_var = tk.IntVar(value=dz_r_init)
    gp_sens_var = tk.IntVar(value=sens_init)
    gp_btn_vars = {}

    def reset_gp_defaults():
        gp_enabled_var.set(True)
        gp_inv_y_var.set(False)
        gp_dz_l_var.set(7849)
        gp_dz_r_var.set(8689)
        gp_sens_var.set(100)
        for bk, _ in GAMEPAD_BTN_DEFS:
            gp_btn_vars[bk].set(GAMEPAD_DEFAULTS[bk])

    ttk.Button(gp_top, text="Reset Defaults", command=reset_gp_defaults).pack(side="right", padx=4)

    gp_axes = ttk.LabelFrame(tab_gp, text="Sticks & Sensitivity (Left Stick: Move/Strafe | Right Stick: Turn/Look)", padding=(12, 8))
    gp_axes.pack(fill="x", padx=12, pady=4)

    chk_row = ttk.Frame(gp_axes)
    chk_row.grid(row=0, column=0, columnspan=3, sticky="w", pady=(0, 6))
    ttk.Checkbutton(chk_row, text="Enable Native XInput Gamepad (Controller 1)", variable=gp_enabled_var).pack(side="left", padx=(0, 18))
    ttk.Checkbutton(chk_row, text="Invert Look Y-Axis", variable=gp_inv_y_var).pack(side="left")

    ttk.Label(gp_axes, text="Left Stick Deadzone (0–30000):", width=28).grid(row=1, column=0, sticky="w", pady=2)
    ttk.Scale(gp_axes, from_=0, to=30000, variable=gp_dz_l_var, orient="horizontal", length=280, command=lambda v: gp_dz_l_var.set(int(float(v)))).grid(row=1, column=1, padx=6)
    ttk.Label(gp_axes, textvariable=gp_dz_l_var, width=8).grid(row=1, column=2, sticky="w")

    ttk.Label(gp_axes, text="Right Stick Deadzone (0–30000):", width=28).grid(row=2, column=0, sticky="w", pady=2)
    ttk.Scale(gp_axes, from_=0, to=30000, variable=gp_dz_r_var, orient="horizontal", length=280, command=lambda v: gp_dz_r_var.set(int(float(v)))).grid(row=2, column=1, padx=6)
    ttk.Label(gp_axes, textvariable=gp_dz_r_var, width=8).grid(row=2, column=2, sticky="w")

    ttk.Label(gp_axes, text="Look Sensitivity (% 20–300):", width=28).grid(row=3, column=0, sticky="w", pady=2)
    ttk.Scale(gp_axes, from_=20, to=300, variable=gp_sens_var, orient="horizontal", length=280, command=lambda v: gp_sens_var.set(int(float(v)))).grid(row=3, column=1, padx=6)
    ttk.Label(gp_axes, textvariable=gp_sens_var, width=8).grid(row=3, column=2, sticky="w")

    gp_btns = ttk.LabelFrame(tab_gp, text="Button & Trigger Bindings (HUD prompts swap automatically on input)", padding=(12, 8))
    gp_btns.pack(fill="both", expand=True, padx=12, pady=(6, 10))

    for i, (bk, label) in enumerate(GAMEPAD_BTN_DEFS):
        col = 0 if i < 6 else 2
        row_idx = i if i < 6 else i - 6
        cur = bots_gp.get(bk, GAMEPAD_DEFAULTS[bk])
        if cur not in GAMEPAD_BTN_CHOICES:
            cur = GAMEPAD_DEFAULTS[bk]
        var = tk.StringVar(value=cur)
        gp_btn_vars[bk] = var
        ttk.Label(gp_btns, text=label, width=22).grid(row=row_idx, column=col, sticky="w", pady=3, padx=(4, 4))
        ttk.Combobox(gp_btns, textvariable=var, values=GAMEPAD_BTN_CHOICES, state="readonly", width=12).grid(row=row_idx, column=col + 1, sticky="w", pady=3, padx=(0, 18))

    refresh_preview()
    root.mainloop()
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description="Godzilla Online v0.71 Keyboard & Gamepad Remapper")
    ap.add_argument("--dir", default=DEFAULT_DIR, help="Offline game directory containing KEYBOARD.DAT and BOTS.DAT")
    ap.add_argument("--check", action="store_true", help="Non-interactive verification of KEYBOARD.DAT & BOTS.DAT parsing")
    args = ap.parse_args()

    if args.check:
        kb = load_keyboard_dat(os.path.join(args.dir, "KEYBOARD.DAT"))
        bkb = load_bots_keybinds(os.path.join(args.dir, "BOTS.DAT"))
        bgp = load_bots_gamepad(os.path.join(args.dir, "BOTS.DAT"))
        print(f"[OK] KEYBOARD.DAT loaded ({sum(1 for v in kb.values() if v)} bound keys), BOTS.DAT [keybinds]={len(bkb)}, [gamepad]={bgp['enabled']} ({probe_xinput_status()})")
        return 0
    return launch_gui(args.dir)


if __name__ == "__main__":
    sys.exit(main())
