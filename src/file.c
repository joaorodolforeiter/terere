#include "file.h"

#include <stdio.h>
#include <stdlib.h>

Buffer read_file(const char *path) {
    FILE *file = fopen(path, "rb");
    if (file == nullptr)
        return (Buffer) {0};

    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return (Buffer) {0};
    }

    const long length = ftell(file);
    if (length <= 0 || fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return (Buffer) {0};
    }

    uint8_t *data = malloc((size_t) length);
    if (data == nullptr || fread(data, 1, (size_t) length, file) != (size_t) length) {
        free(data);
        fclose(file);
        return (Buffer) {0};
    }

    fclose(file);
    return (Buffer) {.data = data, .size = (size_t) length};
}

void free_file(const Buffer buffer) {
    free(buffer.data);
}
