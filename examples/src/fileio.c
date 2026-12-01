#include <stdio.h>
#include <string.h>

static const char text[] = "line one\nline two\nline three\n";
static int g_failures = 0;

static void check(const int condition, const char *name) {
    printf("%s  %s\n", condition ? "PASS" : "FAIL", name);
    if (!condition) ++g_failures;
}

int main(void) {
    const char *name = "terere_fileio.tmp";
    const size_t length = sizeof(text) - 1;
    char buffer[128];

    FILE *file = fopen(name, "wb+");
    check(file != NULL, "fopen wb+");

    check(fwrite(text, 1, length, file) == length, "fwrite");
    check(fseek(file, 0, SEEK_END) == 0 && ftell(file) == (long) length, "fseek SEEK_END & ftell");

    check(fseek(file, 0, SEEK_SET) == 0, "fseek SEEK_SET");

    memset(buffer, 0, sizeof(buffer));
    check(fread(buffer, 1, sizeof(buffer), file) == length, "fread");
    check(memcmp(buffer, text, length) == 0, "fread content matches");

    check(fread(buffer, 1, sizeof(buffer), file) == 0, "fread at end of file");

    check(fseek(file, 5, SEEK_SET) == 0 && ftell(file) == 5, "fseek offset");
    check(fread(buffer, 1, 3, file) == 3 && memcmp(buffer, "one", 3) == 0, "fread after seek");

    check(fseek(file, -4, SEEK_END) == 0 && ftell(file) == (long) length - 4, "fseek SEEK_END negative");

    check(fclose(file) == 0, "fclose");

    file = fopen(name, "rb");
    check(file != NULL, "fopen rb existing");
    if (file != NULL)
        fclose(file);

    check(remove(name) == 0, "remove");

    file = fopen(name, "rb");
    check(file == NULL, "fopen rb on missing file fails");

    return g_failures;
}

