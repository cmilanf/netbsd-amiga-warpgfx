#!/usr/bin/env python3
#
# Copyright (c) 2026 Carlos Milán Figueredo
# with assistance from Kiro and Anthropic Claude Opus 5.5
# SPDX-License-Identifier: BSD-2-Clause
#
"""Extract the video PLL DRP tables that csgfx.card computes.

Since Warp firmware 3076 the RTG driver sets the pixel clock itself by
reprogramming the FPGA's video PLL (a Xilinx 7-series MMCM) through its
dynamic reconfiguration port (DRP).  csgfx.card 30.76 turns a pixel clock
into a divider configuration (ResolvePixelClock) and then into a list of
23 (DRP address, keep mask, value) records.

This maintainer tool runs those routines of a local, unmodified copy of
csgfx.card in a 68040 emulator and prints the records as C initialisers
for sys/arch/amiga/dev/warpgfxreg.h and diag/warpdiag.h.  The AmigaOS
driver itself is not part of this repository; keep your copy under
amigaos_driver/ (ignored by git).

Requirements: Python 3.9+, unicorn >= 2.0 (pip install unicorn).

Usage:
  scripts/extract-csgfx-drp.py [--card PATH] [--routines ADDR,...] HZ...

The default routine addresses are those of csgfx.card 30.76 (Nov 23 2026,
16128 bytes); --routines overrides them for another build, as
RESOLVE,TABLE,FREQ,TABLE_BSS (hex offsets into code hunk 0 and the BSS hunk).
"""

import argparse
import hashlib
import struct
import sys

try:
    from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
    from unicorn.m68k_const import (UC_CPU_M68K_M68040, UC_M68K_REG_A4,
                                    UC_M68K_REG_A7, UC_M68K_REG_D0)
except ImportError:
    sys.exit('extract-csgfx-drp.py: needs the unicorn Python module '
             '(pip install unicorn)')

# Routine offsets of csgfx.card 30.76 in code hunk 0 and the BSS hunk.
DEFAULT_ROUTINES = {
    'resolve': 0x2f3c,      # (hz, cfg *) -> achieved hz; cfg = D, O, M*8
    'table': 0x30e8,        # (cfg *, table *) -> 0 on success
    'freq': 0x2e94,         # (cfg *) -> hz
    'table_bss': 0x1a0,     # BSS offset of the 23-record table
}
DRP_RECORDS = 23

SEG_BASE = 0x100000
SEG_STRIDE = 0x10000
EXEC = 0x200000
STACK = 0x300000
HALT = 0x0f0000
CFG = 0x500000


def parse_hunks(data):
    pos = 0

    def u32():
        nonlocal pos
        v = struct.unpack_from('>I', data, pos)[0]
        pos += 4
        return v

    if u32() != 0x3f3:
        raise SystemExit('not an AmigaOS load file')
    while u32():
        pass
    u32()
    first, last = u32(), u32()
    sizes = [u32() & 0x3fffffff for _ in range(last - first + 1)]
    segs = []
    cur = None
    while pos < len(data):
        kind = u32() & 0x3fffffff
        if kind in (0x3e9, 0x3ea):
            n = u32()
            cur = {'data': data[pos:pos + 4 * n], 'relocs': {}}
            pos += 4 * n
            segs.append(cur)
        elif kind == 0x3eb:
            u32()
            cur = {'data': b'', 'relocs': {}}
            segs.append(cur)
        elif kind == 0x3ec:
            while True:
                n = u32()
                if n == 0:
                    break
                target = u32()
                for _ in range(n):
                    cur['relocs'][u32()] = target
        elif kind == 0x3f2:
            pass
        else:
            raise SystemExit('unsupported hunk type 0x%x' % kind)
    return segs, sizes


class Card:
    def __init__(self, data):
        segs, sizes = parse_hunks(data)
        uc = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        uc.ctl_set_cpu_model(UC_CPU_M68K_M68040)
        uc.mem_map(0, 0x800000)
        self.bases = [SEG_BASE + i * SEG_STRIDE for i in range(len(segs))]
        for i, seg in enumerate(segs):
            if sizes[i] * 4 > SEG_STRIDE:
                raise SystemExit('hunk %d is too large' % i)
            image = bytearray(seg['data'])
            for off, target in seg['relocs'].items():
                value = struct.unpack_from('>I', image, off)[0]
                struct.pack_into('>I', image, off, value + self.bases[target])
            uc.mem_write(self.bases[i], bytes(image))
        # Every exec.library vector returns at once (Forbid/Permit).
        uc.mem_write(EXEC - 0x1000, b'\x4e\x75' * 0x800)
        uc.mem_write(HALT, b'\x4e\x71' * 4)
        uc.mem_write(self.bases[1] + 0xc, struct.pack('>I', EXEC))
        self.uc = uc
        self.nsegs = len(segs)

    def call(self, offset, *args):
        sp = STACK
        for arg in reversed(args):
            sp -= 4
            self.uc.mem_write(sp, struct.pack('>I', arg & 0xffffffff))
        sp -= 4
        self.uc.mem_write(sp, struct.pack('>I', HALT))
        self.uc.reg_write(UC_M68K_REG_A7, sp)
        self.uc.reg_write(UC_M68K_REG_A4, self.bases[1] + 0x7ffe)
        self.uc.emu_start(self.bases[0] + offset, HALT, count=5000000)
        return self.uc.reg_read(UC_M68K_REG_D0)

    def read(self, addr, n):
        return bytes(self.uc.mem_read(addr, n))


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--card', default='amigaos_driver/csgfx.card')
    ap.add_argument('--routines')
    ap.add_argument('hz', nargs='+', type=int)
    opts = ap.parse_args()

    routines = dict(DEFAULT_ROUTINES)
    if opts.routines:
        parts = [int(x, 16) for x in opts.routines.split(',')]
        if len(parts) != 4:
            ap.error('--routines takes RESOLVE,TABLE,FREQ,TABLE_BSS')
        routines = dict(zip(('resolve', 'table', 'freq', 'table_bss'),
                            parts))

    data = open(opts.card, 'rb').read()
    print('/* %s, sha256 %s */' % (opts.card.rsplit('/', 1)[-1],
                                   hashlib.sha256(data).hexdigest()))
    card = Card(data)
    table = card.bases[card.nsegs - 1] + routines['table_bss']
    for hz in opts.hz:
        achieved = card.call(routines['resolve'], hz, CFG)
        cfg = card.read(CFG, 4)
        if card.call(routines['table'], CFG, table) != 0:
            raise SystemExit('%d Hz: configuration out of range' % hz)
        recs = card.read(table, DRP_RECORDS * 6)
        if card.call(routines['freq'], CFG) != achieved:
            raise SystemExit('%d Hz: inconsistent frequency' % hz)
        div, out, mult8 = cfg[0], cfg[1], struct.unpack('>H', cfg[2:])[0]
        print('/* %u Hz requested, %u Hz programmed: '
              'D %u, M %u.%03u, O %u */' % (hz, achieved, div, mult8 // 8,
                                            (mult8 % 8) * 125, out))
        print('#define WARPGFX_DRP_%u \\' % hz)
        lines = []
        for i in range(DRP_RECORDS):
            addr, mask, value = struct.unpack_from('>HHH', recs, i * 6)
            lines.append('{ 0x%02x, 0x%04x, 0x%04x }' % (addr, mask, value))
        for i in range(0, DRP_RECORDS, 2):
            sep = ', \\' if i + 2 < DRP_RECORDS else ''
            print('\t' + ', '.join(lines[i:i + 2]) + sep)
        print()


if __name__ == '__main__':
    main()
