#include <Windows.h>

extern int main(int argc, char **argv);

static int parse_command_line(char **argv, const int max) {
    static char buffer[4096];

    const char *src = GetCommandLineA();
    if (src == NULL)
        return 0;

    size_t n = 0;
    while (src[n] != '\0' && n < sizeof(buffer) - 1) {
        buffer[n] = src[n];
        ++n;
    }
    buffer[n] = '\0';

    char *p = buffer;
    int argc = 0;

    for (;;) {
        while (*p == ' ' || *p == '\t') ++p;
        if (*p == '\0') break;

        char *out = p;
        if (argc < max) argv[argc] = out;

        int in_quotes = 0;

        if (argc == 0) {
            while (*p != '\0' && (in_quotes || (*p != ' ' && *p != '\t'))) {
                if (*p == '"') in_quotes = !in_quotes;
                else *out++ = *p;
                ++p;
            }
        } else {
            while (*p != '\0') {
                int backslashes = 0;
                while (*p == '\\') {
                    ++p;
                    ++backslashes;
                }

                if (*p == '"') {
                    for (int i = 0; i < backslashes / 2; ++i) *out++ = '\\';
                    if (backslashes % 2) *out++ = '"';
                    else in_quotes = !in_quotes;
                    ++p;
                } else {
                    for (int i = 0; i < backslashes; ++i) *out++ = '\\';
                    if (*p == '\0') break;
                    if (!in_quotes && (*p == ' ' || *p == '\t')) break;
                    *out++ = *p++;
                }
            }
        }

        if (*p != '\0') ++p;
        *out = '\0';
        ++argc;
    }

    if (argc < max)
        argv[argc] = NULL;

    return argc;
}

void mainCRTStartup(void) {
    char *argv[64];
    const int argc = parse_command_line(argv, 63);
    const int code = main(argc, argv);
    ExitProcess((UINT) code);
}
