# Architecture

This document gives the source layout of UMSKT and the build targets.

## Source layout

| Folder | Contents |
| --- | --- |
| `src/cli/` | The command-line program. It parses the arguments, reads `keys.json` and calls libumskt. |
| `src/libumskt/` | The library. PIDGEN2, PIDGEN3 (BINK1998 and BINK2002), confirmation IDs, debug and progress output. |
| `src/crypto/` | Big-number, elliptic-curve, SHA-1 and random-number code. `crypto.h` has the classes that libumskt uses. The `mini_*` files have the C functions under the classes. `bn_limbs.h` and the `bn_kernels_*` files have the limb arithmetic for 16-bit, 32-bit and 64-bit processors. |
| `include/umskt/` | The public C header `umskt.h` of libumskt. Refer to [LIBRARY.md](LIBRARY.md). |
| `src/windows/` | The freestanding Windows C runtime, the JSON parser and the resources. |
| `cmake/` | CMake scripts. `embed_keys.cmake` puts `keys.json` into the program. `check_win_baseline.cmake` checks the Windows programs. `toolchains/` has the clang-retro toolchain files. Refer to [BUILDING.md](BUILDING.md). |
| `tests/` | GoogleTest unit tests. Refer to [TESTING.md](TESTING.md). |

### CLI files

| File | Function |
| --- | --- |
| `cli.h` | Shared types (`Options`, `CurveStrings`, `Command`, `ProgressBar`) and function declarations. |
| `main.cpp` | Entry point. Checks the limits of the options, then runs the command of the mode. |
| `commands.cpp` | The command table: one `Command` (mode, use of `keys.json`, run function) for each mode. |
| `options.cpp` | Parses the command-line arguments. |
| `help.cpp` | Shows the usage text. |
| `output.cpp` | Writes text to the standard output and the standard error output. |
| `progress.cpp` | Shows the progress bar. `ProgressBar` implements the `ProgressSink` interface of libumskt. |
| `util.cpp` | Parses numbers and reads files and the standard input. |
| `keysfile.cpp` | Reads the BINK, product and activation data from `keys.json`. `CurveStrings` frees its strings in its destructor. `activation_load` makes the confirmation ID constants of one "Activation" entry. `unpack_number` decodes the packed numbers of an embedded `keys.json` that `cmake/embed_keys.cmake` packed (`UMSKT_PACK_EMBEDDED_KEYS`). |
| `pidgen.cpp` | Generates and validates PIDGEN3 (BINK) product keys. |
| `pidgen2.cpp` | Generates and validates PIDGEN2 keys (`--pidgen2`, and `-V` with a key of 10, 11 or 17 digits). |
| `confirmationid.cpp` | Generates confirmation IDs. |

To add an operation, add a `MODE` value, write a run function with the signature `int (Options *, const char *json, JsonLength length)`, and add one entry to the table in `commands.cpp`.

## Integer types

The sources use the short names of `src/stdint_short.h` for the fixed-width integers:

| Name | Type |
| --- | --- |
| `u8`, `u16`, `u32`, `u64` | `uint8_t`, `uint16_t`, `uint32_t`, `uint64_t` |
| `s8`, `s16`, `s32`, `s64` | `int8_t`, `int16_t`, `int32_t`, `int64_t` |
| `u128`, `s128` | `unsigned __int128`, `__int128`. Only where the compiler has them. |

Rules:

* Use a fixed-width type for a value that must have a known size. `int` has 16 bits on 16-bit MS-DOS.
* Do not use the Windows names (`BYTE`, `WORD`, `DWORD`, `QWORD`, `BOOL`). Only `src/windows/dllmain.cpp` uses them, for the Windows API.
* The public C header `include/umskt/umskt.h` uses the `<stdint.h>` names, so that it adds no names to programs that include it.

## Byte order

UMSKT runs on little-endian processors (x86, ARM) and on big-endian processors (PowerPC, 68k). All conversions between bytes and integers are in one file, `src/byteorder.h`:

| Function | Operation |
| --- | --- |
| `umskt::loadLE16`, `loadLE32`, `loadLE64` | Read a little-endian integer from bytes. |
| `umskt::storeLE16`, `storeLE32`, `storeLE64` | Write an integer as little-endian bytes. |
| `umskt::loadBE32`, `storeBE32` | Read and write the big-endian words of SHA-1. |

Product keys, installation IDs, confirmation ID data and hash messages use little-endian byte order. Obey these rules:

* Do not copy an integer to bytes, or bytes to an integer, with `memcpy`, a pointer cast or a `union`. Use the functions in `byteorder.h`.
* To make a `umskt::BigNum` from an integer, use `BigNum::fromUint64`. To get the low 64 bits, use `BigNum::low64`.
* To convert a product key to its two 64-bit words, use `PIDGEN3::unbase24(u64 (&)[2], ...)` and `PIDGEN3::base24(..., const u64 (&)[2])`.

The `big-endian` job of the Linux workflow runs the unit tests on PowerPC in qemu. Refer to [TESTING.md](TESTING.md).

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

* Each object owns its C object through the `OwnedHandle<T, Free>` mixin base. The mixin frees the object one time, and gives `ok()`, move, `reset()` and `release()`. A C++20 concept (`FreeFunctionFor`) makes sure that `Free` accepts a `T *`.
* `BigNum` can be copied and moved. `EllipticCurve` and `EcPoint` can be moved but not copied.
* An operation that fails returns `false`, or an empty object for which `ok()` is `false`. The classes do not use exceptions.
* The classes do not use the C++ standard library, so the freestanding Windows and MS-DOS builds can use them.
* An `EcPoint` keeps a pointer to its curve. Keep the curve valid while the point is in use.

`keys.json` holds the private key k with K = kG for each BINK. `BINK1998::Generate` and `BINK2002::Generate` both take this k. `BINK1998::Generate` uses n − k internally.

### PIDGEN3 key schemes

`BINK1998` and `BINK2002` derive from `PIDGEN3::Scheme<Self>` (CRTP) in `src/libumskt/pidgen3/Scheme.h`. The base class holds the common steps one time:

* `Verify`: Base24 to raw bits, `Unpack`, the point P = sG + eK (and P = sP for BINK2002), then the hash check.
* `search`: R = cG for a random c, then the candidates R + G, R + 2G, ... for at most 4096 attempts, with progress output.

A scheme gives only its own parts. The C++20 concept `umskt::KeyLayout` lists them: `Fields`, `kFieldBits`, `kSquareSignature`, `Pack`, `Unpack`, `verifyScalars`, `checkPoint` and `describe`. A scheme that does not have one of these parts does not compile. To add a scheme, write these parts and derive from `PIDGEN3::Scheme`.

### Confirmation ID constants

The constants of each product family are in the "Activation" section of `keys.json`. The library does not contain them.

| keys.json entry | Modes |
| --- | --- |
| `Windows XP` | `Windows` |
| `Office XP / Office 2003` | `OfficeXP`, `Office2K3`, `Office2K7` |
| `Windows XP Plus! Digital Media Edition` | `PlusDME`, `OfficeAcc` |

`ConfirmationID::activationName(mode)` gives the entry name for a mode. `ConfidParams::fromDecimal` makes a `ConfidParams` from the decimal strings `p`, `x` "0" to "5", `priv` and `iid_key`. It also calculates the two values that are not in `keys.json`:

* The reciprocal ceil(2^170 / p), for the division in `Field::quotient`.
* The smallest value that is not a square mod p (Euler's criterion), for the square root.

`fromDecimal` refuses a p that is even or not between 2^42 and 2^57, a coefficient that is not less than p, a polynomial with f[5] not 1, a `priv` of 2^128 or more and an `iid_key` of 2^32 or more. The `mul` value of `keys.json` is not used.

The CLI loads the entry for the mode and gives the constants to `ConfirmationID::Generate`. `Generate` does not change the constants, so threads can share them.

### Progress output

The library sends progress reports to one `ProgressSink` (`src/libumskt/libumskt.h`). The interface has two functions: `report(phase, current, total)` and `lineBreak()`.

* A C++ caller derives from `ProgressSink` and calls `UMSKT::setProgressSink`. The CLI progress bar does this.
* A C caller gives a function pointer to `UMSKT::setProgress`. The library wraps the function in an adapter sink.

The library does not delete a sink. The caller owns the sink and keeps it valid while it is set.

### C interface

`include/umskt/umskt.h` is the C interface of libumskt. `src/libumskt/libumskt.cpp` implements it with the classes above. The type `PIDGEN3_Curve` is opaque and holds one `PIDGEN3::Curve`.

* `UMSKT_API` marks each function of the C interface. It is `__declspec(dllexport)` or `__declspec(dllimport)` on Windows, and default visibility on other targets. It is empty if `UMSKT_STATIC` is defined.
* `umskt_core` is compiled with hidden visibility. Thus the shared library exports only the functions of the C interface.
* The C interface does not use C++ types, exceptions or `operator new`.

Refer to [LIBRARY.md](LIBRARY.md) for the functions and for the procedure to link a program with the library.

## Build targets

| Target | Type | Contents |
| --- | --- | --- |
| `umskt_core` | CMake object library | All libumskt and crypto sources. The other targets use these objects. |
| `umskt_cli_core` | CMake object library | The CLI sources without `main.cpp`, the JSON parser and the embedded `keys.json`. The program and the CLI tests use these objects. |
| `umskt` | Program | `src/cli/main.cpp`, the `umskt_cli_core` objects and the `umskt_core` objects. |
| `libumskt` | Static or shared library (`libumskt.a`, `libumskt.so.2`, `umskt.lib`, `umskt.dll`) | The `umskt_core` objects and the C interface. Only if `UMSKT_BUILD_LIBRARY=ON`, on hosted targets. `BUILD_SHARED_LIBS` selects the type. |
| `umskt_tests` | Program | The libumskt unit tests (GoogleTest). Only if `UMSKT_BUILD_TESTS=ON`. |
| `umskt_cli_tests` | Program | The CLI unit tests (GoogleTest). Only if `UMSKT_BUILD_TESTS=ON`. |
| `umskt_c_api_tests` | Program | The C interface unit tests (GoogleTest). Only if `UMSKT_BUILD_TESTS=ON` and `UMSKT_BUILD_LIBRARY=ON`. |
| `umskt_c_header_check` | CMake object library | Compiles `umskt.h` as C89 with `-pedantic -Werror`. Only with `umskt_c_api_tests`. |

The compile options and definitions of the freestanding Windows build apply to `umskt`, `umskt_cli_core` and `umskt_core`. If you add an option for the freestanding build, add it to the three targets. Use the `UMSKT_COMPILE_TARGETS` list in `CMakeLists.txt` for this.

The hosted targets are Linux, macOS, FreeBSD (clang-retro) and Windows with MSVC or clang-cl. The freestanding Windows build (clang-retro), the MS-DOS build (clang-retro) and the Emscripten build do not make `libumskt`. Only Linux, macOS and Windows (MSVC or clang-cl) make the unit tests, because GoogleTest needs a C++ standard library.

CMake writes `umskt/version.h` into the build folder from `cmake/version.h.in`. Refer to [RELEASING.md](RELEASING.md).
