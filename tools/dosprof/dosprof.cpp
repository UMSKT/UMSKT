/* This file is a part of the UMSKT Project.
 *
 * Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Sampling profiler for the 16-bit MS-DOS program (UMSKT_DOS16_PROFILE).
 * Not for releases. Refer to tools/dosprof/README.md.
 *
 * A constructor sets the timer (IRQ 0) to DOSPROF_RATE times the BIOS rate
 * and installs a handler. For each tick the handler adds 1 to the counter
 * of the 16-byte block that has the interrupted CS:IP. At exit the program
 * writes the counters to PROF.BIN, and dosprof.py gives them to the symbols
 * of the linker map.
 *
 * PROF.BIN: DOSPROF_BLOCKS little-endian 16-bit counters, then a 32-bit
 * count of the samples outside the program. Block i is the addresses
 * 16 * i to 16 * i + 15 from the start of the load module, the same
 * addresses as in the map (segment * 16 + offset).
 */

#include <dos.h>
#include <i86.h>
#include <stdio.h>
#include <stdlib.h>

/** The number of 16-byte blocks: 256 KiB of program. */
#define DOSPROF_BLOCKS 16384u
/** The timer rate, as a multiple of the BIOS rate (18.2 Hz): 1165 Hz. */
#define DOSPROF_RATE 64u

static void(__interrupt __far *g_oldTimer)();
static unsigned __far g_blocks[DOSPROF_BLOCKS];
static unsigned g_loadSegment;
static unsigned g_tick;
static unsigned long g_outside;

/**
 * Timer interrupt handler: count the interrupted address. Each
 * DOSPROF_RATE ticks it calls the BIOS handler, so the time of day stays
 * correct.
 *
 * @param r The registers of the interrupted code.
 */
static void __interrupt __far dosprof_tick(union INTPACK r) {
    unsigned long address = ((unsigned long)r.w.cs << 4) + r.w.ip - ((unsigned long)g_loadSegment << 4);
    unsigned long block = address >> 4;
    if (block < DOSPROF_BLOCKS) {
        g_blocks[(unsigned)block]++;
    } else {
        g_outside++;
    }
    if (++g_tick >= DOSPROF_RATE) {
        g_tick = 0;
        _chain_intr(g_oldTimer);
    }
    outportb(0x20, 0x20);
}

/**
 * Set the timer rate.
 *
 * @param divisor The divisor of the 1.193 MHz clock. 0 is 65536 (18.2 Hz).
 */
static void dosprof_set_rate(unsigned divisor) {
    outportb(0x43, 0x36);
    outportb(0x40, (unsigned char)(divisor & 0xFF));
    outportb(0x40, (unsigned char)(divisor >> 8));
}

/** Stop the samples, restore the timer and write PROF.BIN. */
static void dosprof_stop(void) {
    _disable();
    dosprof_set_rate(0);
    _dos_setvect(8, g_oldTimer);
    _enable();
    FILE *f = fopen("PROF.BIN", "wb");
    if (!f) {
        return;
    }
    for (unsigned i = 0; i < DOSPROF_BLOCKS; i++) {
        unsigned count = g_blocks[i];
        fwrite(&count, sizeof(count), 1, f);
    }
    fwrite(&g_outside, sizeof(g_outside), 1, f);
    fclose(f);
}

/** Start the samples before main. */
__attribute__((constructor)) static void dosprof_start(void) {
    g_loadSegment = _psp + 0x10;
    g_oldTimer = _dos_getvect(8);
    _disable();
    _dos_setvect(8, (void(__interrupt __far *)())dosprof_tick);
    dosprof_set_rate(65536ul / DOSPROF_RATE);
    _enable();
    atexit(dosprof_stop);
}
