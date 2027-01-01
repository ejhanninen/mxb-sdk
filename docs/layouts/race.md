# Race, riders, replay, ghosts, plugin data: layouts (beta21g)

> **Take this as a good lead, not as a fact.** It comes from reading beta21g's code and watching it run, and it can be wrong or incomplete. Values differ between bikes,
> tracks, settings and computers, and an update of the game can change or move anything. Try it yourself, offline, before you build on it.

Addresses are RVAs. "seen" = checked in the running game (reading only), "code" = read in the program, "guess" = likely, not proven.

## 1. The race database (0x40068 bytes, twice)
Host copy 0x4cfe50 (the one that decides), client copy 0x50fec0 (the one that is shown). Both exist also in a local time trial, where the game
runs its own host in the same process (seen). Offsets are the same in both.

| Offset | Type | Meaning | Sure |
|---|---|---|---|
| +0x0 | int | event type: 0 none, 1 testing, 2 race, 4 straight rhythm | seen (for example 1) |
| +0x4 | char[] | event name (empty in testing) | code |
| +0x68 | int | 1 = no qualifying of its own: the timed practice decides who chooses a gate first | code |
| +0x6c, +0x70, +0x74 | int | minutes of practice, pre-qualify, qualify practice | code |
| +0x78 / +0x7c | int | qualify minutes / laps | code |
| +0x80 | int | warm-up minutes | code |
| +0x84 / +0x88, +0x8c / +0x90 | int | race 1 minutes / laps, race 2 minutes / laps | code |
| +0x94 | int | seconds the others may still ride after the winner is home, stock 180 | code |
| +0x98 | int | sighting lap on | code |
| +0x9c | int | start: 0 gate with the 30-second board, otherwise lights 1-5 | code |
| +0x170.., +0x240.., +0x310.. | - | grid given in advance for qualify, race 1, race 2 | code |
| +0x3e0 | int | last session of the event | code |
| +0x3e4 | int | track handle | code |
| +0x44c | float | track length (m) | seen |
| +0x450 | int | the longest a lap may take, in ms: track length x 55 + 30000. It also ends a race | code |
| +0x454, +0x47c, +0x4a4, +0x4cc | 0x28 each | timing lines: finish, split 1, split 2, holeshot: {long, left, right, hint, left point xyz, right point xyz} | seen (finish, splits) |
| +0x544 / +0x548 | int / 0x48 each | pit stalls | seen (for example 20) |
| +0x14ec / +0x14f0 | int / 0x48 each | gate places: {long, lat, angle, 4 corner points, direction} | seen (for example 20) |
| +0x230c / +0x2310 | int / ptr, 0x30 each | cut checkpoints: line (0x28), +0x28 penalty in s, +0x2c flags | seen (for example 1: long 30, -9..9, 1.0 s, 0) |
| +0x2318 | int | number of entries | seen |
| +0x2320 | 0x178 each | entries (table 1a) | seen |
| +0xcde0 / +0xcde4 | int | session now / session next | seen |
| +0xcde8 | 0x6148 each | sessions 0 waiting, 1 practice, 2 pre-qualify, 3 qualify practice, 4 qualify, 5 warm-up, 6 race 1, 7 race 2; testing uses 0 (waiting) and the block at +0x6c98 | code; +0x6c98 seen |
| +0x3d828.. | int | straight rhythm format | code |
| +0x3d8f8 / +0x3d900 | int / 0x690 each | straight rhythm session now / sessions | code |

### 1a. Entry (0x178 bytes)
| Offset | Type | Meaning | Sure |
|---|---|---|---|
| +0x0, +0x28, +0x68, +0x88 | char[] | rider name, bike name, short bike name, category | seen |
| +0xc4 | int | race number | seen |
| +0xcc | int | no longer active | code |
| +0xd0 | int | pit stall | code |
| +0xd8 | int | off the track | code |
| +0xe4 / +0xf0 | float[3] | position now / one step before | seen |
| +0x108, +0x10c | float | place along the track and to the side, one step before | seen |
| +0x110, +0x114 | float | the same now | seen |
| +0x118 | float | speed over ground (m/s) | code |
| +0x13c | int | flag bits (yellow, blue), made by 0x10b570 | code |
| +0x158 | int | waiting for the first line crossing | code |
| +0x15c | float | clock when this lap began (s) | code |

### 1b. Session (0x6148 bytes)
| Offset | Type | Meaning | Sure |
|---|---|---|---|
| +0x0 | int | exists | seen |
| +0x4 | int | state: 0x10 running, 0x20 start sequence (races) or completed, 0x40 sighting lap, 0x100 pre-start, 0x200 race over, 0x400 complete, 0x800 cancelled | code |
| +0x8 | 0x1d0 each | results per entry (table 1c), same order as the entries | code |
| +0x5aa8 / +0x5b70 / +0x5b74 | int[50] / int / int | order of gate choice / how many / valid | code |
| +0x5b78 | int[50] | race number at each gate | code |
| +0x5c40 / +0x5c44 / +0x5c4c | int | length in ms / extra laps / laps | code |
| +0x5c68 / +0x5c6c / +0x5c70 | int | clock at the start / target / elapsed, ms | +0x5c68 and +0x5c70 seen |
| +0x5c74 | int[50] | classification: race numbers in order | seen |
| +0x5e04 / +0x5ecc | int[50] / int[3][50] | race numbers by ideal lap / by the best time in each third of the lap | code |
| +0x6124 | int | race number that took the holeshot | code |
| +0x6128, +0x612c, +0x6130, +0x6134 | int, float, ... | conditions, air temperature, further weather | temperature seen (for example 20.0) |
| +0x6138 / +0x613c / +0x6140 | int / int / ptr, 0x10 each | contacts between riders: {time, race number 1, race number 2, value}, added by 0x106a10 | code |

### 1c. Result of one rider in a session (0x1d0 bytes)
| Offset | Type | Meaning |
|---|---|---|
| +0x0 / +0x4 | int | status: 0 fine, 1 did not start, 3 retired, 4 disqualified / reason |
| +0x8 | int | laps done |
| +0x14 | int | finished |
| +0x18, +0x1c.. | int | number of the best lap, of the laps with the best splits |
| +0x28 / +0x30 | int / ptr, 0x14 each | lap list: {flags (bit 0 = invalid), split 1, split 2, lap time, last} times in s |
| +0x38 / +0x3c | int / 0x14 each, 20 at most | penalties: {offence 1 jump start, 2 cutting; lap; start; type 0 = time; seconds} |
| +0x1cc | float | holeshot time (s) |
All "code".

### 1d. Game functions that change it (host side, offline only)
| RVA | Does |
|---|---|
| 0x101d20 / 0x102210 / 0x1024a0 | set up a testing / race (with all lengths) / straight rhythm event |
| 0x1026f0 | reads finish line, splits, holeshot, stalls, gates and checkpoints of the track into the database |
| 0x101e10 | start session n (restart or skip) |
| 0x100110, 0xffc20, 0xffee0, 0xfeaf0 | next session, begin a race (sighting lap or pre-start), begin a timed session, begin testing |
| 0x104bf0 | tick(ms, clock); inside: 0xfeb70 testing, 0x101560 practice, 0x100330 races and qualify, 0x103290 / 0x104460 straight rhythm |
| 0xfd7b0 | add a lap; 0xfdd20 add a time penalty; 0xfdb30 rider status; 0xfeaa0 disqualify |
| 0xfd3f0 | cutting test against the checkpoints |
| 0xff470 | order of gate choice |
| 0x10ded0 / 0x10ccb0 / 0x10eda0 | sort: race / best lap / straight rhythm |
| 0x10c6e0 | crossing test of a timing line, with the exact fraction of the step |

### 1e. Ready readers on the client copy
0x106f50 gate position 0..1, 0x107070 30-second board, 0x107110 start lights, 0x107200 pit/gate access, 0x107310 own gate, 0x109d60 own stall,
0x108110 session clock, 0x109de0 elapsed, 0x10a1d0 position, 0x108930 / 0x108b60 gaps, 0x107750 sum of penalties, 0x1084a0 best lap, 0x1083d0 last lap,
0x10a080 n-th lap, 0x10a250 holeshot, 0x10a380 / 0x10c9f0 standing right in the gate, 0x10b8d0 flags shown to a rider, 0x10aad0 straight rhythm clock.

### 1f. One pointer for all race events: 0x4cfe48
`void (*cb)(int kind, void* data)`, set to 0x75c80 when the host starts (0x1026f0, 0x811b0), called by the host code for everything that happens:
1 lap (0x20 bytes: race number, session, flags, time, lap time, split 1, split 2, lap), 2 lap begun (0x14), 3 split (0x14), 4 holeshot (0xc),
5 session begun (0x1b0), 6 session state (0x1b0), 7 status or penalty (0x2c), 8 entry removed (4), 9 straight rhythm session (0x10),
10 heat started (0x24), 12 (0x14) and 13 (0x28) straight rhythm lap and status, only passed on (fields not made out). 11 is closed (lap data sent on with private ids).
Event 9 carries the session and its weather.

## 2. Replay
Ten slots, pointers at 0xe4b2e0, handle = slot + 1; the game's own recording is the handle in 0xe53dc8 (seen: it always records on track).

### 2a. Replay object (0x1b77c8 bytes)
| Offset | Meaning |
|---|---|
| +0x0 / +0xc / +0x10 | name[10] / version (15) / date |
| +0x14 / +0x18 | size / pointer of the ring buffer |
| +0x20 / +0x28 | number of chunks (50 at most) / chunks, 0x8ca0 each: id, type, item size, count |
| +0x1b7768, +0x1b776c, +0x1b7770 | markers: count, room, pointer (0x2c each: id, kind, time ms, a, b, c, closed, four values) |
| +0x1b7784 / +0x1b7788 / +0x1b7790 | oldest step: offset / time / full state |
| +0x1b7798 / +0x1b779c / +0x1b77a0 | play: offset / time / state |
| +0x1b77b8 / +0x1b77bc / +0x1b77c0 | recording: offset / time / state |
Seen: name, version, buffer, chunks, markers, end time, state size. The rest: code.
One step is 30 ms. A step holds only what changed; when the ring is full the oldest steps are folded into the full state at the start.
A step is stored as {int size, chunk data, int size}, so it can be walked both ways (0x12c8f0, find 0x12c100).

### 2b. What the game records (chunks made in 0x1155e0)
| Id | Content |
|---|---|
| 1 | weather: conditions and two numbers (0xc bytes), put back by 0x9a50 and message 149 |
| 2 | wetness of the track, one float (message 343) |
| 3 / 4 | three terrain masks, 1 byte per cell / terrain heights, 2 bytes per cell |
| 5 | event type |
| 6 | session, state, clock, elapsed... (0x1c) |
| 7 | holeshot {race number, time} |
| 8 | straight rhythm heat (0x24) |
| 9 | gate access, start lights, gate position 0..1, board, first ten of the gate choice (0x38) |
| 10 | worst flag shown (0 none ... 3) |
| 11 | per rider: standing (last lap, best lap, gap, laps, penalties, status) 0x28 |
| 12 | per rider: engine speed, gear, controls shown (0x20) |
| 13 / 14 | per rider: 13 = pit stall of a rider in the pits, 14 = value of rider slot +0x50c0 (meaning not made out) |
| 15 | per rider: the bike and rider state, 456 bytes before bit-packing (seen), 0x760 bytes when unpacked (table 4a; writer 0x114b00, reader 0x114350) |
| 16 | skid marks, 4000 x 0x50 |
| 17, 18, 20-34 | particle lists, 1000 x 0x24 |
| 19 | 400 x 0x50 list |
| 35 | contact points of this step, 20 x 0x24 {rider or thing, points, strength} |
Markers: 1 session begun, 2 lap (rider, closed with lap time and splits), 3 straight rhythm heat, 4 contact between two riders.

### 2c. .rpy file (`replays\<name>.rpy`)
`"RPY\0"`, int 10, name[10], int 15, 8-byte date, int header size (0x8888; 0x7c08 is read too), header, int from ms, int to ms, int chunk count,
chunk definitions (id, type, size, count; a grid 5 ints; packed: coder 0x8c08 bytes + int + count x 12), int data size, full first state, steps,
int marker count, markers (10 ints each).
Header (global 0xe4b540): +0x0 track, +0x20 layout, +0x74 / +0x78 gates, +0x2d0 / +0x2d4 stalls, +0x52c finish line, +0x530 / +0x534 splits, +0x538 holeshot,
+0x548 fifty riders x 0x2a0 (used, names of rider, bike, paint, helmet, suit, boots..., +0x264 race number, +0x288..+0x29c when present).

## 3. Trainers (ghosts)
Ten slots, pointers at 0xe4b380, handle = slot + 1. Object: +0 samples, +4 bytes used, +8 room, +0x10 data, +0x18 coder (the same one the replay uses).
Sample: {float time in s, ushort size, packed bike state, ushort size}. Reading gives the state blended between two samples.
`.trn` file: `"GHS\0"`, int 2, name[10], int version (6), int header size (0x57c; 0x53c is read too), header, int samples, int bytes, samples.
Header: +0x0 track, +0x20 layout, +0x40 / +0x44 two track numbers (message 358; a trainer of a changed track is not loaded), +0x48 bike, +0x68 series, +0x88 tyres,
+0xa8 .. +0x248 paint and gear names (0x20 each), +0x268 colours (0x20), +0x288 race number, +0x28c name, +0x2ac lap time (s), +0x2b0 setup (0x2cc bytes).

| Address | Meaning |
|---|---|
| 0xe55a38 / 0xe55a3c | trainers shown / lead in seconds (settings trainer, trainer_lead) |
| 0xf3db54 | trainer system is up |
| 0xf3db4c / 0xf3e244 / 0x109e0a4 | handles: lap being recorded / best lap of this visit / best lap from the file |
| 0xf48624 | which of the two best laps is shown (1 = from the file) |
| 0xf4329c / 0xf43294 | last lap time / best lap time (s) |
| 0xf3e518, 0x109e378 | their bikes |
| 0x106bb40 | ten more trainers, 0x5054 each: +0 used, +4 handle, +8 bike, +0xc setup, +0x2d8 model, +0x4f4c lap time. Filled from the menu (0xe4560), all shown at once. That function loads bike, paint and gear itself, so writing a slot by hand does not make a ghost |
Functions: 0x1fb10 load for this track and bike, 0x20b20 record one sample per frame, 0x20ea0 save the best lap, 0x213f0 free all, 0xf2340 place the bike of a trainer from a state.
Files: `profiles\<profile>\trainers\<track>-<layout>_<class>.trn` (own), `trainers\*.trn` (collected).

## 4. Rider slots (client): 0xf4ee20, 50 x 0x5b24
| Offset | Meaning | Sure |
|---|---|---|
| +0x0 / +0x4 / +0x8 / +0xc | used / bike handle / to be removed / race number | seen (+0x0, +0x4, +0xc), +0x8 code |
| +0x10, +0x30, +0x50, +0x70, +0x90 | names of rider, bike, series, tyres, paint | seen |
| +0xb0.. / +0x250 | names of the gear (0x20 each) / colours | seen / code |
| +0x50ac | 1 other player, 0 own rider | code, 0 seen |
| +0x50b0 | on the track | seen |
| +0x50b4 / +0x50b8 / +0x50bc | shown bike / solid ghost body (messages 643-650) / name tag | code |
| +0x50c4 | the shown state, 0x760 bytes (table 4a) | seen |
| +0x5828 | place on the track is known; +0x582c place (m), +0x5830 speed along the track, +0x5834 side | seen |
| +0x5b18 / +0x5b1c | index in the replay / open lap marker | code |
Own rider: number 0xe62710 (1-based, seen).

### 4a. The shown state (0x760 bytes)
The same block comes from message 606 (own bike), sits in every rider slot, and is what replay and trainers pack. Names from the filling of the official
telemetry struct in 0xf1ac0. "seen" = plausible values read from the own bike standing on the track.
| Offset | Meaning | Sure |
|---|---|---|
| +0x0 | valid | seen |
| +0x4 | matrix; position in +0x10, +0x20, +0x30 | seen |
| +0x44 / +0x50 / +0x54 | velocity xyz / speed / turning speed xyz (rad) | seen |
| +0xb0 / +0xb4 | steer angle / steer torque | code |
| +0x13c, +0x140 (front) / +0x204, +0x208 (rear) | wheel turning speed, wheel radius | seen (for example 0.339, 0.328 m) |
| +0x148 / +0x210 | wheel touches the ground | seen (for example 1) |
| +0x170 / +0x238 | ground material under the wheel (the official struct gives this + 1) | seen (for example 7) |
| +0x2cc, +0x2d0 (front) / +0x31c, +0x320 (rear) | suspension length, speed | seen |
| +0x3b4 | engine speed in turns per second, x 60 = rpm | seen (for example 38.7 = 2319 rpm, idling) |
| +0x3c0 / +0x3c4 / +0x3cc | fuel / engine temperature / water temperature | seen |
| +0x410, +0x414, +0x418, +0x41c | throttle, front brake, rear brake, clutch | code |
| +0x424 | gear | code |
| +0x430 / +0x434.. | fallen / matrix of the fallen rider (position +0x444, +0x454, +0x464) | code |
| +0x478 | rider standing, 0..1; the official flag is this >= 0.5 | code |
| +0x488..+0x540 | gestures and body moves of the rider (pairs of kind and amount) | guess |
| +0x5c8 | simulation clock in ms | code |
| +0x5f0 | acceleration xyz (g) | code |
For other riders and in replays only a part is filled: the packed fields listed in 0x1f100 and 0x114b00. Wheel contact is in the replay part (0x114b00).
Brake pressure (m_afBrakePressure) of the official telemetry struct is never written by 0xf1ac0: its two floats hold leftovers. The SDK should mark it so.

## 5. Start procedure (0x100330, host)
1. Pre-start (0x100): until all stand right in the gate for 6 s, or ceil(sqrt(riders)) x 5 + 25 s are over.
2. Sighting lap (0x40) if database +0x98 is set.
3. Start sequence (0x20): gate start = fixed part + 10 s + random 0-5 s; lights start = 6 s + random 2-5 s.
4. Board (0x107070): 1 from 25 to 20 s, 2 from 10 to 5 s before the fixed part ends. Lights (0x107110): 1 to 4 come on one per second in the last 4 s of the fixed part and stay through the random delay; 5 = the first 30 s of running.
5. Leaving in the last 3 s is a jump start: gate = disqualified (status 4), lights = 10 s (float 0x3953bc).
6. Gate position 0x106f50 falls from 1 to 0 in the last 200 ms before the target time, then the state is running (0x10).
7. Race over (0x200) when the first is home, complete (0x400) after +0x94 s.

## 6. Replay view
| Address | Meaning |
|---|---|
| 0xe5666c / 0xe56670 | play time (ms) / remainder |
| 0xe56674 / 0xe56660 | speed (buttons -16..16, 0 = stop) / slow motion: speed counts as 1/n |
| 0xe56678 / 0xe56658 | oldest / newest time |
| 0xe56664 / 0xe5665c | start / end mark of the clip, -1 = none |
| 0xe56668 | live |
| 0x4ca2a8 / 0x4ca2a0 / 0x4c91d4 | watched rider slot / camera (0 track cameras, 1..n bike cameras, orbit, free, free roam) / n |
| 0x4c9198 / 0x4c9194 | panel hidden / reason the view was opened (3 = from a running session, the only one with a live button) |
Functions: 0xc3b60 scene, 0xbd690 panel, 0xbf610 jump to session or lap, 0xbcd10 and 0xbce80 save, 0xeb370 list, 0xeb220 delete, 0xeb790 load, 0x114350 rider state,
0x11b3a0 track cameras (camset%d / camera%d: type, pos, pos2, center, fov, rot, limit, autozoom).

## 7. Line files (.tl) and racing line
File: 4 bytes `"TL "` with closing 0, int count, count x {float distance along the centreline, float side offset}. Loader 0x1ec560, messages 360-368.
Per track or layout (0x59d0): bestline 0xf433cc, pitlane 0xf433d0, minrace 0xf433d4, maxrace 0xf433d8, checkleft 0xf433dc, checkright 0xf433e0
(seen, for example 1, 2, 3, 4, 0, 0). bestline: corner view of the helmet camera (0xb6b0) and the centreline handed to plugins. The other four: reset places and limits.

## 8. Reset, marker, gate
Reset: 0x21d20(rider, out) decides; hold time 0x3dfaf4 (3000 ms), delay left 0x3dfaec, refused 0x3df790 (1 not stopped, 2 track not clear),
type 0xe62940 (0-3), delay 0xe62944; places 0xf3dbc8 / count 0xf3dbc0, 0x28 each, every 10 m (0x21510). Done by 0x118760 (message 603), start 0x1187d0 (604).
Marker: x y z angle 0x3dfad8..0x3dfae4, valid 0x3e634c. `profiles\<p>\marker.ini`: `[track/layout] x= y= z= angle=`. `gate.ini`: key gate; chosen gate 0xe5a688.
Records: `profiles\<p>\records.ini`: `[track/layout] bike=seconds unixdate`. `usage.ini`: how often each bike, helmet and other gear was used.

## 9. Pit board and trackside
Pit board: lines 0x3e62d0, 0x3e62da, 0x3e62e4 (10 characters each), shown 0x3e62bc (model) / 0x3e62c0 (screen), place 0x3e62c4 / 0x3e62ac, model 0x3e61d0,
texture 0x3e6240; 0x12ef0 load, 0x13510 update, 0x13ef0 screen. Trackside, each frame 0x9050: timing board 0x88a0, standings board 0x8aa0 (rows 0xf43470),
text into a texture 0x8680, start lights 0x8060, pit light 0x83f0, gate 0x8310, 30-second board node 0xf433c4 (23 seen).

## 10. Computer riders
The program has none (no string, no code). What is there to build them offline: message 567 loads further bikes with full physics into a session (pool per session, 0x1bf0f0),
603/604 place them, 583-602 steer them, 606 reads them. Or without physics: ghost bodies 643-650 that follow given poses and can be touched. Line and pace: .tl files and trainer samples.
Not tried: a second bike of the game's own kind in one session, its sound and its drawing.

## 11. Could not be found out
- Host events 12 and 13: only that they belong to straight rhythm and their sizes.
- Second value of message 971. Rider slot +0x50c0 (replay chunk 14). Fields of replay chunk 8 (heat, 0x24 bytes) in order.
- Sprint as a format of its own: no separate code seen, only the lengths of races; elimination does not exist.
- Whether the game accepts a .rpy with additional chunks when the mod is missing.
- State block between +0x5c and +0xac, +0x480..+0x5c0 (rider body and gestures), and what is filled for other riders in the wheel part.
- Message 961 (speed trap): handler there, nobody sends it. Message 962 (holeshot): sent, but the handler does nothing.
- Track map drawn by the game: only the data was found, no drawing.
- Closed and not looked at: dedicated host commands, network callbacks, private ids, lap data sending, bike registration.
