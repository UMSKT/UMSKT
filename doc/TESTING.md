# Testing

This document tells you how to build and run the libumskt known-vector tests.

## Scope

The tests examine these parts of libumskt:

| Test group | Part | What the tests examine |
| --- | --- | --- |
| `MiniBN` | `src/crypto/mini_bn.cpp` | Decimal and byte conversion, modular arithmetic, modular square root, word division. |
| `MiniEC` | `src/crypto/mini_ec.cpp` | Point addition and multiplication on the BINK 2E curve. |
| `MiniSHA1` | SHA-1 | The FIPS 180 digests of `"abc"` and of the empty string. |
| `Crypto` | `src/crypto/crypto.cpp`, `PIDGEN3::Curve` | The crypto classes: conversions, copy and move, word and modular operations, point arithmetic, SHA-1, loading a curve. |
| `PIDGEN2` | `src/libumskt/pidgen2/PIDGEN2.cpp` | The mod 7 check digit, site IDs, retail, Office 97 and OEM keys, invalid keys, generate then validate. |
| `PIDGEN3` | `src/libumskt/pidgen3/key.cpp`, `util.cpp` | Base24 coding and the curve parameters. |
| `BINK1998` | `src/libumskt/pidgen3/BINK1998.cpp` | Pack and unpack, a known valid key, invalid keys, generate then validate. |
| `BINK2002` | `src/libumskt/pidgen3/BINK2002.cpp` | Pack and unpack, a known valid key, invalid keys, generate then validate, serial range. |
| `ConfID` | `src/libumskt/confid/confid.cpp` | Confirmation IDs for known installation IDs, and the error codes. |
| `CAPI` | `include/umskt/umskt.h`, `src/libumskt/libumskt.cpp` | The C interface from a C99 program: known PIDGEN3 and PIDGEN2 keys, generate then validate, invalid curves, confirmation IDs. Only if `UMSKT_BUILD_LIBRARY=ON`. |

The tests do not examine the CLI. The CI workflows examine the CLI.

## Sources of the test vectors

- The known BINK1998 and BINK2002 keys are from the unit tests on the `neo-refactor` branch.
- The PIDGEN2 keys 095-1111111, 0956-1111111 and 06099-OEM-0009516-11111 are from the PIDGEN2 unit tests on the `neo-refactor` branch. 111-1111111 is the well-known Windows 95 retail key.
- The Windows installation ID is the CI test input.
- The Office 2007 installation ID and product ID are from issue #90.
- The expected confirmation IDs are the output of master at commit `769a3df`. They are regression vectors. They were not checked against a Microsoft activation server.

## Requirements

- A hosted build: Linux, macOS, FreeBSD, or Windows with MSVC or clang-cl. For the FreeBSD build (clang-retro), run `tests/umskt_tests` and `tests/umskt_c_api_test` with `bsdrun` on Linux. Refer to [BUILDING.md](BUILDING.md).
- CMake 3.20 or later, for `ctest --test-dir`.

You cannot build the tests for the freestanding Windows, MS-DOS or Emscripten targets. If you set `UMSKT_BUILD_TESTS` for these targets, CMake shows a warning and does not add the tests.

## Procedure

1. Configure a build folder with the tests:

   ```sh
   cmake -S . -B build-tests -DCMAKE_BUILD_TYPE=Release -DUMSKT_BUILD_TESTS=ON
   ```

2. Build:

   ```sh
   cmake --build build-tests --parallel
   ```

3. Run all test groups:

   ```sh
   ctest --test-dir build-tests --output-on-failure
   ```

4. To run one test group, give its name as a prefix:

   ```sh
   ./build-tests/tests/umskt_tests BINK2002
   ```

The test program returns 0 if all checks pass. It returns 1 if one or more checks fail, or if no test case agrees with the prefix.

## Add a test case

1. Open the applicable file in `tests/`, or make a new file and add it to `tests/CMakeLists.txt`.
2. Write a summary comment above the test case.
3. Define the test case with `UT_TEST(Group_Name)`. Start the name with the test group name, so that CTest runs it in that group.
4. Use `UT_EXPECT(expression)` and `UT_EXPECT_STREQ(got, expected)` for the checks.
5. If the test case adds a new test group, add the group name to the `foreach` list in `tests/CMakeLists.txt`.
