#ifndef TERERE_FILE_H
#define TERERE_FILE_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t *data;
    size_t size;
} Buffer;

[[nodiscard]] Buffer read_file(const char *path);
void free_file(Buffer buffer);

#endif
