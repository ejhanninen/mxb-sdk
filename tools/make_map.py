"""Writes include/mxb/game.h, the map of the game, from the lists in map/. To add something: write it there and run python tools/make_map.py
(--check: fail when game.h is out of date or the guide names something that is not in it)"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
read = lambda n: (ROOT / 'map' / n).read_text(encoding='utf-8')
TAKEN = set('near far small interface class switch default register union struct float double int short long char void enum const static this new delete operator '
            'and or not xor if else for do while break case return auto bool true false private public protected template typename using namespace goto try catch throw '
            'signed unsigned volatile inline extern friend virtual export asm min max IN OUT OPTIONAL ERROR DELETE'.split())
TYPES = {'i32': 'int', 'f32': 'float', 'f64': 'double', 'i16': 'short', 'u8': 'uint8_t', 'text': 'char', 'ptr': 'void*'}


def word(s):
    s = re.sub(r'\W+', '_', s).strip('_')
    return '_' + s if s[:1].isdigit() else s + '_' if s in TAKEN else s


def camel(s): return ''.join(w[:1].upper() + w[1:] for w in re.split(r'[._]', s))


LISTS = {n: [int(x, 16) for x in v.split(',')] for n, v in re.findall(r'^LIST\((\w+), (.*)\)$', read('values.inc'), re.M)}
PLAYER, RIDERS, STRIDE, COUNT, HANDLE, HANDLES, LOADED = 0xe62710, 0xf4ee20, 0x5b24, 50, 4, 0x567770, 0x38 # the way to your own bike


def places():
    kinds = 'game bike add ptr each list plist ptrs cptrs pptrs ids idof find parts chain shapes'.split()
    names = {k: (lambda *a, k=k: (k, *a)) for k in kinds} | {n: n for n in LISTS}
    more = {n: n for n in 'i32 f32 f64 i16 u8 text self look set above0 option now'.split()}
    out = []
    for line in read('values.inc').split('\n'):
        if line.startswith('PLACE('): name, *steps = eval('[' + line[6:line.rindex(')')] + ']', {}, names); out.append((name, steps, []))
        elif line.startswith('VALUE('): out[-1][2].append(eval('[' + re.sub(r', ptr, (?=\d)', ', "ptr", ', line[6:line.rindex(')')]) + ']', {}, more))
    return out


LOOKS = (ROOT / 'loader/src/looks.cpp').read_text(encoding='utf-8') # what the loader leaves open online: parts of the program, and groups of messages
SEEN = [(int(a, 16), int(b, 16)) for a, b in re.findall(r'\{(0x\w+), (0x\w+)\}', re.search(r'FUNCTIONS\[\] = (.*?);', LOOKS)[1])]
SHUT = set(re.findall(r'"([^"]+)"', re.search(r'CLOSED_MODULES\[\] = (.*?);', LOOKS, re.S)[1]))


def lone(): # (address, type, how many, name, seen or offline, what) of globals.inc
    return [(int(a, 16), t, int(n), name, when, what) for a, t, n, name, when, what in re.findall(r'^GLOBAL\((\w+), ([\w*]+), (\d+), "(\w+)", (\w+), "(.*)"\)$', read('globals.inc').replace('\\\\', '\\'), re.M)]


def fields(values, low):
    seen, out = set(), []
    for name, at, kind, width, unit, access, help_ in values:
        if kind == 'self': continue
        n = word(name) or 'value'
        while n in seen: n += '_'
        seen.add(n)
        many = f'[{width}]' if width > 1 or kind == 'text' else ''
        about = ', '.join(x for x in (unit, help_.replace('*/', '* /')) if x)
        field = f'{TYPES[kind]} {n}{many}'
        out.append(f'    {field};' if at == low else f'    MX_AT({at - low:#x}, {field});')
        if about: out[-1] += f' // {about}'
    return out


# What stays closed online; the rest is there in every session.
CLOSED, OPEN = (re.findall(r'"([^"]+)"', re.search('^' + n + r'\((.*)\)$', read('values.inc'), re.M)[1]) for n in ('CLOSED', 'OPEN'))
def harmless(name):
    inside = lambda of: any(name == x or name.startswith(x + '.') for x in of)
    return not inside(CLOSED) or inside(OPEN)


def place(name, steps, values):
    top = 'mx::menus()' if name.startswith('installed.') else 'walk::pages()' if name.startswith(('page', 'test_page')) else 'mx::base()' if not harmless(name) else 'walk::looks_of(rider)' if name.startswith('rider.pose') else 'mx::looks()' # how others ride is theirs
    args, code = [], top
    low = min((v[1] for v in values), default=0) if [s[0] for s in steps] == ['game'] else 0 # things begin where they begin in the game, so that a pointer from a hook fits
    seen = {}
    for kind, *a in steps:
        if kind in ('each', 'list', 'plist', 'ptrs', 'cptrs', 'pptrs', 'ids', 'idof', 'parts', 'chain', 'shapes'):
            label = word(a.pop(0))
            seen[label] = seen.get(label, 0) + 1
            if seen[label] > 1: label += str(seen[label])
            args.append((label, kind))
        if kind == 'game': code = top if not a[0] else f'walk::add({top}, {a[0]:#x})'
        elif kind == 'bike': code = 'walk::bike()'
        elif kind in ('add', 'ptr'): code = f'walk::{kind}({code}, {a[0]:#x})'
        elif kind == 'find': code = f'walk::find({code}, {a[0]:#x}, {a[1]:#x})'
        else: code = f'walk::{kind}({", ".join([code, args[-1][0]] + ['walk::' + x if isinstance(x, str) else hex(x) if abs(x) > 9 else str(x) for x in a])})'
    if low: code = f'walk::add({code}, {low:#x})'
    return args, code, low


def make():
    out = ['''// game.h - the map of the game: where everything is in MX Bikes beta21g. Written by tools/make_map.py, do not edit.
//
//   if (auto* p = game::rider_pose()) if (p->fallen) ...          // your own rider. Every pointer is NULL while there is nothing. Online there is
//                                                                 // no bike, physics, track, controls, race and options; the rest is there
//   if (auto* c = game::camera()) c->mode = 1;                    // straight into the game's memory
//   for (int i = 0; auto* e = game::queue(i); ++i) ...            // lists end with NULL. Where an id is asked for, xyz_id(i) lists them
//   mx::hook(fn::piece_draw, ...);  mx::engine(msg::object_load, ...);
//
// Ask again every frame: the game frees things. What you write stays: put it back yourself, or use mx::patch().
// fn: functions by name. msg: docs/messages.md tells what they want. driver, windows, shaders: what the game calls in OpenGL, the sound library and
// Windows, and its shader programs.
#pragma once
#include "mxb.h"
#include <cstring>
#pragma warning(push)
#pragma warning(disable : 4201) // structs without a name
#pragma pack(push, 1)
#define MX_JOIN2(a, b) a##b
#define MX_JOIN(a, b) MX_JOIN2(a, b)
#define MX_AT(offset, field) struct { char MX_JOIN(before_, __LINE__)[offset]; field; }

namespace game {
// How the game keeps things: one step each, and NULL goes through all of them.
namespace walk {
using P = uint8_t*;
template <class T> T get(P p, ptrdiff_t at) { T v; memcpy(&v, p + at, sizeof v); return v; }
inline P add(P p, ptrdiff_t at) { return p ? p + at : nullptr; }
inline P ptr(P p, ptrdiff_t at) { return p ? get<P>(p, at) : nullptr; }
inline P each(P p, int i, int n, ptrdiff_t at, ptrdiff_t size) { return p && i >= 0 && i < n ? p + at + i * size : nullptr; }
inline P list(P p, int i, ptrdiff_t count, int most, ptrdiff_t at, ptrdiff_t size) { return p && i < most && i < get<int>(p, count) ? each(p, i, most, at, size) : nullptr; }
inline P plist(P p, int i, ptrdiff_t count, int most, ptrdiff_t at, ptrdiff_t size) { return p && i < most && i < get<int>(p, count) ? each(ptr(p, at), i, most, 0, size) : nullptr; }
inline P ptrs(P p, int i, int n, ptrdiff_t at) { return ptr(each(p, i, n, at, 8), 0); }
inline P cptrs(P p, int i, ptrdiff_t count, int most, ptrdiff_t at) { return ptr(list(p, i, count, most, at, 8), 0); }
inline P pptrs(P p, int i, ptrdiff_t count, int most, ptrdiff_t at) { return ptr(plist(p, i, count, most, at, 8), 0); }
inline P in_table(P t, int id) { // {count; {id; -; thing}...}, in order
    int low = 0, high = t && id ? get<int>(t, 0) : 0;
    while (low < high) {
        const int middle = (low + high) / 2, here = get<int>(t, 4 + middle * 16);
        if (here == id) return get<P>(t, 12 + middle * 16);
        if (here < id) low = middle + 1; else high = middle;
    }
    return nullptr;
}
inline P ids(P p, int id, ptrdiff_t at) { return in_table(ptr(p, at), id); }
inline P idof(P p, int i, ptrdiff_t at) { P t = ptr(p, at); return t ? each(t, i, get<int>(t, 0), 4, 16) : nullptr; }
inline P find(P p, ptrdiff_t table, ptrdiff_t id) { return p ? in_table(ptr(mx::looks(), table), get<int>(p, id)) : nullptr; }
template <size_t N> P parts(P p, int i, const uint32_t (&at)[N]) { return p && i >= 0 && i < static_cast<int>(N) ? p + at[i] : nullptr; }
inline P chain(P p, int i, ptrdiff_t first, ptrdiff_t next) { for (p = ptr(p, first); p && i > 0; --i) p = ptr(p, next); return i < 0 ? nullptr : p; }
inline P shapes(P p, int i) { return p && get<int>(p, 8) >= 10 && get<int>(p, 8) <= 13 ? chain(p, i, 0x88, 0x38) : nullptr; } // what is in a group of the physics''']
    for n, l in LISTS.items(): out.append(f'constexpr uint32_t {n}[] = {{' + ', '.join(map(hex, l)) + '};')
    out.append('}')
    out.append(f'''inline int me() {{ auto* b = mx::looks(); return b ? walk::get<int>(b, {PLAYER:#x}) - 1 : -1; }} // your own rider, from 0
namespace walk {{
inline P pages() {{ P p = mx::looks(); return p ? p : mx::menus(); }} // the main menu has no session
inline P looks_of(int rider) {{ return rider == me() ? mx::looks() : mx::base(); }}
inline P bike() {{ // yours, in the physics
    P b = mx::base(), rider = each(b, me(), {COUNT}, {RIDERS:#x}, {STRIDE:#x});
    if (!rider || !get<int>(rider, 0)) return nullptr;
    P link = in_table(ptr(b, {HANDLES:#x}), get<int>(rider, {HANDLE:#x}));
    P found = link ? in_table(ptr(ptr(link, 8), 0x28), get<int>(link, 0)) : nullptr;
    return found && get<int>(found, {LOADED:#x}) ? found : nullptr;
}}
}}
''')
    total = 0
    for name, steps, values in places():
        args, code, low = place(name, steps, values)
        inside = fields(values, low)
        total += len(inside)
        if not inside: continue
        kind, call = camel(name), word(name)
        if args and args[0][0] == 'rider' and name.startswith('rider'): a = 'int rider = me()' if len(args) == 1 else ', '.join(f'int {x}' for x, _ in args)
        else: a = ', '.join(f'int {x}' for x, k in args)
        ask = [f'{x}: its id' for x, k in args if k == 'ids']
        out += [f'union {kind} {{'] + inside + [f'}};', f'inline {kind}* {call}({a}) {{ return reinterpret_cast<{kind}*>({code}); }}' + (f' // {", ".join(ask)}' if ask else ''), '']
    rows = re.findall(r'^X\("([^"]+)", (0x[0-9a-fA-F]+), (\w+), ([^,]+), (\w+)\)', read('bike_settings.inc'), re.M)
    seen = set()
    out.append('union BikeSettings { // the settings of your bike under their names in its .cfg, as the physics uses them now')
    for n, at, kind, factor, how in sorted(rows, key=lambda r: int(r[1], 16)):
        w = word(n)
        while w in seen: w += '_'
        seen.add(w)
        note = [f'{factor} of the file\'s units'] if factor.strip() != '1' else []
        if how == 'fixed': note.append('do not change')
        if how == 'positive': note.append('above 0')
        out.append(f'    MX_AT({int(at, 16):#x}, {TYPES[kind]} {w});' + (' // ' + ', '.join(note) if note else ''))
    total += len(rows)
    out += ['};', f'inline BikeSettings* bike_settings() {{ return reinterpret_cast<BikeSettings*>(walk::bike()); }}', '}', '#undef MX_AT', '#pragma pack(pop)', '#pragma warning(pop)', '']
    out += ['', '// Single places: a number, a text or a list each. `if (int* n = globals::menu_depth()) ...`. The offline ones are NULL online.', 'namespace globals {',
            'template <class T, bool SEEN> struct Place { uint32_t at; T* operator()() const { return reinterpret_cast<T*>(game::walk::add(SEEN ? mx::looks() : mx::base(), at)); } };',
            'template <class T> using Seen = Place<T, true>;', 'template <class T> using Offline = Place<T, false>;']
    for a, t, n, name, when, what in lone(): out.append(f'constexpr {when.capitalize()}<{t}> {word(name)}{{{a:#x}}}; // ' + (f'[{n}] ' if n > 1 else '') + what)
    total += len(lone())
    out += ['}', '']
    text = read('functions.inc')
    closed = [(int(a, 16), int(b, 16)) for a, b in re.findall(r'^CLOSED\((0x[0-9a-f]+), (0x[0-9a-f]+)\)', text, re.M)]
    only = {int(a, 16) for a in re.findall(r'^CALL_ONLY\((0x[0-9a-f]+)\)', text, re.M)}
    out.append('namespace fn { // for hook, replace and function. A + in front: online too')
    count, names = 0, set()
    for at, name, what in re.findall(r'^KNOWN\((0x[0-9a-f]+), "(\w+)", "((?:[^"\\]|\\.)*)"\)', text, re.M):
        a = int(at, 16)
        if any(x <= a < y for x, y in closed): continue
        count += 1
        w = word(name)
        if w in names: w += '_' + at[2:]
        names.add(w)
        note = ('+ ' if any(x <= a < y for x, y in SEEN) else '') + re.sub(r'\\(.)', r'\1', what)
        out.append(f'constexpr uint32_t {w} = {at}; // {note}' + (' (to call, not to hook)' if a in only else ''))
    symbols = re.findall(r'^(CELL|CODE|IMPORT)\((?:(?<=IMPORT\()(\w+), )?(\w+), (0x[0-9a-f]+)\)', read('symbols.inc'), re.M)
    for kind, _, name, at in symbols: # two functions with the same code are one in the program
        if kind == 'CODE' and name not in names: out.append(f'constexpr uint32_t {name} = {at}; // physics library'); count += 1
    out += ['}', '', '// Pointers the game keeps to functions of the graphics and sound drivers, and calls them through. Call through them as well, or patch() one to step in between.',
            '//   auto use = *reinterpret_cast<void(__stdcall**)(unsigned)>(mx::looks() + driver::glUseProgramObjectARB);', 'namespace driver {']
    out += [f'constexpr uint32_t {name} = {at};' for kind, lib, name, at in symbols if kind == 'CELL' or lib == 'OPENGL32']
    out += ['}', '', '// The same for what the game takes from Windows and from its C runtime. Memory that the game is to free must come from its own malloc or operator_new.', 'namespace windows {']
    out += [f'constexpr uint32_t {name} = {at}; // {lib}' for kind, lib, name, at in symbols if kind == 'IMPORT' and lib != 'OPENGL32']
    programs, spots = [], []
    for line in read('shaders.inc').split('\n'):
        if m := re.match(r'SHADER\((\w+), (\w+), (\w+), ("[^"]*")\)', line): programs.append(f'    {{{m[1]}, {m[2]}, {m[3]}, {m[4]}}},')
        elif m := re.match(r'PLACE\("(\w+)", (\w+), (\w+)\)', line): spots.append(f'    {{{len(programs) - 1}, {m[2]}, "{m[1]}", {m[3]}}},')
    out += ['}', '', '// The shader programs of the game. To put one of your own in its place: compile it, write its number to `program` and where its variables are to every `at`.', 'namespace shaders {',
            'struct Program { uint32_t program, vertex, fragment; const char* draws; }; // where its number is kept (0 until it is made), and its two texts (0: OpenGL does that part itself)', 'constexpr Program all[] = {', *programs, '};',
            'struct Variable { int of; uint32_t at; const char* name; bool attribute; }; // of: which of the programs above', 'constexpr Variable variables[] = {', *spots, '};']
    out += ['}', '', 'namespace msg { // for engine and engine_hook. A + in front: online too. Behind the arguments their kinds: i number, f decimal, p pointer. Then what it does, and what the arguments want']
    does = {int(i): (d.strip().replace('\\|', '|').rstrip('.'), a.strip().replace('\\|', '|')) for i, d, a in re.findall(r'^\| (\d+) \|[^|]*\|[^|]*\|((?:[^|\\]|\\.)*)\|((?:[^|\\]|\\.)*)\|', (ROOT / 'docs/messages.md').read_text(encoding='utf-8'), re.M)}
    messages, used = 0, set()
    for i, types, group, name, state in re.findall(r'^X\((\d+), "([^"]*)", "([^"]*)", "([^"]*)", (open|shut)', read('messages.inc'), re.M):
        if state != 'open' or not name: continue
        short, _, wants = name.partition('(')
        w = word(short)
        if w in used: w += '_' + i
        used.add(w)
        messages += 1
        about, want = does.get(int(i), ('', ''))
        given = '(' + wants.rstrip(')').replace(',', ', ') + ')' if wants.rstrip(')') else ''
        out.append(f'constexpr int {w} = {i}; // ' + ' '.join(x for x in ('' if group in SHUT else '+', given, types + ':', about, '' if want in ('', 'as named', '-') else f'[{want}]', f'({group})') if x))
    out += ['}', '']
    return '\n'.join(out), total, count, messages


if __name__ == '__main__':
    text, values, functions, messages = make()
    to = ROOT / 'include/mxb/game.h'
    if '--check' in sys.argv:
        if not to.exists() or to.read_text(encoding='utf-8') != text: sys.exit('include/mxb/game.h is out of date: python tools/make_map.py')
        parts = {n: set(re.findall(r'\w+', b)) for n, b in re.findall(r'^namespace (\w+) \{(.*?)^\}', text, re.M | re.S)} | {'game': set(re.findall(r'\w+', text[:text.index('\nnamespace globals')]))}
        header = set(re.findall(r'\w+', (ROOT / 'include/mxb/mxb.h').read_text(encoding='utf-8')))
        wrong = [f'{f.name}: {n}::{x}' for f in [ROOT / 'README.md', *(ROOT / 'docs').rglob('*.md')] for n, x in re.findall(r'\b(fn|msg|game|globals|driver|windows|shaders|mx)::(\w+)', f.read_text(encoding='utf-8'))
                 if not x.endswith('_') and x != 'name' and x not in (header if n == 'mx' else parts.get(n, set()))]
        sys.exit('not in the map: ' + ', '.join(wrong) if wrong else 0)
    to.write_text(text, encoding='utf-8', newline='\n')
    print(f'{values} values, {functions} functions, {messages} messages, {text.count(chr(10))} lines')
