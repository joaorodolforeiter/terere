#define _POSIX_C_SOURCE 200809L
#include "windows.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#define WINAPI __attribute__((ms_abi))

typedef void *Handle;

#define GENERIC_READ 0x80000000u

enum {
    GENERIC_WRITE = 0x40000000,
    CREATE_NEW = 1,
    CREATE_ALWAYS = 2,
    OPEN_EXISTING = 3,
    OPEN_ALWAYS = 4,
    TRUNCATE_EXISTING = 5,
};

static char *command_line = "";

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

WINAPI static const char *get_command_line() {
    return command_line;
}

WINAPI static Handle get_std_handle(const uint32_t id) {
    return (Handle) (intptr_t) (id == (uint32_t) -11 ? STDOUT_FILENO : -1);
}

WINAPI static void exit_process(const uint32_t code) {
    exit((int) code);
}

WINAPI static Handle create_file(
    const char *name,
    const uint32_t access,
    const uint32_t share,
    const void *security,
    const uint32_t disposition,
    const uint32_t attributes,
    const void *template_file
) {
    (void) share;
    (void) security;
    (void) attributes;
    (void) template_file;

    int flags = O_RDONLY;
    if ((access & GENERIC_READ) && (access & GENERIC_WRITE))
        flags = O_RDWR;
    else if (access & GENERIC_WRITE)
        flags = O_WRONLY;

    switch (disposition) {
        case CREATE_NEW: flags |= O_CREAT | O_EXCL; break;
        case CREATE_ALWAYS: flags |= O_CREAT | O_TRUNC; break;
        case OPEN_ALWAYS: flags |= O_CREAT; break;
        case TRUNCATE_EXISTING: flags |= O_TRUNC; break;
        case OPEN_EXISTING: break;
        default: return (Handle) (intptr_t) -1;
    }

    return (Handle) (intptr_t) open(name, flags, 0666);
}

WINAPI static int32_t close_handle(Handle handle) {
    return close((int) (intptr_t) handle) == 0;
}

WINAPI static int32_t read_file(
    Handle handle,
    void *data,
    const uint32_t size,
    uint32_t *read_count,
    const void *unused
) {
    (void) unused;
    const ssize_t result = read((int) (intptr_t) handle, data, size);
    if (read_count != nullptr)
        *read_count = result < 0 ? 0 : (uint32_t) result;
    return result >= 0;
}

WINAPI static int32_t write_file(
    Handle handle,
    const void *data,
    const uint32_t size,
    uint32_t *written,
    const void *unused
) {
    (void) unused;
    const ssize_t result = write((int) (intptr_t) handle, data, size);
    if (written != nullptr)
        *written = result < 0 ? 0 : (uint32_t) result;
    return result >= 0;
}

WINAPI static uint32_t get_file_size(Handle handle, uint32_t *high) {
    struct stat info;
    if (fstat((int) (intptr_t) handle, &info) != 0)
        return 0xFFFFFFFF;

    if (high != nullptr)
        *high = 0;
    return (uint32_t) info.st_size;
}

WINAPI static uint32_t set_file_pointer(
    Handle handle,
    const int32_t distance,
    const int32_t *high,
    const uint32_t method
) {
    (void) high;
    const off_t position = lseek((int) (intptr_t) handle, distance, (int) method);
    return position < 0 ? 0xFFFFFFFF : (uint32_t) position;
}

WINAPI static int32_t delete_file(const char *name) {
    return unlink(name) == 0;
}

typedef struct {
    const char *name;
    Function function;
} Export;

static const Export exports[] = {
    {.name = "GetStdHandle", .function = (Function) get_std_handle},
    {.name = "ExitProcess", .function = (Function) exit_process},
    {.name = "GetCommandLineA", .function = (Function) get_command_line},
    {.name = "CreateFileA", .function = (Function) create_file},
    {.name = "CloseHandle", .function = (Function) close_handle},
    {.name = "ReadFile", .function = (Function) read_file},
    {.name = "WriteFile", .function = (Function) write_file},
    {.name = "GetFileSize", .function = (Function) get_file_size},
    {.name = "SetFilePointer", .function = (Function) set_file_pointer},
    {.name = "DeleteFileA", .function = (Function) delete_file},
};

Function find_windows_function(const char *dll, const char *name) {
    printf("Looking for function: %s %s\n", dll, name);
    if (strcasecmp(dll, "kernel32.dll") != 0) {
        fprintf(stderr, "Function not found: %s %s\n", dll, name);
        return nullptr;
    }

    for (size_t i = 0; i < sizeof(exports) / sizeof(exports[0]); ++i) {
        if (strcmp(name, exports[i].name) == 0)
            return exports[i].function;
    }

    fprintf(stderr, "Function not found: %s %s\n", dll, name);

    return nullptr;
}
