#include "windows.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

typedef void *Handle;

__attribute__((ms_abi))
static Handle get_std_handle(
    const uint32_t id
) {
    return (Handle) (intptr_t) (id == (uint32_t) -11 ? STDOUT_FILENO : -1);
}

__attribute__((ms_abi))
static int32_t write_file(
    // ReSharper disable once CppParameterMayBeConst
    Handle handle,
    const void *data,
    const uint32_t size,
    uint32_t *written,
    const void *unused
) {
    (void) unused;
    ssize_t result = write((int) (intptr_t) handle, data, size);
    if (written != nullptr)
        *written = result < 0 ? 0 : (uint32_t) result;
    return result >= 0;
}

__attribute__((ms_abi))
static void exit_process(
    const uint32_t code
) {
    _exit((int) code);
}

Function find_windows_function(const char *dll, const char *name) {
    printf("Looking for function: %s %s\n", dll, name);
    if (strcasecmp(dll, "kernel32.dll") != 0) {
        fprintf(stderr, "Function not found: %s %s\n", dll, name);
        return nullptr;
    }

    if (strcmp(name, "GetStdHandle") == 0)
        return (Function) get_std_handle;
    if (strcmp(name, "WriteFile") == 0)
        return (Function) write_file;
    if (strcmp(name, "ExitProcess") == 0)
        return (Function) exit_process;

    fprintf(stderr, "Function not found: %s %s\n", dll, name);

    return nullptr;
}
