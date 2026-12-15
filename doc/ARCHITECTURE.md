# Architecture

This document gives the source layout of UMSKT and the build targets.

## Source layout

| Folder | Contents |
| --- | --- |
| `src/cli/` | The command-line program. It parses the arguments, reads `keys.json` and calls libumskt. |
| `src/libumskt/` | The library. PIDGEN2, PIDGEN3 (BINK1998 and BINK2002), confirmation IDs, debug and progress output. |
| `src/crypto/` | Big-number, elliptic-curve, SHA-1 and random-number code. The API has the same shape as the OpenSSL API. |
| `src/windows/` | The freestanding Windows C runtime, the JSON parser, resources and DLL exports. |
| `cmake/` | CMake scripts. `embed_keys.cmake` puts `keys.json` into the program. `check_win_baseline.cmake` checks the Windows programs. `toolchains/` has the clang-retro toolchain files. Refer to [BUILDING.md](BUILDING.md). |
| `tests/` | Known-vector tests. Refer to [TESTING.md](TESTING.md). |

### CLI files

| File | Function |
| --- | --- |
| `cli.h` | Shared types (`Options`, `Curve`, `ProgressCtx`) and function declarations. |
| `main.cpp` | Entry point. Selects the operation and checks the limits of the options. |
| `options.cpp` | Parses the command-line arguments. |
| `help.cpp` | Shows the usage text. |
| `output.cpp` | Writes text to the standard output and the standard error output. |
| `progress.cpp` | Shows the progress bar. |
| `util.cpp` | Parses numbers and reads files and the standard input. |
| `keysfile.cpp` | Reads the BINK and product data from `keys.json`. |
| `pidgen.cpp` | Generates and validates product keys. |
| `confirmationid.cpp` | Generates confirmation IDs. |

## Build targets

| Target | Type | Contents |
| --- | --- | --- |
| `umskt_core` | CMake object library | All libumskt and crypto sources. The other targets use these objects. |
| `umskt` | Program | The CLI, the JSON parser, the embedded `keys.json` and the `umskt_core` objects. |
| `libumskt` | Static library (`libumskt.a` or `umskt.lib`) | The `umskt_core` objects. Only if `UMSKT_BUILD_LIBRARY=ON`, on hosted targets. |
| `umskt_tests` | Program | The known-vector tests. Only if `UMSKT_BUILD_TESTS=ON`, on hosted targets. |

The compile options and definitions of the freestanding Windows build apply to `umskt` and `umskt_core`. If you add an option for the freestanding build, add it to the two targets. Use the `UMSKT_COMPILE_TARGETS` list in `CMakeLists.txt` for this.

The hosted targets are Linux, macOS, FreeBSD and Windows with MSVC. The freestanding Windows build (clang-retro), the MS-DOS build (clang-retro) and the Emscripten build do not make `libumskt` or `umskt_tests`.
