#include <stdio.h>

int main(int argc, char **argv) {
    int status = 0;

    for (int i = 1; i < argc; ++i) {
        FILE *file = fopen(argv[i], "rb");

        if (file == NULL) {
            status = 1;
            continue;
        }

        char buffer[1024];
        size_t count = 0;

        while ((count = fread(buffer, 1, sizeof(buffer), file)) > 0)
            fwrite(buffer, 1, count, stdout);

        fclose(file);
    }

    return status;
}

