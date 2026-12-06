#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include "offline_bots.h"

/* ============================================================================
 * SEH Unhandled Exception Diagnostics (crash_dump.log + optional minidump)
 * Strictly zero new static DLL imports (dbghelp.dll resolved dynamically).
 * ============================================================================ */
static volatile LONG s_in_crash = 0;

static int is_readable_addr(uintptr_t addr, size_t len) {
    MEMORY_BASIC_INFORMATION mbi;
    if (VirtualQuery((LPCVOID)addr, &mbi, sizeof(mbi)) != sizeof(mbi)) {
        return 0;
    }
    if (mbi.State != MEM_COMMIT) return 0;
    if (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) return 0;
    DWORD p = mbi.Protect & 0xFF;
    if (p != PAGE_READONLY && p != PAGE_READWRITE &&
        p != PAGE_EXECUTE_READ && p != PAGE_EXECUTE_READWRITE &&
        p != PAGE_WRITECOPY && p != PAGE_EXECUTE_WRITECOPY) {
        return 0;
    }
    uintptr_t region_end = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
    return (addr + len) <= region_end;
}

typedef BOOL (WINAPI *fn_minidump_write_t)(
    HANDLE hProcess, DWORD ProcessId, HANDLE hFile,
    int DumpType, void *ExceptionParam, void *UserStreamParam, void *CallbackParam);

typedef struct {
    DWORD ThreadId;
    PEXCEPTION_POINTERS ExceptionPointers;
    BOOL ClientPointers;
} MINIDUMP_EX_INFO_LOCAL;

static void try_write_minidump(EXCEPTION_POINTERS *ep) {
    HMODULE hDbg = LoadLibraryA("dbghelp.dll");
    if (!hDbg) return;
    fn_minidump_write_t pWrite =
        (fn_minidump_write_t)(void *)GetProcAddress(hDbg, "MiniDumpWriteDump");
    if (pWrite) {
        HANDLE hFile = CreateFileA("crash_dump.dmp", GENERIC_WRITE, 0, NULL,
                                   CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hFile != INVALID_HANDLE_VALUE) {
            MINIDUMP_EX_INFO_LOCAL mei;
            mei.ThreadId = GetCurrentThreadId();
            mei.ExceptionPointers = ep;
            mei.ClientPointers = FALSE;
            pWrite(GetCurrentProcess(), GetCurrentProcessId(), hFile,
                   0 /* MiniDumpNormal */, &mei, NULL, NULL);
            CloseHandle(hFile);
        }
    }
    FreeLibrary(hDbg);
}

static LONG WINAPI bots_seh_filter(EXCEPTION_POINTERS *ep) {
    if (InterlockedExchange(&s_in_crash, 1) != 0) {
        return EXCEPTION_CONTINUE_SEARCH;
    }

    FILE *f = fopen("crash_dump.log", "w");
    if (f && ep && ep->ExceptionRecord && ep->ContextRecord) {
        EXCEPTION_RECORD *er = ep->ExceptionRecord;
        CONTEXT *ctx = ep->ContextRecord;

        char mod_name[MAX_PATH] = "<unknown>";
        uintptr_t mod_base = 0;
        HMODULE hMod = NULL;
        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                               GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               (LPCSTR)er->ExceptionAddress, &hMod) && hMod) {
            mod_base = (uintptr_t)hMod;
            GetModuleFileNameA(hMod, mod_name, sizeof(mod_name));
        }

        fprintf(f, "=== GODZILLA.EXE v0.71 OFFLINE CRASH DUMP ===\n");
        fprintf(f, "ExceptionCode : 0x%08lX\n", (unsigned long)er->ExceptionCode);
        fprintf(f, "ExceptionAddr : 0x%08lX (%s + 0x%08lX)\n",
                (unsigned long)(uintptr_t)er->ExceptionAddress,
                mod_name,
                (unsigned long)((uintptr_t)er->ExceptionAddress - mod_base));
        if (er->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && er->NumberParameters >= 2) {
            fprintf(f, "AccessType    : %s @ 0x%08lX\n",
                    er->ExceptionInformation[0] ? "WRITE" : "READ",
                    (unsigned long)er->ExceptionInformation[1]);
        }
        fprintf(f, "EAX=0x%08lX EBX=0x%08lX ECX=0x%08lX EDX=0x%08lX\n",
                (unsigned long)ctx->Eax, (unsigned long)ctx->Ebx,
                (unsigned long)ctx->Ecx, (unsigned long)ctx->Edx);
        fprintf(f, "ESI=0x%08lX EDI=0x%08lX EBP=0x%08lX ESP=0x%08lX\n",
                (unsigned long)ctx->Esi, (unsigned long)ctx->Edi,
                (unsigned long)ctx->Ebp, (unsigned long)ctx->Esp);
        fprintf(f, "EIP=0x%08lX EFLAGS=0x%08lX\n",
                (unsigned long)ctx->Eip, (unsigned long)ctx->EFlags);
        fprintf(f, "Mode=%d InMatch=%d NumBots=%d TotalActors=%d\n",
                (int)g_cfg.mode, g_in_match, g_num_bots,
                is_readable_addr(VA_TOTAL_ACTORS, 4) ? *(int32_t *)VA_TOTAL_ACTORS : -1);

        fprintf(f, "\nStack (16 dwords from ESP=0x%08lX):\n", (unsigned long)ctx->Esp);
        for (int i = 0; i < 16; i++) {
            uintptr_t sp = (uintptr_t)ctx->Esp + (uintptr_t)(i * 4);
            if (is_readable_addr(sp, 4)) {
                fprintf(f, "  [ESP+%02X] 0x%08lX\n", i * 4, (unsigned long)(*(uint32_t *)sp));
            } else {
                fprintf(f, "  [ESP+%02X] <unreadable>\n", i * 4);
                break;
            }
        }
        fflush(f);
        fclose(f);
    }

    try_write_minidump(ep);
    return EXCEPTION_CONTINUE_SEARCH;
}

void crash_init(void) {
    SetUnhandledExceptionFilter(bots_seh_filter);
}
