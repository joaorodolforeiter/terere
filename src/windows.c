#define _GNU_SOURCE
#include "windows.h"

#include <asm/prctl.h>
#include <errno.h>
#include <fcntl.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <wchar.h>

// ABI x64 do Windows.
#define WINAPI __attribute__((ms_abi))

typedef void *Handle;

// FILE da msvcrt tem 48 bytes (usada em __iob_func).
typedef struct {
    uint8_t data[48];
} MsvcrtFile;

static int saved_argc = 0;
static char **saved_argv = nullptr;
static char *empty_env[] = {nullptr};
static char **initenv_ptr = empty_env;
static int fmode_val = 0;
static int commode_val = 0;
static uint32_t last_error = 0;
static uintptr_t teb[32];
static uint8_t peb[256];
static MsvcrtFile iob[20];

static char *command_line = "";

static FILE *to_linux_file(void *stream) {
    if (stream == &iob[0]) return stdin;
    if (stream == &iob[1]) return stdout;
    if (stream == &iob[2]) return stderr;
    return (FILE *) stream;
}

static void append_argument(FILE *stream, const char *arg) {
    const bool quote = arg[0] == '\0' || strpbrk(arg, " \t\"") != nullptr;
    if (quote) fputc('"', stream);
    for (; *arg != '\0'; ++arg) {
        if (*arg == '"') fputc('\\', stream);
        fputc(*arg, stream);
    }
    if (quote) fputc('"', stream);
}

void windows_set_command_line(const int argc, char **argv) {
    saved_argc = argc;
    saved_argv = argv;

    // TEB mínimo (StackBase, StackLimit, Self e PEB) lido pelo CRT via GS.
    teb[1] = ~0ULL;
    teb[2] = 0;
    teb[6] = (uintptr_t) teb;
    teb[12] = (uintptr_t) peb;
    // Aponta GS para o TEB; glibc não tem wrapper para arch_prctl.
    syscall(SYS_arch_prctl, ARCH_SET_GS, teb);

    size_t size = 0;
    FILE *stream = open_memstream(&command_line, &size);
    if (stream == nullptr)
        return;

    for (int i = 0; i < argc; ++i) {
        if (i > 0) fputc(' ', stream);
        append_argument(stream, argv[i]);
    }

    fclose(stream);
}

// --- KERNEL32.dll functions ---

WINAPI static const char *get_command_line_a(void) { return command_line; }
// -11 = STD_OUTPUT_HANDLE.
WINAPI static Handle get_std_handle(const uint32_t id) {
    return (Handle) (intptr_t) (id == (uint32_t) -11 ? STDOUT_FILENO : -1);
}
WINAPI static void exit_process(const uint32_t code) { exit((int) code); }
WINAPI static uint32_t get_last_error(void) { return last_error; }
WINAPI static void initialize_critical_section(void *cs) { (void) cs; }
WINAPI static void enter_critical_section(void *cs) { (void) cs; }
WINAPI static void leave_critical_section(void *cs) { (void) cs; }
WINAPI static void delete_critical_section(void *cs) { (void) cs; }
WINAPI static void *set_unhandled_exception_filter(void *f) { (void) f; return nullptr; }
WINAPI static void win_sleep(const uint32_t ms) { usleep(ms * 1000); }
WINAPI static void *tls_get_value(const uint32_t idx) { (void) idx; last_error = 0; return nullptr; }
// NULL = próprio executável (image_base padrão x64).
WINAPI static Handle get_module_handle_a(const char *name) {
    return name == nullptr ? (Handle) (uintptr_t) 0x140000000ULL : nullptr;
}
WINAPI static Function get_proc_address(const Handle mod, const char *name) {
    (void) mod; (void) name; return nullptr;
}
WINAPI static int32_t get_cp_info(const uint32_t cp, void *info) {
    (void) cp;
    if (info != nullptr) memset(info, 0, 20);
    return 1;
}
WINAPI static int32_t multi_byte_to_wide_char(
    const uint32_t cp, const uint32_t flags,
    const char *src, const int32_t src_len,
    uint16_t *dst, const int32_t dst_len
) {
    (void) cp; (void) flags;
    if (src == nullptr || src_len == 0) return 0;
    const size_t n = src_len < 0 ? strlen(src) + 1 : (size_t) src_len;
    if (dst != nullptr && dst_len > 0) {
        if ((size_t) dst_len < n) return 0;
        for (size_t i = 0; i < n; ++i) dst[i] = (uint8_t) src[i];
    }
    return (int32_t) n;
}
WINAPI static int32_t wide_char_to_multi_byte(
    const uint32_t cp, const uint32_t flags,
    const uint16_t *src, const int32_t src_len,
    char *dst, const int32_t dst_len,
    const char *def, int32_t *used_def
) {
    (void) cp; (void) flags; (void) def;
    if (used_def != nullptr) *used_def = 0;
    if (src == nullptr || src_len == 0) return 0;
    size_t n = 0;
    if (src_len < 0) {
        while (src[n] != 0) ++n;
        ++n;
    } else {
        n = (size_t) src_len;
    }
    if (dst != nullptr && dst_len > 0) {
        if ((size_t) dst_len < n) return 0;
        for (size_t i = 0; i < n; ++i) dst[i] = (char) (src[i] & 0xFF);
    }
    return (int32_t) n;
}
// Página RWX fictícia para satisfazer checagens do CRT.
WINAPI static size_t virtual_query(const void *addr, void *info, const size_t len) {
    if (info != nullptr && len >= 48) {
        memset(info, 0, 48);
        uintptr_t *fields = (uintptr_t *) info;
        fields[0] = (uintptr_t) addr & ~0xFFFULL;
        fields[1] = 0x140000000ULL;
        fields[2] = 0x04;
        fields[3] = 0x1000;
        fields[4] = (0x1000ULL << 32) | 0x40ULL;
    }
    return 48;
}
WINAPI static int32_t virtual_protect(
    void *addr, const size_t size, const uint32_t new_prot, uint32_t *old_prot
) {
    (void) addr; (void) size; (void) new_prot;
    if (old_prot != nullptr) *old_prot = 0x40;
    return 1;
}

// --- msvcrt.dll functions ---

WINAPI static int msvcrt_getmainargs(
    int *argc, char ***argv, char ***env, const int wildcard, const void *startinfo
) {
    (void) wildcard; (void) startinfo;
    *argc = saved_argc;
    *argv = saved_argv;
    *env = empty_env;
    return 0;
}
WINAPI static void *msvcrt_iob_func(void) { return iob; }
WINAPI static void msvcrt_set_app_type(const int type) { (void) type; }
WINAPI static void *msvcrt_setusermatherr(void *handler) { return handler; }
WINAPI static void msvcrt_initterm(Function *start, Function *end) {
    for (Function *fn = start; fn < end; ++fn) {
        if (*fn != nullptr) (*fn)();
    }
}
WINAPI static void msvcrt_amsg_exit(const int code) { exit(code); }
WINAPI static void msvcrt_cexit(void) { fflush(nullptr); }
WINAPI static void msvcrt_exit(const int code) { exit(code); }
WINAPI static void msvcrt_abort(void) { abort(); }
WINAPI static int msvcrt_atexit(void (*fn)(void)) { (void) fn; return 0; }
WINAPI static int *msvcrt_errno(void) { return &errno; }
// 65001 = UTF-8.
WINAPI static uint32_t msvcrt_lc_codepage_func(void) { return 65001; }
WINAPI static int msvcrt_mb_cur_max_func(void) { return 1; }
WINAPI static struct lconv *msvcrt_localeconv(void) { return localeconv(); }
WINAPI static void msvcrt_lock(const int locknum) { (void) locknum; }
WINAPI static void msvcrt_unlock(const int locknum) { (void) locknum; }
WINAPI static void *msvcrt_c_specific_handler(void) { return nullptr; }
WINAPI static void *msvcrt_signal(const int sig, void *handler) {
    (void) sig; return handler;
}

// Wrappers para converter ABI Windows -> Linux.
WINAPI static void *msvcrt_malloc(const size_t size) { return malloc(size); }
WINAPI static void *msvcrt_calloc(const size_t n, const size_t size) { return calloc(n, size); }
WINAPI static void *msvcrt_realloc(void *ptr, const size_t size) { return realloc(ptr, size); }
WINAPI static void msvcrt_free(void *ptr) { free(ptr); }
WINAPI static void *msvcrt_memcpy(void *dst, const void *src, const size_t n) { return memcpy(dst, src, n); }
WINAPI static void *msvcrt_memset(void *dst, const int c, const size_t n) { return memset(dst, c, n); }
WINAPI static int msvcrt_memcmp(const void *a, const void *b, const size_t n) { return memcmp(a, b, n); }
WINAPI static size_t msvcrt_strlen(const char *s) { return strlen(s); }
WINAPI static int msvcrt_strcmp(const char *a, const char *b) { return strcmp(a, b); }
WINAPI static int msvcrt_strncmp(const char *a, const char *b, const size_t n) { return strncmp(a, b, n); }
WINAPI static char *msvcrt_strerror(const int err) { return strerror(err); }
// Windows usa wchar_t de 16 bits; Linux usa 32.
WINAPI static size_t msvcrt_wcslen(const uint16_t *s) {
    size_t n = 0;
    while (s[n] != 0) ++n;
    return n;
}

WINAPI static FILE *msvcrt_fopen(const char *path, const char *mode) { return fopen(path, mode); }
WINAPI static int msvcrt_fclose(void *stream) { return fclose(to_linux_file(stream)); }
WINAPI static int msvcrt_fflush(void *stream) {
    return fflush(stream == nullptr ? nullptr : to_linux_file(stream));
}
WINAPI static size_t msvcrt_fread(void *ptr, const size_t size, const size_t n, void *stream) {
    return fread(ptr, size, n, to_linux_file(stream));
}
WINAPI static size_t msvcrt_fwrite(const void *ptr, const size_t size, const size_t n, void *stream) {
    return fwrite(ptr, size, n, to_linux_file(stream));
}
WINAPI static int msvcrt_fputc(const int c, void *stream) { return fputc(c, to_linux_file(stream)); }
WINAPI static int msvcrt_fputs(const char *s, void *stream) { return fputs(s, to_linux_file(stream)); }
WINAPI static char *msvcrt_fgets(char *s, const int n, void *stream) { return fgets(s, n, to_linux_file(stream)); }
WINAPI static int msvcrt_fseek(void *stream, const long offset, const int whence) {
    return fseek(to_linux_file(stream), offset, whence);
}
WINAPI static long msvcrt_ftell(void *stream) { return ftell(to_linux_file(stream)); }
WINAPI static int msvcrt_setvbuf(void *stream, char *buf, const int mode, const size_t size) {
    return setvbuf(to_linux_file(stream), buf, mode, size);
}
WINAPI static int msvcrt_puts(const char *s) { return puts(s); }
WINAPI static int msvcrt_putchar(const int c) { return putchar(c); }
WINAPI static int msvcrt_remove(const char *path) { return remove(path); }

// Varargs da ABI do Windows exigem __builtin_ms_va_list.
WINAPI static int msvcrt_vfprintf(void *stream, const char *fmt, __builtin_ms_va_list args) {
    (void) stream; (void) fmt; (void) args;
    return 0;
}
WINAPI static int msvcrt_fprintf(void *stream, const char *fmt, ...) {
    (void) stream; (void) fmt;
    return 0;
}

WINAPI static int32_t is_dbcs_lead_byte_ex(
    const uint32_t codepage,
    const uint8_t character
) {
    (void) codepage;
    (void) character;
    return 0;
}

typedef void (__attribute__((ms_abi)) *OnExitFunction)(void);

#define MAX_ONEXIT 64

static OnExitFunction onexit_functions[MAX_ONEXIT];
static size_t onexit_count = 0;

WINAPI static OnExitFunction msvcrt_onexit(
    OnExitFunction function
) {
    if (function == nullptr || onexit_count >= MAX_ONEXIT)
        return nullptr;

    onexit_functions[onexit_count++] = function;
    return function;
}

typedef struct {
    const char *name;
    Function function;
} Export;

static const Export kernel32_exports[] = {
    {.name = "DeleteCriticalSection", .function = (Function) delete_critical_section},
    {.name = "EnterCriticalSection", .function = (Function) enter_critical_section},
    {.name = "ExitProcess", .function = (Function) exit_process},
    {.name = "GetCPInfo", .function = (Function) get_cp_info},
    {.name = "GetCommandLineA", .function = (Function) get_command_line_a},
    {.name = "GetLastError", .function = (Function) get_last_error},
    {.name = "GetModuleHandleA", .function = (Function) get_module_handle_a},
    {.name = "GetProcAddress", .function = (Function) get_proc_address},
    {.name = "GetStdHandle", .function = (Function) get_std_handle},
    {.name = "InitializeCriticalSection", .function = (Function) initialize_critical_section},
    {.name = "LeaveCriticalSection", .function = (Function) leave_critical_section},
    {.name = "MultiByteToWideChar", .function = (Function) multi_byte_to_wide_char},
    {.name = "SetUnhandledExceptionFilter", .function = (Function) set_unhandled_exception_filter},
    {.name = "Sleep", .function = (Function) win_sleep},
    {.name = "TlsGetValue", .function = (Function) tls_get_value},
    {.name = "VirtualProtect", .function = (Function) virtual_protect},
    {.name = "VirtualQuery", .function = (Function) virtual_query},
    {.name = "WideCharToMultiByte", .function = (Function) wide_char_to_multi_byte},
    {.name = "IsDBCSLeadByteEx", .function = (Function) is_dbcs_lead_byte_ex},
};

// Entradas com & são variáveis globais importadas via IAT.
static const Export msvcrt_exports[] = {
    {.name = "__C_specific_handler", .function = (Function) msvcrt_c_specific_handler},
    {.name = "___lc_codepage_func", .function = (Function) msvcrt_lc_codepage_func},
    {.name = "___mb_cur_max_func", .function = (Function) msvcrt_mb_cur_max_func},
    {.name = "__getmainargs", .function = (Function) msvcrt_getmainargs},
    {.name = "__initenv", .function = (Function) &initenv_ptr},
    {.name = "__iob_func", .function = (Function) msvcrt_iob_func},
    {.name = "__set_app_type", .function = (Function) msvcrt_set_app_type},
    {.name = "__setusermatherr", .function = (Function) msvcrt_setusermatherr},
    {.name = "_amsg_exit", .function = (Function) msvcrt_amsg_exit},
    {.name = "_cexit", .function = (Function) msvcrt_cexit},
    {.name = "_commode", .function = (Function) &commode_val},
    {.name = "_errno", .function = (Function) msvcrt_errno},
    {.name = "_fmode", .function = (Function) &fmode_val},
    {.name = "_initterm", .function = (Function) msvcrt_initterm},
    {.name = "_lock", .function = (Function) msvcrt_lock},
    {.name = "_unlock", .function = (Function) msvcrt_unlock},
    {.name = "abort", .function = (Function) msvcrt_abort},
    {.name = "atexit", .function = (Function) msvcrt_atexit},
    {.name = "calloc", .function = (Function) msvcrt_calloc},
    {.name = "exit", .function = (Function) msvcrt_exit},
    {.name = "fclose", .function = (Function) msvcrt_fclose},
    {.name = "fflush", .function = (Function) msvcrt_fflush},
    {.name = "fgets", .function = (Function) msvcrt_fgets},
    {.name = "fopen", .function = (Function) msvcrt_fopen},
    {.name = "fprintf", .function = (Function) msvcrt_fprintf},
    {.name = "fputc", .function = (Function) msvcrt_fputc},
    {.name = "fputs", .function = (Function) msvcrt_fputs},
    {.name = "fread", .function = (Function) msvcrt_fread},
    {.name = "free", .function = (Function) msvcrt_free},
    {.name = "fseek", .function = (Function) msvcrt_fseek},
    {.name = "ftell", .function = (Function) msvcrt_ftell},
    {.name = "fwrite", .function = (Function) msvcrt_fwrite},
    {.name = "localeconv", .function = (Function) msvcrt_localeconv},
    {.name = "malloc", .function = (Function) msvcrt_malloc},
    {.name = "memcmp", .function = (Function) msvcrt_memcmp},
    {.name = "memcpy", .function = (Function) msvcrt_memcpy},
    {.name = "memset", .function = (Function) msvcrt_memset},
    {.name = "putchar", .function = (Function) msvcrt_putchar},
    {.name = "puts", .function = (Function) msvcrt_puts},
    {.name = "realloc", .function = (Function) msvcrt_realloc},
    {.name = "remove", .function = (Function) msvcrt_remove},
    {.name = "setvbuf", .function = (Function) msvcrt_setvbuf},
    {.name = "signal", .function = (Function) msvcrt_signal},
    {.name = "strcmp", .function = (Function) msvcrt_strcmp},
    {.name = "strerror", .function = (Function) msvcrt_strerror},
    {.name = "strlen", .function = (Function) msvcrt_strlen},
    {.name = "strncmp", .function = (Function) msvcrt_strncmp},
    {.name = "vfprintf", .function = (Function) msvcrt_vfprintf},
    {.name = "wcslen", .function = (Function) msvcrt_wcslen},
    {.name = "_onexit", .function = (Function) msvcrt_onexit},
};

Function find_windows_function(const char *dll, const char *name) {
    const Export *table = nullptr;
    size_t count = 0;

    // Nomes de DLL no Windows são case-insensitive.
    if (strcasecmp(dll, "kernel32.dll") == 0) {
        table = kernel32_exports;
        count = sizeof(kernel32_exports) / sizeof(kernel32_exports[0]);
    } else if (strcasecmp(dll, "msvcrt.dll") == 0) {
        table = msvcrt_exports;
        count = sizeof(msvcrt_exports) / sizeof(msvcrt_exports[0]);
    } else {
        fprintf(stderr, "DLL not found: %s (symbol %s)\n", dll, name);
        return nullptr;
    }

    for (size_t i = 0; i < count; ++i) {
        if (strcmp(name, table[i].name) == 0)
            return table[i].function;
    }

    fprintf(stderr, "Function not found: %s %s\n", dll, name);
    return nullptr;
}

