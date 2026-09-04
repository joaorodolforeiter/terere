typedef void *HANDLE;
typedef unsigned long DWORD;
typedef int BOOL;

#define STD_OUTPUT_HANDLE ((DWORD)-11)

__declspec(dllimport)
HANDLE __stdcall GetStdHandle(DWORD nStdHandle);

__declspec(dllimport)
BOOL __stdcall WriteFile(
    HANDLE hFile,
    const void *buffer,
    DWORD bytesToWrite,
    DWORD *bytesWritten,
    void *overlapped
);

__declspec(dllimport)
void __stdcall ExitProcess(unsigned int exitCode);

void entry(void)
{
    const char message[] = "Hello from PE on Linux!\n";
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