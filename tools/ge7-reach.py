#!/usr/bin/env python3
"""RE3 addresses a GE7 routine can write: the union over every branch outcome until a stall, a gap or a revisit.

  ge7-reach.py IMG START [START ...]      one line per start: the RE3 addresses in the order first reached
  ge7-reach.py IMG --slots TABLE.md       the same for every 6.5 GE7 start in platforms/express/hq2-slot-table.md
  ge7-reach.py IMG --writers ADDR [ADDR]  every microstore address that writes the RE3 address
  ge7-reach.py IMG --selftest             checks the 6.5 base ge7.bin (085d9e92...) against the lists quoted in platforms/express

Over-approximates: conditions 2, 3, 4, 6, 7 and 8 are followed both ways, 5 is a plain jump and 1 a jump whose next word still runs, so it lists what a routine can write, not what one run writes.
Conditions 2, 6 and 8 are calls that return (platforms/express/microcode.md, "Calls and returns"), which supersedes the old rule that 2 and 6 never branch; the walk does not model the return.
"""
import sys, re
from pathlib import Path

src = (Path(__file__).with_name('ge7-step.py')).read_text().replace('\nmain()\n', '\n')
G = {'__file__': str(Path(__file__).with_name('ge7-step.py'))}
exec(compile(src, 'ge7-step', 'exec'), G)
load, dec = G['load'], G['dec']

def reach(M, start, limit=4000):
    seen, order, work = set(), [], [start]
    while work:
        a = work.pop()
        while a in M and a not in seen and len(seen) < limit:
            seen.add(a); d = dec(M[a])
            if d['re'] is not None and d['re'] not in order: order.append(d['re'])
            if d['cond'] == 10 and not d['tgt']:
                a += 1                      # the word after the stall carries the closing write
                if a in M and a not in seen:
                    seen.add(a); r = dec(M[a])['re']
                    if r is not None and r not in order: order.append(r)
                break
            if d['cond'] == 5: a = d['tgt']; continue          # an unconditional jump
            if 1 <= d['cond'] <= 8: work.append(d['tgt'])
            if d['cond'] == 1:                                # a jump whose next word still runs (one-word delay, inferred)
                if a + 1 in M and a + 1 not in seen:
                    seen.add(a + 1); r = dec(M[a + 1])['re']
                    if r is not None and r not in order: order.append(r)
                a = d['tgt']; continue
            a += 1
    return order, seen

WANT = {2720: [0x63], 2736: [0x63], 33545: [0x63], 33603: [0x62], 32514: [0x08, 0x00, 0x21, 0x22, 0x5f, 0x20],
        33026: [0x00, 0x08, 0x21, 0x23, 0x24, 0x25, 0x5f, 0x20], 2743: [], 2753: [], 33552: [0x60, 0x6b, 0x63, 0x40, 0x41, 0x42]}

def main():
    img = Path(sys.argv[1]).read_bytes(); M = load(img); args = sys.argv[2:]
    if args == ['--selftest']:
        bad = [(s, reach(M, s)[0]) for s, w in WANT.items() if reach(M, s)[0] != w]
        for s, got in bad: print('FAIL %d: %s' % (s, ' '.join('%02x' % x for x in got)))
        print('ok' if not bad else 'FAILED'); sys.exit(bool(bad))
    if args and args[0] == '--writers':
        want = {int(x, 0) for x in args[1:]}
        for a in sorted(M):
            d = dec(M[a])
            if d['re'] in want: print('%d writes %#x' % (a, d['re']))
        return
    if args and args[0] == '--slots':
        rows = []
        for l in Path(args[1]).read_text().splitlines():
            m = re.match(r'\| (\d+) \| `\+0x[0-9a-f]+` \| [^|]+\| [^|]+\| [^|]+\| [^|]+\| ([^|]+)\| (\d+) \|', l)
            if m: rows.append((int(m.group(1)), int(m.group(3))))
        for slot, st in rows:
            o, s = reach(M, st); print('slot %d ge7 %d: %s (%d words)' % (slot, st, ' '.join('%02x' % x for x in o), len(s)))
        return
    for st in map(int, args):
        o, s = reach(M, st); print('ge7 %d: %s (%d words)' % (st, ' '.join('%02x' % x for x in o), len(s)))
main()
