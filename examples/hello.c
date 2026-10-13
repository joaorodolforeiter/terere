#include <Windows.h>

void entry(void) {
    char message[] = "!\n";

    DWORD written;

    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);

    WriteFile(
        out,
        message,
        sizeof(message) - 1,
        &written,
        0
    );

    ExitProcess(123);
}