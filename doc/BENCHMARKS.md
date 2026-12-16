# Benchmarks

This document tells you how to measure the speed of libumskt. For the profile results and the decisions about processor-specific code, refer to [BENCHMARKS-details.md](BENCHMARKS-details.md).

## Run the benchmarks

The benchmarks are not part of CI. Run them by hand before and after you change the BN, EC, SHA-1 or kernel code.

1. Configure a release build with the benchmark program:

   ```sh
   cmake -S . -B build-bench -DCMAKE_BUILD_TYPE=Release -DUMSKT_BUILD_BENCH=ON
   cmake --build build-bench --target umskt_bench
   ```

2. Run the program. The argument is the time for each workload, in seconds (default 1):

   ```sh
   build-bench/umskt_bench 2
   ```

3. Run the program two times. If a value changes by more than 10%, the computer was busy. Run it again.

To measure the 32-bit code of the Windows x86 and MS-DOS targets on a 64-bit computer, add `-DCMAKE_CXX_FLAGS=-DUMSKT_NO_NATIVE_MUL128` to the configure command. To measure the real 32-bit code, build with `-m32` (on Debian and Ubuntu, install `g++-multilib`).

`umskt_bench` does not run on the 16-bit MS-DOS target. For that target, use the sampling profiler in DOSBox. Refer to [tools/dosprof/README.md](../tools/dosprof/README.md).

## Workloads

| Workload | What it measures |
| --- | --- |
| `mul_limbs` | One limb multiplication kernel, for 12 limbs (384 bits) and 16 limbs (512 bits). |
| `BN_mod_mul` | One field multiplication: product and remainder. |
| `EC point mul` | One scalar multiplication of the generator. |
| `SHA-1 200 bytes` | One digest of a BINK hash message. |
| `BINK1998` and `BINK2002` | One key generation (with its search) and one key validation. |
| `Confirmation ID` | One Windows confirmation ID. |

## Results

Intel Xeon at 2.30 GHz, clang 18, release build. Time for each operation.

| Workload | Before stage 16 | 32-bit code | 64-bit code |
| --- | --- | --- | --- |
| `BN_mod_mul` 384-bit | 16.6 µs | 0.48 µs | 0.17 µs |
| `BN_mod_mul` 512-bit | 25.8 µs | 0.75 µs | 0.27 µs |
| EC point mul (BINK 2E) | 94.6 ms | 2.87 ms | 1.12 ms |
| EC point mul (BINK 54) | 202.7 ms | 5.65 ms | 2.30 ms |
| BINK1998 generate | 101.3 ms | 2.85 ms | 1.17 ms |
| BINK2002 generate | 188.6 ms | 5.73 ms | 2.43 ms |
| BINK2002 validate | 67.0 ms | 2.30 ms | 0.92 ms |
| SHA-1 200 bytes | 0.69 µs | 0.67 µs | 0.65 µs |
| Confirmation ID | 207 µs | 291 µs | 203 µs |

The 32-bit code is the code of the Windows x86, MS-DOS and 32-bit PowerPC targets. The 64-bit code is the code of the x86-64, ARM64 and other 64-bit targets.
