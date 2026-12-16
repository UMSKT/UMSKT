# Testing

This document tells you how to build and run the UMSKT unit tests. The tests use [GoogleTest](https://github.com/google/googletest).

## Scope

There are three test programs. CTest finds each test case in them.

| Program | Source files | What the tests examine |
| --- | --- | --- |
| `umskt_tests` | `test_mini_bn.cpp`, `test_crypto.cpp`, `test_pidgen2.cpp`, `test_pidgen3.cpp`, `test_confid.cpp` | libumskt: the BN, EC and SHA-1 code, the crypto classes, PIDGEN2, PIDGEN3 (BINK1998 and BINK2002) and confirmation IDs. |
| `umskt_cli_tests` | `test_cli.cpp` | The CLI: command line options, number parsing, and loading the keys file and the embedded curves. |
| `umskt_c_api_tests` | `test_c_api.cpp`, `c_header_check.c` | The C interface in `include/umskt/umskt.h`. Only if `UMSKT_BUILD_LIBRARY=ON`. |

The test suites are:

| Test suite | Part | What the tests examine |
| --- | --- | --- |
| `MiniBN` | `src/crypto/mini_bn.cpp`, `bn_limbs.h`, `bn_kernels_mul64.cpp`, `bn_kernels_mul16.cpp` | Decimal and byte conversion, modular arithmetic, modular square root, word division, the long division (16-bit, 32-bit and 64-bit limbs, with the correction and add-back steps), the stack paths of the modular functions, and the agreement of all limb multiplication and Montgomery kernels. |
| `WideMul` | `src/crypto/wide_mul.h` | The 32 x 32 bit multiplication with 16-bit parts (8086), and the 128-bit multiplication and division. |
| `MiniEC` | `src/crypto/mini_ec.cpp` | Point addition and multiplication on the BINK 2E curve. |
| `MiniSHA1` | SHA-1 | The FIPS 180 digests of `"abc"` and of the empty string. |
| `Crypto` | `src/crypto/crypto.cpp`, `PIDGEN3::Curve` | Conversions, copy and move, the `OwnedHandle` move and self-move, word and modular operations, point arithmetic, SHA-1, loading a curve. |
| `PIDGEN2` | `src/libumskt/pidgen2/PIDGEN2.cpp` | The mod 7 check digit, site IDs, retail, Office 97 and OEM keys, invalid keys, generate then validate. |
| `PIDGEN3` | `src/libumskt/pidgen3/key.cpp`, `util.cpp` | Base24 coding and the curve parameters. |
| `BINK1998` | `src/libumskt/pidgen3/BINK1998.cpp` | Pack and unpack, a known valid key, invalid keys, generate then validate. |
| `BINK2002` | `src/libumskt/pidgen3/BINK2002.cpp` | Pack and unpack, a known valid key, invalid keys, generate then validate, serial range. |
| `KeyLayoutTest` | `src/libumskt/pidgen3/Scheme.h` | A typed test for each scheme: Unpack, Pack and Base24 give the same raw value for 2000 keys. The `KeyLayout` concept is checked at compile time. |
| `Progress` | `src/libumskt/debugoutput.cpp` | A `ProgressSink` receives the reports of a key search, and the C callback adapter of `setProgress`. |
| `ConfID` | `src/libumskt/confid/confid.cpp`, `confid_math.cpp` | Confirmation IDs for known installation IDs, the error codes, the field laws of `Residue`, the binary inverse of the 8086 build, an invalid `ConfidMode`, and two threads with different modes at the same time. |
| `ConfIDParams` | `src/libumskt/confid/confid_math.cpp` | `ConfidParams::fromDecimal` makes the same constants as the former built-in constants, for the three product families. It refuses values that are not valid. |
| `CliOptions` | `src/cli/options.cpp` | The defaults and each option group, `--help`, `--version` and errors. |
| `CliUtil` | `src/cli/util.cpp` | Decimal and hexadecimal parsing and the string helpers. |
| `CliKeysFile` | `src/cli/keysfile.cpp` | The embedded keys file, a missing keys file, `CurveStrings` after a failed load, the three "Activation" entries for each mode, and the decoder of packed numbers. |
| `CliCommands` | `src/cli/commands.cpp` | The command table has one command for each mode. |
| `CAPI`, `CAPIVersion`, `CAPIPidgen2`, `CAPIConfirmationID` | `src/libumskt/libumskt.cpp` | Version values, curve loading, known keys, generate then validate, PIDGEN2, confirmation ID constants and confirmation IDs through the C interface. |

`c_header_check.c` is not a test program. It is compiled as C89 with `-pedantic -Werror`. If `umskt.h` is not valid C89, the build stops.

## Sources of the test vectors

- The known BINK1998 and BINK2002 keys are from the unit tests on the `neo-refactor` branch.
- The PIDGEN2 keys 095-1111111, 0956-1111111 and 06099-OEM-0009516-11111 are from the PIDGEN2 unit tests on the `neo-refactor` branch. 111-1111111 is the well-known Windows 95 retail key.
- The Windows installation ID is the CI test input.
- The Office 2007 installation ID and product ID are from issue #90.
- The confirmation ID constants (`kActWindows`, `kActOffice`, `kActPlusDme` in `test_vectors.h`) are copies of the "Activation" section of `keys.json`. The Plus! Digital Media Edition `priv` was corrected in `keys.json` to the multiplier that master uses.
- The expected confirmation IDs are the output of master at commit `769a3df`. They are regression vectors. They were not checked against a Microsoft activation server.

## Requirements

- A target with a C++ standard library: Linux, macOS, or Windows with MSVC or clang-cl.
- CMake 3.20 or later, for `ctest --test-dir`.
- GoogleTest 1.14 or later. If CMake does not find an installed copy, it downloads GoogleTest 1.17.0 and checks its SHA-256. To always download it, set `-DUMSKT_FETCH_GTEST=ON`.

You cannot build the tests for the freestanding Windows, MS-DOS, FreeBSD (clang-retro) or Emscripten targets, because they have no C++ standard library. If you set `UMSKT_BUILD_TESTS` for these targets, CMake shows a warning and does not add the tests. The CI workflows of these targets do a short smoke check of the program: they generate a key, validate it, and compare a known confirmation ID.

## Procedure

1. Configure a build folder with the tests and the library:

   ```sh
   cmake -S . -B build-tests -DCMAKE_BUILD_TYPE=Release -DUMSKT_BUILD_TESTS=ON -DUMSKT_BUILD_LIBRARY=ON
   ```

2. Build:

   ```sh
   cmake --build build-tests --parallel
   ```

3. Run all tests:

   ```sh
   ctest --test-dir build-tests --output-on-failure
   ```

   With a multi-configuration generator (Visual Studio), add `-C Release`.

4. To run one test suite, use a GoogleTest filter:

   ```sh
   ./build-tests/tests/umskt_tests --gtest_filter='BINK2002.*'
   ```

   Or use a CTest name filter:

   ```sh
   ctest --test-dir build-tests -R BINK2002
   ```

A test program returns 0 if all tests pass, and 1 if a test fails.

## Big-endian test run

The tests also run on 32-bit PowerPC, a big-endian processor, in qemu. This finds byte-order errors. The Linux workflow does this in the `big-endian` job. The `arm64-qemu` job does the same on ARM64.

1. Install the tools (Ubuntu): `clang`, `g++-powerpc-linux-gnu` and `qemu-user`. On Ubuntu, `g++-powerpc-linux-gnu` and `gcc-multilib` cannot be installed together.
2. Configure, build and run:

   ```sh
   cmake -S . -B build-ppc -DCMAKE_BUILD_TYPE=Release \
     -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/linux-powerpc-qemu.cmake \
     -DUMSKT_BUILD_TESTS=ON -DUMSKT_BUILD_LIBRARY=ON
   cmake --build build-ppc --parallel
   ctest --test-dir build-ppc --output-on-failure
   ```

CTest runs each test program in `qemu-ppc`.

To test the 64-bit BN kernels on a processor with no 128 / 64 bit division instruction, use the ARM64 toolchain file in the same way: install `g++-aarch64-linux-gnu`, and use `cmake/toolchains/linux-aarch64-qemu.cmake`. CTest runs each test program in `qemu-aarch64`.

## Add a test case

1. Open the applicable file in `tests/`, or make a new file and add it to the applicable program in `tests/CMakeLists.txt`.
2. Write a summary comment above the test case.
3. Define the test case with `TEST(Suite, Name)`. Use an existing suite name if the test examines the same part.
4. Use the GoogleTest checks, for example `EXPECT_TRUE`, `EXPECT_EQ` and `EXPECT_STREQ`. Use `ASSERT_*` if the test cannot continue after a failure.
5. CTest finds the new test case when it runs. You do not need to change `tests/CMakeLists.txt` for a new test case in an existing file.
