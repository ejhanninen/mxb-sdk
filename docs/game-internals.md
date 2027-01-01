# Game internals (beta21g)

> **Take this as a good lead, not as a fact.** It comes from reading beta21g's code and watching it run, and it can be wrong or incomplete. Values differ between bikes,
> tracks, settings and computers, and an update of the game can change or move anything. Try it yourself, offline, before you build on it.

Notes for people working on the SDK. Addresses are relative to the start of `mxbikes.exe`,
PE timestamp 1795803066, image size 0x10fd000. Nothing from the game itself is stored in this repository.

More layouts, by subject: [scene](layouts/scene.md), [renderer and shaders](layouts/render.md), [track and weather](layouts/track.md),
[bike](layouts/bike.md), [physics library and cars](layouts/physics.md), [looks, animation, cameras, file formats](layouts/looks.md),
[sound and input](layouts/sound-input.md), [menus, settings, files](layouts/menus-files.md), [race and replay](layouts/race.md).
What every engine message does: [messages.md](messages.md).

## Session

| Address | Type | Meaning |
|---|---|---|
| `0x598650` | int | Transport: 1 in-process loopback, 2 UDP. Set by the connect routine `0x2a2420`: an empty server address selects loopback |
| `0x598904` | int | Connection progress; 7 = in session (also for local sessions) |
| `0xe62948` | int | Mode: 0 local time trial, 2 online race, 3 online testing. 1 is unexplained, so it stays locked |
| `0xf39edc` | int | Non-zero for a dedicated server |
| `0xe62710` | int | The player's rider number, from 1 |
| `0xf4ee20` | 50 x 0x5b24 | Riders: `+0` used, `+4` bike handle |
| `0x567770` | pointer | Bike handle table |

Both local and online sessions go through the "connection" screen, so which start function ran proves nothing.

Handle tables are `int count`, then sorted `{int id; int pad; void* object}`. A bike handle leads to
`{int inner; void* group}`, and the table at `group+0x28` maps `inner` to the bike object (0x24c48 bytes).

`EventDeinit` reaches plugins before the game destroys the bike (`0x71d00`), so restoring values there is safe.

## Bike object

Filled by `0x18ff70` from the bike's `.cfg`; each offset is next to its setting name in that function.
Engine speeds are in revolutions per second.

| Offset | Type | Setting |
|---|---|---|
| `0x710` | double | Fuel left, litres |
| `0x748` | double | engine/inertia |
| `0x790` | double | Engine speed, live |
| `0x7d0`, `0x7d8` | int, double[] | Limiters. Some bikes have none |
| `0x7f4`, `0x7f8` | int, 0x108 each | Engine maps; `+0xd0` torque curve, `+0xe8` engine braking curve |
| `0xd28` | int | Active map |
| `0xd48` | double | engine/FuelRatio |
| `0xd5c`, `0xd78` | float, double | OptTemperature, HeatingFactor |
| `0xdc0` | double | engine/Clutch/MaxTorque |
| `0xe50`, `0xe54` | float | MaxRPM, ShiftRPM |
| `0x30f0` | int | Gears |
| `0x14838`, `0x14840` | int, 0xb0 each | Brake discs, `+0x80` PressureToTorque; second wheel at `+0xe310` |
| `0x8` | pointer | The session group this bike belongs to |
| `0xbc`, `0xf8` | int | Fork and rear suspension type; 3 and 5 mean none |
| `0x3168` | float[] | Gear ratios by gear, from 1 |
| `0x36d0` | double | Final drive |
| `0x47c0`, `0x52b8` | float, double | Front spring and preload, live |
| `0x4e38`, `0x5230` | double[3] | Front compression and rebound damping: slow, fast, very fast |
| `0x5cec`, `0x67e0`, `0x6360`, `0x6758` | same types | The same four for the rear |
| `0x6c38` | 10 x 0x1330 | Tyres of the front wheel; rear at `+0xe310`. The one in use is at `0x12c1c` |
| `0x23924` | int | The rider has fallen off (set by `0x1a7ad0`) |
| `0x242b8` to `0x24358` | float | Rider settings, from `0x192f20` |

The live suspension values come from the garage setup. The game writes them again when the setup changes
(`0x19a100`, `0x196580`), so what a mod wrote there is gone then: look again every frame, or hook those two.

In a tyre, compounds start at `+0x2a8` (0x2b0 each, count at `+0x2a4`). In a compound, 14 surfaces start at `+0x64`,
each 8 floats: dry grip, wet grip, long and lat stiffness, dry and wet resistance, compacting, bulldozing.
The tyre force function `0x1a3090` reads them every step.

A curve is `{flags, pad, count, pad, float (*points)[2]}`. The engine step `0x19fdc0` evaluates the active
curves every tick: `torque = (curve - braking) * throttle + braking`.

## Physics world and bodies

What a mod makes in these worlds stays there until the program ends, into the next session and online, because the game never clears them.
So whoever makes a body, a shape or a joint has to destroy it, at the latest in `MX_EVENT_DEINIT`.

Open Dynamics Engine, single precision. A group has its world pointer at `+0x40`; gravity is `float[3]` at `world+0x38`,
normally (0, -9.81, 0).

Body pointers in the bike: chassis `0x440`, steering `0x3798`, fork `0x5368`, swingarm `0x68d8`, wheels `0x14be8` and
`0x22ef8`, rider `0x23fb8`. In a body: world `+0x8`, mass `+0x48`, position `+0xc0`, rotation `+0xd0` (3 rows of 4),
quaternion `+0x100` (w first), velocity `+0x110`, spin `+0x120`, force `+0x130`, torque `+0x140`.
The bike's own axes are y up and z forward.

## Engine messages

Game code calls the engine through one function, `(*0x566c48)(id, ...)`, dispatched by the table at `0x128048`
(972 ids, 963 of them valid, 11,195 calls in the game). It has a variable argument list: every argument is one 8-byte slot, decimals are
doubles, and the result is a 32-bit whole number. The longest takes 21. All of them with their arguments:
[messages.md](messages.md) and `map/messages.inc`.

The SDK watches messages by replacing the pointer at `0x566c48`, only while a mod needs it. Online those of the physics and the like are closed (`loader/src/looks.h`).
It refuses 0-16, 19-31, 35-37, 56-61 and 773-971 (system, display setup, archives, network, accounts, file reading, replay, plugin loader),
463, 516, 519, 539, 543, 609 and 651, which read the licence file, and 172, 173, 196, 197, 358, 376, 385, 386, 517, 518, 559-562, 610-612, 649 and 662-664, which give
the numbers the game checks against cheating.

Plugins may export 33 functions. `RaceSpeed` is looked up but never called. `DrawInit` must return 0 for a plugin's sprites to count, and `Draw` must set
both counts, because the game does not clear them.

## Drawing a frame

Every scene sets its camera with message 177, then sends 66, which draws the whole 3D frame. Menus and HUD come after that,
then the buffer swap, called straight from the main loop `0x135ca0`. Everything runs on one thread. The SDK puts its scene and camera
changes in just before 66 and takes them out right after.

| Address | Type | Meaning |
|---|---|---|
| `0x57cc60` | 10 x 0x750 | Views: `+0` used, `+4` id, `+8` special, `+0x14` width, `+0x18` height, `+0x1c` left, `+0x24` bottom (all 0 to 1), `+0x30` camera |
| `0x57c0a0` | 12 x 0xe4 | Cameras: `+4` field of view, `+0x60` camera-to-world matrix, position in the last column |
| `0x584540` | pointer to pointer | Screen: `+0x18` size in pixels, `+0x20` aspect |
| `0x584870` | pointer | Scene objects, in the same kind of table as handles |

The field of view is for a 4:3 screen: `side = tan(fov / 2)`, times `aspect / 1.3333` on wider ones, and `height = side / aspect`.

A scene object is 0x1910 bytes: file name `+0`, flags `+0x110` (0x100 hidden, 0x80 see-through), parent `+0x114`, matrix `+0x11c`,
box `+0x15c`, detail levels `+0x1ec` and `+0x1f0`, opacity `+0x268` (on: `+0x26c`), hidden in view `+0x1900`, only in view `+0x1904`.
A detail level has the size from which on it is used at `+0`, its node count at `+0x10` and nodes at `+0x18`, 0x3f8 each: name `+0`, flags `+0x64` (0x400 hidden),
children `+0x290` and `+0x298`. Objects with a parent, such as boots and helmet, get their matrix while the frame is drawn, so changing it has no effect.

Ids of the player's models are in the rider slot: chassis `0x274`, front wheel `0x284`, rear wheel `0x288`, steering `0x2c4`, fork `0x2d4`,
swingarm `0x2e4`, rider `0x448`, boots `0x44c` and `0x450`, helmet `0x454`, neck brace `0x468`, protection `0x46c`.
The first-person set is `0x3c4` further on, and has no swingarm, rear wheel, neck brace or protection.

## Bones and animations

Matrices are 3 or 4 rows of 4, position in the last column. Numbers of nodes, materials and animations start at 1 in messages.
All offsets of this part are in `include/mxb/game.h`.

During message 66 each object goes through `0x221e10`: blend the animations (`0x220050`), work out the bones
(`0x2434a0`, `0x243370`), pull the hands to the bars (IK, `0x220e30`), then its box. Message 124 does the first two on demand.

- `work = local * turns`, `world = parent's world * work`. A node with flag 0x4000 is placed again: `place * inverse(place_base) * world`.
- With flag 0x800 the skin follows it: `skin (+0x1c0) = world * bind`. So `inverse(bind)` is the bone's place in the rest pose.
- Layers are blended from the highest down. What an animation gets is `(1 - used by higher layers) * its weight * the bone's weight * the layer's weight`.
- A keyframe is 7 floats: rotation x, y, z, w and position.
- The node with flag 0x2000 owns the skinned triangles. Its skin list has 0x7c bytes per corner: position, normal, tangent with side, how many bones
  pull, their indices (from 0) and weights. One bone alone pulls fully, whatever its weight says. `0x248610` works out the corners on the processor.
  Checked against its result in the game: the same to 0.1 mm.

**Detail levels.** The rider, boots and helmet have three, for further and further away, each with its own nodes (73, 72 and 72 for the rider) and
triangles. `0x24a4d0` picks one per view, from a size that depends on distance, field of view and the object's radius, and writes its number to the
object at `+0x1e8`. Everything above happens in level 0 only. For another level, the same function copies each node's `work` and flags from level 0
(list of indices at detail `+0xc8`), and for placed nodes (0x4000) also `world`; `0x243520` works out the rest. But it skips placed nodes, so their `skin`
is never updated: anything bent by them stays where it was. In level 0 the skin is right. So a mod that moves bones has to keep the object in level 0 meanwhile.

The rider seen from outside has 73 nodes, 75 animations and 6 layers. The game uses layer 0 to 5: 3 for gestures and tricks, 2 for looking around
and dabbing, 1 for the foot, 4 for `Raise Arm`, 5 for sliding and coming off. At rest it stands upright, faces +z, and has its soles at y = 0.
Ankles and toes bend no skin. The boots hang on `riderRIG_LeftKneeTwist` and `riderRIG_RightKneeTwist`, the helmet on `riderRIG_Head`.
The first-person rider is a separate model with other axes.

## Materials and textures

A material is 0x48 bytes: texture `+0`, frame `+0x10`, shader `+0x18` (may be empty), glow `+0x20`. Textures are a linked list from `0x584878`:
name `+0`, flags `+0x64` (1 holes, 2 see-through, 0x800 a cube of six pictures), size `+0x68`, OpenGL name `+0xd4`, next `+0xe8`. One cube has size 0 x 0 and cannot be read.

| Shader field | Meaning |
|---|---|
| `+0` | Bits: 1 mirror, 2 mirror mask, 4 shine, 8 shine map, 0x10 normal map, 0x20 and 0x40 surroundings. 0x100 is not understood |
| `+0x4` | float[3]: mirror seen straight on, at the edges, and the power between the two |
| `+0x10`, `+0x28` | Mirror mask and shine map. The engine goes by the pointer, not the bit; empty means a white texture |
| `+0x18` | Surroundings, a cube texture. With 0x20 it replaces the colour, with 0x40 it is added. With either it must be there |
| `+0x20`, `+0x30`, `+0x38` | Shininess, normal map (must be there with 0x10), normal map repeats |

A mirror with neither 0x20 nor 0x40 shows the live surroundings, if the object has them (`+0x2d0`): bike and helmet do, the rider does not.
A mirror (1) with neither shine (4) nor a normal map (0x10) is not drawn at all: `0x24b960` picks a function that is empty in this build.
Give it shine then. The colours of a mesh's corners only count for the track: objects are lit by their material, without `GL_COLOR_MATERIAL`.
None of these shaders uses the glow. It is OpenGL's emission, so it only shows on materials drawn without one.

`0x57cba0` and `0x57cba4` are the graphics settings `reflection_disable` and `shaders_disable`. With the second, all shader fields are ignored.

## Triangles

Models keep their triangles in memory and on the graphics card; the engine draws from the card. A detail level without its own card
copy (`+0x38`) uses the one of its mesh. A way to a new shape: ask for a sphere (message 86) with enough triangles and replace them.

The track has two sets. The one that is drawn is the object of type 1. The one the physics uses is at `0x568488` (3 slots of 0x6160):
solid ground at `+0x5e0`, solid objects at `+0x610`, and the terrain grid: columns and rows `+0x740`, heights as shorts `+0x750`, original heights `+0x748`,
size in metres `+0x758`, height range `+0x760`, corner `+0x764`, surface layers `+0x770`, ruts `+0x7a8`.
`height = corner.y + (value + 32768) / 65535 * range`. Checked in the game: the rear axle is 0.30 m above it, the size of the wheel.

## Controls

`0x586ec0` holds 200 slots of 0x150 bytes: used `+0`, name `+0xc`, kind `+0x2c` (1 zero to one, 2 minus one to one, 3 pressed, 4 held), value `+0x14c`.
The game reads one with message 742. The 28 of the rider start with `CTRL_`.

## Time

The only clock is `timeGetTime`. The main loop waits until at least one clock millisecond has passed, so a full stop would hang the game:
let it go on at a twentieth at least. The frame limiter's milliseconds are at `0x566778`.

## Changing its code

- The program never looks at its own code while it runs, so hooks work by a jump at the start of a function. Online only in the parts that draw, sound, show menus or play replays (`loader/src/looks.h`); before a session ends every byte is back.
- It was built as one piece (link-time optimised): 489 places call a function and count on registers that a function is normally free to change. A hook
  therefore keeps **all** registers for the caller, decimals too (`loader/src/code_entry.asm`). A `replace` in C++ cannot promise that: hook where you can.
- 4,293 functions have their beginning written in `.pdata`; some very small ones are not there. Where a jump does not fit, a function can only be called: 21 of the known ones.
- Making a hook stops the game's threads for a moment. MinHook would list the threads of the whole computer for that, 50 ms each time; ours takes 0.1 (`loader/src/threads.cpp`).
- Drawing goes `view_draw`, `piece_draw`, `mesh_draw`. A shader's number is made in `shader_make` and picked in `shader_use`, see [render.md](layouts/render.md).
- Keyboard and mouse: DirectInput for riding, shared with other programs, so the window still gets normal messages, which the menus use.

## Off limits

The random number (`0x39268c`) and the start gate's timer could tell a mod when the gate drops, so both are closed online, as are all raw reads.

The game checks bike files and reports mismatches to servers. The SDK must not patch, bypass or fake these.

### What the game checks

Read from its code, so that mods can warn about it. Nothing here is touched or answered by the SDK. A server can remove a player for "Cheat" with one of these reasons:

| Reason | What was seen to be looked at |
|---|---|
| Bike Physics | a sum over the bike's files. Closed online in the SDK |
| Bike Setup, Helpers | not followed up: only the names are known. The setup and the aids are closed online |
| Tearoffs | check numbers of the visor's picture files (messages 172 and 173). Both are closed |
| View Settings | the camera places stored with the bike (`camera.target`, `camera.onboard`, `camera.helmet`) and the goggles' picture. Closed online |
| Effects | the files of dirt and rain on the visor. Closed online (`visor`) |

A head cam that only moves the camera of the frame being drawn is not among them, but it is a view setting by any other name: say so next to the switch.
This list can be wrong or incomplete, and a server or an update can look at more.

## Supporting a new build

Until this is done the loader stays asleep in a build it does not know, and the game runs as if there were no mods.

1. Find the addresses in the new build: `loader/src/game.cpp` for the loader itself, `loader/src/looks.cpp` for what is open online, `map/` for everything else.
2. Run `python tools/make_map.py` and build.
3. Load any bike offline and run `python tools/check_map.py`. It only reads, and shows what is at every place of the map.
