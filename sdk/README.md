# Nimera C SDK

Build the example from this exported directory using GNU Make, Clang with
the AArch64 target, and LLD:

```sh
make -C example USER_CC=clang USER_LD=ld.lld
```

The example is `example/build/example.elf`. It opens a window, draws a
greeting and exits when that window is closed. This is a guest executable;
do not run it directly on your host. Transfer it to Nimera using the matching
revision's app installation or filesystem tooling, then open it in a
graphical Nimera session.

To start your own app, copy the example directory, replace `main.c`, and
set `SDK_DIR` to the SDK root if the copy is kept elsewhere. The runtime
provides the ELF entry point, syscall wrappers, GUI helpers and font.
This is freestanding AArch64 C11: no host libc, toolchain or emulator is
bundled. Target the Nimera revision that exported this SDK; cross-version
ABI compatibility is not promised.
