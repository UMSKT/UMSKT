# Benchmarks: details

This document gives the profile results of stage 16, the results for the 16-bit MS-DOS program, and the decisions about processor-specific code. For the procedure, refer to [BENCHMARKS.md](BENCHMARKS.md).

## Procedure

1. Profile with `valgrind --tool=callgrind` on the CLI: `umskt -b 54 -n 2` and `umskt -b 2E -n 20`.
2. Find the functions with the most instructions.
3. Change one function. Measure with `umskt_bench`. Keep the change only if it is faster.
4. Run the unit tests on x86-64, on 32-bit PowerPC (big-endian, `qemu-ppc`) and on ARM64 (`qemu-aarch64`, toolchain `cmake/toolchains/linux-aarch64-qemu.cmake`).

## Profile before stage 16

More than 98% of the time was in `bn_mod`, which every field multiplication calls. `bn_mod` divided with shift and subtract: one subtraction and one shift for each bit of the quotient, with a new `BIGNUM` for each call. `malloc` and `free` used about 30% of the instructions.

The limb multiplication kernels used less than 1% of the time. Thus, processor-specific multiplication code could not give a speedup at that time.

## Changes

| Change | File | Result |
| --- | --- | --- |
| Long division (Knuth, algorithm D) with one 32-bit quotient limb for each step | `mini_bn.cpp` | `BN_mod_mul` 31 times faster |
| `BN_mod_mul`, `BN_mod_add`, `BN_mod_sub` and the new `BN_mod_mul_word` use stack buffers, not `BIGNUM` temporaries | `mini_bn.cpp` | No allocation in a field operation |
| `bn_usub` works in place | `mini_bn.cpp` | No temporary for `r = r - b` |
| Each `jpoint` keeps its scratch numbers; the new coordinates are swapped in, not copied | `mini_ec.cpp` | No allocation in the point loop. EC point mul 1.3 to 1.4 times faster |
| 64-bit limb kernels: multiplication and long division with a 64 x 64 = 128 bit multiplication | `bn_kernels_mul64.cpp`, `wide_mul.h` | `BN_mod_mul` 2.7 times faster on 64-bit processors |
| Division steps use a reciprocal (Moeller and Granlund), not a division instruction | `bn_kernels_mul64.cpp` | One 128 / 64 bit division for each long division, not one for each step. ARM64 has no such instruction |

## Processor-specific code

`wide_mul.h` selects the 64 x 64 = 128 bit multiplication for each compiler:

| Compiler and processor | Multiplication | Division (one for each long division) |
| --- | --- | --- |
| GCC or clang, x86-64 | `unsigned __int128` (`MUL`) | `DIVQ` (inline assembly) |
| GCC or clang, ARM64, PowerPC64, RISC-V 64 | `unsigned __int128` (`UMULH`, `MULHDU`, `MULHU`) | Two 64 / 64 bit divisions (Hacker's Delight, `divlu`) |
| MSVC, x64 | `_umul128` | `_udiv128` |
| MSVC or clang-cl, ARM64 | `__umulh` or `unsigned __int128` | Two 64 / 64 bit divisions (`divlu`) |
| 32-bit processors | Four 32-bit multiplications | Not used: the 32-bit kernels apply |

`div128` does not use the 128-bit division of the compiler, because the MSVC and clang-cl run time libraries do not have it (`__udivti3`). The selection is at compile time. All 64-bit processors have the instruction, so a runtime check is not necessary.

## Code that was examined and not added

| Candidate | Result of the measurement | Decision |
| --- | --- | --- |
| SHA-1 instructions (x86 SHA-NI, ARMv8 SHA1) | SHA-1 uses less than 1% of the time of a key generation. A key generation needs few hash attempts. | Not added. |
| ARM NEON or PowerPC AltiVec BN kernels | The carry chain of a limb multiplication does not divide into vector lanes. The compiler makes no vector code from it. | Not added. |
| AVX2 and SSE2 builds of the 32-bit kernels | The AVX2 kernel has the same speed as the scalar kernel (12 limbs: 77 ns and 80 ns). The 64-bit kernel takes 47 ns. | On 64-bit builds the dispatcher uses the 64-bit kernel for the multiplication. The AVX2 and SSE2 kernels stay for the 32-bit Windows build. Measure them on real hardware before you remove them. |
| Montgomery field arithmetic for the EC code | The remainder kernel uses about 45% of the time now. Montgomery multiplication can remove the division, but the EC code must then keep the coordinates in Montgomery form. | Not added in stage 16. It is a possible next step. |

## 16-bit MS-DOS program

### Profile

The 8086 has a 16 x 16 = 32 bit multiplication only. The profile (`tools/dosprof`) showed these hot spots:

| Hot spot | Cause |
| --- | --- |
| The limb kernels, 83% of a key generation | Each 32 x 32 bit limb product was a far call to `__muldi3`, the 64 x 64 bit multiplication of the compiler. |
| `json_object_find`, 13% of a validation | Each of the 9 fields of a BINK started its search at the top of `keys.json`. Each search skipped all of `"Products"` one character at a time. |
| `__udivdi3`, 44% of a confirmation ID | `Field::inv` divided 64-bit numbers for each step of the Euclidean algorithm. |

### Changes

| Change | File | Result |
| --- | --- | --- |
| 16-bit limb kernels for multiplication, long division and Montgomery multiplication. One template (`bnlimbs`) makes the 16-bit, 32-bit and 64-bit kernels | `bn_limbs.h`, `bn_kernels_mul16.cpp` | One `MUL` instruction for each limb pair. The 64-bit kernel code is now the same template. |
| 8086 assembly for the two inner rows (multiply and add, multiply and subtract) | `bn_kernels_mul16.cpp` | 9 instructions for each limb, not about 25. clang made the carries with branches. |
| `mul32x32` with four 16 x 16 bit multiplications | `wide_mul.h` | `mul128` and the confirmation ID arithmetic do not call `__muldi3`. |
| Find the BINK object and the "Activation" entry one time | `keysfile.cpp` | 2 searches from the top, not 9. |
| Binary inverse (`Field::invBinary`) | `confid_math.cpp` | No 64-bit division. Only for 16-bit processors: it is 2 times slower on x86-64 and about 20% slower on x86. |
| The 32-bit kernels (portable, SSE2, AVX2) and the 32-bit long division also use the template. The division uses a reciprocal, as the 64-bit kernel does | `bn_kernels.inc.cpp`, `mini_bn.cpp` | Less code. On x86 (32-bit) `BN_mod_mul` is about 1.25 times faster. |

### Results

DOSBox, `core=normal`, `cycles=fixed 50000`, large model. The profiler counts its samples at 1165 Hz of emulated time, so the values do not change between runs. A smaller value is faster.

| Command | Before | After | Speedup |
| --- | --- | --- | --- |
| `-b 2C -V` (BINK1998 validate) | 2892 | 703 | 4.1 |
| `-b 5A -V` (BINK2002 validate) | 9806 | 2378 | 4.1 |
| `-i` (Windows confirmation ID) | 2108 | 905 | 2.3 |
| `-b 2C -c 365 -n 8` (8 BINK1998 keys) | 125326 | 29909 | 4.2 |
| `-b 5A -n 8` (8 BINK2002 keys) | 289287 | 66605 | 4.3 |

The key generation values change with the random numbers. The other values do not change.

`umskt_bench` on the same Xeon, before and after. The value is the smallest of 3 runs (time for each operation):

| Workload | x86 (`-m32`) before | x86 (`-m32`) after | x86-64 before | x86-64 after |
| --- | --- | --- | --- | --- |
| `BN_mod_mul` 384-bit | 0.66 µs | 0.53 µs | 0.21 µs | 0.20 µs |
| `BN_mod_mul` 512-bit | 0.99 µs | 0.78 µs | 0.31 µs | 0.29 µs |
| BINK1998 generate | 3.87 ms | 3.25 ms | 1.42 ms | 1.30 ms |
| BINK2002 generate | 7.78 ms | 6.32 ms | 2.85 ms | 2.65 ms |
| BINK2002 validate | 2.73 ms | 2.30 ms | 1.08 ms | 1.02 ms |
| Confirmation ID (Windows) | 715 µs | 692 µs | 244 µs | 241 µs |

The x86-64 differences are smaller than the variation between runs (about 5%). The x86 code is about 1.2 times faster.

### Code that was examined and not added

| Candidate | Result of the measurement | Decision |
| --- | --- | --- |
| Inline assembly for one limb (`mac`, `msub`) | The compiler put the operands in memory. A validation was 2% faster. | Replaced by the assembly rows. |
| Pointer loops in the C kernels | 1% slower on the 8086. | Not added. |
| Euclidean inverse with subtraction for quotients 1 to 3 | 25% slower on x86-64. | Not added. |
| `mul64lo` (64-bit product without `__muldi3`) in `Field::mul` | No change on the 8086. | Not added. |
