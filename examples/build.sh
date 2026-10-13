clang \
  --target=x86_64-pc-windows-msvc \
  -fuse-ld=lld \
  -ffreestanding \
  -I "../xwin/crt/include" \
  -I "../xwin/sdk/include/ucrt" \
  -I "../xwin/sdk/include/shared" \
  -I "../xwin/sdk/include/um" \
  -L "../xwin/sdk/lib/um/x86_64" \
  -Wl,/entry:entry \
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
  hello.c -o hello.exe
