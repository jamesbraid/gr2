#!/usr/bin/env python3
"""Writes the HQ2 and GE7 microcode tables that the inventory config's ucode sources read.
Names are NetBSD's console token names, the only names a public source gives these routines.
"""
import argparse
import importlib.util
import os
import sys

CONSOLE = {401: 'INIT', 402: 'COLOR', 403: 'FINISH', 404: 'PNT2I', 405: 'RECTI2D', 406: 'CMOV2I', 407: 'LINE2I',
           408: 'DRAWCHAR', 409: 'RECTCOPY'}


def main(argv):
    p = argparse.ArgumentParser(
        description=__doc__,
        epilog='hq2_slots.tsv has one row per FIFO slot with a first-level HQ2 word; ge7_routines.tsv has one per '
               'GE7 routine an HQ2 walk starts.')
    p.add_argument('hq2_slots_py',
                   help='tools/hq2-slots.py, whose walk this reuses (an argument, so the key covers it)')
    p.add_argument('hq2_bin')
    p.add_argument('ge7_bin')
    p.add_argument('outdir')
    args = p.parse_args(argv)
    hq2_slots, hq2_bin, ge7_bin, out = args.hq2_slots_py, args.hq2_bin, args.ge7_bin, args.outdir
    spec = importlib.util.spec_from_file_location('hq2_slots', hq2_slots)
    hs = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(hs)
    hq2 = hs.rows(hs.load(hq2_bin))
    ge7 = hs.load(ge7_bin)
    starts = {}
    for slot, (words, cond, ended, ge) in sorted(hq2.items()):
        if ended == 'ge':
            starts.setdefault(ge, []).append(slot)
    with open(os.path.join(out, 'hq2_slots.tsv'), 'w') as f:
        f.write('slot\tname\twords\tge7\tconditional\n')
        for slot, (words, cond, ended, ge) in sorted(hq2.items()):
            f.write('%d\t%s\t%d\t%s\t%s\n' % (slot, CONSOLE.get(slot, ''), words,
                                              ge if ended == 'ge' else 'ends', 'yes' if cond else 'no'))
    with open(os.path.join(out, 'ge7_routines.tsv'), 'w') as f:
        f.write('address\tname\tslots\trecord\n')
        for ge, slots in sorted(starts.items()):
            name = next((CONSOLE[s] for s in slots if s in CONSOLE), '')
            f.write('%d\t%s\t%s\t%s\n' % (ge, name, ','.join(map(str, slots)), 'yes' if ge in ge7 else 'no'))


if __name__ == '__main__':
    main(sys.argv[1:])
