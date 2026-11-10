#include "minilibc.h"

int main(int argc, char **argv) {
    int status = 0;

    for (int i = 1; i < argc; ++i) {
        const HANDLE file = CreateFileA(argv[i], GENERIC_READ, 0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);

        if (file == INVALID_HANDLE_VALUE) {
            status = 1;
            continue;
        }

        char buffer[1024];
        DWORD count = 0;

        while (ReadFile(file, buffer, sizeof(buffer), &count, 0) && count > 0) {
            DWORD written = 0;
            WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), buffer, count, &written, 0);
        }

        CloseHandle(file);
    }

    return status;
}
