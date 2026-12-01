#!/bin/sh
cd "$(dirname "$0")" || exit 1

mkdir -p bin

if [ "$#" -eq 0 ]; then
    set -- hello args cat copy fileio
fi

for name in "$@"; do
    x86_64-w64-mingw32-gcc "src/$name.c" -o "bin/$name.exe" || exit 1
done

