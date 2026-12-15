# Architecture

This document gives the source layout of UMSKT and the build targets.

## Source layout

| Folder | Contents |
| --- | --- |
| `src/cli/` | The command-line program. It parses the arguments, reads `keys.json` and calls libumskt. |
| `src/libumskt/` | The library. PIDGEN2, PIDGEN3 (BINK1998 and BINK2002), confirmation IDs, debug and progress output. |
| `src/crypto/` | Big-number, elliptic-curve, SHA-1 and random-number code. `crypto.h` has the classes that libumskt uses. The `mini_*` files have the C functions under the classes. |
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

## Crypto class model

libumskt uses the classes of `src/crypto/crypto.h` in namespace `umskt`. They wrap the C functions of `mini_openssl.h`, which have the same shape as the OpenSSL functions.

| Class | Function |
| --- | --- |
| `BigNum` | An integer of any size. Decimal and byte conversion, word operations, shifts and modular arithmetic (add, subtract, multiply, square, square root, inverse). |
| `EllipticCurve` | A curve y² = x³ + ax + b over GF(p). |
| `EcPoint` | A point on an `EllipticCurve`: affine coordinates, addition and scalar multiplication. |
| `Sha1` | The SHA-1 digest. |
| `Random` | Random bytes from the random source of UMSKT. |
| `PIDGEN3::Curve` | The curve, the generator G, the public key K, the order n and the private key k of one BINK. |

Rules for the classes:

* Each object owns its C object and frees it in its destructor. `BigNum` can be copied and moved. `EllipticCurve` and `EcPoint` cannot be copied.
* An operation that fails returns `false`, or an empty object for which `ok()` is `false`. The classes do not use exceptions.
* The classes do not use the C++ standard library, so the freestanding Windows and MS-DOS builds can use them.
* An `EcPoint` keeps a pointer to its curve. Keep the curve valid while the point is in use.

`keys.json` holds the private key k with K = kG for each BINK. `BINK1998::Generate` and `BINK2002::Generate` both take this k. `BINK1998::Generate` uses n − k internally.

### C exports

`libumskt.cpp` exports these functions for other programs:

| Function | Function of the export |
| --- | --- |
| `PIDGEN3_Curve_new`, `PIDGEN3_Curve_free` | Load the curve of a BINK from decimal strings, and free it. Give NULL for n and k to validate keys only. |
| `PIDGEN3_BINK1998_Verify`, `PIDGEN3_BINK1998_Generate` | Validate and generate BINK1998 keys. |
| `PIDGEN3_BINK2002_Verify`, `PIDGEN3_BINK2002_Generate` | Validate and generate BINK2002 keys. |
| `ConfirmationID_Generate` | Generate a confirmation ID. |
| `PIDGEN2_GenerateRetail`, `PIDGEN2_GenerateOEM` | Generate PIDGEN2 keys. |

These replace the earlier exports that took `EC_GROUP`, `EC_POINT` and `BIGNUM` pointers. A program that used the earlier exports must change to the curve handle.

## Build targets

| Target | Type | Contents |
| --- | --- | --- |
| `umskt_core` | CMake object library | All libumskt and crypto sources. The other targets use these objects. |
| `umskt` | Program | The CLI, the JSON parser, the embedded `keys.json` and the `umskt_core` objects. |
| `libumskt` | Static library (`libumskt.a` or `umskt.lib`) | The `umskt_core` objects. Only if `UMSKT_BUILD_LIBRARY=ON`, on hosted targets. |
| `umskt_tests` | Program | The known-vector tests. Only if `UMSKT_BUILD_TESTS=ON`, on hosted targets. |

The compile options and definitions of the freestanding Windows build apply to `umskt` and `umskt_core`. If you add an option for the freestanding build, add it to the two targets. Use the `UMSKT_COMPILE_TARGETS` list in `CMakeLists.txt` for this.

The hosted targets are Linux, macOS, FreeBSD and Windows with MSVC. The freestanding Windows build (clang-retro), the MS-DOS build (clang-retro) and the Emscripten build do not make `libumskt` or `umskt_tests`.
