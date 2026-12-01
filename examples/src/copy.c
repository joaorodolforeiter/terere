#include <stdio.h>

int main(int argc, char **argv) {
    if (argc != 3)
        return 2;

    FILE *source = fopen(argv[1], "rb");
    FILE *destination = fopen(argv[2], "wb");

    if (source == NULL || destination == NULL)
        return 1;

    char buffer[1024];
    size_t count = 0;
    size_t total = 0;

    while ((count = fread(buffer, 1, sizeof(buffer), source)) > 0)
        total += fwrite(buffer, 1, count, destination);

    fclose(source);
    fclose(destination);

    printf("copied %zu bytes\n", total);

    return 0;
}

