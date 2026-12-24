#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# ///
"""What every GE7 routine of a microcode build reads and writes, and what every HQ2 slot therefore does.

  ge7-effects.py GE7.BIN HQ2.BIN [--page OUT.md] [--slot N ...]

A straight-line routine (no branch, call or return before its stall) is run on ge7-step.py's data-path
model with symbolic input words, under every reading of the selects the known answers leave open; an
effect is printed as a value only when all readings give the same one. Any other routine is summarised
from its words: the RE3 addresses, the state words, the calls and the flag lines.
"""
import argparse, re, sys, types
from pathlib import Path

HERE = Path(__file__).resolve().parent


def module(name, file):
    m = types.ModuleType(name)
    m.__file__ = str(HERE / file)
    exec(compile((HERE / file).read_text().replace('\nmain()\n', '\n'), file, 'exec'), m.__dict__)
    return m


G, HS = module('ge7step', 'ge7-step.py'), module('hq2slots', 'hq2-slots.py')
F = G.field

# Field values the data-path model implements, or the idle value (DSEL 2); any other value on a path is reported.
MODELLED = (('ALUA', 65, 3, {0, 1, 3, 4, 5, 6, 7}), ('ALUB', 68, 3, {0, 1, 3, 4, 6, 7}), ('MPYA', 59, 3, {0, 1, 3, 6}),
            ('MPYB', 62, 3, {0, 1, 3, 4, 5, 6}), ('REGFDEST', 86, 2, {0, 3}), ('RAM0DEST', 74, 3, {0, 3}),
            ('RAM1DEST', 77, 3, {0, 1}), ('RAM2DEST', 80, 3, {0}), ('MISCSRC', 83, 1, {0}), ('DSEL', 88, 2, {2}),
            ('REGSEL', 72, 1, {0}), ('REGE', 16, 4, {0}))


class S(str):
    """A value that depends on something the routine reads."""


def show(v):
    return str(v) if isinstance(v, S) else '%#x' % v


def sym(fmt, *a):
    s = fmt % tuple(show(x) for x in a)
    return S(s if len(s) <= 90 else '(long expression)')


_alu, _mult, _s32 = G.alu, G.mult, G.S32
NOFLAGS = dict(zero=False, neg=False, pas=False, eq=False, mzero=False, mneg=False)
PASS = {'IPASSA': 0, 'FPASSA': 0, 'MPASSA': 0, 'IPASSB': 1, 'FPASSB': 1, 'MPASSB': 1}


def alu(fn, a, b, cnt=0):
    if not (isinstance(a, S) or isinstance(b, S)):
        return _alu(fn, a, b, cnt)
    n = G.ALU.get(fn, 'alu%d' % fn)
    if n in PASS:
        return (a, b)[PASS[n]], dict(NOFLAGS)
    return (sym(n + '(%s)', a) if n[1:] in ('NEGA', 'ABSA', 'OTA', 'LOATA', 'IXA') else
            sym(n + '(%s)', b) if n[1:] in ('NEGB', 'ABSB', 'LOATB', 'IXB') else
            sym(n + '(%s, %s)', a, b)), dict(NOFLAGS)


def mult(op, a, b):
    if op >= 2:
        return (a, b)[op - 2], {}
    if not (isinstance(a, S) or isinstance(b, S)):
        return _mult(op, a, b)
    return sym(('IMPY', 'FMPY')[op] + '(%s, %s)', a, b), {}


G.alu, G.mult, G.S32 = alu, mult, lambda v: 0 if isinstance(v, S) else _s32(v)


class Inputs(dict):
    def __init__(self, fmt):
        super().__init__()
        self.fmt = fmt

    def get(self, k, default=None):
        if k in self:
            return self[k]
        return S(self.fmt % k)


class Symbolic(G.Engine):
    @staticmethod
    def rom(sel, rb):
        return sym('rom%d(%%s)' % sel, rb) if isinstance(rb, S) else G.Engine.rom(sel, rb)


# Values that depend on the bus or on the pipeline as the previous routine left it are not stated.
UNFIXED = re.compile(r'\b(?:bus|before2?m?|held)\b')
# The reading ge7-step.py defaults to, and each open select's other readings, flipped one at a time.
BASE = dict(ADVANCE=False, REGALU=False, HELD=False, ZERO4=False, MPYB6='alu')
SWITCHES = (('the address pointer rule', dict(ADVANCE=True)), ('the register write source', dict(REGALU=True)),
            ('source select 4', dict(HELD=True)), ('source select 4', dict(ZERO4=True)),
            ('multiplier select 6', dict(MPYB6='mult')))


def run(M, K, start, reading):
    e = type('R', (Symbolic,), dict(BASE, **reading))(M, K, bus=S('bus'))
    e.ram0, e.ram1, e.state = Inputs('in%d'), Inputs('ram1[%#x]'), Inputs('state[%#x]')
    e.regs = [S('r%d' % i) for i in range(16)]
    e.held = S('held')
    e.hist = [(S('before2'), dict(NOFLAGS), S('before2m')), (S('before'), dict(NOFLAGS), S('beforem'))]
    e.alus = [S('before2'), S('before')]
    e.run(start, 2000)
    got = {}
    for _, a, v in e.re:
        got.setdefault(('RE3', a), []).append(show(v))
    for _, a, v in e.stores:
        got.setdefault(('state', a), []).append(show(v))
    for k, v in e.ram0.items():
        got[('input', k)] = [show(v)]
    return {k: ', '.join(v) for k, v in got.items()}


def evaluate(M, K, start):
    """(input slots the values use, {(what, address): (value under BASE, names of the selects whose reading changes it)})."""
    base = run(M, K, start, {})
    effects = {k: (v, []) for k, v in base.items()}
    for name, flip in SWITCHES:
        other = run(M, K, start, flip)
        for k in set(base) | set(other):
            if base.get(k) != other.get(k):
                why = effects.setdefault(k, (None, []))[1]
                if name not in why:
                    why.append(name)
    inputs = {int(i) for v, _ in effects.values() if v for i in re.findall(r'\bin(\d+)', v)}
    return sorted(inputs), effects


def routine(M, start):
    """Facts read off the words reachable from start, following branches and calls, ending each path at its stall or return."""
    f = dict(words=0, straight=True, re=set(), state=set(), calls=set(), lines=set(), unknown=set(), gap=False)
    seen, todo = set(), [start]
    while todo:
        a = todo.pop()
        while a not in seen:
            if a not in M:
                f['gap'] = True
                break
            seen.add(a)
            w, d = M[a], G.dec(M[a])
            c, ctl = d['cond'], d['ctl']
            for n, lo, width, ok in MODELLED:
                if F(w, lo, width) not in ok:
                    f['unknown'].add('%s %d' % (n, F(w, lo, width)))
            if d['alu'] not in G.ALU:
                f['unknown'].add('ALU function %d' % d['alu'])
            if ctl in (0x34, 0x35):
                f['unknown'].add('control %#x' % ctl)
            if c >= 11:
                f['unknown'].add('condition %d' % c)
            if d['re'] is not None:
                f['re'].add(d['re'])
            if ctl in G.ADDR and d['tgt']:
                f['state'].add(d['tgt'])
            if c == 10 and not d['tgt']:
                seen.add(a + 1)
                break
            if c == 9:                                  # return, with one delay word
                f['straight'] = False
                seen.add(a + 1)
                break
            if 1 <= c <= 8:
                f['straight'] = False
                if c in (2, 4, 6, 8):
                    f['calls'].add(d['tgt'])
                else:
                    todo.append(d['tgt'])
                if c in (3, 4, 7, 8):
                    f['lines'].add(F(w, 51, 8))
                if c in (1, 5):
                    break
            a += 1
    f['words'], f['span'] = len(seen), (min(seen, default=start), max(seen, default=start))
    return f


def hexes(values):
    return ', '.join('%#x' % v for v in sorted(values)) or 'none'


def describe(M, K, start):
    """(one sentence per fact about the routine at start, True when every effect is stated)."""
    f = routine(M, start)
    where = 'read from `ge7.bin` microstore address %#x to %#x' % f['span']
    if f['straight'] and not f['gap']:
        inputs, effects = evaluate(M, K, start)
        stated, open_, why = [], [], set()
        for (w, at), (v, readings) in effects.items():
            if v is None or '(long' in v or UNFIXED.search(v):
                open_.append('%s %#x' % (w, at))
            else:
                stated.append('%s %#x = %s' % (w, at, v))
            why |= set(readings)
        out = ['straight line of %d words' % f['words'], 'the values written use input slots %s' % hexes(inputs),
               'writes ' + '; '.join(stated) if stated else 'writes no value that can be shown' if effects else 'writes nothing']
        if open_:
            out.append('the value written to %s is unknown' % ', '.join(open_))
        if why:
            out.append('the effect of %s is unknown, and these values depend on it' % ', '.join(sorted(why)))
        done = not open_ and not why
    else:
        out = ['%d words reachable without following calls' % f['words'], 'RE3 addresses written: %s' % hexes(f['re']),
               'state words named: %s' % hexes(f['state']), 'routines called: %s' % (', '.join(map(str, sorted(f['calls']))) or 'none'),
               'flag lines tested: %s' % hexes(f['lines']), 'the effect of the branches and calls is unknown']
        done = False
    if f['unknown']:
        out.append('the effect of %s is unknown' % ', '.join(sorted(f['unknown'])))
        done = False
    return [where] + out, done


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('ge7')
    ap.add_argument('hq2')
    ap.add_argument('--page')
    ap.add_argument('--check', action='store_true', help='check the results against facts established another way')
    ap.add_argument('--slot', type=int, action='append')
    a = ap.parse_args()
    data = Path(a.ge7).read_bytes()
    M, K = G.load(data), G.constants(data)
    slots = HS.rows(HS.load(a.hq2))
    facts = {s: describe(M, K, s) for s in sorted({ge for *_, end, ge in slots.values() if end == 'ge'})}
    if a.check:
        sys.exit(check(M, K, slots))
    if a.page:
        Path(a.page).write_text(page(slots, facts))
    if a.slot:
        for n in a.slot:
            words, _, end, ge = slots[n]
            print('slot %d: %d operand words, %s' % (n, words, 'GE7 %d: %s' % (ge, '; '.join(facts[ge][0])) if end == 'ge' else 'starts no routine'))
    print('%d routines, %d with every effect stated; %d slots, %d fully stated' % (
        len(facts), sum(d for _, d in facts.values()), len(slots),
        sum(end != 'ge' or facts[ge][1] for *_, end, ge in slots.values())))


def check(M, K, slots):
    """Positive controls: a straight-line routine's values use no more input slots than the operand count of the
    `hq2.bin` walk that starts it, and routines with a documented effect give it."""
    over, exact, total = [], 0, 0
    for n, (words, cond, end, ge) in sorted(slots.items()):
        if end == 'ge' and not cond and routine(M, ge)['straight']:
            total += 1
            used = len(evaluate(M, K, ge)[0])
            exact += used == words
            if used > words:
                over.append(n)
    print('of %d straight-line slots, %d use as many input slots as the walk reads operand words and %d use more: %s'
          % (total, exact, len(over), over))
    bad = 0
    for ge, key, want in ((1607, ('RE3', 0x62), 'in0'), (33617, ('RE3', 0x69), 'in0'), (35979, ('state', 0x1d), 'bus')):
        got = evaluate(M, K, ge)[1].get(key, (None,))[0]
        print('%s GE7 %d %s %#x = %s' % ('ok  ' if got == want else 'FAIL', ge, key[0], key[1], got))
        bad += got != want
    return bad


def sentence(parts):
    return ''.join('%s. ' % (t if t.startswith(('in', 'state')) else t[0].upper() + t[1:]) for t in parts).strip()


def page(slots, facts):
    out = ['# What each HQ2 slot and GE7 routine reads and writes', '',
           'Written by `tools/ge7-effects.py ucode/ge7.bin ucode/hq2.bin --page` from the IRIX 6.5 images; do not edit.',
           'Field meanings and their ratings are in [the GE7 microword](microcode.md#the-ge7-microword).',
           '`in0` is input slot 0, `state[x]` a state word as it was on entry. Every value is inferred: it rests on the',
           'data-path model, with each open select reading flipped in turn to see which values depend on it.', '',
           '## Slots', '', '| Slot | What `hq2.bin` and `ge7.bin` show | Grade |', '|---|---|---|']
    starts = {}
    for n, (words, cond, end, ge) in sorted(slots.items()):
        text = ['%d operand words' % words]
        if end == 'ge':
            starts.setdefault(ge, []).append(n)
            text += ['`hq2.bin` starts GE7 routine %d, listed below' % ge]
            text += [t for t in facts[ge][0] if 'unknown' in t or t.startswith(('read from', 'writes', 'RE3', 'state words'))]
        else:
            continue
        if cond:
            text.append('the branch condition in the walk is unknown')
        out.append('| %d | %s | inferred |' % (n, sentence(text)))
    out += ['', '## Routines', '', '| Routine | What `ge7.bin` shows | Grade |', '|---|---|---|']
    for ge, (text, _) in sorted(facts.items()):
        out.append('| %d | %s | inferred |' % (ge, sentence(['started by `hq2.bin` slots %s' % ', '.join(map(str, starts[ge]))] + text)))
    return '\n'.join(out) + '\n'


if __name__ == '__main__':
    main()
