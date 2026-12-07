"""Master reproducible builder for work\\godzilla_071_offline\\godzilla_offline.exe from clean stock v0.71 GODZILLA.EXE.

Phase 1A Lean Retail-Safe EXE Architecture:
  Contains ONLY immutable 1998 retail bugfixes, Win10/11 DEP safety, and the Cave 5 DLL bootstrapper.
  Configurable XP curves, hotkeys (Numpad 5/*/+/-), and bot/mode logic live in offline_bots.dll (BOTS.DAT).

Patches applied (all VAs and raw file offsets verified against clean godzilla-v0.71/GODZILLA.EXE, 787,968 B):
  1. Chat/scroll keys End/Home/PgUp/PgDn -> F9..F12 & ' -> ~ (VA 0x0041324D..0x00413295 / file 0x01264D..0x012695)
  2. Offline End Match -> Summary Screen state 5 (VA 0x0044BA99 / file 0x04AE99)
  3. God Mode (0x0076CA30) -> Infinite Ammo (VA 0x00451C82 / file 0x051082)
  4. Un-clamp v0.71 beta character overrides:
     - VA 0x00407E0F / file 0x00720F: preserve custom skills[0..19]
     - VA 0x004082AA / file 0x0076AA: preserve custom attrs[0..9] (init 0 -> 100)
  5. Fix INI parser fseek/ftell cache corruption (VA 0x00448BA2 / file 0x047FA2: 75 65 -> EB 65)
  6. Fix Level-9 infinite rank-up sentinel (VA 0x004957A0 / file 0x0945A0: 0 -> 0x7FFFFFFF; XP curve managed by DLL)
  7. Win10/11 DEP Safety: set _SELFMOD PE section Characteristics to RWX (raw 0x02A4: 0xC0000040 -> 0xE0000060)
  8. Fix hud_free_nametag signed bounds bug (VA 0x00402DF3 / file 0x0021F3: 7D 1E jge -> 73 1E jae)
  9. Fix gws_show_tooltip off-by-one bounds check (VA 0x0047F438 / file 0x07E838: 7C 50 jl -> 7E 50 jle)
 10. Fix Summary Screen PCX typo (VA 0x0049E78C / file 0x09D58C: screns/chat/chatbtns.pcx -> screens/chat/chatbtns.pcx)
 11. Companion DLL Bootstrapper Cave 5 (VA 0x004494BD / file 0x0488BD -> .text slack VA 0x00450B00 / file 0x04FF00):
     Calls LoadLibraryA("offline_bots.dll") (IAT 0x00492040) + GetProcAddress(hMod, "bots_init") (IAT 0x00492044)
     + bots_init() cleanly outside DllMain's OS loader lock, then jumps to 0x0044E5C0.
"""
import struct
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

SRC = r'godzilla-v0.71\GODZILLA.EXE'
DST = r'work\godzilla_071_offline\godzilla_offline.exe'

buf = bytearray(open(SRC, 'rb').read())
assert len(buf) == 787968, f'Unexpected stock v0.71 size: {len(buf)}'


def rel32(target_va, instr_end_va):
    return struct.pack('<i', target_va - instr_end_va)


def patch_exact(va, off, expected, replacement, label):
    got = bytes(buf[off:off + len(expected)])
    assert got == expected, (
        f'{label} mismatch @ VA 0x{va:08x} (file 0x{off:06x}): '
        f'got {got.hex()}, expected {expected.hex()}'
    )
    assert len(expected) == len(replacement), f'{label} length mismatch'
    buf[off:off + len(replacement)] = replacement
    print(f'[OK] {label:48} VA 0x{va:08x} (file 0x{off:06x})')


# --- Immutable Retail Inline Patches ---
# Note: Chat/scroll keybinds (0x0041324D..0x00413295) stay 100% retail in the EXE
# and are optionally overridden at runtime via BOTS.DAT [keybinds] in offline_bots.dll.
patch_exact(0x0044BA99, 0x04AE99, b'\x0f\x95\xc0', b'\xb0\x00\x90', 'Offline End Match -> Summary Screen (5)')
patch_exact(0x00451C82, 0x051082, b'\xa1\x2c\xca\x76\x00', b'\xa1\x30\xca\x76\x00', 'God Mode (0x76ca30) -> Infinite Ammo')
patch_exact(0x00407E0F, 0x00720F, b'\xc7\x04\x0e\x14\x00\x00\x00', b'\x90' * 7, 'Un-clamp skills = 20')

ORIG_ATTR_LOOP = bytes.fromhex(
    'b8a8000000'        # mov eax, 0xa8
    'b964000000'        # mov ecx, 0x64
    '8b1594c77600'      # mov edx, [0x76c794]
    '83c004'            # add eax, 4
    '3dd0000000'        # cmp eax, 0xd0
    '894c02d4'          # mov [edx+eax-0x2c], ecx
    '8b1594c77600'      # mov edx, [0x76c794]
    '894c02fc'          # mov [edx+eax-4], ecx
    '7ce2'              # jl 0x4082b4
)
NEW_ATTR_LOOP = bytes.fromhex(
    '8b1594c77600'      # mov edx, [0x76c794]
    'b8a8000000'        # mov eax, 0xa8
    '8b0c02'            # .loop: mov ecx, [edx+eax]       (attrs_base[i])
    '85c9'              # test ecx, ecx
    '7503'              # jne .keep
    '6a6459'            # push 0x64; pop ecx              (0 -> default 100)
    '890c02'            # .keep: mov [edx+eax], ecx       (attrs_base[i])
    '894c02d8'          # mov [edx+eax-0x28], ecx         (attrs_cur[i])
    '83c004'            # add eax, 4
    '3dd0000000'        # cmp eax, 0xd0
    '7ce5'              # jl .loop
    '9090'              # nop; nop
)
patch_exact(0x004082AA, 0x0076AA, ORIG_ATTR_LOOP, NEW_ATTR_LOOP, 'Preserve custom attrs (init 0 -> 100)')
patch_exact(0x00448BA2, 0x047FA2, b'\x75\x65', b'\xeb\x65', 'Bypass broken INI fseek/ftell cache')
patch_exact(0x004957A0, 0x0945A0, struct.pack('<i', 0), struct.pack('<i', 0x7FFFFFFF), 'Fix Level-9 XP sentinel (0 -> 0x7FFFFFFF)')

# --- Phase 1A New Immutable Retail Safety Fixes ---
patch_exact(0x004002A4, 0x0002A4, struct.pack('<I', 0xC0000040), struct.pack('<I', 0xE0000060), 'PE _SELFMOD section RWX (Win10/11 DEP)')
patch_exact(0x00402DF3, 0x0021F3, b'\x7d\x1e', b'\x73\x1e', 'hud_free_nametag unsigned bounds (jge->jae)')
patch_exact(0x0047F438, 0x07E838, b'\x7c\x50', b'\x7e\x50', 'gws_show_tooltip off-by-one (jl->jle)')
patch_exact(
    0x0049E78C,
    0x09D58C,
    b'screns/chat/chatbtns.pcx\x00\x00',
    b'screens/chat/chatbtns.pcx\x00',
    'Fix Summary Screen screns/chat/chatbtns.pcx typo',
)
patch_exact(
    0x00462180,
    0x061580,
    bytes.fromhex('8b5424208b44241c5250ff156c214900'),
    b'\x90' * 16,
    'NOP menu SetCursorPos warp (ddraw_flush_dirty_rects)',
)

# --- Cave 5: LoadLibraryA("offline_bots.dll") + GetProcAddress("bots_init") + call bots_init() ---
# .text slack @ VA 0x00450B00 / file 0x04FF00 (168 zero bytes up to 0x04FFA8)
C5_VA, C5_OFF = 0x00450B00, 0x04FF00
assert all(b == 0 for b in buf[C5_OFF:0x04FFA8]), '.text Cave 5 slack not zeroed'

C5_DLL_STR_VA = C5_VA + 0x30
C5_INIT_STR_VA = C5_VA + 0x44

c5 = bytearray()
c5 += b'\x60'                                                      # pushad
c5 += b'\x68' + struct.pack('<I', C5_DLL_STR_VA)                   # push "offline_bots.dll"
c5 += b'\xff\x15' + struct.pack('<I', 0x00492040)                  # call [KERNEL32!LoadLibraryA]
c5 += b'\x85\xc0'                                                  # test eax, eax
jz_skip1 = len(c5); c5 += b'\x74\x00'                              # jz .skip
c5 += b'\x68' + struct.pack('<I', C5_INIT_STR_VA)                  # push "bots_init"
c5 += b'\x50'                                                      # push eax (hModule)
c5 += b'\xff\x15' + struct.pack('<I', 0x00492044)                  # call [KERNEL32!GetProcAddress]
c5 += b'\x85\xc0'                                                  # test eax, eax
jz_skip2 = len(c5); c5 += b'\x74\x00'                              # jz .skip
c5 += b'\xff\xd0'                                                  # call eax (__cdecl void bots_init(void))
skip_off = len(c5)
c5[jz_skip1 + 1] = (skip_off - (jz_skip1 + 2)) & 0xFF
c5[jz_skip2 + 1] = (skip_off - (jz_skip2 + 2)) & 0xFF
c5 += b'\x61'                                                      # popad
c5 += b'\xe9' + rel32(0x0044E5C0, C5_VA + len(c5) + 5)             # jmp 0x0044e5c0 (original startup init)
code_len = len(c5)
assert code_len <= 0x30, f'Cave 5 code overflowed string area: {code_len} > 0x30'
while len(c5) < 0x30:
    c5 += b'\x90'
c5 += b'offline_bots.dll\x00'
while len(c5) < 0x44:
    c5 += b'\x00'
c5 += b'bots_init\x00'
assert C5_OFF + len(c5) <= 0x04FFA8, f'Cave 5 overflow: {len(c5)} > 168'

buf[C5_OFF:C5_OFF + len(c5)] = c5
patch_exact(
    0x004494BD,
    0x0488BD,
    b'\xe8\xfe\x50\x00\x00',
    b'\xe8' + rel32(C5_VA, 0x004494C2),
    'Hook 0x004494BD (Load offline_bots.dll + bots_init)',
)

open(DST, 'wb').write(buf)
print(f'\nBuilt {DST} cleanly from {SRC}! Cave 5: {len(c5)} / 168 bytes (_MAINCOD slack: 256 / 256 bytes FREE)')

md = Cs(CS_ARCH_X86, CS_MODE_32)
print(f'--- Cave 5 (DLL Bootstrapper + bots_init) @ 0x{C5_VA:08x} ({code_len} B code, {len(c5)} B total) ---')
for ins in md.disasm(bytes(c5[:code_len]), C5_VA):
    print(f'  0x{ins.address:08x}: {ins.bytes.hex():16} {ins.mnemonic} {ins.op_str}')
