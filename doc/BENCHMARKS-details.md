# Benchmarks: details

This document gives the profile results of stage 16 and the decisions about processor-specific code. For the procedure, refer to [BENCHMARKS.md](BENCHMARKS.md).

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
