/*
 * godzilla_launcher.c - Native Win32 Launcher & On-the-Fly Patcher
 * Godzilla Online v0.71 Offline Edition
 *
 * Clean-room native bootstrapper (zero Python, zero external runtime DLLs):
 *   - Supports RecompLauncher (--game-dir "{input:game}") and standalone/drop-in mode.
 *   - Validates stock Godzilla Online v0.71 GODZILLA.EXE (787,968 bytes, SHA-256).
 *   - Verifies required assets and GameStorm companion DLLs (checks both game_dir and parent dir).
 *   - Applies all 10 verified immutable retail fixes + Cave 5 DLL bootstrapper byte-identically
 *     to tools/build_godzilla_071_patched.py without modifying the user's original GODZILLA.EXE.
 *   - Links read-only asset folders via non-admin NTFS junctions and preserves CHAR.BIN, BOTS.DAT,
 *     and ddraw.ini across updates.
 *
 * Exit codes (mapped in recomplauncher.json):
 *   0 - Success
 *   1 - Valid Godzilla Online v0.71 GODZILLA.EXE not found / picker cancelled
 *   2 - Required GameStorm DLLs (commeg32.dll, initar.dll, mss32.dll) or asset folders missing
 *   3 - Binary patch verification failed, staging failed, or offline_bots.dll missing
 */

#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <winioctl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#define STOCK_V071_SIZE 787968u
#define STOCK_V071_SHA256 "4966f9d70f701d41da5283ee73c201245005f9634ed24cb2f8122c67622f888c"

static int g_quiet = 0;

static void show_error(const char *title, const char *fmt, ...) {
    char msg[2048];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);
    fprintf(stderr, "[ERROR] %s: %s\n", title, msg);
    if (!g_quiet) {
        MessageBoxA(NULL, msg, title, MB_OK | MB_ICONERROR);
    }
}

/* ============================================================================
 * Minimal Self-Contained SHA-256 (Public Domain / FIPS 180-4)
 * ============================================================================ */
typedef struct {
    uint32_t state[8];
    uint64_t bitlen;
    uint8_t data[64];
    size_t datalen;
} sha256_ctx;

static const uint32_t k_sha256[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
};

static inline uint32_t rotr32(uint32_t x, uint32_t n) {
    return (x >> n) | (x << (32u - n));
}

static void sha256_transform(sha256_ctx *ctx, const uint8_t data[64]) {
    uint32_t m[64];
    for (int i = 0; i < 16; ++i) {
        m[i] = ((uint32_t)data[i * 4] << 24) | ((uint32_t)data[i * 4 + 1] << 16) |
               ((uint32_t)data[i * 4 + 2] << 8) | (uint32_t)data[i * 4 + 3];
    }
    for (int i = 16; i < 64; ++i) {
        uint32_t s0 = rotr32(m[i - 15], 7) ^ rotr32(m[i - 15], 18) ^ (m[i - 15] >> 3);
        uint32_t s1 = rotr32(m[i - 2], 17) ^ rotr32(m[i - 2], 19) ^ (m[i - 2] >> 10);
        m[i] = m[i - 16] + s0 + m[i - 7] + s1;
    }

    uint32_t a = ctx->state[0], b = ctx->state[1], c = ctx->state[2], d = ctx->state[3];
    uint32_t e = ctx->state[4], f = ctx->state[5], g = ctx->state[6], h = ctx->state[7];

    for (int i = 0; i < 64; ++i) {
        uint32_t S1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
        uint32_t ch = (e & f) ^ ((~e) & g);
        uint32_t t1 = h + S1 + ch + k_sha256[i] + m[i];
        uint32_t S0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t t2 = S0 + maj;

        h = g; g = f; f = e; e = d + t1;
        d = c; c = b; b = a; a = t1 + t2;
    }

    ctx->state[0] += a; ctx->state[1] += b; ctx->state[2] += c; ctx->state[3] += d;
    ctx->state[4] += e; ctx->state[5] += f; ctx->state[6] += g; ctx->state[7] += h;
}

static void sha256_bytes_hex(const uint8_t *buf, size_t len, char out_hex[65]) {
    sha256_ctx ctx;
    ctx.datalen = 0;
    ctx.bitlen = 0;
    ctx.state[0] = 0x6a09e667u; ctx.state[1] = 0xbb67ae85u;
    ctx.state[2] = 0x3c6ef372u; ctx.state[3] = 0xa54ff53au;
    ctx.state[4] = 0x510e527fu; ctx.state[5] = 0x9b05688cu;
    ctx.state[6] = 0x1f83d9abu; ctx.state[7] = 0x5be0cd19u;

    for (size_t i = 0; i < len; ++i) {
        ctx.data[ctx.datalen++] = buf[i];
        if (ctx.datalen == 64) {
            sha256_transform(&ctx, ctx.data);
            ctx.bitlen += 512;
            ctx.datalen = 0;
        }
    }

    size_t i = ctx.datalen;
    if (ctx.datalen < 56) {
        ctx.data[i++] = 0x80;
        while (i < 56) ctx.data[i++] = 0x00;
    } else {
        ctx.data[i++] = 0x80;
        while (i < 64) ctx.data[i++] = 0x00;
        sha256_transform(&ctx, ctx.data);
        memset(ctx.data, 0, 56);
    }

    ctx.bitlen += (uint64_t)ctx.datalen * 8u;
    for (int j = 0; j < 8; ++j) {
        ctx.data[63 - j] = (uint8_t)(ctx.bitlen >> (j * 8));
    }
    sha256_transform(&ctx, ctx.data);

    static const char hex[] = "0123456789abcdef";
    for (int j = 0; j < 8; ++j) {
        for (int b = 0; b < 4; ++b) {
            uint8_t v = (uint8_t)(ctx.state[j] >> (24 - b * 8));
            out_hex[(j * 4 + b) * 2] = hex[v >> 4];
            out_hex[(j * 4 + b) * 2 + 1] = hex[v & 0xF];
        }
    }
    out_hex[64] = '\0';
}

/* ============================================================================
 * Path & Filesystem Helpers
 * ============================================================================ */
static void strip_trailing_slash(char *path) {
    size_t n = strlen(path);
    while (n > 3 && (path[n - 1] == '\\' || path[n - 1] == '/')) {
        path[--n] = '\0';
    }
}

static void join_path(char *out, size_t out_sz, const char *dir, const char *name) {
    if (out_sz == 0) return;
    size_t dn = strlen(dir);
    size_t nn = strlen(name);
    int need_sep = (dn > 0 && dir[dn - 1] != '\\' && dir[dn - 1] != '/');
    size_t pos = 0;
    size_t copy_d = (dn < out_sz - 1) ? dn : (out_sz - 1);
    memcpy(out, dir, copy_d);
    pos += copy_d;
    if (need_sep && pos < out_sz - 1) {
        out[pos++] = '\\';
    }
    if (pos < out_sz - 1) {
        size_t rem = (out_sz - 1) - pos;
        size_t copy_n = (nn < rem) ? nn : rem;
        memcpy(out + pos, name, copy_n);
        pos += copy_n;
    }
    out[pos] = '\0';
}

static int file_exists(const char *path) {
    DWORD a = GetFileAttributesA(path);
    return (a != INVALID_FILE_ATTRIBUTES) && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static int dir_exists(const char *path) {
    DWORD a = GetFileAttributesA(path);
    return (a != INVALID_FILE_ATTRIBUTES) && (a & FILE_ATTRIBUTE_DIRECTORY);
}

static int is_reparse_dir(const char *path) {
    DWORD a = GetFileAttributesA(path);
    return (a != INVALID_FILE_ATTRIBUTES) &&
           (a & FILE_ATTRIBUTE_DIRECTORY) &&
           (a & FILE_ATTRIBUTE_REPARSE_POINT);
}

static void get_parent_dir(const char *path, char *out, size_t out_sz) {
    snprintf(out, out_sz, "%s", path);
    strip_trailing_slash(out);
    char *slash = strrchr(out, '\\');
    char *fslash = strrchr(out, '/');
    if (fslash && (!slash || fslash > slash)) slash = fslash;
    if (slash && slash > out + 2) {
        *slash = '\0';
    }
}

static int same_dir(const char *a, const char *b) {
    char fa[MAX_PATH], fb[MAX_PATH];
    if (!GetFullPathNameA(a, MAX_PATH, fa, NULL)) snprintf(fa, MAX_PATH, "%s", a);
    if (!GetFullPathNameA(b, MAX_PATH, fb, NULL)) snprintf(fb, MAX_PATH, "%s", b);
    strip_trailing_slash(fa);
    strip_trailing_slash(fb);
    return _stricmp(fa, fb) == 0;
}

static int read_entire_file(const char *path, uint8_t **out_buf, size_t *out_len) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0;
    if (fseek(fp, 0, SEEK_END) != 0) { fclose(fp); return 0; }
    long sz = ftell(fp);
    if (sz < 0) { fclose(fp); return 0; }
    if (fseek(fp, 0, SEEK_SET) != 0) { fclose(fp); return 0; }
    uint8_t *buf = (uint8_t *)malloc((size_t)sz);
    if (!buf) { fclose(fp); return 0; }
    if (sz > 0 && fread(buf, 1, (size_t)sz, fp) != (size_t)sz) {
        free(buf);
        fclose(fp);
        return 0;
    }
    fclose(fp);
    *out_buf = buf;
    *out_len = (size_t)sz;
    return 1;
}

static int write_entire_file(const char *path, const uint8_t *buf, size_t len) {
    FILE *fp = fopen(path, "wb");
    if (!fp) return 0;
    int ok = (fwrite(buf, 1, len, fp) == len);
    fclose(fp);
    return ok;
}

typedef struct {
    DWORD  ReparseTag;
    WORD   ReparseDataLength;
    WORD   Reserved;
    WORD   SubstituteNameOffset;
    WORD   SubstituteNameLength;
    WORD   PrintNameOffset;
    WORD   PrintNameLength;
    WCHAR  PathBuffer[MAX_PATH * 2 + 16];
} GZ_REPARSE_MOUNT_BUFFER;

static int create_junction(const char *link_path, const char *target_path) {
    if (is_reparse_dir(link_path)) {
        RemoveDirectoryA(link_path);
    } else if (dir_exists(link_path)) {
        /* Real directory already present (e.g., user placed assets manually); keep it. */
        return 1;
    }

    char full_target[MAX_PATH];
    if (!GetFullPathNameA(target_path, MAX_PATH, full_target, NULL)) {
        snprintf(full_target, sizeof(full_target), "%s", target_path);
    }
    strip_trailing_slash(full_target);

    if (!CreateDirectoryA(link_path, NULL)) {
        return 0;
    }

    HANDLE hDir = CreateFileA(
        link_path,
        GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
        NULL
    );
    if (hDir == INVALID_HANDLE_VALUE) {
        RemoveDirectoryA(link_path);
        return 0;
    }

    WCHAR wtarget[MAX_PATH];
    int wlen = MultiByteToWideChar(CP_ACP, 0, full_target, -1, wtarget, MAX_PATH);
    if (wlen <= 1) {
        CloseHandle(hDir);
        RemoveDirectoryA(link_path);
        return 0;
    }
    size_t target_chars = (size_t)(wlen - 1);

    GZ_REPARSE_MOUNT_BUFFER rbuf;
    ZeroMemory(&rbuf, sizeof(rbuf));

    /* SubstituteName = "\??\<full_target>" (4 prefix chars + target_chars) */
    WCHAR *p = rbuf.PathBuffer;
    p[0] = L'\\'; p[1] = L'?'; p[2] = L'?'; p[3] = L'\\';
    memcpy(p + 4, wtarget, (target_chars + 1) * sizeof(WCHAR));
    size_t sub_chars = 4 + target_chars;

    /* PrintName = "<full_target>" right after SubstituteName's NUL terminator */
    size_t print_off_chars = sub_chars + 1;
    memcpy(p + print_off_chars, wtarget, (target_chars + 1) * sizeof(WCHAR));

    rbuf.ReparseTag = IO_REPARSE_TAG_MOUNT_POINT;
    rbuf.SubstituteNameOffset = 0;
    rbuf.SubstituteNameLength = (WORD)(sub_chars * sizeof(WCHAR));
    rbuf.PrintNameOffset = (WORD)(print_off_chars * sizeof(WCHAR));
    rbuf.PrintNameLength = (WORD)(target_chars * sizeof(WCHAR));
    rbuf.ReparseDataLength = (WORD)(8 + (sub_chars + 1 + target_chars + 1) * sizeof(WCHAR));

    DWORD bytes_ret = 0;
    BOOL ok = DeviceIoControl(
        hDir,
        FSCTL_SET_REPARSE_POINT,
        &rbuf,
        (DWORD)(8 + rbuf.ReparseDataLength),
        NULL,
        0,
        &bytes_ret,
        NULL
    );
    CloseHandle(hDir);

    if (!ok) {
        RemoveDirectoryA(link_path);
        return 0;
    }
    return dir_exists(link_path);
}

static const GUID k_CLSID_FileOpenDialog = {
    0xDC1C5A9Cu, 0xE88Au, 0x4DDEu, { 0xA5, 0xA1, 0x60, 0xF8, 0x2A, 0x20, 0xAE, 0xF7 }
};
static const GUID k_IID_IFileOpenDialog = {
    0xD57C7288u, 0xD4ADu, 0x4768u, { 0xBE, 0x02, 0x9D, 0x96, 0x95, 0x32, 0xD9, 0x60 }
};

static int pick_folder_dialog(char *out_dir, size_t out_sz) {
    /* Modern Windows Explorer folder picker (IFileOpenDialog + FOS_PICKFOLDERS) */
    IFileOpenDialog *pfd = NULL;
    HRESULT hr = CoCreateInstance(&k_CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER,
                                  &k_IID_IFileOpenDialog, (void **)&pfd);
    if (SUCCEEDED(hr) && pfd) {
        DWORD opts = 0;
        if (SUCCEEDED(IFileOpenDialog_GetOptions(pfd, &opts))) {
            IFileOpenDialog_SetOptions(pfd, opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
        }
        IFileOpenDialog_SetTitle(pfd, L"Select your Godzilla Online v0.71 folder (containing GODZILLA.EXE)");
        IFileOpenDialog_SetOkButtonLabel(pfd, L"Select Folder");

        hr = IFileOpenDialog_Show(pfd, NULL);
        if (SUCCEEDED(hr)) {
            IShellItem *psi = NULL;
            if (SUCCEEDED(IFileOpenDialog_GetResult(pfd, &psi)) && psi) {
                PWSTR wpath = NULL;
                if (SUCCEEDED(IShellItem_GetDisplayName(psi, SIGDN_FILESYSPATH, &wpath)) && wpath) {
                    int n = WideCharToMultiByte(CP_ACP, 0, wpath, -1, out_dir, (int)out_sz, NULL, NULL);
                    CoTaskMemFree(wpath);
                    IShellItem_Release(psi);
                    IFileOpenDialog_Release(pfd);
                    if (n > 0) {
                        strip_trailing_slash(out_dir);
                        return 1;
                    }
                    return 0;
                }
                IShellItem_Release(psi);
            }
        }
        IFileOpenDialog_Release(pfd);
        return 0;
    }

    /* Fallback to legacy SHBrowseForFolderA if COM IFileOpenDialog is unavailable */
    BROWSEINFOA bi;
    ZeroMemory(&bi, sizeof(bi));
    bi.lpszTitle = "Select your Godzilla Online v0.71 folder (containing GODZILLA.EXE and game assets):";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE | BIF_NONEWFOLDERBUTTON;
    LPITEMIDLIST pidl = SHBrowseForFolderA(&bi);
    if (!pidl) return 0;
    char path[MAX_PATH];
    BOOL ok = SHGetPathFromIDListA(pidl, path);
    CoTaskMemFree(pidl);
    if (!ok) return 0;
    snprintf(out_dir, out_sz, "%s", path);
    strip_trailing_slash(out_dir);
    return 1;
}

/* ============================================================================
 * Byte-Verified v0.71 Binary Patcher (1:1 Parity with build_godzilla_071_patched.py)
 * ============================================================================ */
static void put_le16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static void put_le32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

/* Exact match of retail FUN_00412760 (VA 0x00412760 / raw 0x011B60) */
static uint16_t calc_char_checksum(const uint8_t *buf, size_t len) {
    uint32_t bl = 0x7Eu;
    uint32_t dl = 0x7Eu;
    for (size_t i = 0; i < len; ++i) {
        bl = (bl + buf[i]) & 0xFFu;
        dl = (dl + bl) & 0xFFu;
    }
    return (uint16_t)((dl - (((bl + dl) & 0xFFFFu) << 8)) & 0xFFFFu);
}

/* Generate a clean-room 746-byte starter CHAR.BIN with Slot 1 = "Ollie" (Soldier, no Test squad) */
static int write_default_char_bin(const char *path) {
    uint8_t buf[0x2EA];
    memset(buf, 0, sizeof(buf));

    put_le32(buf + 0x0000, 9u); /* outer version */
    put_le32(buf + 0x0004, 9u); /* inner version */

    uint8_t *rec = buf + 0x0008; /* Slot 1 (244 bytes) */
    memcpy(rec + 0x00, "Oli", 4);
    memset(rec + 0x14, 100, 10); /* attrs_cur[0..9] = 100 */
    memset(rec + 0x20, 100, 10); /* attrs_base[0..9] = 100 */
    rec[0x40] = 0;               /* role = 0 (Soldier) */
    rec[0x41] = 1;               /* level = 1 */
    rec[0x43] = 0x10;            /* Soldier appearance flag */
    for (int i = 0; i < 20; ++i) {
        put_le16(rec + 0x44 + i * 2, 20u); /* skills[0..19] = 20 */
    }
    put_le32(rec + 0x6C, 2u);    /* image_id = 2 (Ollie Soldier portrait) */
    put_le32(rec + 0x70, 0u);    /* xp = 0 */

    /* Standard Soldier starter loadout */
    static const uint32_t k_weapons[7] = { 1u, 2u, 17u, 18u, 4u, 35u, 20u };
    static const uint32_t k_ammo[7]    = { 200u, 100u, 100u, 100u, 100u, 100u, 100u };
    for (int i = 0; i < 7; ++i) {
        put_le32(rec + 0x78 + i * 4, k_weapons[i]);
        put_le32(rec + 0xA0 + i * 4, k_ammo[i]);
    }
    /* Squad tag (+0xE8..+0xEF) intentionally left blank (no "Test" squad) */
    put_le32(rec + 0xF0, 3u);

    uint16_t inner = calc_char_checksum(buf + 0x0008, 0x02E4 - 0x0008);
    put_le16(buf + 0x02E4, inner);
    put_le16(buf + 0x02E6, 0u);
    uint16_t outer = calc_char_checksum(buf + 0x0004, 0x02E8 - 0x0004);
    put_le16(buf + 0x02E8, outer);

    return write_entire_file(path, buf, sizeof(buf));
}

static int patch_exact(uint8_t *buf, size_t buf_len, uint32_t va, uint32_t off,
                       const uint8_t *expected, const uint8_t *replacement,
                       size_t len, const char *label) {
    if ((size_t)off + len > buf_len) {
        show_error("Patch Error", "%s out of bounds @ VA 0x%08X (file 0x%06X)", label, va, off);
        return 0;
    }
    if (memcmp(buf + off, expected, len) != 0) {
        show_error("Patch Error", "%s byte mismatch @ VA 0x%08X (file 0x%06X)", label, va, off);
        return 0;
    }
    memcpy(buf + off, replacement, len);
    return 1;
}

static int apply_v071_patches(uint8_t *buf, size_t len) {
    if (len != STOCK_V071_SIZE) return 0;

    /* 1. Offline End Match -> Summary Screen (state 5) */
    {
        const uint8_t exp[3] = { 0x0f, 0x95, 0xc0 };
        const uint8_t rep[3] = { 0xb0, 0x00, 0x90 };
        if (!patch_exact(buf, len, 0x0044BA99u, 0x04AE99u, exp, rep, 3, "Offline End Match -> Summary Screen")) return 0;
    }
    /* 2. God Mode (0x76CA30) -> Infinite Ammo */
    {
        const uint8_t exp[5] = { 0xa1, 0x2c, 0xca, 0x76, 0x00 };
        const uint8_t rep[5] = { 0xa1, 0x30, 0xca, 0x76, 0x00 };
        if (!patch_exact(buf, len, 0x00451C82u, 0x051082u, exp, rep, 5, "God Mode -> Infinite Ammo")) return 0;
    }
    /* 3. Un-clamp skills = 20 */
    {
        const uint8_t exp[7] = { 0xc7, 0x04, 0x0e, 0x14, 0x00, 0x00, 0x00 };
        const uint8_t rep[7] = { 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };
        if (!patch_exact(buf, len, 0x00407E0Fu, 0x00720Fu, exp, rep, 7, "Un-clamp skills = 20")) return 0;
    }
    /* 4. Preserve custom attrs (init 0 -> 100) */
    {
        const uint8_t exp[40] = {
            0xb8, 0xa8, 0x00, 0x00, 0x00,
            0xb9, 0x64, 0x00, 0x00, 0x00,
            0x8b, 0x15, 0x94, 0xc7, 0x76, 0x00,
            0x83, 0xc0, 0x04,
            0x3d, 0xd0, 0x00, 0x00, 0x00,
            0x89, 0x4c, 0x02, 0xd4,
            0x8b, 0x15, 0x94, 0xc7, 0x76, 0x00,
            0x89, 0x4c, 0x02, 0xfc,
            0x7c, 0xe2
        };
        const uint8_t rep[40] = {
            0x8b, 0x15, 0x94, 0xc7, 0x76, 0x00,
            0xb8, 0xa8, 0x00, 0x00, 0x00,
            0x8b, 0x0c, 0x02,
            0x85, 0xc9,
            0x75, 0x03,
            0x6a, 0x64, 0x59,
            0x89, 0x0c, 0x02,
            0x89, 0x4c, 0x02, 0xd8,
            0x83, 0xc0, 0x04,
            0x3d, 0xd0, 0x00, 0x00, 0x00,
            0x7c, 0xe5,
            0x90, 0x90
        };
        if (!patch_exact(buf, len, 0x004082AAu, 0x0076AAu, exp, rep, 40, "Preserve custom attrs")) return 0;
    }
    /* 5. Bypass broken INI fseek/ftell cache */
    {
        const uint8_t exp[2] = { 0x75, 0x65 };
        const uint8_t rep[2] = { 0xeb, 0x65 };
        if (!patch_exact(buf, len, 0x00448BA2u, 0x047FA2u, exp, rep, 2, "Bypass INI fseek/ftell cache")) return 0;
    }
    /* 6. Fix Level-9 XP sentinel (0 -> 0x7FFFFFFF) */
    {
        const uint8_t exp[4] = { 0x00, 0x00, 0x00, 0x00 };
        const uint8_t rep[4] = { 0xff, 0xff, 0xff, 0x7f };
        if (!patch_exact(buf, len, 0x004957A0u, 0x0945A0u, exp, rep, 4, "Fix Level-9 XP sentinel")) return 0;
    }
    /* 7. PE _SELFMOD section RWX (Win10/11 DEP) */
    {
        const uint8_t exp[4] = { 0x40, 0x00, 0x00, 0xc0 };
        const uint8_t rep[4] = { 0x60, 0x00, 0x00, 0xe0 };
        if (!patch_exact(buf, len, 0x004002A4u, 0x0002A4u, exp, rep, 4, "PE _SELFMOD RWX (DEP)")) return 0;
    }
    /* 8. hud_free_nametag unsigned bounds (jge -> jae) */
    {
        const uint8_t exp[2] = { 0x7d, 0x1e };
        const uint8_t rep[2] = { 0x73, 0x1e };
        if (!patch_exact(buf, len, 0x00402DF3u, 0x0021F3u, exp, rep, 2, "hud_free_nametag unsigned bounds")) return 0;
    }
    /* 9. gws_show_tooltip off-by-one (jl -> jle) */
    {
        const uint8_t exp[2] = { 0x7c, 0x50 };
        const uint8_t rep[2] = { 0x7e, 0x50 };
        if (!patch_exact(buf, len, 0x0047F438u, 0x07E838u, exp, rep, 2, "gws_show_tooltip off-by-one")) return 0;
    }
    /* 10. Fix Summary Screen screns/chat/chatbtns.pcx typo */
    {
        const uint8_t exp[26] = "screns/chat/chatbtns.pcx\0";
        const uint8_t rep[26] = "screens/chat/chatbtns.pcx";
        if (!patch_exact(buf, len, 0x0049E78Cu, 0x09D58Cu, exp, rep, 26, "Fix Summary Screen PCX typo")) return 0;
    }
    /* 11. Fix menu mouse lag: NOP redundant SetCursorPos(x,y) in ddraw_flush_dirty_rects (0x00462150).
     *     Under upscaled cnc-ddraw (adjmouse=true), GetCursorPos+SetCursorPos truncates & warps
     *     the physical Windows cursor backwards on every menu frame. GetCursorPos @ 0x00462175 stays intact. */
    {
        const uint8_t exp[16] = {
            0x8b, 0x54, 0x24, 0x20,             /* mov edx, [esp+0x20] */
            0x8b, 0x44, 0x24, 0x1c,             /* mov eax, [esp+0x1c] */
            0x52,                               /* push edx */
            0x50,                               /* push eax */
            0xff, 0x15, 0x6c, 0x21, 0x49, 0x00  /* call [USER32!SetCursorPos] */
        };
        const uint8_t rep[16] = {
            0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90,
            0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90
        };
        if (!patch_exact(buf, len, 0x00462180u, 0x061580u, exp, rep, 16, "NOP menu SetCursorPos warp")) return 0;
    }

    /* 11. Cave 5: LoadLibraryA("offline_bots.dll") + GetProcAddress("bots_init") + bots_init() */
    const uint32_t c5_va = 0x00450B00u;
    const uint32_t c5_off = 0x04FF00u;
    const uint32_t c5_slack_end = 0x04FFA8u;
    for (uint32_t p = c5_off; p < c5_slack_end; ++p) {
        if (buf[p] != 0) {
            show_error("Patch Error", "Cave 5 slack @ file 0x%06X is not zeroed", c5_off);
            return 0;
        }
    }

    uint8_t c5[168];
    memset(c5, 0, sizeof(c5));
    size_t pos = 0;
    const uint32_t dll_str_va = c5_va + 0x30u;
    const uint32_t init_str_va = c5_va + 0x44u;

    c5[pos++] = 0x60;                                      /* pushad */
    c5[pos++] = 0x68; put_le32(c5 + pos, dll_str_va); pos += 4;
    c5[pos++] = 0xff; c5[pos++] = 0x15; put_le32(c5 + pos, 0x00492040u); pos += 4; /* call [LoadLibraryA] */
    c5[pos++] = 0x85; c5[pos++] = 0xc0;                    /* test eax, eax */
    size_t jz1 = pos; c5[pos++] = 0x74; c5[pos++] = 0x00;  /* jz .skip */
    c5[pos++] = 0x68; put_le32(c5 + pos, init_str_va); pos += 4;
    c5[pos++] = 0x50;                                      /* push eax */
    c5[pos++] = 0xff; c5[pos++] = 0x15; put_le32(c5 + pos, 0x00492044u); pos += 4; /* call [GetProcAddress] */
    c5[pos++] = 0x85; c5[pos++] = 0xc0;                    /* test eax, eax */
    size_t jz2 = pos; c5[pos++] = 0x74; c5[pos++] = 0x00;  /* jz .skip */
    c5[pos++] = 0xff; c5[pos++] = 0xd0;                    /* call eax */
    size_t skip_off = pos;
    c5[jz1 + 1] = (uint8_t)((skip_off - (jz1 + 2)) & 0xFFu);
    c5[jz2 + 1] = (uint8_t)((skip_off - (jz2 + 2)) & 0xFFu);
    c5[pos++] = 0x61;                                      /* popad */
    c5[pos++] = 0xe9;                                      /* jmp 0x0044E5C0 */
    put_le32(c5 + pos, 0x0044E5C0u - (c5_va + (uint32_t)pos + 4u));
    pos += 4;

    if (pos > 0x30u) {
        show_error("Patch Error", "Cave 5 code overflowed string area");
        return 0;
    }
    while (pos < 0x30u) c5[pos++] = 0x90;
    memcpy(c5 + 0x30u, "offline_bots.dll", 17);
    memcpy(c5 + 0x44u, "bots_init", 10);
    size_t c5_total = 0x44u + 10u;

    memcpy(buf + c5_off, c5, c5_total);

    /* Hook call @ VA 0x004494BD (file 0x0488BD) -> Cave 5 */
    {
        const uint8_t exp[5] = { 0xe8, 0xfe, 0x50, 0x00, 0x00 };
        uint8_t rep[5] = { 0xe8, 0, 0, 0, 0 };
        put_le32(rep + 1, c5_va - 0x004494C2u);
        if (!patch_exact(buf, len, 0x004494BDu, 0x0488BDu, exp, rep, 5, "Hook 0x004494BD -> Cave 5")) return 0;
    }

    return 1;
}

/* ============================================================================
 * Native Win32 Display & Window Settings Dialog (edits ddraw.ini directly)
 * Returns: 0 = Cancel, 1 = Save Only, 2 = Save & Launch
 * ============================================================================ */
enum {
    IDC_MODE_COMBO   = 1001,
    IDC_RES_COMBO    = 1002,
    IDC_ASPECT_CHK   = 1003,
    IDC_VSYNC_CHK    = 1004,
    IDC_SHADER_COMBO = 1005,
    IDC_DEVMODE_CHK  = 1009,
    IDC_BTN_LAUNCH   = 1006,
    IDC_BTN_SAVE     = 1007,
    IDC_BTN_CANCEL   = 1008
};

typedef struct {
    const char *install_dir;
    char ddraw_ini[MAX_PATH];
    HWND hMode;
    HWND hRes;
    HWND hAspect;
    HWND hVsync;
    HWND hDevmode;
    HWND hShader;
    int result;
    int done;
} display_dlg_state;

static const struct { const char *label; int w; int h; } k_res_presets[] = {
    { "Auto (Desktop / Native 640x480)", 0, 0 },
    { "800 x 600 (4:3 Window)",          800, 600 },
    { "960 x 720 (4:3 Window)",          960, 720 },
    { "1280 x 960 (4:3 Window)",         1280, 960 },
    { "1440 x 1080 (4:3 Window)",        1440, 1080 },
    { "1600 x 1200 (4:3 Window)",        1600, 1200 },
    { "1920 x 1080 (16:9 Window)",       1920, 1080 }
};

static const struct { const char *label; const char *value; } k_shader_presets[] = {
    { "Nearest Neighbor (Crisp 1998 Pixels)", "Shaders\\nearest-neighbor.glsl" },
    { "Bilinear (Smooth)",                    "Bilinear" },
    { "Lanczos (Sharp Upscale)",              "Lanczos" },
    { "CRT (Scanlines)",                      "Shaders\\crt-lottes.glsl" }
};

static void save_display_settings(display_dlg_state *st) {
    /* Seed ddraw.ini from ddraw.ini.default first if absent */
    if (!file_exists(st->ddraw_ini)) {
        char def_ini[MAX_PATH];
        join_path(def_ini, sizeof(def_ini), st->install_dir, "ddraw.ini.default");
        if (file_exists(def_ini)) {
            CopyFileA(def_ini, st->ddraw_ini, TRUE);
        }
    }

    int mode_idx = (int)SendMessageA(st->hMode, CB_GETCURSEL, 0, 0);
    if (mode_idx == 1) {
        /* Windowed */
        WritePrivateProfileStringA("ddraw", "fullscreen", "false", st->ddraw_ini);
        WritePrivateProfileStringA("ddraw", "windowed",   "true",  st->ddraw_ini);
        WritePrivateProfileStringA("ddraw", "border",     "true",  st->ddraw_ini);
    } else if (mode_idx == 2) {
        /* Exclusive Fullscreen */
        WritePrivateProfileStringA("ddraw", "fullscreen", "true",  st->ddraw_ini);
        WritePrivateProfileStringA("ddraw", "windowed",   "false", st->ddraw_ini);
        WritePrivateProfileStringA("ddraw", "border",     "false", st->ddraw_ini);
    } else {
        /* Borderless Fullscreen */
        WritePrivateProfileStringA("ddraw", "fullscreen", "true",  st->ddraw_ini);
        WritePrivateProfileStringA("ddraw", "windowed",   "true",  st->ddraw_ini);
        WritePrivateProfileStringA("ddraw", "border",     "false", st->ddraw_ini);
    }

    int res_idx = (int)SendMessageA(st->hRes, CB_GETCURSEL, 0, 0);
    if (res_idx < 0 || res_idx >= (int)(sizeof(k_res_presets) / sizeof(k_res_presets[0]))) res_idx = 0;
    char wbuf[16], hbuf[16];
    snprintf(wbuf, sizeof(wbuf), "%d", k_res_presets[res_idx].w);
    snprintf(hbuf, sizeof(hbuf), "%d", k_res_presets[res_idx].h);
    WritePrivateProfileStringA("ddraw", "width",  wbuf, st->ddraw_ini);
    WritePrivateProfileStringA("ddraw", "height", hbuf, st->ddraw_ini);

    LRESULT aspect = SendMessageA(st->hAspect, BM_GETCHECK, 0, 0);
    WritePrivateProfileStringA("ddraw", "maintas", (aspect == BST_CHECKED) ? "true" : "false", st->ddraw_ini);

    LRESULT vsync = SendMessageA(st->hVsync, BM_GETCHECK, 0, 0);
    WritePrivateProfileStringA("ddraw", "vsync", (vsync == BST_CHECKED) ? "true" : "false", st->ddraw_ini);

    LRESULT devm = SendMessageA(st->hDevmode, BM_GETCHECK, 0, 0);
    WritePrivateProfileStringA("ddraw", "devmode", (devm == BST_CHECKED) ? "true" : "false", st->ddraw_ini);

    int sh_idx = (int)SendMessageA(st->hShader, CB_GETCURSEL, 0, 0);
    if (sh_idx >= 0 && sh_idx < (int)(sizeof(k_shader_presets) / sizeof(k_shader_presets[0]))) {
        WritePrivateProfileStringA("ddraw", "shader", k_shader_presets[sh_idx].value, st->ddraw_ini);
    }
}

static LRESULT CALLBACK display_dlg_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    display_dlg_state *st = (display_dlg_state *)GetWindowLongPtrA(hwnd, GWLP_USERDATA);
    switch (msg) {
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == IDC_BTN_LAUNCH && st) {
                save_display_settings(st);
                st->result = 2;
                st->done = 1;
                DestroyWindow(hwnd);
                return 0;
            } else if (id == IDC_BTN_SAVE && st) {
                save_display_settings(st);
                st->result = 1;
                st->done = 1;
                DestroyWindow(hwnd);
                return 0;
            } else if (id == IDC_BTN_CANCEL && st) {
                st->result = 0;
                st->done = 1;
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        }
        case WM_CLOSE:
            if (st) { st->result = 0; st->done = 1; }
            DestroyWindow(hwnd);
            return 0;
        default:
            break;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

static int show_display_settings_dialog(const char *install_dir) {
    display_dlg_state st;
    ZeroMemory(&st, sizeof(st));
    st.install_dir = install_dir;
    join_path(st.ddraw_ini, sizeof(st.ddraw_ini), install_dir, "ddraw.ini");

    const char *cls = "GodzillaDisplayDlg";
    WNDCLASSA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = display_dlg_proc;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = cls;
    RegisterClassA(&wc);

    int dlg_w = 430, dlg_h = 310;
    int sx = (GetSystemMetrics(SM_CXSCREEN) - dlg_w) / 2;
    int sy = (GetSystemMetrics(SM_CYSCREEN) - dlg_h) / 2;

    HWND hwnd = CreateWindowExA(
        WS_EX_DLGMODALFRAME, cls,
        "Godzilla Online v0.71 - Display & Window Settings",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        sx, sy, dlg_w, dlg_h,
        NULL, NULL, wc.hInstance, NULL
    );
    if (!hwnd) return 0;
    SetWindowLongPtrA(hwnd, GWLP_USERDATA, (LONG_PTR)&st);

    HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);

    HWND hL1 = CreateWindowA("STATIC", "Display Mode:", WS_CHILD | WS_VISIBLE, 18, 18, 130, 20, hwnd, NULL, wc.hInstance, NULL);
    st.hMode = CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_TABSTOP, 155, 14, 245, 120, hwnd, (HMENU)IDC_MODE_COMBO, wc.hInstance, NULL);
    SendMessageA(st.hMode, CB_ADDSTRING, 0, (LPARAM)"Borderless Fullscreen (Recommended)");
    SendMessageA(st.hMode, CB_ADDSTRING, 0, (LPARAM)"Windowed (Movable / Easy Screenshots)");
    SendMessageA(st.hMode, CB_ADDSTRING, 0, (LPARAM)"Exclusive Fullscreen");

    HWND hL2 = CreateWindowA("STATIC", "Window Resolution:", WS_CHILD | WS_VISIBLE, 18, 54, 130, 20, hwnd, NULL, wc.hInstance, NULL);
    st.hRes = CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_TABSTOP, 155, 50, 245, 180, hwnd, (HMENU)IDC_RES_COMBO, wc.hInstance, NULL);
    for (size_t i = 0; i < sizeof(k_res_presets) / sizeof(k_res_presets[0]); ++i) {
        SendMessageA(st.hRes, CB_ADDSTRING, 0, (LPARAM)k_res_presets[i].label);
    }

    HWND hL3 = CreateWindowA("STATIC", "Scaling Shader:", WS_CHILD | WS_VISIBLE, 18, 90, 130, 20, hwnd, NULL, wc.hInstance, NULL);
    st.hShader = CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_TABSTOP, 155, 86, 245, 140, hwnd, (HMENU)IDC_SHADER_COMBO, wc.hInstance, NULL);
    for (size_t i = 0; i < sizeof(k_shader_presets) / sizeof(k_shader_presets[0]); ++i) {
        SendMessageA(st.hShader, CB_ADDSTRING, 0, (LPARAM)k_shader_presets[i].label);
    }

    st.hAspect  = CreateWindowA("BUTTON", "Maintain 4:3 Aspect Ratio", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | WS_TABSTOP, 155, 124, 245, 22, hwnd, (HMENU)IDC_ASPECT_CHK, wc.hInstance, NULL);
    st.hVsync   = CreateWindowA("BUTTON", "Enable VSync (reduces tearing)", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | WS_TABSTOP, 155, 150, 245, 22, hwnd, (HMENU)IDC_VSYNC_CHK, wc.hInstance, NULL);
    st.hDevmode = CreateWindowA("BUTTON", "Free Mouse Cursor (don't lock to window)", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | WS_TABSTOP, 155, 176, 255, 22, hwnd, (HMENU)IDC_DEVMODE_CHK, wc.hInstance, NULL);

    HWND hNote = CreateWindowA("STATIC", "Saves directly to ddraw.ini (changes apply on next launch).", WS_CHILD | WS_VISIBLE, 18, 206, 385, 20, hwnd, NULL, wc.hInstance, NULL);

    HWND hB1 = CreateWindowA("BUTTON", "Save && Launch", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON | WS_TABSTOP, 75, 236, 110, 28, hwnd, (HMENU)IDC_BTN_LAUNCH, wc.hInstance, NULL);
    HWND hB2 = CreateWindowA("BUTTON", "Save Only", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 195, 236, 95, 28, hwnd, (HMENU)IDC_BTN_SAVE, wc.hInstance, NULL);
    HWND hB3 = CreateWindowA("BUTTON", "Cancel", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 300, 236, 85, 28, hwnd, (HMENU)IDC_BTN_CANCEL, wc.hInstance, NULL);

    HWND ctrls[] = { hL1, st.hMode, hL2, st.hRes, hL3, st.hShader, st.hAspect, st.hVsync, st.hDevmode, hNote, hB1, hB2, hB3 };
    for (size_t i = 0; i < sizeof(ctrls) / sizeof(ctrls[0]); ++i) {
        SendMessageA(ctrls[i], WM_SETFONT, (WPARAM)hFont, TRUE);
    }

    /* Read current values from ddraw.ini (or ddraw.ini.default) */
    char read_ini[MAX_PATH];
    if (file_exists(st.ddraw_ini)) {
        snprintf(read_ini, sizeof(read_ini), "%s", st.ddraw_ini);
    } else {
        join_path(read_ini, sizeof(read_ini), install_dir, "ddraw.ini.default");
    }

    char fs[16] = "true", win[16] = "true", ma[16] = "true", vs[16] = "false", dm[16] = "true", sh[128] = "";
    GetPrivateProfileStringA("ddraw", "fullscreen", "true",  fs,  sizeof(fs),  read_ini);
    GetPrivateProfileStringA("ddraw", "windowed",   "true",  win, sizeof(win), read_ini);
    GetPrivateProfileStringA("ddraw", "maintas",    "true",  ma,  sizeof(ma),  read_ini);
    GetPrivateProfileStringA("ddraw", "vsync",      "false", vs,  sizeof(vs),  read_ini);
    GetPrivateProfileStringA("ddraw", "devmode",    "true",  dm,  sizeof(dm),  read_ini);
    GetPrivateProfileStringA("ddraw", "shader",     "",      sh,  sizeof(sh),  read_ini);
    int cur_w = GetPrivateProfileIntA("ddraw", "width",  0, read_ini);
    int cur_h = GetPrivateProfileIntA("ddraw", "height", 0, read_ini);

    int mode_sel = 0;
    if (_stricmp(fs, "false") == 0 && _stricmp(win, "true") == 0) mode_sel = 1;
    else if (_stricmp(fs, "true") == 0 && _stricmp(win, "false") == 0) mode_sel = 2;
    SendMessageA(st.hMode, CB_SETCURSEL, (WPARAM)mode_sel, 0);

    int res_sel = 0;
    for (size_t i = 0; i < sizeof(k_res_presets) / sizeof(k_res_presets[0]); ++i) {
        if (k_res_presets[i].w == cur_w && k_res_presets[i].h == cur_h) {
            res_sel = (int)i;
            break;
        }
    }
    SendMessageA(st.hRes, CB_SETCURSEL, (WPARAM)res_sel, 0);

    int sh_sel = 0;
    for (size_t i = 0; i < sizeof(k_shader_presets) / sizeof(k_shader_presets[0]); ++i) {
        if (_stricmp(k_shader_presets[i].value, sh) == 0) {
            sh_sel = (int)i;
            break;
        }
    }
    SendMessageA(st.hShader, CB_SETCURSEL, (WPARAM)sh_sel, 0);

    SendMessageA(st.hAspect,  BM_SETCHECK, (_stricmp(ma, "true") == 0) ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageA(st.hVsync,   BM_SETCHECK, (_stricmp(vs, "true") == 0) ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageA(st.hDevmode, BM_SETCHECK, (_stricmp(dm, "true") == 0) ? BST_CHECKED : BST_UNCHECKED, 0);

    ShowWindow(hwnd, SW_SHOWNORMAL);
    UpdateWindow(hwnd);
    SetForegroundWindow(hwnd);
    MSG msg;
    while (!st.done && GetMessageA(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageA(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    return st.result;
}

/* ============================================================================
 * Main Entry Point
 * ============================================================================ */
int main(int argc, char **argv) {
    char install_dir[MAX_PATH] = {0};
    char game_dir[MAX_PATH] = {0};
    int force_pick = 0;
    int patch_only = 0;
    int no_wait = 0;
    int display_config = 0;
    int picked_via_dialog = 0;

    if (!GetModuleFileNameA(NULL, install_dir, MAX_PATH)) {
        show_error("Launcher Error", "Failed to determine launcher directory.");
        return 3;
    }
    {
        char *slash = strrchr(install_dir, '\\');
        if (slash) *slash = '\0';
        strip_trailing_slash(install_dir);
    }

    for (int i = 1; i < argc; ++i) {
        if ((strcmp(argv[i], "--game-dir") == 0 || strcmp(argv[i], "-g") == 0) && i + 1 < argc) {
            snprintf(game_dir, sizeof(game_dir), "%s", argv[++i]);
            strip_trailing_slash(game_dir);
        } else if (strcmp(argv[i], "--pick-dir") == 0) {
            force_pick = 1;
        } else if (strcmp(argv[i], "--patch-only") == 0) {
            patch_only = 1;
        } else if (strcmp(argv[i], "--no-wait") == 0) {
            no_wait = 1;
        } else if (strcmp(argv[i], "--quiet") == 0) {
            g_quiet = 1;
        } else if (strcmp(argv[i], "--display-config") == 0 || strcmp(argv[i], "--settings") == 0) {
            display_config = 1;
        }
    }

    if (display_config) {
        int dlg_res = show_display_settings_dialog(install_dir);
        if (dlg_res != 2) {
            return 0;
        }
        /* dlg_res == 2 ("Save & Launch"): fall through to normal launch */
    }

    char ini_path[MAX_PATH];
    join_path(ini_path, sizeof(ini_path), install_dir, "launcher.ini");

    if (game_dir[0] == '\0' && !force_pick) {
        /* 1. Drop-in mode: GODZILLA.EXE already in install_dir */
        char local_exe[MAX_PATH];
        join_path(local_exe, sizeof(local_exe), install_dir, "GODZILLA.EXE");
        if (file_exists(local_exe)) {
            snprintf(game_dir, sizeof(game_dir), "%s", install_dir);
        } else {
            /* 2. Previously saved path in launcher.ini */
            GetPrivateProfileStringA("Paths", "game_dir", "", game_dir, sizeof(game_dir), ini_path);
            strip_trailing_slash(game_dir);
        }
    }

    if (game_dir[0] == '\0' || force_pick) {
        if (g_quiet) {
            show_error("Godzilla Online v0.71 Required", "No --game-dir provided in quiet mode.");
            return 1;
        }
        CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
        int picked = pick_folder_dialog(game_dir, sizeof(game_dir));
        CoUninitialize();
        if (!picked) {
            return 1;
        }
        picked_via_dialog = 1;
        WritePrivateProfileStringA("Paths", "game_dir", game_dir, ini_path);
    }

    /* Validate stock v0.71 GODZILLA.EXE */
    char stock_exe_path[MAX_PATH];
    join_path(stock_exe_path, sizeof(stock_exe_path), game_dir, "GODZILLA.EXE");
    if (!file_exists(stock_exe_path)) {
        show_error(
            "Godzilla Online v0.71 Not Found",
            "Could not find GODZILLA.EXE in:\n%s\n\n"
            "Please select your Godzilla Online v0.71 folder (containing GODZILLA.EXE, "
            "the game asset folders, and commeg32.dll / initar.dll / mss32.dll).",
            game_dir
        );
        return 1;
    }

    uint8_t *exe_buf = NULL;
    size_t exe_len = 0;
    if (!read_entire_file(stock_exe_path, &exe_buf, &exe_len)) {
        show_error("Read Error", "Failed to read:\n%s", stock_exe_path);
        return 1;
    }

    char stock_hash[65];
    sha256_bytes_hex(exe_buf, exe_len, stock_hash);

    if (exe_len != STOCK_V071_SIZE || _stricmp(stock_hash, STOCK_V071_SHA256) != 0) {
        free(exe_buf);
        show_error(
            "Unsupported GODZILLA.EXE Version",
            "Found GODZILLA.EXE (%u bytes), which does not match Godzilla Online v0.71.\n\n"
            "Expected: Godzilla Online v0.71 (1998-07-29), 787,968 bytes.\n"
            "Note: The original 1998 GameStorm CD shipped v0.40, which is not supported.\n\n"
            "Selected folder:\n%s",
            (unsigned)exe_len, game_dir
        );
        return 1;
    }

    /* Verify required asset folders in game_dir */
    static const char *k_req_dirs[] = { "FONTS", "GRID00", "IMAGES", "SCREENS", "SOUNDS", "VOXELS" };
    char missing_list[1024] = {0};
    for (size_t i = 0; i < sizeof(k_req_dirs) / sizeof(k_req_dirs[0]); ++i) {
        char dpath[MAX_PATH];
        join_path(dpath, sizeof(dpath), game_dir, k_req_dirs[i]);
        if (!dir_exists(dpath)) {
            strncat(missing_list, "\n  - ", sizeof(missing_list) - strlen(missing_list) - 1);
            strncat(missing_list, k_req_dirs[i], sizeof(missing_list) - strlen(missing_list) - 1);
            strncat(missing_list, "\\", sizeof(missing_list) - strlen(missing_list) - 1);
        }
    }

    /* Verify required GameStorm companion DLLs (check game_dir, parent dir, or already in install_dir) */
    static const char *k_req_dlls[] = { "commeg32.dll", "initar.dll", "mss32.dll" };
    char dll_src_paths[3][MAX_PATH];
    char parent_dir[MAX_PATH];
    get_parent_dir(game_dir, parent_dir, sizeof(parent_dir));

    for (size_t i = 0; i < 3; ++i) {
        char p1[MAX_PATH], p2[MAX_PATH], p3[MAX_PATH];
        join_path(p1, sizeof(p1), game_dir, k_req_dlls[i]);
        join_path(p2, sizeof(p2), parent_dir, k_req_dlls[i]);
        join_path(p3, sizeof(p3), install_dir, k_req_dlls[i]);
        if (file_exists(p1)) {
            snprintf(dll_src_paths[i], MAX_PATH, "%s", p1);
        } else if (file_exists(p2)) {
            snprintf(dll_src_paths[i], MAX_PATH, "%s", p2);
        } else if (file_exists(p3)) {
            snprintf(dll_src_paths[i], MAX_PATH, "%s", p3);
        } else {
            dll_src_paths[i][0] = '\0';
            strncat(missing_list, "\n  - ", sizeof(missing_list) - strlen(missing_list) - 1);
            strncat(missing_list, k_req_dlls[i], sizeof(missing_list) - strlen(missing_list) - 1);
        }
    }

    if (missing_list[0] != '\0') {
        free(exe_buf);
        show_error(
            "Missing Required Game Files",
            "Your Godzilla Online v0.71 folder is missing required files:%s\n\n"
            "Make sure your v0.71 folder contains all game asset directories and the "
            "3 GameStorm runtime DLLs (commeg32.dll, initar.dll, mss32.dll).",
            missing_list
        );
        return 2;
    }

    /* Verify offline_bots.dll is present in install_dir */
    char bots_dll_path[MAX_PATH];
    join_path(bots_dll_path, sizeof(bots_dll_path), install_dir, "offline_bots.dll");
    if (!file_exists(bots_dll_path)) {
        free(exe_buf);
        show_error(
            "Missing offline_bots.dll",
            "Could not find offline_bots.dll next to godzilla_launcher.exe.\n"
            "Please re-extract the release archive cleanly."
        );
        return 3;
    }

    /* Patch stock v0.71 buffer in memory */
    if (!apply_v071_patches(exe_buf, exe_len)) {
        free(exe_buf);
        return 3;
    }

    char patched_hash[65];
    sha256_bytes_hex(exe_buf, exe_len, patched_hash);

    /* Write godzilla_offline.exe to install_dir only if missing or outdated */
    char patched_exe_path[MAX_PATH];
    join_path(patched_exe_path, sizeof(patched_exe_path), install_dir, "godzilla_offline.exe");

    int need_write = 1;
    if (file_exists(patched_exe_path)) {
        uint8_t *existing = NULL;
        size_t existing_len = 0;
        if (read_entire_file(patched_exe_path, &existing, &existing_len)) {
            if (existing_len == exe_len) {
                char existing_hash[65];
                sha256_bytes_hex(existing, existing_len, existing_hash);
                if (strcmp(existing_hash, patched_hash) == 0) {
                    need_write = 0;
                }
            }
            free(existing);
        }
    }

    if (need_write) {
        if (!write_entire_file(patched_exe_path, exe_buf, exe_len)) {
            free(exe_buf);
            show_error("Write Error", "Failed to write patched executable:\n%s", patched_exe_path);
            return 3;
        }
    }
    free(exe_buf);

    /* Stage asset junctions & read-only data files when game_dir != install_dir */
    if (!same_dir(game_dir, install_dir)) {
        static const char *k_all_dirs[] = {
            "FONTS", "GRID00", "GRID01", "GRID02", "GRID03", "GRID04", "GRID05",
            "IMAGES", "LIGHT", "SCREENS", "SOUNDS", "VOXELS"
        };
        for (size_t i = 0; i < sizeof(k_all_dirs) / sizeof(k_all_dirs[0]); ++i) {
            char src_d[MAX_PATH], dst_d[MAX_PATH];
            join_path(src_d, sizeof(src_d), game_dir, k_all_dirs[i]);
            join_path(dst_d, sizeof(dst_d), install_dir, k_all_dirs[i]);
            if (dir_exists(src_d)) {
                if (!create_junction(dst_d, src_d)) {
                    show_error("Staging Error", "Failed to link asset directory:\n%s -> %s", dst_d, src_d);
                    return 3;
                }
            }
        }

        static const char *k_data_files[] = {
            "ARENA.DAT", "COLOR.DAT", "GODZILLA", "KEYBOARD.DAT", "LAUNCH.TXT",
            "MAIN.DAT", "MENU.DAT", "PATTERN.DAT", "SPELL.BIN", "SYSTEM.DAT"
        };
        for (size_t i = 0; i < sizeof(k_data_files) / sizeof(k_data_files[0]); ++i) {
            char src_f[MAX_PATH], dst_f[MAX_PATH];
            join_path(src_f, sizeof(src_f), game_dir, k_data_files[i]);
            join_path(dst_f, sizeof(dst_f), install_dir, k_data_files[i]);
            if (file_exists(src_f) && !file_exists(dst_f)) {
                CopyFileA(src_f, dst_f, TRUE);
            }
        }

        /* Generate a clean-room starter CHAR.BIN ("Ollie", Soldier, no Test squad) only if absent */
        {
            char dst_char[MAX_PATH];
            join_path(dst_char, sizeof(dst_char), install_dir, "CHAR.BIN");
            if (!file_exists(dst_char)) {
                write_default_char_bin(dst_char);
            }
        }
    }

    /* Ensure companion GameStorm DLLs are in install_dir */
    for (size_t i = 0; i < 3; ++i) {
        char dst_dll[MAX_PATH];
        join_path(dst_dll, sizeof(dst_dll), install_dir, k_req_dlls[i]);
        if (!file_exists(dst_dll) && dll_src_paths[i][0] != '\0') {
            CopyFileA(dll_src_paths[i], dst_dll, TRUE);
        }
    }

    /* Ensure staged MAIN.DAT uses offline protocol=single (stock v0.71 has protocol=aries) */
    {
        char main_dat[MAX_PATH];
        join_path(main_dat, sizeof(main_dat), install_dir, "MAIN.DAT");
        if (file_exists(main_dat)) {
            char proto[64] = {0};
            GetPrivateProfileStringA("socket", "protocol", "", proto, sizeof(proto), main_dat);
            if (_stricmp(proto, "single") != 0) {
                WritePrivateProfileStringA("socket", "protocol", "single", main_dat);
            }
        }
    }

    /* Install offline MONSTER.DAT from MONSTER.DAT.default (replaces stock Darkstorm stub) */
    if (!same_dir(game_dir, install_dir)) {
        char src_mon[MAX_PATH], dst_mon[MAX_PATH];
        join_path(src_mon, sizeof(src_mon), install_dir, "MONSTER.DAT.default");
        join_path(dst_mon, sizeof(dst_mon), install_dir, "MONSTER.DAT");
        if (file_exists(src_mon)) {
            CopyFileA(src_mon, dst_mon, FALSE);
        }
    }

    /* Seed BOTS.DAT and ddraw.ini from .default templates only if absent */
    {
        static const char *k_defaults[][2] = {
            { "BOTS.DAT.default", "BOTS.DAT" },
            { "ddraw.ini.default", "ddraw.ini" }
        };
        for (size_t i = 0; i < 2; ++i) {
            char src_cfg[MAX_PATH], dst_cfg[MAX_PATH];
            join_path(src_cfg, sizeof(src_cfg), install_dir, k_defaults[i][0]);
            join_path(dst_cfg, sizeof(dst_cfg), install_dir, k_defaults[i][1]);
            if (file_exists(src_cfg) && !file_exists(dst_cfg)) {
                CopyFileA(src_cfg, dst_cfg, TRUE);
            }
        }
    }

    if (patch_only) {
        printf("[OK] Staged and patched %s (SHA-256: %s)\n", patched_exe_path, patched_hash);
        return 0;
    }

    /* Guard against launching raw 1998 DirectDraw without cnc-ddraw (ddraw.dll) */
    {
        char ddraw_path[MAX_PATH];
        join_path(ddraw_path, sizeof(ddraw_path), install_dir, "ddraw.dll");
        if (!file_exists(ddraw_path)) {
            show_error(
                "Missing ddraw.dll (cnc-ddraw)",
                "ddraw.dll was not found next to godzilla_launcher.exe.\n\n"
                "Running Godzilla Online (1998) on Windows 10/11 without cnc-ddraw can "
                "lock up fullscreen DirectDraw. Please extract and launch from the full "
                "release ZIP (or build\\release_stage\\) which includes ddraw.dll."
            );
            return 3;
        }
    }

    /* Standalone first-run confirmation so picking a folder does not ambush the user */
    if (picked_via_dialog && !g_quiet) {
        int ans = MessageBoxA(
            NULL,
            "Godzilla Online v0.71 was verified and set up successfully!\n\n"
            "Your original game folder was not modified.\n\n"
            "Launch the game now?\n"
            "(Click No to open Display & Window Settings, or Cancel to exit.)",
            "Godzilla Online v0.71 Offline Edition - Ready",
            MB_YESNOCANCEL | MB_ICONINFORMATION
        );
        if (ans == IDCANCEL) {
            return 0;
        }
        if (ans == IDNO) {
            int dlg_res = show_display_settings_dialog(install_dir);
            if (dlg_res != 2) { /* 2 = Save & Launch */
                return 0;
            }
        }
    }

    /* Launch godzilla_offline.exe in install_dir */
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    ZeroMemory(&pi, sizeof(pi));
    si.cb = sizeof(si);

    char cmdline[MAX_PATH + 4];
    snprintf(cmdline, sizeof(cmdline), "\"%s\"", patched_exe_path);

    if (!CreateProcessA(patched_exe_path, cmdline, NULL, NULL, FALSE, 0, NULL, install_dir, &si, &pi)) {
        show_error("Launch Error", "Failed to start godzilla_offline.exe (Win32 error %lu).", GetLastError());
        return 3;
    }

    DWORD exit_code = 0;
    if (!no_wait) {
        WaitForSingleObject(pi.hProcess, INFINITE);
        GetExitCodeProcess(pi.hProcess, &exit_code);
    }
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return (int)exit_code;
}
