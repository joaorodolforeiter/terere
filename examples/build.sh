#!/bin/sh
cd "$(dirname "$0")" || exit 1

mkdir -p bin

if [ "$#" -eq 0 ]; then
    set -- hello args cat copy fileio
fi

for name in "$@"; do
    clang \
      --target=x86_64-pc-windows-msvc \
      -fuse-ld=lld \
      -ffreestanding \
      -fno-builtin \
      -I "runtime" \
      -I "../xwin/crt/include" \
      -I "../xwin/sdk/include/ucrt" \
      -I "../xwin/sdk/include/shared" \
      -I "../xwin/sdk/include/um" \
      -L "../xwin/sdk/lib/um/x86_64" \
      -Wl,/entry:mainCRTStartup \
      -Wl,/subsystem:console \
      -Wl,/nodefaultlib \
      -Wl,kernel32.lib \
      \
      -Wno-nonportable-include-path \
      -Wno-pragma-pack \
      -Wno-microsoft-anon-tag \
      -Wno-ignored-pragma-intrinsic \
      -Wno-ignored-attributes \
      \
      runtime/crt0.c "src/$name.c" -o "bin/$name.exe" || exit 1
done
