# Track, ground, objects, weather and light: layouts

> **Take this as a good lead, not as a fact.** It comes from reading beta21g's code and watching it run, and it can be wrong or incomplete. Values differ between bikes,
> tracks, settings and computers, and an update of the game can change or move anything. Try it yourself, offline, before you build on it.

Addresses are RVAs. "seen" = read in the running game, the rest is from the code. Nothing was written or tried in the game.
Scenery, marshals and line grids: from the code only.

## Two copies of the track (seen)
| What | Address |
|---|---|
| Slot S | 0x5677a0 + i*0x6160; i = 0 client copy (track number 1, the player's bike), i = 1 in-process server copy (number 2, decides), i = 2 unused |
| Track proper T | S + 0xce8 = 0x568488 + i*0x6160 |

A lasting change must reach both. How the wheel does it: it digs in the client's pending grid (T+0x7c8, flag T+0x7d0), 353 adds the block to copy 2, 352 sets the result on copy 1, and 354 -> 147 hand it to the picture each frame.

## S, physics slot
| Offset | Type | Meaning |
|---|---|---|
| +0x40, +0x48, +0x50 | ptr | ODE world, space, contact joint group |
| +0x60 | 20 x 0xa0 | vehicle pair contacts |
| +0xce0, +0xce4 | int, float | water changes with time; its timer |
| +0x1830, +0x1834 | int, 0x88 each | object types (max 50): name[100], +0x64 box count (max 2), +0x68 boxes float[3], +0x80 material (0 concrete, 2 tyre, 4 hay bale, 5 plastic), +0x84 soft 0-3 (seen) |
| +0x32c4, +0x32d0 | int, ptr | placed objects, 0x40 each: type, +4 pos[3], +0x10 rot[3] degrees, +0x20 ODE space, +0x28 data {0x80, S, index} (seen) |
| +0x32e0 | ptr | static space; ground mesh +0x32e8 (space) .. +0x3300, terrain +0x3318 .. +0x3330, object mesh +0x3348 .. +0x3360, .lyt objects +0x3378 |
| +0x3398 | int, float x3, float[3] | conditions, air temperature, ground temperature, air density, wind vector (seen, for example 0, 20, 20, 1.223) |
| +0x33b4, +0x33b8 | int, 0x98 each | shelters (max 50): pos[3], angle, size x, size z, matrix +0x18, inverse +0x58 |
| +0x516c, +0x5170, +0x5940 | int, 0x28 each, space | start gate boxes: pos[3], heading, size[3], geom +0x20 (20 live; space off in practice, seen) |
| +0x5948, +0x5950, +0x6120 | the same | pit stall boxes (20 live) |
| +0x6128, +0x612c | int, float[4] | flat ground mode and plane |
| +0x613c | int | 1 = no crash from landing too hard (1 live) |
| +0x6140 | int | option set by 0x1bcd40, passed to every vehicle; meaning unknown (0 live) |
| +0x6144 .. +0x6158 | | vehicle contacts: record flag, time ms, capacity, count, open ones, list 0x24 each {id, part, id, part, impact speed, start, active, last, ended} |

## T, track
| Offset | Type | Meaning |
|---|---|---|
| +4, +8 | int, ptr | surfaces, 0x3c each: name[16], +0x10 bump heights[4], +0x20 wave lengths[4], +0x30 height offset (seen) |
| +0x10 | int[15] | surface number to 1-based entry in that list |
| +0x4c | int | light load, no deformation |
| +0x50 | 4 x 0x30 | lines: +4 segment count, +8 segments 0x60 each, +0x10 start x, +0x14 z, +0x18 heading, +0x1c length, +0x20 open, +0x28 exported segments 0x1c each |
| +0x110 | float[6] | bounds |
| +0x128, +0x12c, +0x130, +0x134 | int x3, float | wetness (0x7fffffff = 1), pending change, at load, last value for the picture |
| +0x138 | 4 x 0x128 | line grids: sizes, groove +0x38, marbles +0x88, water +0xd8, each with changed, loaded, pending and picture parts |
| +0x5d8, +0x5dc, +0x7f8 | float | multipliers of groove, water, ruts |
| +0x5e0, +0x600, +0x608 | | ground mesh, surface per triangle, zone per triangle |
| +0x610, +0x630 | | object mesh, surface per triangle |
| +0x640, +0x64c | | search tree, hits 0x18 each (max 10, count +0x648) |
| +0x740, +0x744 | int | terrain columns, rows |
| +0x748, +0x750 | short* | heights as loaded, heights in use |
| +0x758, +0x760, +0x764 | float[2], float, float[3] | size, height range, origin |
| +0x770, +0x778 | int, ptr | layers 0x20 each {surface, width +4, height +8, byte mask +0x10, depth in metres +0x18}; layer 0 has no mask and lies at the bottom (seen, for example 11 compact soil below, 7 soil 0.15 m on top) |
| +0x780, +0x788 | int, ptr | zone masks 0x18 each {number, width, height, mask +0x10} (0 live) |
| +0x790 .. +0x7a0 | int | block size 64x64, blocks across, down, total (65x65 = 4225, seen) |
| +0x7a8, +0x7b0, +0x7c0, +0x7c8, +0x7d0 | int32*, byte*, ... | ruts 16.16, changed blocks, ruts as loaded, pending ruts, pending blocks |
| +0x7e0, +0x7e8, +0x7f0 | short*, byte*, byte* | for the picture: shorts, changed blocks, out flags |
| +0x800, +0x808 | int, 0xe8 each | soft obstacles |

Heights: `height = as loaded - (rut >> 16)`; metres = short * range / 65535 + range / 2 (seen at three known points, within 3 cm).

## The drawn ground (seen)
Object pool pointer 0x584870 {count, then 16 bytes each {id, -, pointer}}, sorted by id, lookup 0x15bcd0(pool, id). Track object id at 0xf432e4. In the object, +0x18f8 -> drawn ground D:
| Offset | Meaning |
|---|---|
| D+0, +4 | columns, rows |
| D+8, +0x10 | unsigned short heights as loaded, drawn now; = physics short + 32768 |
| D+0x20 | height range |
| D+0x30, +0x38 | layer count (5 live), layers 0xa0 each: mask size +0x30, +0x34, mask +0x38, depth +0x44, drawn mask size +0x48, +0x4c, drawn mask +0x50 |
| D+0x208 .. +0x21c | ready flag, block width, height, blocks across, down, total |
| D+0x220 | per block {?, deepest rut} |

0x260340 lowers the heights and blends the layers by rut depth: digging uncovers the next layer.
Moving scenery hangs on *(object + 0x1e0): +0x1908 count, +0x1910 list 0x94 each {kind 0 object, 1 flag; object id +4; ...; channel +0x38; phase +0x3c}, +0x1918 channels, +0x191c channels 0x130 each {file, count +0x104, {max wind, time} pairs +0x108}, +0x24fc wind speed, +0x2500 direction.

## Solid contact numbers (seen), writable table 0x396b50, 0xc each {friction, bounce, stiffness}
| Entry | Who | Values |
|---|---|---|
| 1 | hard ground | 1000, 0.1, 200 |
| 2 | grass | 10000, 0, 25 |
| 3 | soil | 10000, 0, 25 |
| 4 | sand | 20000, 0, 25 |
| 5 | rails or walls (guess) | 200, 0.2, 100 |
| 6 | tyres | 1000, 0.8, 25 |
| 7 | wire fence | 2000, 0.4, 50 |
| 8 | hay bale | 10000, 0, 25 |
| 9 | plastic | 50, 0.2, 100 |
| 10 | vehicles and riders | 10, 0.4, 50 |
| 11 | unknown | 100, 0.1, 25 |

Two materials combine as sqrt(a*b). Step length in ms at 0x396b48 (2). The names of the ODE functions are inferred from how they are used.
ODE: create box 0x2b57f0(space, x, y, z), position 0x2ae470, rotation 0x2aeca0, data 0x2ae440, collide bits 0x2ae5d0, enable 0x2ae5e0, disable 0x2ae5f0, is enabled 0x2ae600 (flag 0x10 at geom+0xc, seen), destroy 0x2ae420, trimesh 0x2bc500 / 0x2bc550 / 0x2bca90, heightfield 0x2ba010 / 0x2ba0a0 / 0x2ba1e0 / 0x2ba210, collide 0x2ae620, space create 0x2b05a0, gravity 0x2ad830.

## Surface numbers
0 asphalt 1, 1 asphalt 2, 2 asphalt 3, 3 concrete, 4 grass, 5 sand, 6 kerb, 7 soil, 8 paint, 9 artificial turf, 10 soft soil, 11 compact soil, 12 gravel, 13 rock.
Digging per surface, dry to wet: grass, soft soil 2 to 3; sand 2.5 to 2; soil 1 to 1.5; gravel 1.4; compact soil 0; the others never. Amount = slid distance * min(force, 5000) * 4e-5 * step.

## Weather record, 0x18 bytes
{int conditions 0 clear 1 cloudy 2 rain; air temperature; ground temperature; air density; wind speed; wind direction in degrees}
0x3e7100 practice (seen), 0x3e7118 session kinds 2-4, 0x3e7130 kind 5, 0x3e7148 kinds 6 and 7; 0x5aa80 returns the current one.
Physics: wind, air density, air and ground temperature, wetness. Picture only: conditions, sky, fog, light colours, sun position, flags.
Event choices: 0x3e7310 no overjump crash, 1c deformation scale, 20 reset ruts between sessions, 24 no deformation, 28 keep wear at a new event, 2c realistic weather, 30 conditions, 34 start wetness, 38 temperature, 3c wind direction * 45 degrees, 40 wind speed.
Lights and sky: sun 0xf432e8, track lights 0xf432ec, sky choice 0xf432f0 (decimal, 0 to 1), conditions shown 0xf432f4.

## Race layout at 0x50fec0 (client) and 0x4cfe50 (server copy) (seen)
| Offset | Meaning |
|---|---|
| +0x3e4, +0x3e8, +0x408 | race data loaded (2 server, 1 client), track name, layout name |
| +0x44c | length of the centreline |
| +0x454, +0x47c, +0x4a4, +0x4cc | finish, split 1, split 2, holeshot: 0x28 each {distance, left, right, ?, two end points}; the client copy has the end points of the finish line only |
| +0x544, +0x548 | pit stalls, 0x48 each {distance, side, angle, four corners, direction} |
| +0x1358, +0x14e8 | pit boards {distance, side}, their height |
| +0x14ec, +0x14f0 | start places, 0x48 each, as the pit stalls |
| +0x2300 | 30 seconds board {distance, side, angle} |
| +0x230c, +0x2310 | checkpoints, pointer 0x30 each {distance, left, right, line, two end points, penalty +0x28, start +0x2c}; server copy only |

## Gate, lights, boards, marshals
Gate state 0x106f50: 1 up, 0 down, falls in the last 200 ms of the countdown. Drawn by 0x8310 (gates 0xf432f8 count, 0xf432fc ids), solid while above 0.1 (message 372, sent in 0x6e180). Start lights 0x8060, state 0x107110. Pit lights 0x83f0, state 0x107200. Boards 0x88a0, 0x8aa0, 0x8680. All of these run from 0x9050 each frame.
Marshals: count 0xf43474, list 0xf43478, 0x2c each {pos[3], distance, side, direction[3], flag, phase, distance to the rider}; ten nearest shown with the object pairs at 0xf445a8. Flagman: place 0xf44648, state 0xf44668, object 0xf44674, animations 0xf44678 and 0xf4467c.

## Lines (.tl)
Table 0x579c00, 100 pointers, id = index + 1: {+0 count, +8 points {distance, offset}, +0x10 length of the centreline, +0x14 own length, +0x18 own distance per point, +0x20 made by 0x1ed6f0, +0x30 T}. Ids live: 1 best line, 2 pit lane, 3 minrace, 4 maxrace; 151 points each. Entries 5 and 6 held unreadable numbers, so do not trust an id that the game did not hand out.

## Tracks and files
Track list pointer 0x109de98, count 0xf43298, 0x4c4 each: +0 id, +0x20 name, +0x60 long name, +0xb0 picture, +0x1b4 map, +0x2b8 author, +0x2f8 place, +0x33c layout, +0x35c and +0x37c path parts (seen).
Track folder: .ini, .rdf, .lyt, .trp or .trh, .grv, .dfm, .roc, .map, .pnt, default.pnt, .amb, .lgh, glow.cfg, .scr, .env, .ssc, bestline, pitlane, minrace, maxrace, checkleft and checkright (.tl), gfx.cfg, marshals.cfg, .tsc, gate.edf, stall.edf.
`.dfm`: "DFM", columns, rows, int32 per point. `.grv` "GRV", `.mrb` "MRB", `.wet` "WET".

## Not found out
- Messages 358 and 376 are left out on purpose (closed). 359 returns a block of unknown meaning that was empty; 363 was only skimmed.
- What the zone number of the ground does in the game.
- A box or mesh added at runtime is solid: a crate lies on both (tried). Whether a tyre grips on one was not tried. The game does not clean it up.
- Whether negative ruts look right: the drawn layers probably show the lowest one.
- Another track without the menus: a mod can press the buttons of the game's own pages, and the game does the rest (tried). Loading one by sending 309 and the others yourself was not tried: the order and the side effects are not known.
- Meaning of S+0x6140, contact material 11, T+0x820, the callback pointer 0x396b40.
- Spectators: nothing of their own found. Gusts, changing weather within a session, time of day: nothing found.
- Which flag number (1, 2, 4) and which flagman code (8, 0x10, 0x20, 0x40) is which flag.
- Moving scenery, marshals and track cameras were not seen live.
