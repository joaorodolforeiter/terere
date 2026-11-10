#include "minilibc.h"

int main(int argc, char **argv) {
    print("argc = ");
    print_u64((unsigned long long) argc);
    print("\n");

    for (int i = 0; i < argc; ++i) {
        print("argv[");
        print_u64((unsigned long long) i);
        print("] = <");
        print(argv[i]);
        print(">\n");
    }

    return argc;
}
