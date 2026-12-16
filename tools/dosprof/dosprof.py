#!/usr/bin/env python3
# This file is a part of the UMSKT Project.
#
# Copyleft (C) 2019-2026 UMSKT Contributors (et.al.)
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Give the samples of PROF.BIN (tools/dosprof/dosprof.cpp) to the symbols
of the linker map, and show the functions with the most samples.

usage: dosprof.py umskt.map PROF.BIN [count]
"""
import bisect
import re
import shutil
import struct
import subprocess
import sys

BLOCKS = 16384


def read_symbols(path):
    """Read the symbols of a map file, sorted by address.

    :param path: The map file of the linker.
    :return: A list of (address, name).
    """
    symbols = []
    pattern = re.compile(r'^([0-9a-f]{4}):([0-9a-f]{4})[*+]?\s+(\S+)')
    with open(path, errors='replace') as f:
        for line in f:
            m = pattern.match(line)
            if m:
                symbols.append(((int(m.group(1), 16) << 4) + int(m.group(2), 16), m.group(3)))
    symbols.sort()
    return symbols


def demangle(names):
    """Demangle C++ names with llvm-cxxfilt, if it is on the PATH.

    :param names: The names from the map file.
    :return: The demangled names, in the same order.
    """
    tool = shutil.which('llvm-cxxfilt')
    if not tool or not names:
        return names
    out = subprocess.run([tool, '-_'], input='\n'.join(names), capture_output=True, text=True).stdout
    lines = out.split('\n')
    return lines[:len(names)] if len(lines) >= len(names) else names


def main():
    """Show the profile."""
    if len(sys.argv) < 3:
        print(__doc__)
        return 2
    symbols = read_symbols(sys.argv[1])
    data = open(sys.argv[2], 'rb').read()
    blocks = struct.unpack('<%dH' % BLOCKS, data[:2 * BLOCKS])
    outside = struct.unpack('<I', data[2 * BLOCKS:2 * BLOCKS + 4])[0]
    count = int(sys.argv[3]) if len(sys.argv) > 3 else 25
    addresses = [a for a, _ in symbols]
    totals = {}
    for block, samples in enumerate(blocks):
        if samples:
            i = bisect.bisect_right(addresses, block * 16 + 8) - 1
            name = symbols[i][1] if i >= 0 else '?'
            totals[name] = totals.get(name, 0) + samples
    total = sum(blocks) + outside
    print('samples %d (outside the program %d)' % (total, outside))
    names = sorted(totals, key=lambda n: -totals[n])[:count]
    for name, shown in zip(names, demangle(names)):
        print('%6.2f%%  %7d  %s' % (100.0 * totals[name] / max(total, 1), totals[name], shown))
    return 0


if __name__ == '__main__':
    sys.exit(main())
