# looks: layouts of bike, rider and cameras (MX Bikes beta21g)

> **Take this as a good lead, not as a fact.** It comes from reading beta21g's code and watching it run, and it can be wrong or incomplete. Values differ between bikes,
> tracks, settings and computers, and an update of the game can change or move anything. Try it yourself, offline, before you build on it.

Addresses are offsets from the program's base (0x140000000). "seen" = read in the running game, "code" = read in the program, "guess" = not proven. Without a mark: code.
Message numbers are engine messages (dispatcher at `*0x566c48`; decimals are passed as double). Matrices are 16 floats, row by row, position in the 4th column.

Contents: 1 pose, 2 rider slot, 3 gfx set, 4 movement rules, 5 animations, 6 animation state on the bike, 7 templates, 8 cameras, 9 file formats, 10 object in memory, 11 gauges and pit board, 12 visor, smoke, spray, 13 not found out.

## 1. Pose of a rider (0x760 bytes, at slot + 0x50c4)

Slot = 0xf4ee20 + i * 0x5b24. Filled every frame by 0x15f10: own bike with message 606 (0x1b0bd0), remote and replay riders with 0x15370. Used by 0x591f0 -> 0x51a80 (sounds) and 0x522d0 (picture). To change it for every rider: after 0x15f10, before 0x591f0.
Seen: chassis matrix, throttle, clutch, gear, turns per second, standing, distance, fork, shock, wheel radius, surface, dirt. The rest: code.

| offset | type | meaning |
|---|---|---|
| +0 | int | riding |
| +4 | matrix | chassis |
| +44 | float[3] | velocity |
| +50 | float | speed |
| +54 | float[3] | spin |
| +60 | float[3] | acceleration in g |
| +6c | matrix | steering |
| +ac, +b0 | float | steer ratio, steer angle |
| +bc | matrix | upper fork |
| +fc, +1c4 | wheel (0xc8 bytes) | front, rear; see below |
| +28c | matrix | fork, lower part |
| +2cc, +2d0, +2d4 | float | fork travel, speed, travel 0..1 |
| +2dc | matrix | swingarm |
| +31c, +320, +324 | float | shock length, speed, travel 0..1 |
| +32c | int | type of rear suspension |
| +330, +370 | matrix | linkage |
| +3b0 | float | engine load |
| +3b4 | float | engine turns per second |
| +3b8 | int | engine stopped |
| +3c0, +3c4 | float | fuel, water temperature |
| +3d0 | int | starter / backfire sound |
| +3d4, +3d8 | float | crank turns, clutch turns |
| +3f8 | text | engine map name |
| +40c | float | lean in degrees |
| +410, +414, +418, +41c | float | throttle, front brake, rear brake, clutch |
| +420, +424, +428 | | shift lever, gear, shift event |
| +42c | float | dirt on the bike |
| +430, +434 | int | fallen, ms since the fall |
| +438 | matrix | rider |
| +478, +47c, +480 | float | standing, forward/back, sideways |
| +484 | float | wheelie (from 15 to 30 degrees) |
| +488, +48c | float | look up/down, look sideways |
| +494, +498 | float | feet when stopping/starting: position, side |
| +49c, +4a0, +4a4, +4a8 | | gesture: id, position, phase (whole number), weight (decimal) |
| +4ac .. +4b8 | | raise arm: on, position, phase, weight |
| +4bc .. +4c8 | | clutch fingers: same four |
| +4cc .. +4d8 | | front brake fingers |
| +4dc .. +4e8 | | gear foot (1 up, 2 down) |
| +4ec .. +4f8 | | rear brake foot |
| +4fc, +504, +508 | | look to a side: side, phase, amount |
| +50c | float | distance ridden |
| +510, +514 | | has slid, dirt on the rider |
| +518 | float | sitting on the ground |
| +51c, +520 | | in the air (0/1), amount that follows it by 4 per second |
| +524, +528, +52c, +530 | | direction (-1, 0, 1), seconds, state, seconds x 5 (up to 1), from bike +23be4, +23bf0, +23bec; guess: side of the next tight bend under hard braking (see 13) |
| +534, +538 | | foot dab: side (-1, 0, 1), depth by lean 20 to 60 degrees |
| +53c, +540 | | dab: moving, weight (0.15 s) |
| +544 | matrix | body, for the dynamic view |
| +584 | matrix | head, for the static view |
| +5c8 | int | ms |
| +5cc | float[3] x 5 | smoothed values |
| +608 | int | state (2 = no rider) |
| +60c | matrix | stand / linkage |
| +6a4 | float | share of weight on the front, percent |
| +6e8 .. +70c | float | suspension frequencies and damping |
| +720 | matrix | not made out |

Wheel (0xc8 bytes): +0 matrix, +40 spin (rad/s), +44 radius, +48 loaded radius, then contact point, normal, velocity; +74 surface, +78 wetness, +94 compound, +98/+9c/+a0 tyre layers, +a4 dirt.

## 2. Rider slot, what matters for looks

| offset | meaning |
|---|---|
| +30 | bike name; +90 bike paint; more names from +b0 (0x20 each) |
| +270 | state |
| +274 | gfx set (section 3); the first-person set is 0x3c4 bytes further |
| +4eec | spray block; +198 exhaust emitter, +19c position, +1a8 direction, +1b4 top_rpm/60, +1b8 max_rpm/60 (emitter, position, direction seen) |
| +50a8 | camera target |
| +50ac | remote rider |
| +50bc | name tag |
| +50c4 | pose (section 1) |
| +5b0c, +5b10 | rider stand object, hidden |

## 3. gfx set (dword index n: address = slot + 0x274 + 4 n)

| n (hex) | meaning |
|---|---|
| 0; 1-3 | chassis object; its offset |
| 4, 5 | wheels |
| 6-9 | contact shadow helpers |
| a, b; c, d | rims; blurred rims |
| e-10, 11-13 | wheel offsets |
| 14; 15-17 | steering; offset |
| 18; 19-1b | front suspension; offset |
| 1c; 1d-1f | rear suspension; offset |
| 20-22 | throttle grip: part, axis, greatest turn |
| 23-25 | brake lever (seen, for example 4, 6, 30.0) |
| 26-28 | rear brake pedal |
| 29; 2a; 2b-2d | pedal chain (IK); its part; target |
| 2e-30 | clutch lever |
| 31-33 | shifter |
| 34, 35 | clutch: part, axis |
| 36; 37-39; 3a | shock: link part, position, chain (IK) |
| 3b, 3c, 3d, 3e | shock slide: part, axis, reflength, slidescale |
| 3f, 40, 41, 42-44 | chain: IK, simple, engine part, position |
| 45, 46; 47, 48 | tyre side materials; tyre materials |
| 49-5c; 5d-70 | frames of the side; frames of the tyre (2 x 10 each) |
| 71, 72, 73 | chain material, axis, ratio (seen, for example 2, 2, 0.035) |
| 74, 75 | rider loaded, rider object |
| 76, 77; 78 | boots; helmet |
| 79 | helmet camera model |
| 7a-7c | rider offset |
| 7d, 7e | neck brace, body protection |
| 7f-d8 | animation numbers (section 5) |
| d9, da, db, dc | full lean, look sideways, look up, look down (seen, for example 55, 100, 20, 80 degrees) |
| dd, de | IK of left and right hand |
| df; e0; e1-e3; e4-e6 | left grip: mode, part, position, direction |
| e7-ee | right grip, same |
| ef, f0 | first-person set exists, shown |

By byte offset: +780 bike shadow group, +784 contact shadow group, +788 rider shadow group, +78c reflection probe, +790 combined_dirt, +794..+7ac which parts use the mud colour, +7b0 hidden, +4c54..+4c70 debug shapes. Mud colour: 0x3e70e8, three floats (seen, for example 0.52, 0.42, 0.32).

Functions: 0x4c910 attach templates, 0x4a5f0 find parts and animations, 0x44990 show, 0x44b00 hide, 0x4dc70 hide all, 0x4dd70 transparency, 0x4d7b0 / 0x4ccf0 / 0x4db40 repaint, 0x4cc50 stand, 0x44840 delete objects, 0x4dfc0 free everything.

## 4. Which value moves what (0x522d0)

| part | value | how |
|---|---|---|
| throttle grip, levers, pedals | pose control 0..1 | control x greatest turn around axis 0 x, 1 y, 2 z (+4 = other way); message 122 |
| clutch basket | clutch turns | x 360, message 122 |
| shock slide | shock length | (length - reflength) x slidescale, message 123 |
| shapes in the steering | steer ratio | (1 - ratio) / 2 |
| shapes in the fork | fork travel 0..1 | direct |
| shapes in chassis and swingarm | shock travel 0..1 | direct |
| rim or blurred rim | wheel spin | blurred from 10 rad/s |
| tyre picture | wheel spin, compound | picture 1 from 20, 2 from 65 rad/s, plus compound x 3; message 112 |
| chain | turn of the rear wheel seen from the swingarm, x ratio | texture slides, message 114; blurred picture from 20 rad/s |
| mud on the bike | dirt | steps above 0.1, 0.5, 0.9; message 117 |
| mud on the rider | rider dirt | steps at 0.1666 and 0.5 |
| tyre layers | wheel +98..+a0 | steps at 0.1 and 0.7 |

No code was found that moves needles or lights on the bike model.

## 5. Rider animations (gfx set index 7f-d8)

Numbers are found by name with message 130 when the rider is attached (0x4a5f0).

Layers are set with message 135 in 0x4a5f0 and were seen on the rider object; an animation without that call stays on layer 0. Names are compared without regard to capitals.

| n (hex) | animation name, in this order | layer |
|---|---|---|
| 7f-81 | leaning sitting back / leaning sitting / leaning sitting forward | 0 |
| 82-84 | leaning standing back ground / leaning standing ground / leaning standing forward ground | 0 |
| 85-87 | leaning sitting back jump / leaning sitting jump / leaning sitting forward jump | 0 |
| 88-8a | leaning standing back / leaning standing / leaning standing forward (in the air) | 0 |
| 8b-8d | leaning standing back groundsit / leaning standing groundsit / leaning standing forward groundsit | 0 |
| 8e-90 | leaning back leg dangle / leaning leg dangle / leaning forward leg dangle | 3 |
| 91, 92 | torso lean sitting / torso lean standing | 2 |
| 93-9e | head lean ... : sitting, standing ground, sitting jump, standing; each back / middle / forward | 0 |
| 9f, a0, a1, a2 | Change Gear Up / Change Gear Up Blend / Change Gear Down / Change Gear Down Blend | 0 * |
| a3, a4 | Rear Brake / Rear Brake Blend | 0 * |
| a5 | Kickstart | 3 |
| a6, a7 | Clutch / Clutch Blend | 2 * |
| a8 | Raise Arm | 4 |
| a9, aa, ab, ac, ad | Complaint Sitting / Complaint Standing / Frustration / Celebration Sitting / Celebration Standing | 3 |
| ae-b7 | Nac Nac / No Feet / Can Can / Heel Clicker / Indian Air / Point Back / Ruler / Superman / Super Nac / Taunt | 3 |
| b8, b9 | Wheelie Sitting / Wheelie Standing | 3 |
| ba | Throttle | 0 |
| bb, bc | Front Brake / Front Brake Blend | 2 * |
| bd, be, bf | left foot stop / right foot stop / both feet stop | 1 |
| c0, c1, c2 | left foot start / right foot start / both feet start | 1 |
| c3, c4 | dab left / dab right | 2 |
| c5, c6 | push forwards / push backwards | 3 * |
| c7, c8, c9, ca | LookBack Left Sitting / LookBack Left Standing / LookBack Right Sitting / LookBack Right Standing | 3 |
| cb-d0 | look left / look right / look down left / look down right / look up left / look up right | 2 |
| d1 | Tearoff | 3 |
| d2-d5 | Detach Left / Detach Right / Slide / Slide Stop | 5 |
| d6-d8 | highside detach / highside midair / highside land (no code starts them) | 0 * |

\* not in the riding style that was running (its 75 animations do not hold these), so this layer is from the code only. It also shows that a style may leave animations out.

**Weights of layer 0.** s = standing, a = in the air, g = sitting on the ground, f = forward/back (-1..1).
Position in the animation = (1 - lean / full lean) / 2.
Sitting (1-s)(1-a)(1-g)(1-|f|); on the ground the same with g for (1-g); jump (1-s) a; standing on the ground s (1-a); standing in the air s a. The share |f| goes to the forward or back version.
**Others.** Upper body: position from |x|^0.75. Feet: (1 - cos(2 pi phase)) / 2 while the phase is below 0.5. Look: pose +488 and +48c over the ranges d9-dc. "Blend" versions play in the first half of blending in. A higher layer covers the lower ones by its weight (0x220050).
**Hands.** The left hand lets go in gestures 5, 6, 7, 16, 1a, 1d, 1e and with a raised arm; both off in 10-13 (decimal: the fall).

| gesture id (hex) | what | seconds |
|---|---|---|
| 1, 2 | push forwards, backwards | 1.5 |
| 3, 4 | look back, sitting | 0.5 |
| 5 | tear-off | 0.9 |
| 6, 1d | complaint sitting, standing | 1.2 |
| 7, 1e | celebration sitting, standing | 1.6 |
| 8 | frustration | 1.3 |
| 9 | kickstart | 3 |
| a, b | thrown off left, right | 1.3 |
| c, d | sliding (loop 1.5 s), coming to rest (below 0.5 m/s) | 2.5 for the second |
| e-10 | highside; never set | |
| 11-1a | tricks | 1.5 |
| 1b, 1c | look back, standing | |
| 1f, 20 | wheelie | 0.75 |
| 21 | leg dangle | 0.75 |

Blending: 0.2 s (0.4 for 1b, 1c, 1e), raise arm 0.45, fingers 0.1, dab 0.15.
Message 602(bike, kind, value, amount): kind 0 gesture, 1 raise arm, 2 look to a side (1 left, 2 right). The value of kind 0 is **not** the gesture id: the game sends 1 look back, 2 complaint, 3 celebration, 4 frustration, 5 tear-off, 6-15 (decimal) tricks, 16 wheelie, 17 leg dangle, 0 none. The handler picks the sitting or standing version (standing above 0.25) and the side to look back.

## 6. Animation state on the simulated bike (own bike only)

Handler for the decisions: 0x1a8560. Start of a gesture: 0x1b4cb0.

| bike + | meaning |
|---|---|
| 2391c | stance type (0 sport, 1 and 2 motocross) |
| 23924, 23944 | fallen, seconds since the fall |
| 239cc | body matrix |
| 23b7c, 23be0 | 25 last values of +24a68 x 9.81, and their mean |
| 23f18, 1c, 20 | foot dab: 0 none, 1 held (up to 0.5 s), 2 out, 3 back; side; seconds |
| 23f3c, 23f40 | feet when stopping: position, side |
| 23f44, 48, 4c, 50, 54 | gesture id, let go, time, blend state, blend timer |
| 23f58, 5c, 60, 64 | raise arm: on, position, phase, blend |
| 23f68, 70, 74 | clutch fingers: on, phase, blend; start at 10 percent lever |
| 23f78, 80, 84 | front brake fingers, same |
| 23f88, 8c, 90, 94 | gear foot: 1 up / 2 down, position, phase, blend |
| 23f98, a0, a4 | rear brake foot; only without a gesture |
| 23fa8, ac, b0, b4 | look to a side: side, wanted, phase, shown; 3.5 per second |
| 241cc, 241d0 | body touches the ground, how deep |
| 241d4, 241d8 | metres slid on soil-like ground, has slid |
| 241e0 | dirt on the rider |

Foot down below 4 m/s (8 on surface 5, 12 for the sport stance). A fall starts in 0x1a7ad0 (thrown off left or right by the sign of +0x3888). After that the rider is **one stiff body** (0x1a7c20: spring 70000, friction 1.5 x the push of the ground, which stops at 10000), no ragdoll with joints.
Trick waiting for the jump: 0xe626c0 (number), 0xe62720 (ms left, 2000 at the choice), chosen in 0x6d000.

## 7. Templates

Limits the loaders keep in memory: 10 bikes, 2 riders, 5 helmets, 5 boots, 2 tyres, 2 animation sets.

| table | address | entry | count at |
|---|---|---|---|
| bikes | 0xf4ede8 (pointer) | 0x4334, looks from +5d0 | 0xf48218 |
| riders | 0xf3dc68 | 0x1224 | 0xf3dc60 |
| boots | 0xf4edb0 | 0x208 | 0xf3db58 |
| helmets | 0xf3dc70 | 0x268 | 0xf3dc64 |
| protection | 0xf432a8 | 0x1ec | |
| helmet cameras | 0xf48610 | 0x188 | 0xf4ee00 |
| tyres | 0xf48618 | 0x608, looks from +1f8 | 0x109decc |
| riding styles | 0xf3e220 | 0x354 | 0x109de8c |
| paints: bikes, suits, protection | 0xf4edf8, 0xf3dc90, 0xf4edd0 | 0x18c | 0x109de88, 0xf3db50, 0xf432c0 |
| fonts: misc, rider | 0xf4eda0, 0xf48658 | 0x188 | 0xf3db9c, 0x109dea4 |

Player's chosen names: texts from 0xe55520 to 0xe55740, race number 0xe552b0.

**Bike looks** (offset from +5d0). Names become part numbers when the bike is attached; after that only the gfx set counts.
Models: chassis +24, shadow +28, ambientshadow +2c, steer +30/+34, front_susp +38/+3c, rear_susp +40/+44.
throttlegrip name +48, axis +ac, maxrot +b0. brakelever +b4, +118, +11c. rearbrakepedal +120, +184, +188; has link +18c, link +190, reference +1f4, position +258, linkpos +264, mastercylinder +270, position +2d4. clutchlever +2e0, +344, +348. shifter +34c, +3b0, +3b4. clutch +3b8, axis +41c.
shock +420, name +424, reference +488, position +4ec, turn +4f8, link +504, position +568, slideaxis +574, slidescale +578, reflength +57c.
chain +580, name +584, reference +5e8, position +64c, turn +658, second position +664, turn +670, engine link +67c, position +6e0, texture +6ec, axis +750 (u 0, v 1, -u 2, -v 3), ratio +754.
leftgrip type +758, link +75c, position +7c0, direction +7cc. rightgrip +7d8, +7dc, +840, +84c.
Offsets: chassis +858, front_wheel +864, rear_wheel +870, steer +87c, front_susp +888, rear_susp +894, rider +8a0. Number textures: chassis +8ac, steer +910.

**Rider**: +e8 folder, +31c loaded, +320 model, +324 shadow, +328 and +38c bones for the boots, +3f0 bone for the helmet; left hand: +454 reference, +4b8 position, +4c4 turn, +4d0 end bone, +534 root bone; right hand: +598, +5fc, +608, +614, +678; +6dc neck brace bone, +740 protection bone, +7a4 number texture, +808 name texture, +86c number of joint limits (up to 20), +870 limits (0x7c each: name[100], 6 floats), +1220 own mud colour.
**Boots**: +1f0 loaded, +1f4 models[2], +1fc shadows[2], +204 mud colour. **Helmet**: +1f4 model, +1f8 shadow, +1fc bone for the helmet camera, +260 mud colour.
**Riding style** (rider\animations\<style>\gfx.cfg: anim, anim2 ..., maxlean, headmaxrot, headmaxpitchup, headmaxpitchdown; loader 0x49bb0): +1ac loaded, +1b0 number of files, +1b4 files (100 ints), +344..+350 the four limits.

## 8. Cameras

### Riding camera: 0xb6b0
Mode 0x3df798 (0 static, 1 dynamic, 2 outside; seen), only two views 0x3df79c, next view 0xb640, reset 0xaff0, name on screen 0x104d0 (3000 ms), save 0x107a0.
Result: matrix, +40 field of view, +44 velocity, +50 show first-person models, +54 kind.
Copy of the last one: 0xe54398 matrix, 0xe543d8 velocity, 0xe54394 rider shown, 0xe543e4 look sideways, 0xe54388 ms of the frame (seen).
Look with the stick: +-60 degrees, dead zone 0x3dfb38, curve 0x3dfb3c, smoothed value 0x3dfb40 at 600 degrees per second. Keys: 0xf3da94 change view, 0xf3da98 look back, 0xf3da9c sideways.
Seat offsets: 0xf3db80 static, 0xf3db88 dynamic (sideways, up); limits 0xf3db90, 0xf3db94; saved in profiles\<profile>\cockpit\<bike>.ini (0x140c0 load, 0x14300 keys, 0x14810 save).
After a crash the camera glides: 0x3e6300 matrix, 0x3e62f0 velocity, 0x3e62fc time (speed / 19.62 s). The outside view always uses 75 degrees.

| view setting (live) | address |
|---|---|
| fov, tilt, pitch | 0xe559dc, e0, e4 |
| shift sideways, up, along; dynamic_shift | 0xe559e8, ec, f0; f4 |
| corner_anticipation (0 off, 1 track, 2 lean), scale | 0xe559f8, fc |
| lean_heading_scale, free_look, free_look_input | 0xe55a00, 04, 08 |
| mode, show_HUD, show_riderstand | 0xe55a0c, 10, 14 |
| outside view: mode, dynamic, corner_anticipation, free_look, follow_bike, distance, height, latoffset | 0xe55a18, 1c, 20, 24, 28, 2c, 30, 34 |

### Track, on-board and helmet cameras (messages 393-404)
Track camera sets: number 0x55024c, pointer 0x550250. Set, 0x40 bytes: +4 name[32], +24 surface, +28 number of cameras, +30 cameras, +38 camera in use. (Code only.)

| camera (0x74 bytes) | meaning |
|---|---|
| +0 | type: 0 stands and turns to the rider, 1 fixed, 2 slides between two points, 3 slides on an arc |
| +24, +30, +34 | position, up/down, heading |
| +3c | field of view |
| +40, +4c | second point, centre of the arc |
| +58, +5c, +60 | limited, from, to (metres along the track) |
| +64, +68, +6c, +70 | own zoom, reference, least, most |

Choice (0x11bfe0, 0x11b8c0): the nearest camera whose range holds the rider; types 1-3 need the rider's box in view, others an angle below 90 degrees. Without a field of view: 60.

Targets: 0x550260, 50 x 0x574 bytes (seen).

| target + | meaning |
|---|---|
| 0, 4 | used, active |
| 8, 14, 18 | position, surface, size |
| 24, 64, a4 | matrices of chassis, steering, helmet |
| e4 | velocity |
| f0 | number of on-board cameras (up to 10) |
| f4 | on-board cameras, 0x3c each: name[24], +18 part (0 chassis, 1 steering), +1c position, +28 two angles, +34 field of view, +38 gyro |
| 34c | ref_rot |
| 358 | number of helmet cameras (up to 10) |
| 35c | helmet cameras, 0x34 each: name[24], +18 position, +24 two angles, +30 field of view |
| 564, 570 | centre, metres along the track |

Camera numbers: 1 to number of sets, then on-board, then helmet. Templates of both kinds: 0x550258 (0x490 each).

### Replay and spectator: 0xc3b60
0x4ca2a8 watched rider (-1 none), 0x4ca2a0 camera number, 0x4c91d4 how many. 0 = automatic; 1..n = cameras of the target; then orbit, bike-fixed, free camera, and free walking (only with a head tracker). View number: 0x4c9190.

| | place | angles | field of view | step |
|---|---|---|---|---|
| free | 0x4ca3c8, cc, d0 | heading 0x4c91a0, up/down 0x4c91a4 (+-80), tilt 0x4c91a8 | 0x4c91fc (1.5 to 90) | 0x4ca3f0 (1 to 6: 1.25 x 2^n) |
| orbit | distance 0x4c91bc (1.5 to 5.5) | 0x4c91d8, 0x4c91dc (5 to 40), 0x4c91e0 | 0x4c91f4 (40 to 80) | 0x4ca28c |
| bike-fixed | 0x4ca268, 6c, 70 (+-5, 0 to 5, +-5) | 0x4c91e8, 0x4c91ec (+-40), 0x4c91f0 | 0x4ca298 (40 to 80) | 0x4c91e4 |

Free camera look mode 0x4c91f8: 0 keys, 1 mouse, 2 looks at the rider. It is kept 0.1 m above the ground and inside the track box (10 m around, 100 m up). Its 15 controls: floats from 0xf3dae0 (sideways 2, forward/back 2, up/down 2, turn 2, up/down look 2, tilt key, faster, slower, zoom 2).
Menu cameras: 0x1e5e0, 0x8d100, 0xa7ae0 / 0xa7fa0, 0xe7bf0. Trackside screens: 0x8d50.

## 9. File formats (little-endian; int and float are 4 bytes)

### Model, .edf
Proven with looks/edf.py on 34 of 34 loose model files, read to the last byte. Those files had no skin, no shapes and only 4-channel pictures: skin, shapes and other picture formats are from the code only.

| part | content |
|---|---|
| start | "EDF\0", 6 floats box |
| groups | int number, 0x38 bytes each: floats 1-3 and 4-6 colours (mostly 1.0), int 11 = material, **counted from 1, 0 = none**; the others were 0 in all 34 files |
| vertices | int nv, then one block after the other: positions 12 nv, texture coordinates 8 nv, second coordinates 8 nv, colours 16 nv (4 floats), normals 12 nv (length 1), tangents 16 nv (4th number +1 or -1) |
| triangles | int nt, 3 ints each, **numbers count over the whole file**; the front is clockwise: (b-a) x (c-a) points against the normal in 96 percent of 4122 tested |
| parts | int number, each as below |
| materials | int number, each as below, followed by int number of extra ones (0x38 group record + material) |

Part: name[100], int flags, matrix (own place), second matrix (for flag 0x800), int parent (**from 1, 0 = none**), int number + children (**from 0**), int number + submeshes, int vertex count, int first vertex, [skin], [shapes], 6 floats box.
Submesh, 6 ints: 0, group (from 0), first triangle, number of triangles, first vertex, number of vertices. The submeshes' vertex counts add up to the part's (68 of 68).
Part flags: 0x100 own turn, 0x400 hidden, 0x800 second matrix used, 0x2000 skin, 0x4000 re-based, 0x8000 animated, 0x10000 shapes.
Skin (0x7c per vertex): position, normal, tangent (4), +28 number of bones, +2c ten bone numbers, +54 ten weights.
Shapes: int number; each: int keys, keys x vertices positions, normals, tangents (4), then the keys' floats.

Material: name[100], int flags, int width, int height, 16-byte id, int number of versions + 16-byte id each, then one picture block for the texture and each version; int ext (0, 1, 2). With ext:
A: int; 3 floats; int -> picture; int (2 = other flag) -> second picture. B: int; 1 float (used as shininess); int -> picture. C: int; 1 float; picture with versions. Only ext 2: D int; 3 floats. E int.
What A, C, D, E do on screen: **guess** (reflection, bump). Pictures inside A, B, C have no flags field.
Texture flags: 1 cut-out, 2 transparent, 0x20 name with MIRROR, 0x40 name starting W_ (can be drawn on), 0x1000 name SCREEN_LIVE.

Picture block: int size (with the 8 bytes that follow), int format, int second number (0 in all files seen), zlib data. Formats: 0 four channels, 1 three, 2 and 3 one, 4 and 5 cube of six faces.
Several scenes in one file: the last 8 bytes are "EXT\0" and an int size; at end - size: int offset of the materials, int number, each name[100] + int offset.

### Paint, .pnt (code only)
"PNT\0", name[100], int number; each: texture name[100], int width, int height, 16-byte id, int size, picture block. Extra pictures for a version: "<texture>#2". Up to 10 paints together, names joined with '|' (message 158 repaints a living object). Readers 0x20ab70, 0x20ad50.

### Animation, .anm (code only)
"ANM\0", int number; each: name[100], int frames, int tracks; each track: bone name[100], frames x 0x1c bytes (turn as x, y, z, w; position), float weight. The frames are spread evenly over position 0..1. Readers 0x21cf40, 0x2177a0.

### Levels of detail, .hrc (code only)
Text: level%d/scene (model file), level%d/name, level%d/switch (size on screen). Readers 0x214c70, 0x2174d0.

## 10. Object in memory (found with 0x15bcd0(*0x584870, number))

| offset | meaning |
|---|---|
| +10c, +110 | type (1 map); flags 0x80 see-through, 0x100 hidden, 0x200 skin, 0x2000 shapes |
| +114, +118, +11c | parent object, parent part, matrix |
| +1e8, +1ec, +1f0 | level in use, number of levels, levels |
| +218, +220 | materials: number, pointer (0x48 each) |
| +228, +230 | animations: number, pointer (0x98 each) (seen) |
| +238, +240 | layers: number, pointer (seen) |
| +25c, +260 | IK chains: number, pointer (0x1c8 each) (seen) |
| +268, +2d0 | opacity, reflection probe |
| +1900, +1904 | not in this view, only in this view |

IK chain: +0 mode, +4 target, +10 direction, +1c looseness, +20 and +30 second direction, +24 axis, +3c end bone name, +a0 offset, +ac middle bone name, +110 root bone name. Modes (message 138): 1 to a point, 2 to a point sliding along a line, 3 onto a plane, 4 plane from one side only.
Texture record: +64 flags, +68 width, +6c height, +94 versions, +a8 original pixels, +b0 pixels to draw on, +b8 changed, +bc / +c0 pages (0x20 each). Seen: w_plate 512 x 512, w_number 256 x 256, w_name 256 x 64.

## 11. Gauges and pit board

Block 0x109dee0 (0x19c bytes), from misc\hud\hud.cfg and the bike's hud.cfg. Loader 0x10a80, texts 0x10860, drawing 0x11e70 and 0x11b90, free 0x12330. Seen: the frame at +8 and the gear's place. The rev counter is from the code.

| offset | meaning |
|---|---|
| +4, +8 | picture; place and size (4 floats) |
| +18, +20, +24 | rev counter: centre, first angle, last angle |
| +28 | three kinds of ticks, 0x14 each: picture, colour, radius, width, height |
| +78, +7c, +80, +84 | numbers: font, size, colour; number of segments |
| +88.., +94.., +a0 | rev limits, angles, steps |
| +a8 | hide_tick2 |
| +ac, +b0, +b4, +b8, +bc | needle: picture, colour, width, height, radius |
| +c4 | gear text; +dc shift light picture; +f0 its turns |
| +f4, +10c | speed text, its label |
| +124, +13c, +154 | lap, last lap, best lap |
| +16c, +184 | water temperature, its label |

Pit board: loader 0x12ef0, update 0x13510, object 0x3e61d0, material 0x3e6240, texts 0x3e62d0, 0x3e62da, 0x3e62e4, shown 0x3e62bc. Rider aid icon: 0x3dfaf8 to 0x3dfb0c.

## 12. Visor, smoke, spray

Visor: 0x3dfd50 = 1 cleans; spots number 0x3dfd64, list 0x3dfd68 (0x18 each, up to 50; seen: place2, angle, size, +10 which picture, +14 its moment); rain drops 0x3e0258 (0x1e8 each, up to 50), rain settings 0x3e0224 to 0x3e0254.
Tear-offs: 0x109dec0 left (seen, for example 21), 0xf3dba4 = 1 pulls one, clock 0xf4edc0.
Particles: table 0x565cb0, system 0xe0 bytes, particle 0x4c, emitter 0x7c.
Definition for message 377, by int: 0 most particles, 1 life, 2 gravity, 3 drag, 4 start size, 5 end size, 6 number of colour steps and the steps (from 7), 0x25 number of opacity steps and pairs, 0x30-0x32 colour factor. The offsets were read here; the names come from scene.md, section Particles, where they agree.
Developer drawings of bike physics and links: 0xe5436c (debug/physics), 0xe53f04 (debug/links).

## 13. Not found out

- **Material parts A, C, D, E** in .edf and the first colour group's exact use. An exporter can write ext 0 (no extras).
- **.pnt, .anm, .hrc, skin and shapes** were never checked against a real file. Write a reader and test before trusting them.
- **Animation play modes** 2 to 5 of message 131: only 1 was seen running.
- **Pose +524..+530**: 0x1a8560 fills it when the mean at +23be0 is below -9, the speed above 30 and the lean below 15 degrees; it then walks the track's centreline ahead over 1.5 times the braking distance and stores the side of the first tight curve. That it means "next bend" is a guess, and no reader was found. **Pose +720** was not made out.
- **Message 80** (near shadow point), **113** (three numbers for a material) and **106-109** (bars from .spr pictures, never used by the game): purpose only guessed.
- **387-392** (rain on a glass surface) are never sent by the game; layout of the WSS file not read, never tried.
- **Track cameras** were not seen running.
- **No code found for**: damage on the bike, cloth or loose parts, needles or lights on the bike model, a visible backfire flame, a jointed ragdoll.
- 385 and 386: closed, they belong to the game's own data check; not studied.
- Nothing was changed in the running game, so no "change" item is proven by a write; "seen" means the value was read there and fits.
