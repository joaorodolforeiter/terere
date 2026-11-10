#include "minilibc.h"

int main(int argc, char **argv) {
    if (argc != 3)
        return 2;

    const HANDLE source = CreateFileA(argv[1], GENERIC_READ, 0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    const HANDLE destination = CreateFileA(argv[2], GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);

    if (source == INVALID_HANDLE_VALUE || destination == INVALID_HANDLE_VALUE)
        return 1;

    char buffer[1024];
    DWORD count = 0;
    DWORD total = 0;

    while (ReadFile(source, buffer, sizeof(buffer), &count, 0) && count > 0) {
        WriteFile(destination, buffer, count, &count, 0);
        total += count;
    }

    CloseHandle(source);
    CloseHandle(destination);

    print("copied ");
    print_u64(total);
    print(" bytes\n");

    return 0;
}
