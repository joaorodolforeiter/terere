#include <Windows.h>

int main(int argc, char **argv) {
    (void) argc;
    (void) argv;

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

    return 123;
}