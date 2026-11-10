#include <stdio.h>
#include <stdlib.h>

#include "pe_loader.h"

int main(const int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s dll function\n", argv[0]);
        exit(1);
    }

    return run_pe(argc - 1, argv + 1);
}
