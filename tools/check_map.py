"""Looks up every value of map/values.inc and map/globals.inc in the running game and prints what is there, so that you can see whether an address is right.
Only reads. Usage: python tools/check_map.py [part of a name...] [--all]   --all: also what looks fine"""
import ctypes, math, struct, sys
from ctypes import wintypes as w
from make_map import COUNT, HANDLE, HANDLES, LISTS, PLAYER, RIDERS, STRIDE, lone, places as named

TIMESTAMP = 1795803066 # beta21g
k = ctypes.WinDLL('kernel32', use_last_error=True)
k.OpenProcess.restype = w.HANDLE
k.ReadProcessMemory.argtypes = [w.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p]


class Entry(ctypes.Structure):
    _fields_ = [('size', w.DWORD), ('usage', w.DWORD), ('pid', w.DWORD), ('heap', ctypes.c_void_p), ('module', w.DWORD), ('threads', w.DWORD),
                ('parent', w.DWORD), ('priority', ctypes.c_long), ('flags', w.DWORD), ('name', ctypes.c_char * 260)]


class Module(ctypes.Structure):
    _fields_ = [('size', w.DWORD), ('id', w.DWORD), ('pid', w.DWORD), ('usage', w.DWORD), ('usage2', w.DWORD), ('base', ctypes.c_void_p),
                ('length', w.DWORD), ('handle', w.HMODULE), ('name', ctypes.c_char * 256), ('path', ctypes.c_char * 260)]


def attach():
    k.CreateToolhelp32Snapshot.restype = w.HANDLE
    snap = k.CreateToolhelp32Snapshot(2, 0)
    e = Entry(size=ctypes.sizeof(Entry))
    pid, more = 0, k.Process32First(w.HANDLE(snap), ctypes.byref(e))
    while more:
        if e.name.lower() == b'mxbikes.exe': pid = e.pid
        more = k.Process32Next(w.HANDLE(snap), ctypes.byref(e))
    if not pid: sys.exit('MX Bikes is not running')
    snap = k.CreateToolhelp32Snapshot(8, pid)
    m = Module(size=ctypes.sizeof(Module))
    if not k.Module32First(w.HANDLE(snap), ctypes.byref(m)): sys.exit('cannot look into the game')
    return k.OpenProcess(0x410, False, pid), m.base  # read and query, nothing more


H, BASE = attach()


def raw(address, size):
    b = ctypes.create_string_buffer(size)
    return b.raw if address and k.ReadProcessMemory(H, address, b, size, None) else None


def rd(address, fmt):
    b = raw(address, struct.calcsize(fmt))
    if b is None: return None
    v = struct.unpack(fmt, b)
    return v[0] if len(v) == 1 else v


class Region(ctypes.Structure):
    _fields_ = [('base', ctypes.c_void_p), ('start', ctypes.c_void_p), ('first', w.DWORD), ('part', w.WORD), ('size', ctypes.c_size_t), ('state', w.DWORD), ('protect', w.DWORD), ('kind', w.DWORD)]


k.VirtualQueryEx.argtypes = [w.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t]


def writable(address):
    r = Region()
    return bool(k.VirtualQueryEx(H, address, ctypes.byref(r), ctypes.sizeof(r))) and r.protect in (4, 8, 0x40, 0x80)


def table(address):  # {count; {id; -; thing}...}
    n = rd(address, '<i') if address else 0
    if not n or not 0 < n <= 65536: return []
    b = raw(address + 4, n * 16)
    return [struct.unpack_from('<iiQ', b, i * 16)[::2] for i in range(n)] if b else []


def bike():
    player = rd(BASE + PLAYER, '<i')
    if not 1 <= player <= COUNT: return None
    handle = rd(BASE + RIDERS + (player - 1) * STRIDE + HANDLE, '<i')
    link = dict(table(rd(BASE + HANDLES, '<Q'))).get(handle)
    if not link: return None
    inner, group = rd(link, '<i4xQ')
    return dict(table(rd(group + 0x28, '<Q'))).get(inner)


def options(s, p):  # the places one step leads to, with the item chosen
    kind, a = s[0], s[1:]
    if kind == 'game': return [(None, BASE + a[0])]
    if kind == 'bike': return [(None, bike())]
    if kind == 'add': return [(None, p + a[0])]
    if kind == 'ptr': return [(None, rd(p + a[0], '<Q'))]
    if kind == 'each': return [(i, p + a[2] + i * a[3]) for i in range(a[1])]
    if kind == 'parts': return [(i, p + o) for i, o in enumerate(LISTS[a[1]])]
    if kind == 'list': return [(i, p + a[3] + i * a[4]) for i in range(min(rd(p + a[1], '<i') or 0, a[2]))]
    if kind == 'plist':
        q = rd(p + a[3], '<Q')
        return [(i, q + i * a[4]) for i in range(min(rd(p + a[1], '<i') or 0, a[2]))] if q else []
    if kind == 'ptrs': return [(i, q) for i in range(a[1]) if (q := rd(p + a[2] + i * 8, '<Q'))]
    if kind in ('cptrs', 'pptrs'):
        q = p + a[3] if kind == 'cptrs' else rd(p + a[3], '<Q')
        return [(i, r) for i in range(min(rd(p + a[1], '<i') or 0, a[2])) if (r := rd(q + i * 8, '<Q'))] if q else []
    if kind == 'ids': return table(rd(p + a[1], '<Q'))
    if kind == 'idof':
        t = rd(p + a[1], '<Q')
        return [(i, t + 4 + i * 16) for i in range(len(table(t)))]
    if kind == 'find': return [(None, dict(table(rd(BASE + a[0], '<Q'))).get(rd(p + a[1], '<i')))]
    if kind in ('chain', 'shapes'):
        first, following = a[1:] if kind == 'chain' else (0x88, 0x38)
        out, q = [], rd(p + first, '<Q') if kind == 'chain' or 10 <= (rd(p + 8, '<i') or 0) <= 13 else None
        while q and len(out) < 3000: out.append((len(out), q)); q = rd(q + following, '<Q')
        return out


def places(steps, most=60):  # [(chosen items, address)], at most `most` of each level
    found = [((), 0)]
    for s in steps:
        new = []
        for at, p in found:
            o = options(s, p)
            if len(o) > most: o = o[:most // 2] + o[-most // 2:]
            new += [(at if i is None else at + (i,), q) for i, q in o if q]
        found = new[:4000]
    return found


FORMATS = {'i32': 'i', 'f32': 'f', 'f64': 'd', 'i16': 'h', 'u8': 'B', 'ptr': 'Q', 'self': 'Q'}


def read(p, v):
    if v[2] == 'text':
        b = raw(p + v[1], v[3])
        return None if b is None else b.split(b'\0')[0]
    r = rd(p + v[1], '<%d%s' % (v[3], FORMATS[v[2]]))
    return r if r is None or isinstance(r, tuple) else (r,)


def odd(v, seen):  # reasons to doubt an address
    if any(x is None for x in seen): return 'unreadable'
    if v[2] == 'text': return 'not text' if any(any(c < 32 for c in x) for x in seen) else ''
    flat = [n for x in seen for n in x]
    if v[2] in ('f32', 'f64') and any(not math.isfinite(n) or abs(n) > 1e8 or 0 < abs(n) < 1e-37 for n in flat): return 'not a sensible number'
    if v[2] == 'ptr' and any(n and (n & 7 or not 0x10000 < n < 1 << 47) for n in flat): return 'not a pointer'
    if v[2] == 'i32' and any(abs(n) > 10_000_000 for n in flat): return 'a large number'
    if v[5] == 'above0' and any(not n > 0 for n in flat): return 'should be above 0'
    return ''


def listed():
    kinds = {'int': 'i32', 'float': 'f32', 'char': 'text', 'void*': 'ptr'}
    return named() + [('globals', [('game', 0)], [(name, a, kinds[t], n, '', 'look', what) for a, t, n, name, _, what in lone()])]


def main():
    want = [a for a in sys.argv[1:] if a != '--all']
    if rd(BASE + rd(BASE + 0x3c, '<i') + 8, '<I') != TIMESTAMP: sys.exit('this is not beta21g')
    counts = dict(fine=0, zero=0, odd=0, absent=0)
    for place, steps, values in listed():
        values = [(place + ('.' + v[0] if v[0] else ''), v) for v in values]
        values = [(name, v) for name, v in values if not want or any(x in name for x in want)]
        found = places(steps) if values else []
        for name, v in values:
            seen = [read(p, v) for _, p in found]
            why = odd(v, seen) if found else ''
            if found and v[5] != 'look' and not writable(found[0][1] + v[1]): why = 'NOT WRITABLE'
            empty = all(not x or (v[2] != 'text' and not any(x)) for x in seen)
            kind = 'absent' if not found else 'odd' if why else 'zero' if empty else 'fine'
            counts[kind] += 1
            if kind == 'fine' and not (want or '--all' in sys.argv): continue
            show = []
            for (at, _), x in zip(found, seen):
                if x is None or (v[2] != 'text' and not any(x)) or not x: continue
                t = x.decode('latin1') if v[2] == 'text' else ' '.join(hex(n) if v[2] == 'ptr' else '%g' % n if isinstance(n, float) else str(n) for n in x[:16])
                show.append((','.join(map(str, at)) + ': ' if at else '') + t)
                if len(show) == 3: break
            print(f'{kind:6} {name}  [{len(found)}] {why}  ' + ' | '.join(show)[:230])
    print(counts)


if __name__ == '__main__': main()
