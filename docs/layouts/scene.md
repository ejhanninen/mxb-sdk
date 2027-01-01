# Scene: layouts, and what stayed open

> **Take this as a good lead, not as a fact.** It comes from reading beta21g's code and watching it run, and it can be wrong or incomplete. Values differ between bikes,
> tracks, settings and computers, and an update of the game can change or move anything. Try it yourself, offline, before you build on it.

All addresses are RVAs, all offsets hex. "Seen" = confirmed by reading the running game; the rest was read in the code.
Handle table: `{int count; {int id; pad; void* record}[count] at +4, 16 bytes each}`. Add 0x15baa0, find 0x15bcd0, by index 0x15bdb0, count 0x15bca0, remove 0x15be50.

## Groups in messages.inc that are called something else than they are
| Messages | Called now | Really |
|---|---|---|
| 113 | material_scroll | glow colour of a material (114 is the one that moves a texture) |
| 96 | two arguments | has a third int (object +26c): 1 = the see-through object still hides what is behind |
| 191-195 | meshes | clouds of particles, drawn |
| 218-228 | particles | shadows (218-222, 227) and soft shadows (223-226, 228) |
| 210-216 | scene effects | reflections |
| 229-232 | 2D drawing | flares in the 3D scene |
| 377-384 | game cameras | particle simulation and emitters |
| 246, 247 | 2D drawing | events of menu windows |
| 172, 173, 196, 197, 385, 386 | - | closed: check numbers of settings |

## Tables (seen, unless marked)
| Address | What | Record |
|---|---|---|
| 57cc60 | 10 views, in place | 750 |
| 57c0a0 | 12 cameras, in place (+4 fov, +20 view matrix, +60 matrix) | e4 |
| 581700 | 100 lights, in place | 3c |
| 581600 | 10 light sets, in place | 18 |
| 399070 | clouds of particles | f0 |
| 565cb0 | particle simulations | e0 |
| 57cb68 / 57cb60 | shadows / soft shadows | 3f0 |
| 581580 / 581588 | live reflections / fixed surroundings | 138 / 40 |
| 5815a0 | 10 pointers to sets of marks | 130 |
| 398478 | sets of 3D texts | 20, item 7c |
| 582e80 | 100 pointers to flare sets (code) | 130 |
| 584890 | fonts | 4a38 |
| 399060 | 2D pictures | 158 |
| 398470 / 398468 | model templates / animation sets | 260 / ? |
| 584870 | objects | 1910 |
| 584880 | boxes drawn as lines (code) | ? |

## Light, 3c bytes (seen)
+0 used, +4 type (0 sun, 1 point, 2 spot), +8 pos3, +14 fade per metre, +18 dir3, +24 rgb3, +30 cos inner, +34 cos outer, +38 falloff.
Strength of a point light: 1 up to 1/fade metres, then 1/(d*fade)^2, then 0 past a limit (0x23f180). Every object gets ONE light per frame: the weighted
mean direction and the sum of the colours, worked out at its middle (0x23f530 -> object +270, +27c, +288). A lamp therefore lights an object as a whole, and
the track as a whole at the place 0,0,0: point lights do not make a spot of light on the ground.

## Particles
Cloud (f0, seen): +0 flags (1 picture, 4 stretched, 8 flat, 10 unlit), +4 max, +8 count, +10 data, +18 stretch, +c8 w,h, +d0 pixels, +d8 GL texture, +dc log2 of pictures.
Point (24): +0 pos3, +c rgba, +10 velocity3, +1c size, +20 picture (byte).
Simulation (e0, seen): +0 max, +8 slots, +10 gravity, +14 drag, +18 life, +1c start size, +20 end size, +24 colour keys n, +28 red {time,value}[5], +50 green, +78 blue,
+a0 alpha keys n, +a4 {time,value}[5], +cc colour factor3, +d8 emitter table. Creation parameters (cc): 0 max, 4 life, 8 gravity, c drag, 10 start, 14 end, 18 n, 1c.. red, 44.. green, 6c.. blue, 94 n, 98.. alpha, c0 factor3.
Slot (4c): +0 strength, +4 start3, +10 velocity3, +1c time, +20 place3, +2c velocity now3, +38 used, +3c age, +40 size, +44 rgba, +48 picture.
Emitter: +c radius, +10/+1c side axes, +28 off, +2c pos3 (seen), +38 rate, +3c time left, +40 strength, +44 velocity3, +50 angle, +54 length of the velocity.
Step per time slice: 0x12a180 -> 0x1299c0; new point 0x1298a0; every frame the game reads with 384 and sends with 192 (0x5a2b0; from a replay 0x59c50).
In 0x5a2b0 the three crash effects are sent with the id of the simulation in place of the cloud's; both ids were equal in the running game, so it does no harm there.

Game effect block (8cd4): +0 sim, +4 cloud, +8 count, +c records[1000], +8cac kind (0 wheel, 1 slip smoke, 2 crash, 3 exhaust), +8cb0 min_speed, +8cb4 min_slip,
+8cb8 exit_speed_scale, +8cbc exit_angle, +8cc0 exit_variance, +8cc4 frequency, +8cc8 size_speed_scale, +8ccc size_slip_scale, +8cd0 momentum_scale (seen).
Rider's effects block = slot (f4ee20 + n*5b24) + 4eec: emitter ids +0 (smoke 2, water 2, then dry/wet pairs for two wheels: soil, compact, soft, sand, gravel), +60 mark state, +a8 wake state,
+198 exhaust emitter, +19c place, +1a8 direction, +1b4/+1b8 revs, +760 state read by 0x507f0.

## Marks on the ground
Set (130): +0 max, +8 marks (98 each), +10 w,h, +20 GL texture, +24 one colour on, +28 colour, +2c metres per picture, +30 hidden, +34 late, +38 box min3, +44 box max3, +50 cell, +70 tree (seen up to +50).
Mark given to 200/201 (58): +0 continues, +4 point before3, +10 width a, +14 width b, +18 from3, +24 to3, +30 normal3, +3c normal3, +48 rgba, +4c rgba, +50 distance so far, +54 length.

## 3D text
Set (20): +0 font, +4 hidden, +8 near, +c near fade, +10 far (200), +14 far fade (50), +18 items (seen). Item (7c): +0 text, +64 rgba, +68 box colour, +6c pos3, +78 height.
Distances are scaled by the camera's opening angle, so tags stay readable when zoomed in.

## View (750)
+0 used, +4 number, +8 skipped, +10 (from the area), +14 w, +18 h, +1c left, +20 right, +24, +28 bottom/top, +30 camera, +38..44 tangents, +48..54 near window, +58..64 far window, +68 near asked, +6c near used, +70 far,
+74 world to screen, +b4 main view for more monitors, +b8 keep 4:3, +bc flipped, +c0 mode, +c4 no perspective, +c8 half width, +d0 corners, +130 planes, +190 no wet mirror, +194 no plants, +198 no loose dirt, +1a0 + slot*2d8 lens layers.
Order inside one view (0x24f9c0): soft and moving shadows -> wet ground mirror -> sky and horizon objects -> plants' ground part -> solid and cut-out pieces -> marks, loose dirt, plants (0x24e7b0) -> see-through pieces
-> line boxes -> 3D text -> flares -> particles; then the lens layers (0x252790). Before all views: mirrors in models per view (0x2513a0), TV screens (0x251800).
Pieces of all objects go in one list (0x57cb58, count 0x57cb50), sorted by 0x24b8a0 and drawn by 0x24e9c0. Piece (80): +0 object, +8 flags (1 gets shadows, 2 wet mirror), +10 surface, +18 node, +30 GL texture, +34 class (0 solid, 1 cut out, 2 see-through), +50 distance.

## Object (1910), additions
+10c kind (0 thing, 1 track), +110 flags 20 sky, 40 horizon, 80 opacity on, 100 hidden, 200 skinned, 400 gets shadows, 800/1000 nodes moved/placed, 2000 has shape changes (seen), +118 parent node, +15c/+168 box, +174 matrix kept, +1cc middle3, +1d8 radius, +1e8 detail in use,
+258 one IK round, +26c see-through but hides (third argument of 96), +270 light dir3, +27c light rgb3, +288 matrix of the light, +2c8/+2cc shade known/value, +2d0 live reflection (seen), +2d4 fixed surroundings, +2d8 mirrors n (5), +2e0 mirrors (1d8 each),
+a40 TV screens n (11), +a48 screens (178 each), +18f8 plants, +1900 not in view, +1904 only in view.
Node (3f8): +a8 angles, +b4 shift, +284/+288/+28c lowest picture number of material layers 1-3 for this node (message 127), +2c0 shapes n, +2c8 shapes (30 each, up to 5, in the node itself), +3b8 shape in use, +3c0 box, +3d8 limits on, +3dc limits.
Material: +20 glow3, +2c moved, +30 u, +34 v, +38 layers n, +40 layers (60 each: +0 shader, +8 surface, +40 texture, +4c picture, +50 colour3).
Texture: +64 flags (20 mirror, 40 editable, 800 cube, 1000 TV), +94 extra pictures, +98 list (28 each), +a8 original, +b0 working pixels, +b8 changed, +bc stencils n, +c0 stencils (20 each).

## Track model (object +1e0) of the drawn track
+14e8 ground search, +1538 wet mirror possible, +153c on, +1540/+1544/+1548 values, +1878 shade data, +1908 scenery n, +1910 scenery (94 each), +1918 flag tables n, +191c flag tables (130 each: name, +104 n, +108 {wind limit, time}),
+24fc wind speed, +2500 wind direction, +2504 moving textures n, +2508 {material, time}, +28b0 loose dirt.
Scenery entry (94): +0 kind (0 turning, 1 flag), +4 object, +8 axis3, +14 time of a turn, +18 radius, +1c place3, +28 angle3, +34 parent, +38 flag table, +3c random start, +40 textures n, +44 {material, time}.
Track ids: f432e4 object (seen), f432e8 sun, f432ec light set, f432f0 sky time (seen), f432f4 weather (seen), f432fc gates n f432f8 (seen, 20), f433c4 countdown board, f433e8-f433f8 start lights, f433fc/f43400 pit lights, f43404 clock, f43440 results,
f43478 marshals (2c each, n f43474), f44674 flag man, f44690 more objects (n f44684), f4469c roof areas (98 each, n f44698), 3e61d0 pit board (seen).

## Not found out
- 247: single meaning of its four answers. 151: sixth argument. 217: arguments a and b. 141, 144: single arguments. 139: only read, looks like a debug display.
- There is no ray test against objects in the engine part 210000-269000; only the straight up/down search in the drawn ground (0x222660).
- No message for: place and range of a light, flat/unlit particles, views without perspective, number of a mirror's range. The fields can be written.
- Texture flag 80, box record of 584880, plant map values (16 bit) one by one, what decides that model pictures get the TV or mirror flag.
- Packed or encoded picture data in models was left alone on purpose.
- Not seen live: tyre marks with content, TV screens, mirrors, marshals, moving scenery, light sets; writing was not tried.
- Mark limits (slip needed, width) are constants in 0x3ad50, not settings.
