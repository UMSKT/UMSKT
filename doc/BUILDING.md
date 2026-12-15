# Building UMSKT

This document tells you how to build UMSKT for each target.

## Targets and toolchains

| Target | Toolchain | Host | CMake toolchain file |
| --- | --- | --- | --- |
| Linux, macOS, FreeBSD | The system C++ compiler (GCC or clang) | Same as the target | None |
| Windows x86 (95, 98, ME, NT 4.0 and later) | clang-retro, sysroot `win9x-msvcrt` | Linux x86_64, or Windows with the clang-retro Windows package | `cmake/toolchains/clang-retro-win-x86.cmake` |
| Windows x64 (XP x64, Server 2003 x64 and later) | clang-retro, sysroot `win-vista-x64` | Same as Windows x86 | `cmake/toolchains/clang-retro-win-x64.cmake` |
| Windows ARM and ARM64 | MSVC | Windows | None |
| MS-DOS (i386, DOS/32A stub) | clang-retro, sysroot `i386-msdos` | Same as Windows x86 | `cmake/toolchains/clang-retro-dos32.cmake` |
| Emscripten | emsdk | All | The emsdk toolchain file |

The Windows x86 and x64 programs are freestanding. They use the C runtime in `src/windows/crt_win32.cpp` and import only `kernel32.dll`. The sysroot gives only the headers and the `kernel32` import library.

## Hosted build (Linux, macOS, FreeBSD)

1. Install CMake 3.12 or later, a C++17 compiler and `make` or Ninja.
2. Configure and build:

   ```sh
   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build --parallel
   ```

3. Optional: add `-DUMSKT_BUILD_TESTS=ON` to build the tests. Refer to [TESTING.md](TESTING.md).
4. Optional: add `-DUMSKT_BUILD_LIBRARY=ON` to build the library `libumskt` with its C interface. Add `-DBUILD_SHARED_LIBS=ON` to make a shared library. Refer to [LIBRARY.md](LIBRARY.md).

## Install clang-retro

clang-retro is an LLVM toolchain for old platforms. Its home page is <https://clang-retro.github.io/>.

1. Make sure that `curl`, `tar` and `xz` are on the computer (Linux x86_64).
2. Install the compiler and the sysroots for Windows and MS-DOS:

   ```sh
   curl -fsSL https://clang-retro.github.io/install.sh | sh -s -- win32 dos
   ```

   The script puts the files in `~/.local/opt/clang-retro`. If you run it as `root`, it uses `/opt/clang-retro`. The script checks each file against the `SHA256SUMS` file of the release.
3. Optional: to use a release other than `nightly`, add `-t TAG` after `sh -s --`.

The toolchain files find clang-retro in this order:

1. The `CLANG_RETRO_ROOT` CMake variable.
2. The `CLANG_RETRO_ROOT` environment variable.
3. The folder of the first `clang` on `PATH`, if a clang-retro configuration file is next to it.
4. `~/.local/opt/clang-retro`, then `/opt/clang-retro`.

On Windows, download `clang-retro-windows-x86_64.zip` from the [dos-sdk releases](https://github.com/clang-retro/dos-sdk/releases), extract it, and set `CLANG_RETRO_ROOT` to its folder.

## Windows x86 and x64 build

1. Install clang-retro.
2. Configure and build. Use `x86` or `x64`:

   ```sh
   cmake -S . -B build-win-x86 -DCMAKE_BUILD_TYPE=Release \
         -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/clang-retro-win-x86.cmake
   cmake --build build-win-x86 --parallel
   ```

3. Make sure that the build shows `Windows baseline check passed`. The check is `cmake/check_win_baseline.cmake`. It runs after each link, on all hosts, and stops the build if one of these conditions is not true:
   - x86: OS and subsystem version 4.0. x64: OS and subsystem version 5.2.
   - The only imported DLL is `kernel32.dll`.
   - No import is a function that the baseline Windows does not have.
   - The program has no AVX-512 or FMA instruction.

The program is `build-win-x86/umskt.exe`.

### Notes

- clang-retro has no configuration file for x64 XP. The x64 toolchain file uses the `win-vista-x64` sysroot with the target `x86_64-pc-windows5.2-gnu`. The baseline check makes sure that the result agrees with XP x64.
- The mingw-w64 headers of clang-retro declare `strchr` with C++ overloads and map `snprintf` to `__mingw_snprintf`. `crt_win32.cpp` agrees with these headers.
- lld does not support `--defsym`. CMake gives `--defsym` only to GNU ld.

## MS-DOS build

1. Install clang-retro with the `dos` target.
2. Configure and build:

   ```sh
   cmake -S . -B build-dos -DCMAKE_BUILD_TYPE=Release \
         -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/clang-retro-dos32.cmake
   cmake --build build-dos --parallel
   ```

The program is `build-dos/umskt.exe`. It is a 32-bit LE program with the DOS/32A extender as its stub. It needs an i386 or later processor and no other file (no CWSDPMI). The build uses `-O2` for all build types, because an unoptimized program is too slow in DOSBox.

When you distribute the DOS program, include this acknowledgment, as the DOS/32A license requires:

> This product uses DOS/32 Advanced DOS Extender technology.

The DOS program gets its random numbers from the time and the clock, through a xorshift generator. This source is not strong. Use the DOS program for research only.

To run the program without a window, use DOSBox:

```sh
SDL_VIDEODRIVER=dummy dosbox -c "mount c build-dos" -c "c:" -c "umskt -l > OUT.TXT" -c "exit"
```

## Docker

The clang-retro project has Docker images with the compiler and the sysroots: `ghcr.io/clang-retro/win32`, `ghcr.io/clang-retro/dos` and `ghcr.io/clang-retro/toolchain` (all targets). The compiler is in `/opt/clang-retro`:

```sh
docker run --rm -v "$PWD:/src" ghcr.io/clang-retro/toolchain sh -c \
  'cmake -S . -B build-dos -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/clang-retro-dos32.cmake && cmake --build build-dos'
```

The images do not always include CMake. If CMake is not in the image, install it first.
