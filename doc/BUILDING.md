# Building UMSKT

This document tells you how to build UMSKT for each target.

## Targets and toolchains

LLVM (clang) is the first-party compiler of UMSKT. The CI workflows build each target with clang, clang-cl or clang-retro. Other compilers (GCC, MSVC `cl.exe`) can also build the hosted targets, but CI does not examine them.

| Target | Toolchain | Host | CMake toolchain file |
| --- | --- | --- | --- |
| Linux x86_64, x86 and aarch64 (static) | clang | Same as the target (x86 with `-m32`) | None |
| macOS x86_64 and arm64 | Apple clang | macOS | None |
| FreeBSD x86 (3.0 and later, static) | clang-retro, sysroot `i386-unknown-freebsd` | Linux x86_64 | `cmake/toolchains/clang-retro-freebsd.cmake` |
| Windows x86 (95, 98, ME, NT 4.0 and later) | clang-retro, sysroot `win9x-msvcrt` | Linux x86_64, or Windows with the clang-retro Windows package | `cmake/toolchains/clang-retro-win-x86.cmake` |
| Windows x64 (XP x64, Server 2003 x64 and later) | clang-retro, sysroot `winxp-x64` | Same as Windows x86 | `cmake/toolchains/clang-retro-win-x64.cmake` |
| Windows ARM64 | clang-cl (Visual Studio ClangCL toolset) | Windows | None |
| Termux (ARMv7 and ARM64, Android 7.0 and later) | Android NDK clang | Linux, macOS, Windows or Termux | Android NDK `android.toolchain.cmake` |
| MS-DOS (i386, DOS/32A stub) | clang-retro, sysroot `i386-msdos` | Same as Windows x86 | `cmake/toolchains/clang-retro-dos32.cmake` |
| MS-DOS (8086 real mode) | clang-retro, sysroot `i8086-msdos` | Same as Windows x86 | `cmake/toolchains/clang-retro-dos16.cmake` |
| Emscripten | emsdk | All | The emsdk toolchain file |

The Windows x86 and x64 programs are freestanding. They use the C runtime in `src/windows/crt_win32.cpp` and import only `kernel32.dll`. The sysroot gives only the headers and the `kernel32` import library.

## Hosted build (Linux, macOS)

1. Install CMake 3.12 or later, clang and `make` or Ninja.
2. Configure and build:

   ```sh
   CC=clang CXX=clang++ cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build --parallel
   ```

3. Optional: add `-DUMSKT_BUILD_TESTS=ON` to build the unit tests. They need CMake 3.20 or later and GoogleTest. CMake downloads GoogleTest if it does not find it. Refer to [TESTING.md](TESTING.md).
4. Optional: add `-DUMSKT_BUILD_LIBRARY=ON` to build the library `libumskt` with its C interface. Add `-DBUILD_SHARED_LIBS=ON` to make a shared library. Refer to [LIBRARY.md](LIBRARY.md).
5. Optional (Linux): add `-DUMSKT_STATIC_EXE=ON` to link the program statically. The CI release programs are static. For a 32-bit x86 program on an x86_64 computer, install `gcc-multilib` and `g++-multilib` and add `-DCMAKE_C_FLAGS=-m32 -DCMAKE_CXX_FLAGS=-m32`. `MUSL_STATIC` is the earlier name of `UMSKT_STATIC_EXE`.

## FreeBSD build

1. Install clang-retro with the `i386-unknown-freebsd` sysroot (refer to [Install clang-retro](#install-clang-retro)).
2. Configure and build:

   ```sh
   cmake -S . -B build-freebsd -DCMAKE_BUILD_TYPE=Release \
         -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/clang-retro-freebsd.cmake
   cmake --build build-freebsd --parallel
   ```

The program is `build-freebsd/umskt`. It is a static 32-bit x86 program for FreeBSD 3.0 and later. 64-bit FreeBSD runs it with its 32-bit compatibility layer. The C library is picolibc, from the sysroot. The sysroot has no C++ standard library, so the toolchain file adds `-nostdlib++ -fno-exceptions -fno-rtti`.

To run the program on Linux x86, build `bsdrun` from clang-retro:

```sh
cc -O2 -o bsdrun "$CLANG_RETRO_ROOT/share/clang-retro/bsdrun.c"
./bsdrun build-freebsd/umskt -l
```

## Termux build

The Termux programs are Android programs. The Termux workflow
(`.github/workflows/termux.yml`) cross-compiles them directly with the Android
NDK, without Docker or QEMU. Build for `armeabi-v7a` (ARMv7) and `arm64-v8a`
(64-bit ARMv8) with `ANDROID_PLATFORM=android-24` (Android 7.0) and
`ANDROID_STL=c++_static`. The static C++ runtime leaves only Android system
libraries as dependencies.

```sh
cmake -S . -B build-termux \
      -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
      -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 \
      -DANDROID_STL=c++_static -DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON \
      -DCMAKE_BUILD_TYPE=Release
cmake --build build-termux --parallel
```

Use `-DANDROID_ABI=armeabi-v7a` for ARMv7. On Termux itself, the system clang
and CMake can also build the program natively after `pkg install clang cmake`:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

## Windows ARM64 build

1. Install Visual Studio with the C++ tools for ARM64 and the C++ Clang tools for Windows.
2. Configure and build:

   ```sh
   cmake -G "Visual Studio 18 2026" -A ARM64 -T ClangCL -DWINDOWS_ARM=ON -S . -B build-arm64
   cmake --build build-arm64 --config Release
   ```

## Install clang-retro

clang-retro is an LLVM toolchain for old platforms. Its home page is <https://clang-retro.github.io/>.

1. Make sure that `curl`, `tar` and `xz` are on the computer (Linux x86_64).
2. Install the compiler and the sysroots for Windows and MS-DOS:

   ```sh
   curl -fsSL https://clang-retro.github.io/install.sh | sh -s -- win32 dos
   ```

   The script puts the files in `~/.local/opt/clang-retro`. If you run it as `root`, it uses `/opt/clang-retro`. The compiler comes from the [toolchain release](https://github.com/clang-retro/toolchain/releases). Each sysroot comes from the release of the SDK that owns it, for example `win32-sdk`. The script checks each file against the `SHA256SUMS` file of its release.
3. Optional: to use a release other than `nightly`, add `-t TAG` after `sh -s --`.

The toolchain files find clang-retro in this order:

1. The `CLANG_RETRO_ROOT` CMake variable.
2. The `CLANG_RETRO_ROOT` environment variable.
3. The folder of the first `clang` on `PATH`, if a clang-retro configuration file is next to it.
4. `~/.local/opt/clang-retro`, then `/opt/clang-retro`.

On Windows, download `clang-retro-windows-x86_64.zip` from the [toolchain releases](https://github.com/clang-retro/toolchain/releases), extract it, and set `CLANG_RETRO_ROOT` to its folder.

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

- The x64 toolchain file uses the `winxp-x64.cfg` configuration file and the `winxp-x64` sysroot. If CMake cannot find `winxp-x64.cfg`, install the current clang-retro release again. The baseline check makes sure that the result agrees with XP x64.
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

### 16-bit MS-DOS build (experimental)

The 16-bit program runs on an 8086 or later processor in real mode. It needs no DOS extender.

```sh
cmake -S . -B build-dos16 -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/clang-retro-dos16.cmake
cmake --build build-dos16 --parallel
```

* The build uses the large memory model. In this model an object must be smaller than 64 KiB. The MS-DOS builds pack the long numbers of the embedded `keys.json` (`UMSKT_PACK_EMBEDDED_KEYS`, about 55 KB instead of 84 KB), so it fits. A keys file that `-f` loads must also be smaller than 64 KiB. To load a larger file, set `-DUMSKT_DOS16_MODEL=huge`. The huge program is about 15% slower and larger.
* The program is slow on old processors. A BINK1998 key takes about 160 million instructions, a validation about 30 million and a confirmation ID about 40 million. For the measurements, refer to [BENCHMARKS-details.md](BENCHMARKS-details.md#16-bit-ms-dos-program).
* To find the slow functions, build with `-DUMSKT_DOS16_PROFILE=ON`. Refer to [tools/dosprof/README.md](../tools/dosprof/README.md).
* The GoogleTest tests do not run on this target. The DOS workflow (`.github/workflows/dos.yml`) builds the program and runs the same DOSBox check as for the 32-bit program. Releases have it as `UMSKT-DOS-8086.zip`.

## Docker

The clang-retro project has Docker images with the compiler and the sysroots: `ghcr.io/clang-retro/win32`, `ghcr.io/clang-retro/dos` and `ghcr.io/clang-retro/toolchain` (all targets). The compiler is in `/opt/clang-retro`:

```sh
docker run --rm -v "$PWD:/src" ghcr.io/clang-retro/toolchain sh -c \
  'cmake -S . -B build-dos -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/clang-retro-dos32.cmake && cmake --build build-dos'
```

The images include CMake, `make` and Ninja.

## Version

The version is in `CMakeLists.txt`. To add a suffix to the version, set `-DUMSKT_VERSION_SUFFIX=-dev` (for example). `umskt --version` shows the version. Refer to [RELEASING.md](RELEASING.md).
