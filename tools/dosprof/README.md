# dosprof: sampling profiler for the 16-bit MS-DOS program

dosprof finds the slow functions of the 16-bit MS-DOS program. It is not for releases.

## How it works

1. A constructor sets the timer (IRQ 0) to 1165 Hz and installs a handler.
2. For each tick, the handler records the interrupted address in a counter for each 16 bytes of the program.
3. At exit, the program writes the counters to `PROF.BIN`.
4. `dosprof.py` gives the counters to the symbols of the linker map.

## Procedure

1. Configure and build with the profiler:

   ```sh
   cmake -S . -B build-dos16-prof -DCMAKE_BUILD_TYPE=Release \
         -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/clang-retro-dos16.cmake \
         -DUMSKT_DOS16_PROFILE=ON
   cmake --build build-dos16-prof
   ```

   The build writes the map to `build-dos16-prof/umskt.map`.

2. Copy `umskt.exe` to a DOSBox folder. In the `[cpu]` section of the DOSBox configuration, set `core=normal` and `cycles=fixed 50000`.

3. Run one command, for example `UMSKT.EXE -b 2C -V <key>`. The program writes `PROF.BIN` in the current folder.

4. Show the profile:

   ```sh
   python3 tools/dosprof/dosprof.py build-dos16-prof/umskt.map PROF.BIN 25
   ```

   Put `llvm-cxxfilt` of clang-retro on the `PATH` to see C++ names.

## Compare two builds

With a fixed cycle count, the number of samples is the emulated time of the command. The number does not change between runs of a command that has no random numbers, such as a validation (`-V`) or a confirmation ID (`-i`). Compare the totals of two builds to measure a change. A smaller total is faster.

## Limits

* Only the 16-bit target (`clang-retro-dos16.cmake`). CMake shows a warning for other targets and does not add the profiler.
* The counters cover the first 256 KiB of the program. The first line of the output shows the samples outside the program, for example in DOS or the BIOS.
* The profiler records the function that has the address, not the functions that called it.
