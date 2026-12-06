r"""Apply verified v0.71 structs, globals, and seed function names to the Ghidra project,
then decompile all functions into chunked C files for systematic full-binary labeling.

Usage:
    C:\Users\onlyu\tools\ghidra-mcp-venv\Scripts\python.exe work\tools\ghidra_v071_seed.py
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
OUT_DIR = REPO_ROOT / "work" / "ghidra" / "v071"
DECOMP_DIR = OUT_DIR / "decomp"

# Verified seed functions from PROJECT_CONTEXT.md, offline_bots.c, specs/*.md
SEED_FUNCTIONS: dict[int, tuple[str, str]] = {
    0x00401000: ("ai_monster_tick", "Stock monster AI tick: __fastcall void(void *ctx, int actor_idx)"),
    0x004015D0: ("math_angle_to", "Compute 0..4095 heading angle: forward=(-sin, +cos)"),
    0x00402D70: ("hud_make_nametag", "Allocate floating nametag sprite: __fastcall int16(const char *name, int color_idx)"),
    0x00402DF0: ("hud_free_nametag", "Free floating nametag slot (0..63): __fastcall void(int slot)"),
    0x00406B00: ("char_load_slot", "Load active character slot into g_local_char: __fastcall void(void *ctx, int slot)"),
    0x00412790: ("eng_lock_state", "Lock checksummed game state (1=score, 2=char): __fastcall void(int id)"),
    0x004128F0: ("eng_unlock_state", "Unlock checksummed game state: __fastcall void(int id)"),
    0x00413920: ("eng_get_time", "Return GetTickCount()*10 (10 kHz deci-ms): __cdecl uint32(void)"),
    0x0041ECE0: ("actor_find_by_player_id", "Resolve player_id -> actor_idx in g_actors[]"),
    0x0041EE60: ("roster_find_by_player_id", "Look up player_id in g_live_roster[]"),
    0x00425FB0: ("hud_add_message", "Append HUD chat/status message: __fastcall void(int chan, const char *msg, int color, int flag)"),
    0x00426790: ("actor_register", "Register newly initialized actor into world: __fastcall void(int actor_idx)"),
    0x00426AE0: ("score_award_points", "Award session score/XP points to local player: __fastcall void(int pts)"),
    0x0042BCF0: ("actor_init_monster", "Initialize monster actor from template: __fastcall void(int actor_idx, int mtype)"),
    0x0042C470: ("match_enter_arena_setup", "Match start cursor/arena setup: __fastcall void(void *this, int unused, int arg)"),
    0x0042F580: ("actor_kill", "Kill actor (death FX, score/drop): __fastcall void(int actor_idx)"),
    0x0042F920: ("actor_remove", "Remove actor & free scaled voxel buffer: __fastcall void(int actor_idx)"),
    0x0042FA80: ("player_handle_death", "Handle local player death"),
    0x004301B0: ("actor_alloc", "Allocate actor slot in g_actors[]: __fastcall int(int type)"),
    0x00435680: ("actor_set_voxel_model", "Assign voxel_model_id (+0x248) to actor"),
    0x004357C0: ("actor_init_item", "Initialize pickup item actor (fish/ammo/etc.): __fastcall void(int actor_idx, int item_type)"),
    0x00435A50: ("player_godzilla_grow", "Grow local Baby Godzilla to next stage (+50 HP, full heal/breath, scale)"),
    0x00435C40: ("actor_scale_voxel", "Scale actor voxel buffer for growth stage 0..2: __fastcall int(int actor_idx, int stage, int play_fx, int flag)"),
    0x00435D90: ("player_godzilla_escape", "Trigger local Stage 3 Baby Godzilla Escape NYC: __cdecl int(void)"),
    0x00443830: ("map_get_floor_z", "Query floor Z height at (x,y,cur_z,flag): __fastcall int(int x, int y, int cur_z, int flag)"),
    0x00443A10: ("map_get_ceil_z", "Query ceiling Z height at (x,y): __fastcall int(int x, int y)"),
    0x004470D0: ("player_regen_stats", "Per-frame stamina/breath/HP regeneration: __fastcall void(void *pctx, int dt_ms)"),
    0x00447510: ("map_thin_los", "THIN wall/door line-of-sight test: __fastcall int(int px, int py, int pz_eye, int tx, int ty, int tz_mid) ret 0x10"),
    0x00447860: ("reporter_acquire_target", "Reporter Acquire Target raycast & lock-on: __cdecl int(void)"),
    0x00447940: ("reporter_cam_update", "Update ReporterCam target tracking"),
    0x00447D20: ("reporter_validate_target", "Per-frame validation of Reporter filmed target (<=512 Chebyshev)"),
    0x00447D70: ("actor_chebyshev_dist_to_player", "Chebyshev distance from player to actor"),
    0x004483E0: ("player_check_fish_growth", "Check if local Baby Godzilla has enough colored fish to grow/escape"),
    0x0044ED10: ("match_apply_win_bonus", "Apply match-end winner bonus XP: __fastcall void(void *ctx)"),
    0x0044FF40: ("hud_load_play_background", "Load class-specific HUD background (*gamebackfile): __cdecl void(void)"),
    0x00451D60: ("combat_monster_cast_spell", "Cast actor->spell_num via g_spells_table vtable[1]: __fastcall void(int shooter_actor)"),
    0x00454280: ("raycast_look_target", "Center-screen look raycast: __fastcall int(void *pctx, int *max_dist, int *out_hit_type, int a2, int a3, int a4) ret 0x10"),
    0x00456E80: ("math_sin_angle", "Lookup sin_table[angle & 0xFFF]"),
    0x00456ED0: ("math_cos_angle", "Lookup cos_table[angle & 0xFFF]"),
    0x00458190: ("combat_roll_dice", "Roll RPG dice (dice, num_dice, base): __fastcall int(int dice, int num_dice, int base) ret 4"),
    0x00459A40: ("map_toggle_trigger", "Toggle door/map trigger state: __fastcall int(int trig_id, int new_state, int flag)"),
    0x004812B0: ("gws_fill_rect", "GWS DirectDraw surface FillRect"),
}

# Verified global labels: (va, name, type_hint)
# type_hint: None (label only), "int", "uint", "ptr", "struct:<Name>", "array:<Name>:<count>", "bytes:<count>", "int_array:<count>"
SEED_GLOBALS: list[tuple[int, str, str | None]] = [
    (0x00495778, "g_xp_level_table", None),
    (0x0049BFB0, "g_nametag_color_table", None),
    (0x0049CE78, "g_regen_hp_div_sec", "int"),
    (0x0049CE7C, "g_regen_breath_div_sec", "int"),
    (0x0049CE80, "g_regen_stamina_div_sec", "int"),
    (0x0049DFE4, "g_net_mode", "int"),
    (0x0049FEB8, "g_cos_table", "int_array:4096"),
    (0x004A3EB8, "g_sin_table", "int_array:4096"),
    (0x004B8924, "g_ui_focus_widget_idx", "int"),
    (0x004C72D0, "g_nametag_sprite_bufs", None),
    (0x004D32D0, "g_nametag_slot_used", "bytes:64"),
    (0x004D418C, "g_cur_arena_idx", "int"),
    (0x006484F8, "g_mongen_active_counts", "int_array:64"),
    (0x006F748C, "g_filmed_actor_idx", "int"),
    (0x006F7490, "g_cam_reporter_actor", "int"),
    (0x006F7498, "g_acquiring_target_flag", "int"),
    (0x006F74E8, "g_cam_reporter_roster_slot", "int"),
    (0x006F8370, "g_droppoints_x", "int_array:21"),
    (0x006F83C4, "g_droppoints_y", "int_array:21"),
    (0x006F8568, "g_num_droppoints", "int"),
    (0x006F8570, "g_thin_count", "int"),
    (0x007158C0, "g_player_ctx", "ptr:PlayerCtx"),
    (0x007158D0, "g_summary_roster", "array:PlayerEntry:500"),
    (0x00729924, "g_arena_state", "ptr:ArenaEntry"),
    (0x0072B5B8, "g_arenas", "array:ArenaEntry:32"),
    (0x0072D288, "g_live_roster", "array:PlayerEntry:500"),
    (0x00741AC8, "g_grid_name", "chars:32"),
    (0x00741AFC, "g_total_actors", "int"),
    (0x0074D7F8, "g_score_ptr", "ptr"),
    (0x0076C794, "g_local_char", "ptr:CharStruct"),
    (0x0076C9E0, "g_reporter_cam_active_flag", "int"),
    (0x0076C9F4, "g_online_session_state", "int"),
    (0x0076CA2C, "g_god_mode_flag", "int"),
    (0x0076CA60, "g_end_match_flag", "int"),
    (0x0076CA64, "g_max_player_idx", "int"),
    (0x0076CAF8, "g_spells_table", "ptr_array:SpellObj:45"),
    (0x007793A8, "g_trigger_table", None),
    (0x007F1818, "g_solid_grid", "bytes:16384"),
    (0x007F5870, "g_actors", "array:Actor:1116"),
    (0x0095A640, "g_tile_flags", "bytes:16384"),
    (0x009B1408, "g_thin_active_flag0", "int"),
    (0x009B140C, "g_thin_array", "array:ThinObj:512"),
    (0x00A06348, "g_ui_widgets", None),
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


def build_structs(dtm):
    from ghidra.program.model.data import (
        ArrayDataType,
        ByteDataType,
        CategoryPath,
        CharDataType,
        DataTypeConflictHandler,
        IntegerDataType,
        PointerDataType,
        ShortDataType,
        StructureDataType,
        UnsignedCharDataType,
        UnsignedShortDataType,
        VoidDataType,
    )

    cat = CategoryPath("/Godzilla071")
    i32 = IntegerDataType.dataType
    i16 = ShortDataType.dataType
    u16 = UnsignedShortDataType.dataType
    u8 = UnsignedCharDataType.dataType
    ch = CharDataType.dataType
    pvoid = PointerDataType(VoidDataType.dataType)

    def make_struct(name: str, total_size: int, fields: list[tuple[int, object, str, str]]):
        st = StructureDataType(cat, name, total_size)
        for off, dt, fname, comment in fields:
            st.replaceAtOffset(off, dt, dt.getLength(), fname, comment)
        return dtm.addDataType(st, DataTypeConflictHandler.REPLACE_HANDLER)

    actor_dt = make_struct("Actor", 0x2C4, [
        (0x04, i32, "uid", "30000+slot for managed bots"),
        (0x0C, i16, "active", "nonzero when live"),
        (0x0E, i16, "type", "0=item, 2=monster/bot, 4=remote player"),
        (0x10, i16, "mtype", "monster template or item type"),
        (0x1C, i32, "x_fp", "16.16 fixed-point X"),
        (0x20, i32, "y_fp", "16.16 fixed-point Y"),
        (0x24, i32, "z_fp", "16.16 fixed-point Z"),
        (0x28, i16, "x", "integer world X"),
        (0x2A, i16, "y", "integer world Y"),
        (0x2C, i16, "z", "integer world Z"),
        (0x30, i16, "cur_vel", "current speed"),
        (0x32, i16, "max_vel", "max speed"),
        (0x36, i16, "angle", "heading 0..4095"),
        (0x3A, i16, "image_id", "sprite/voxel image ID"),
        (0x78, i16, "width", "actor collision width"),
        (0x7A, i16, "height", "actor collision height"),
        (0x7C, i16, "cur_hits", "current HP"),
        (0x7E, i16, "max_hits", "max HP"),
        (0x92, i16, "nametag_slot", "floating nametag slot"),
        (0x1D4, i16, "attacker", "-1=local player, >0=actor_idx"),
        (0x1D6, i16, "spell_num", "active weapon/spell ID"),
        (0x1E0, i16, "team", "0=neutral, 1=Blue, 2=Yellow"),
        (0x248, i16, "voxel_model_id", "voxel model ID"),
        (0x258, i16, "is_filmed", "1 while Reporter filming"),
        (0x25A, i16, "scale_dim0", "scaled voxel dim"),
        (0x25C, i16, "scale_dim1", "scaled voxel dim"),
        (0x25E, i16, "scale_dim2", "scaled voxel dim"),
        (0x260, i16, "scale_dim3", "scaled voxel dim"),
        (0x268, pvoid, "scaled_voxel_buf", "heap scaled voxel buffer"),
    ])

    pe_dt = make_struct("PlayerEntry", 0xA4, [
        (0x00, i16, "id", "-1=empty"),
        (0x02, ArrayDataType(ch, 20, 1), "name", "player name"),
        (0x2C, i16, "deaths", ""),
        (0x2E, i16, "kills", ""),
        (0x32, i16, "score", ""),
        (0x34, i16, "arena_id", ""),
        (0x36, i16, "team", ""),
        (0x3C, i16, "role", "0=Soldier,1=Scientist,2=Reporter,3=BabyG"),
        (0x56, i16, "cam_target_id", "ReporterCam filmed player ID"),
        (0x98, ArrayDataType(ch, 12, 1), "squad", "squad name"),
    ])

    pctx_dt = make_struct("PlayerCtx", 0xD00, [
        (0x1C, i32, "player_id", ""),
        (0x20, i32, "x", "world X int"),
        (0x24, i32, "y", "world Y int"),
        (0x28, i32, "x_fp", "16.16 fp X"),
        (0x2C, i32, "y_fp", "16.16 fp Y"),
        (0x30, i32, "eye_z", "camera eye Z"),
        (0x38, i32, "angle", "camera heading 0..4095"),
        (0x64, i32, "eye_height", ""),
        (0x74, i32, "active_spell", ""),
        (0xD4, i32, "team", ""),
        (0xDC, i32, "is_dead", "0=alive,1=dead,2=escaped"),
        (0xCA4, i32, "actor_idx", ""),
        (0xCCC, i32, "session_kills", ""),
    ])

    char_dt = make_struct("CharStruct", 0x100, [
        (0x00, ArrayDataType(ch, 20, 1), "name", ""),
        (0x54, i32, "cur_hp", "HP * 100"),
        (0x58, i32, "max_hp", "max HP * 100"),
        (0x5C, i32, "cur_stamina", ""),
        (0x60, i32, "max_stamina", ""),
        (0x64, i32, "cur_breath", ""),
        (0x68, i32, "max_breath", ""),
        (0x7C, i32, "role", "0=Soldier,1=Scientist,2=Reporter,3=BabyG"),
    ])

    arena_dt = make_struct("ArenaEntry", 0xA8, [
        (0x03, u8, "game_type", "3=EFNY"),
        (0x40, i32, "ended", ""),
        (0x44, u16, "winner_id", ""),
        (0x48, u16, "escape_limit", "EFNY freed limit"),
        (0x88, i32, "winner_team_code", ""),
    ])

    thin_dt = make_struct("ThinObj", 0x114, [
        (0x00, i32, "x", "world X"),
        (0x04, i32, "y", "world Y"),
        (0x84, i32, "thin_type", "0=wall,1=door,5=linked door"),
        (0xD4, i32, "linked_idx", ""),
        (0xF8, i32, "trigger_id", ""),
    ])

    spell_dt = make_struct("SpellObj", 0x90, [
        (0x00, pvoid, "vtable", ""),
        (0x80, i32, "dice", ""),
        (0x84, i32, "num_dice", ""),
        (0x88, i32, "base_dmg", ""),
    ])

    return {
        "Actor": actor_dt,
        "PlayerEntry": pe_dt,
        "PlayerCtx": pctx_dt,
        "CharStruct": char_dt,
        "ArenaEntry": arena_dt,
        "ThinObj": thin_dt,
        "SpellObj": spell_dt,
    }


def apply_type_hint(prog, addr, hint: str, structs: dict):
    from ghidra.program.model.data import (
        ArrayDataType,
        ByteDataType,
        CharDataType,
        IntegerDataType,
        PointerDataType,
        VoidDataType,
    )
    listing = prog.getListing()
    dt = None
    if hint == "int":
        dt = IntegerDataType.dataType
    elif hint == "ptr":
        dt = PointerDataType(VoidDataType.dataType)
    elif hint.startswith("ptr:"):
        dt = PointerDataType(structs[hint.split(":", 1)[1]])
    elif hint.startswith("bytes:"):
        n = int(hint.split(":", 1)[1])
        dt = ArrayDataType(ByteDataType.dataType, n, 1)
    elif hint.startswith("chars:"):
        n = int(hint.split(":", 1)[1])
        dt = ArrayDataType(CharDataType.dataType, n, 1)
    elif hint.startswith("int_array:"):
        n = int(hint.split(":", 1)[1])
        dt = ArrayDataType(IntegerDataType.dataType, n, 4)
    elif hint.startswith("array:"):
        _, sname, cnt = hint.split(":")
        st = structs[sname]
        dt = ArrayDataType(st, int(cnt), st.getLength())
    elif hint.startswith("ptr_array:"):
        _, sname, cnt = hint.split(":")
        pt = PointerDataType(structs[sname])
        dt = ArrayDataType(pt, int(cnt), pt.getLength())
    if dt is None:
        return False
    try:
        end_addr = addr.add(dt.getLength() - 1)
        listing.clearCodeUnits(addr, end_addr, False)
        listing.createData(addr, dt)
        return True
    except Exception as e:
        print(f"  [warn] type {hint} @ {addr}: {e}", flush=True)
        return False


def main() -> None:
    java_home = find_java_home()
    if java_home:
        os.environ["JAVA_HOME"] = java_home
        os.environ["PATH"] = str(Path(java_home) / "bin") + os.pathsep + os.environ.get("PATH", "")
    os.environ.setdefault("GHIDRA_INSTALL_DIR", str(GHIDRA_DIR))

    DECOMP_DIR.mkdir(parents=True, exist_ok=True)

    import pyghidra
    pyghidra.start()

    with pyghidra.open_program(
        str(EXE_PATH),
        project_location=str(PROJ_DIR),
        project_name=PROJ_NAME,
        analyze=False,
    ) as flat:
        from ghidra.app.decompiler import DecompInterface
        from ghidra.program.model.symbol import SourceType
        from ghidra.util.task import ConsoleTaskMonitor

        prog = flat.getCurrentProgram()
        dtm = prog.getDataTypeManager()
        symtab = prog.getSymbolTable()
        fm = prog.getFunctionManager()
        listing = prog.getListing()
        mon = ConsoleTaskMonitor()

        tx = prog.startTransaction("Seed Godzilla v0.71 structs, globals, and verified functions")
        ok_tx = False
        try:
            structs = build_structs(dtm)
            print(f"Created {len(structs)} structs.", flush=True)

            # Apply globals
            g_ok = 0
            g_typed = 0
            for va, name, hint in SEED_GLOBALS:
                addr = flat.toAddr(va)
                try:
                    symtab.createLabel(addr, name, SourceType.USER_DEFINED)
                    g_ok += 1
                except Exception as e:
                    print(f"  [warn] label {name} @ 0x{va:08X}: {e}", flush=True)
                if hint:
                    if apply_type_hint(prog, addr, hint, structs):
                        g_typed += 1
            print(f"Labeled {g_ok}/{len(SEED_GLOBALS)} globals ({g_typed} typed).", flush=True)

            # Apply verified seed functions
            f_ok = 0
            for va, (fname, comment) in SEED_FUNCTIONS.items():
                addr = flat.toAddr(va)
                f = fm.getFunctionAt(addr)
                if f is None:
                    print(f"  [warn] no function at 0x{va:08X} ({fname})", flush=True)
                    continue
                f.setName(fname, SourceType.USER_DEFINED)
                f.setComment(comment)
                f_ok += 1
            print(f"Named {f_ok}/{len(SEED_FUNCTIONS)} verified seed functions.", flush=True)

            # Rename COMMEG32 / INITAR ordinal thunks cleanly so they aren't ambiguous "Ordinal_8"
            thunk_renamed = 0
            for f in fm.getFunctions(True):
                if f.isThunk():
                    t = f.getThunkedFunction(True)
                    if t is not None and t.isExternal():
                        dll = t.getParentNamespace().getName().replace(".DLL", "").replace(".dll", "").lower()
                        tname = t.getName()
                        if tname.startswith("Ordinal_"):
                            new_name = f"{dll}_{tname.lower()}"
                            f.setName(new_name, SourceType.USER_DEFINED)
                            thunk_renamed += 1
            print(f"Disambiguated {thunk_renamed} ordinal import thunks.", flush=True)

            ok_tx = True
        finally:
            prog.endTransaction(tx, ok_tx)

        # pyghidra.open_program holds an outer transaction and saves automatically on context exit.
        print("Applied seed structs/globals/functions (will auto-save on context exit).", flush=True)

        # Now decompile ALL unlabeled functions (plus context) into clean chunks!
        dec = DecompInterface()
        dec.openProgram(prog)

        all_funcs = list(fm.getFunctions(True))
        print(f"Decompiling {len(all_funcs)} functions into {DECOMP_DIR}...", flush=True)

        # Group into chunks of ~45 functions each for parallel analysis
        CHUNK_SIZE = 45
        manifest = []
        chunk_idx = 0
        buf = []
        chunk_vas = []

        for idx, f in enumerate(all_funcs):
            ep = int(f.getEntryPoint().getOffset())
            name = f.getName()
            sz = int(f.getBody().getNumAddresses()) if f.getBody() else 0
            callers = sorted({
                f"{c.getName()}@0x{int(c.getEntryPoint().getOffset()):08X}"
                for c in f.getCallingFunctions(mon)
            })[:10]
            callees = sorted({
                f"{c.getName()}@0x{int(c.getEntryPoint().getOffset()):08X}"
                for c in f.getCalledFunctions(mon)
            })[:15]

            res = dec.decompileFunction(f, 30, mon)
            if res and res.decompileCompleted() and res.getDecompiledFunction():
                code = res.getDecompiledFunction().getC()
            else:
                code = "// DECOMPILE FAILED"

            # Compact blank lines and trim huge functions slightly for indexing while keeping full logic
            lines = [ln for ln in code.splitlines() if ln.strip()]
            if len(lines) > 140:
                code_compact = "\n".join(lines[:110] + [f"// ... ({len(lines) - 130} lines omitted) ..."] + lines[-20:])
            else:
                code_compact = "\n".join(lines)

            entry = (
                f"/* === FUNC 0x{ep:08X} | {name} | size={sz} ===\n"
                f" * callers: {', '.join(callers) if callers else 'none'}\n"
                f" * callees: {', '.join(callees) if callees else 'none'}\n"
                f" */\n{code_compact}\n"
            )
            buf.append(entry)
            chunk_vas.append({"va": f"0x{ep:08X}", "name": name, "size": sz})

            if len(buf) >= CHUNK_SIZE or idx == len(all_funcs) - 1:
                cpath = DECOMP_DIR / f"chunk_{chunk_idx:03d}.c"
                cpath.write_text("\n".join(buf), encoding="utf-8")
                unlabeled_cnt = sum(1 for x in chunk_vas if x["name"].startswith("FUN_"))
                manifest.append({
                    "chunk_id": chunk_idx,
                    "file": str(cpath.relative_to(REPO_ROOT)),
                    "start_va": chunk_vas[0]["va"],
                    "end_va": chunk_vas[-1]["va"],
                    "count": len(chunk_vas),
                    "unlabeled": unlabeled_cnt,
                    "funcs": chunk_vas,
                })
                chunk_idx += 1
                buf = []
                chunk_vas = []

            if (idx + 1) % 250 == 0:
                print(f"  decompiled {idx + 1}/{len(all_funcs)}...", flush=True)

        (DECOMP_DIR / "manifest.json").write_text(json.dumps(manifest, indent=1), encoding="utf-8")
        print(f"Done! Wrote {chunk_idx} chunks to {DECOMP_DIR}.", flush=True)


if __name__ == "__main__":
    main()
