# libumskt library

This document tells you how to build libumskt as a library and how to use its C interface in a different program.

## Scope

libumskt has a C interface in `include/umskt/umskt.h`. Programs in C, C++ and other languages with a C foreign function interface (for example Python `ctypes`) can use it.

The C interface can do these operations:

* Validate and generate BINK1998 product keys (Windows XP and earlier).
* Validate and generate BINK2002 product keys (Windows Server 2003 and later).
* Validate and generate PIDGEN2 keys (Windows 95, Windows NT 4.0, Office 97): retail, Office 97 and OEM.
* Generate confirmation IDs from installation IDs.

The C++ classes of libumskt are internal. The library does not export them.

## Supported targets

| Target | Static library | Shared library |
| --- | --- | --- |
| Linux, FreeBSD | `libumskt.a` | `libumskt.so.2` |
| macOS | `libumskt.a` | `libumskt.2.dylib` |
| Windows with MSVC | `umskt.lib` | `umskt.dll` and the import library `umskt.lib` |
| Freestanding Windows, MS-DOS (clang-retro) | No | No |
| Emscripten | No | No |

The freestanding Windows, MS-DOS and Emscripten builds include the C interface in the program only. If you set `UMSKT_BUILD_LIBRARY` for these targets, CMake shows a warning and does not make the library.

## Build the library

1. Configure a build folder. Set `BUILD_SHARED_LIBS` to select the type of library:

   * Static library:

     ```sh
     cmake -S . -B build-lib -DCMAKE_BUILD_TYPE=Release -DUMSKT_BUILD_LIBRARY=ON
     ```

   * Shared library:

     ```sh
     cmake -S . -B build-lib -DCMAKE_BUILD_TYPE=Release -DUMSKT_BUILD_LIBRARY=ON -DBUILD_SHARED_LIBS=ON
     ```

2. Build:

   ```sh
   cmake --build build-lib --parallel
   ```

3. Optional: install the library, the header, the CMake package and the pkg-config file:

   ```sh
   cmake --install build-lib --prefix /usr/local
   ```

The installation has these files:

| File | Function |
| --- | --- |
| `include/umskt/umskt.h` | The C interface. |
| `include/umskt/version.h` | The release version macros. `umskt.h` includes it. |
| `lib/libumskt.a`, `lib/libumskt.so*`, `umskt.lib`, `umskt.dll` | The library. |
| `lib/cmake/umskt/umsktConfig.cmake` | The CMake package. It gives the target `umskt::libumskt`. |
| `lib/pkgconfig/umskt.pc` | The pkg-config file. |

## Link a program with the library

### CMake

```cmake
find_package(umskt REQUIRED)
target_link_libraries(my_program PRIVATE umskt::libumskt)
```

If the library is not in a standard location, give its prefix in `CMAKE_PREFIX_PATH`.

The target gives the include folder, the `UMSKT_STATIC` definition for the static library and the C++ runtime. A program in C can link with the target. It is not necessary to enable C++ in your project.

### pkg-config

```sh
cc my_program.c $(pkg-config --cflags --libs umskt) -o my_program
```

For the static library, add `--static`:

```sh
cc my_program.c $(pkg-config --cflags --libs --static umskt) -o my_program
```

The `--static` option adds the C++ runtime (`-lstdc++` or `-lc++`). The library is C++ internally, so a program in C must link with the C++ runtime.

### Other build systems

* Add the `include` folder of the installation to the include path.
* For the static library, define `UMSKT_STATIC` before you include `umskt/umskt.h`. Also link with the C++ runtime.
* For the shared library, do not define `UMSKT_STATIC`.

On Windows, `UMSKT_STATIC` is necessary with the static library. Without it, the header declares the functions with `__declspec(dllimport)` and the link fails.

### Python ctypes

```python
import ctypes

import json

lib = ctypes.CDLL("libumskt.so.2")
lib.ConfirmationID_Params_new.restype = ctypes.c_void_p
lib.ConfirmationID_ActivationName.restype = ctypes.c_char_p

mode = 0  # UMSKT_CONFID_MODE_WINDOWS
entry = json.load(open("keys.json"))["Activation"][lib.ConfirmationID_ActivationName(mode).decode()]
x = (ctypes.c_char_p * 6)(*[entry["x"][str(i)].encode() for i in range(6)])
params = ctypes.c_void_p(lib.ConfirmationID_Params_new(
    entry["p"].encode(), x, entry["priv"].encode(), entry["iid_key"].encode()))

out = ctypes.create_string_buffer(49)
result = lib.ConfirmationID_Generate(
    params, b"253286028742154311079061239762245184619981623171292574", out, mode, None, 0)
print(result, out.value.decode())
lib.ConfirmationID_Params_free(params)
```

## Interface

All functions are in `include/umskt/umskt.h`. The header has a documentation comment for each function.

### Constants

| Constant | Value | Meaning |
| --- | --- | --- |
| `UMSKT_API_VERSION` | 2 | Version of the C interface. |
| `UMSKT_VERSION_MAJOR`, `UMSKT_VERSION_MINOR`, `UMSKT_VERSION_PATCH`, `UMSKT_VERSION_STRING` | For example 0, 5, 0 and `"0.5.0"` | Release version of the header, from `umskt/version.h`. Refer to [RELEASING.md](RELEASING.md). |
| `UMSKT_PK_LENGTH` | 25 | Characters in a product key, without dashes. |
| `UMSKT_PK_BUFFER_SIZE` | 26 | Size of a product key buffer, with the terminator. |
| `UMSKT_CONFID_BUFFER_SIZE` | 49 | Size of a confirmation ID buffer, with the dashes and the terminator. |
| `UMSKT_PIDGEN2_INVALID`, `UMSKT_PIDGEN2_RETAIL`, `UMSKT_PIDGEN2_OFFICE`, `UMSKT_PIDGEN2_OEM` | 0 to 3 | Types of PIDGEN2 keys. |
| `UMSKT_PIDGEN2_BUFFER_SIZE` | 24 | Size of a PIDGEN2 key buffer, with the dashes and the terminator. |
| `UMSKT_CONFID_MODE_*` | 0 to 5 | Product family for `ConfirmationID_Generate`. |
| `UMSKT_CONFID_SUCCESS`, `UMSKT_CONFID_ERR_*` | 0 to 6 | Results of `ConfirmationID_Generate`. |

### Functions

| Function | Operation |
| --- | --- |
| `UMSKT_GetApiVersion` | Gives the version of the C interface of the library. |
| `UMSKT_GetVersionString` | Gives the release version of the library, for example `"0.5.0"`. Compare it with `UMSKT_VERSION_STRING` to find the release of the header. |
| `PIDGEN3_Curve_new` | Loads the curve of one BINK from decimal strings, as in `keys.json`. Give NULL for `n` and `k` to validate keys only. Gives NULL if a value is not valid. |
| `PIDGEN3_Curve_free` | Frees a curve. NULL is permitted. |
| `PIDGEN3_Curve_canGenerate` | Gives 1 if the curve has the order and the private key. |
| `PIDGEN3_BINK1998_Verify` | Validates a BINK1998 key. Gives 1 if the key is valid. |
| `PIDGEN3_BINK1998_Generate` | Generates a BINK1998 key from a serial. |
| `PIDGEN3_BINK2002_Verify` | Validates a BINK2002 key and gives its serial. |
| `PIDGEN3_BINK2002_Generate` | Generates a BINK2002 key from a channel ID, AuthInfo and a serial range. |
| `PIDGEN2_Verify` | Validates a PIDGEN2 key. Gives its type (0 if not valid) and its fields in a `PIDGEN2_KeyInfo`. |
| `PIDGEN2_Generate` | Generates a PIDGEN2 key from the fields in a `PIDGEN2_KeyInfo`. Adds the check digits. |
| `ConfirmationID_ActivationName` | Gives the name of the `keys.json` "Activation" entry for a mode, for example `"Windows XP"`. Gives NULL for an unknown mode. |
| `ConfirmationID_Params_new` | Loads the constants of one product family from the decimal strings of an "Activation" entry (`p`, `x` "0" to "5", `priv`, `iid_key`). Gives NULL if a value is not valid. |
| `ConfirmationID_Params_free` | Frees the constants. NULL is permitted. |
| `ConfirmationID_Generate` | Generates a confirmation ID from an installation ID, with the constants of the product family of the mode. |

### Rules

* Give PIDGEN3 product keys without dashes. The PIDGEN3 functions write keys without dashes.
* PIDGEN2 keys can have dashes and the "OEM" group. `PIDGEN2_Generate` writes keys with dashes.
* Make the output buffers the size that the header tells (`UMSKT_PK_BUFFER_SIZE`, `UMSKT_PIDGEN2_BUFFER_SIZE`, `UMSKT_CONFID_BUFFER_SIZE`).
* Free each curve from `PIDGEN3_Curve_new` with `PIDGEN3_Curve_free`.
* Do not use one curve in two threads at the same time.
* Free each `ConfirmationID_Params` with `ConfirmationID_Params_free`.
* Give `ConfirmationID_Generate` the constants of the entry that `ConfirmationID_ActivationName(mode)` names. Other constants give a wrong confirmation ID.
* Many threads can use one `ConfirmationID_Params` at the same time. `ConfirmationID_Generate` does not change it.

### Example

```c
#include <stdio.h>
#include <umskt/umskt.h>

int main(void) {
    char key[UMSKT_PK_BUFFER_SIZE];
    PIDGEN3_Curve *curve = PIDGEN3_Curve_new(p, a, b, gx, gy, kx, ky, n, k); /* values from keys.json */
    if (curve == NULL) {
        return 1;
    }
    if (PIDGEN3_BINK1998_Generate(curve, 640000000u, 0, key) && PIDGEN3_BINK1998_Verify(curve, key)) {
        printf("%s\n", key);
    }
    PIDGEN3_Curve_free(curve);
    return 0;
}
```

`tests/test_c_api.c` is a full example. It uses the BINK 2E and BINK 54 values.

## PIDGEN2 key rules

PIDGEN2 keys have no signature. These rules make a key valid:

| Type | Format | Rules |
| --- | --- | --- |
| Retail | `CCC-NNNNNNK` | The site `CCC` is not 333, 444, 555, 666, 777, 888 or 999. The digit sum of `NNNNNNK` is a multiple of 7, and `K` is 1 to 7. |
| Office 97 | `CCCE-NNNNNNK` | The retail rules. Also, `E` is the last digit of `CCC` plus 1 (after 9 it is 0). |
| OEM | `DDDYY-OEM-0NNNNNK-TTTTT` | The day `DDD` is 0 to 366. The year `YY` is 95 to 99 or 00 to 02. The OEM group starts with 0, its digit sum is a multiple of 7 and `K` is 1 to 7. The tail `TTTTT` has no rule. |

The type comes from the number of digits: 10, 11 or 17.

## Compatibility

* Version 1 of the C interface replaces the earlier exports. The earlier exports took `EC_GROUP`, `EC_POINT` and `BIGNUM` pointers and C++ references. A program that used them must change to the `PIDGEN3_Curve` handle.
* Version 2 of the C interface moves the confirmation ID constants to `keys.json`. `ConfirmationID_Generate` has a new first parameter, the constants from `ConfirmationID_Params_new`. The library does not contain the constants. A program that used version 1 must load the "Activation" entry of `keys.json` and give it to `ConfirmationID_Generate`.
* If a function changes, `UMSKT_API_VERSION` and the version in the shared library name change. Compare `UMSKT_GetApiVersion()` with `UMSKT_API_VERSION` to make sure that the header and the library agree.

## Tests

The `CAPI` test (`tests/test_c_api.c`) is a C99 program. It links with `umskt::libumskt` and examines the C interface. CMake adds it if you set `UMSKT_BUILD_TESTS=ON` and `UMSKT_BUILD_LIBRARY=ON`. Refer to [TESTING.md](TESTING.md).
