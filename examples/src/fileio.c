#include "minilibc.h"

static const char text[] = "line one\nline two\nline three\n";

int main(int argc, char **argv) {
    (void) argc;
    (void) argv;

    const char *name = "terere_fileio.tmp";
    const DWORD length = sizeof(text) - 1;
    char buffer[128];
    DWORD count = 0;

    HANDLE file = CreateFileA(name, GENERIC_READ | GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    check(file != INVALID_HANDLE_VALUE, "CreateFileA CREATE_ALWAYS");

    check(WriteFile(file, text, length, &count, 0) && count == length, "WriteFile");
    check(GetFileSize(file, 0) == length, "GetFileSize");

    check(SetFilePointer(file, 0, 0, FILE_BEGIN) == 0, "SetFilePointer FILE_BEGIN");

    memset(buffer, 0, sizeof(buffer));
    check(ReadFile(file, buffer, sizeof(buffer), &count, 0) && count == length, "ReadFile");
    check(memcmp(buffer, text, length) == 0, "ReadFile content matches");

    check(ReadFile(file, buffer, sizeof(buffer), &count, 0) && count == 0, "ReadFile at end of file");

    check(SetFilePointer(file, 5, 0, FILE_BEGIN) == 5, "SetFilePointer offset");
    ReadFile(file, buffer, 3, &count, 0);
    check(count == 3 && memcmp(buffer, "one", 3) == 0, "ReadFile after seek");

    check(SetFilePointer(file, -4, 0, FILE_END) == length - 4, "SetFilePointer FILE_END");

    check(CloseHandle(file), "CloseHandle");

    file = CreateFileA(name, GENERIC_READ, 0, 0, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, 0);
    check(file == INVALID_HANDLE_VALUE, "CREATE_NEW on existing file fails");

    file = CreateFileA(name, GENERIC_READ, 0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    check(file != INVALID_HANDLE_VALUE, "OPEN_EXISTING");
    CloseHandle(file);

    check(DeleteFileA(name), "DeleteFileA");

    file = CreateFileA(name, GENERIC_READ, 0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    check(file == INVALID_HANDLE_VALUE, "OPEN_EXISTING on missing file fails");

    return g_failures;
}
