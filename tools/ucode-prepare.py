#!/usr/bin/env python3
"""Write the microcode tables the inventory config's ucode sources read, from hq2.bin and ge7.bin.

  ucode-prepare.py HQ2_SLOTS_PY HQ2_BIN GE7_BIN OUTDIR

hq2_slots.tsv has one row per FIFO slot with a first-level HQ2 word, ge7_routines.tsv one per GE7 routine
an HQ2 walk starts. HQ2_SLOTS_PY is tools/hq2-slots.py, whose walk this reuses; it is an argument so that
the inventory key covers it. Names are NetBSD's console token names, the only names for these routines
that a public source gives.
"""
import importlib.util
import os
import sys

CONSOLE = {401: 'INIT', 402: 'COLOR', 403: 'FINISH', 404: 'PNT2I', 405: 'RECTI2D', 406: 'CMOV2I', 407: 'LINE2I',
           408: 'DRAWCHAR', 409: 'RECTCOPY'}


def main(argv):
    hq2_slots, hq2_bin, ge7_bin, out = argv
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
