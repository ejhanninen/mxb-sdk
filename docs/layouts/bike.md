# Bike and rider: the simulation (messages 567-664)

> **Take this as a good lead, not as a fact.** It comes from reading beta21g's code and watching it run, and it can be wrong or incomplete. Values differ between bikes,
> tracks, settings and computers, and an update of the game can change or move anything. Try it yourself, offline, before you build on it.

RVAs from 0x140000000, beta21g. Bike = the bike object (0x24c48 bytes). d = double, f = float, i = int.
**(seen)** = the value was read in the running game and made sense or matched a second place. Everything else was read in the code only.
Nothing was checked at speed, and nothing was written.

## 1. The physics step

`0x1be8e0(session, ms)` does ms / 2 steps of `0x1be3e0(session, dt)`. Step length in ms: int `0x396b48` = 2 **(seen)**. Callers: 0x120560 (session 1 or 2), 0x120810 (session 1).

Order inside one step:

| # | Function | What |
|---|---|---|
| 1 | 0x1efad0 | track drying and weather |
| 2 | **0x1adb20(bike, dt)** | all forces of one bike: the place before the solver |
| 3 | 0x166470(ghost, dt) | pulls the other riders' and replay bikes along |
| 4 | 0x2b00c0, callback 0x1be1c0, 0x1bd880 | collisions; 0x1bd2d0 picks the material |
| 5 | 0x2ad860(world, dt) | solver (Open Dynamics Engine, 32 bit) |
| 6 | 0x1bcae0, 0x1bc870 | contact list for sounds and damage |
| 7 | 0x1b2d10(bike) | built-in recorder, when on |
| 8 | **0x1afcf0(bike, dt)** | reads the bodies back into the bike: the place after the solver |
| 9 | 0x1682d0(ghost) | ghosts read back |

After the step, when a bike's time passes the next 10 ms mark (double 0.01 at 0x3539a0 **(seen)**, counter bike+0x44) and bike+0x48 is set: callback pointer `0x396b40` = 0x120510 **(seen)**, which feeds the plugins. Then 0x1bce70 ages the collision list.

Inside 0x1adb20, in order: auto shift 0x1ad4f0; copy inputs; hold spring; starter; aids; walking; brake help; shift help 0x1ad700; gearbox 0x1a1400; engine 0x19fdc0; chain 0x1a52c0; frame flex; fork 0x1a2a40 / 0x1a2470; rear 0x1a3050 / 0x1a2a80; each wheel 0x1a5af0 (15 ground rays, soil, tyre 0x1a3090); brakes 0x1a5860; centre of mass 0x19ccf0; steering and balance 0x19d3e0; rider 0x1a8560; air 0x19bd90; wings 0x19bd00 / 0x19ba10; wheels in water or soft objects 0x19cb00.
After 0x1afcf0: 0x1af8f0 steering torque, 0x1af440 rider, 0x195bf0 chassis mass with fuel (every step), 0x1af7d0 slipstream box, 0x1aec40 g-forces, 0x1aed50 slide and pitch rates.

An own force: call the AddForce functions of the library (0x2acc00 force, 0x2ace20 force at a point, 0x2acc40 torque, 0x2acd50 torque in body axes) on a body between 1 and 5, best in a hook after 0x1adb20. Forces are cleared by each solver step, so they must be given every 2 ms.

Bodies: chassis +0x440, steering +0x3798, fork +0x5368, swingarm +0x68d8, front wheel +0x14be8, rear wheel +0x22ef8, rider +0x23fb8.
Joints: steering ball +0x37a0 and its angular motor +0x37a8, fork slider +0x5620, front axle hinge +0x14ca0, swingarm ball +0x6b90 and its angular motor +0x6b98, rear axle hinge +0x22fb0. Built in 0x18ca40, anchors set at placing (0x195db0). The rider hangs on no joint: a spring and damper in 0x1a8560 / 0x1af440.

## 2. Session, `0x5677a0 + (session-1)*0x6160`

| Offset | Type | Meaning |
|---|---|---|
| +0x28 | ptr | bike table {count, {id, pad, ptr}} **(seen)**, one entry |
| +0x30 | ptr | ghost table |
| +0x38 | ptr | list of slipstream boxes |
| +0x40, +0x48, +0x50 | ptr | physics world, collision space, contact joints |
| +0x60 | 20 x 0xa0 | contacts between two bodies: kinds, ids, points, speed; read with message 418 |
| +0x3398 | i | weather 0 clear, 1 cloudy, 2 rain **(seen, for example 0)** |
| +0x339c, +0x33a0 | f | air and track temperature **(seen, for example 20, 20)** |
| +0x33a4 | f | air density **(seen, for example 1.2231)** |
| +0x33a8 | f[3] | wind |
| +0x6128, +0x612c | i, f[4] | 1 = flat plane instead of a track, and the plane; set by message 310, never sent |
| +0x613c | i | set by message 375 from 0xe6290c, the "crash mode" option of the race menus: 1 is shown there as Off and switches off the two landing checks of the crash rule **(seen, for example 1)** |
| +0x6140 | i | 1 = bikes do not collide with each other (message 419) **(seen, for example 0)** |
| +0x6144 | i | collision list on (1 bikes and objects, more than 1 also fixed objects) **(seen, for example 1)** |
| +0x6148 | i | clock in ms **(seen)** |
| +0x614c.. | | collision list, 0x24 each: kind a, id a, kind b, id b, relative speed, start ms, active, last ms, taken. Messages 420 on, 421 empty, 422 next, 423 mark as taken |

Contact materials, `0x396b50 + n*12`: f friction limit, f bounce, f stiffness (two bodies are combined: square root of the product, stiffness by mass). **(seen)**
1 hard ground 1000 / 0.1 / 200, 2 grass 10000 / 0 / 25, 3 soil 10000 / 0 / 25, 4 sand 20000 / 0 / 25, 5 200 / 0.2 / 100, 6 1000 / 0.8 / 25, 7 2000 / 0.4 / 50, 8 10000 / 0 / 25, 9 50 / 0.2 / 100, 10 bike and rider parts 10 / 0.4 / 50, 11 rider ball 100 / 0.1 / 25. 5-9 are track object kinds. These are for bodies only: tyres do not use them.

Ground ray: `0x1bb3a0(session, x, y, z, flags, out)` gives point, normal, surface, wetness.

## 3. Bike: general and inputs

| Offset | Type | Meaning |
|---|---|---|
| 0x8 | ptr | session |
| 0x10 | i | free number (message 568), shows up in the collision list |
| 0x14 | text | bike id |
| 0x38, 0x3c | i, byte | on track **(seen)**; spawn counter |
| 0x40 | f | seconds since placing **(seen)** |
| 0x264 | f | speed m/s **(seen)** |
| 0x268 | i | soft ground allowed |
| 0x270 lean, 0x278 throttle, 0x280 front brake, 0x288 rear brake, 0x290 clutch | d | inputs from messages |
| 0x298, 0x29c | i | shift request, held shifter |
| 0x2a8, 0x2b0 | d | rider side, rider fore and aft |
| 0x2b8 foot, 0x2bc stand, 0x2c0 starter | i | |
| 0x2c8, 0x2d0 | d | bar torque, bar angle (direct steer) |
| 0x2d8 .. 0x320 | | the same after all aids: steer 0x2d8, throttle 0x2e0, front brake 0x2e8, rear brake 0x2f0, clutch 0x2f8 **(seen, for example 1 with auto clutch while the input is 0)**, side 0x300, fore-aft 0x308, foot 0x310, shift 0x314-0x31c, stand 0x320 |
| 0x32c, 0x330 | i | stands on its feet, walking direction |
| 0x350, 0x364 | d, f[3] | chassis mass, inertia box |
| 0x370-0x3a8 | d | frame stiffness and damping, front and rear, read every step |
| 0x3b0 | f[16] | chassis matrix |
| 0x3f0, 0x3fc, 0x408, 0x42c, 0x438 | f | turning speed world and local, velocity, velocity of the centre of mass **(seen)**, pitch |
| 0x24554 | f | place of the centre of mass **(seen: matches the bodies)** |
| 0x24b60 | i | 0 rides, 1 held by a spring with rider, 2 held without rider **(seen, for example 0)** |
| 0x24a0c, 0x24a1c, 0x24a20 | f | live wheelbase 1.504, head angle 28.0, trail 0.092 **(seen)** |
| 0x24a60 | f[3] | g-forces |
| 0x24a28 | d | mud on the bike **(seen, grows while standing or slowly riding on soil)** |
| 0x245c0 | d | worst joint error since placing **(seen)** |
| 0x24550 | f | mass without rider **(seen, for example 111.9)** |

## 4. Engine, clutch, gearbox, chain

| Offset | Type | Meaning |
|---|---|---|
| 0x710 | d | fuel in litres **(seen, falls)** |
| 0x748 | d | inertia, live |
| 0x788 | d | primary ratio, live value |
| 0x790 | d | engine speed in turns per second **(seen, for example 38.66 = 2319 rpm)** |
| 0x7e8, 0x7ec | i, f | limiter cuts, how much |
| 0x7f8 + n*0x108 | | engine maps: name, short name +0x64, torque curve +0xd0, engine brake curve +0xe8; evaluated every step by 0x1e0e40 |
| 0xd28 | i | map in use |
| 0xd30, 0xd40 | d | engine torque, throttle at the engine |
| 0xd50 | i | turning direction of the crank: 0 forward, 1 and 3 lengthwise, 2 backward; read every step |
| 0xd60, 0xd80, 0xda0 | d, d, f | engine and water temperature **(seen, for example 72)**, thermostat opening |
| 0xda8, 0xdac, 0xdb0 | i, i, d | stalled, broken, damage 0-100 (grows above BreakingRPM) |
| 0xdd8, 0xde0, 0xde8 | d | clutch torque, clutch closed 0-1, speed behind the clutch |
| 0xe18, 0xe38 | d | clutch pressure plate and ramp angle in use |
| 0x3168 + gear*4 | f | gear ratios in use **(seen, for example 0.467, 0.581, 0.690, 0.815, 0.96 for gears 1-5)**, worked out at placing |
| 0x3220, 0x3250, 0x3254 | i, i, f | gear **(seen)**, phase of a gear change, its timer |
| 0x31a8 + gear*8, 0x31f8 + gear*4 | d, i | gear damage (1 = broken), broken |
| 0x32bc + gear*8 | f, f | auto shift: down and up, turns per second **(seen)** |
| 0x330c | i[3] | last shift for three readers: 1 up, 2 down, 3 failed |
| 0x34e8, 0x3690 | d | sprocket radii **(seen, for example 0.0329, 0.1215)**, from teeth each step |
| 0x36d0 | d | final ratio **(seen, for example 0.2708 = 13/48)**, from teeth at placing |
| 0x3698, 0x36a8, 0x36b0, 0x36c0 | d | shaft speeds and angle, output torque |
| 0x36e0, 0x36ec | f[3] | where the chain leaves the sprockets |
| 0x230d8 | f | torque at the rear wheel |

Start a gear change from code: `0x1a10e0(bike, gear, force)`.

## 5. Suspension

| Fork | Rear | Type | Meaning |
|---|---|---|---|
| 0x52c8 | 0x67f8 | d | position in m **(seen)** |
| 0x52d0 | 0x6800 | d | speed |
| 0x52d8, 0x52e0, 0x52e8 | | d | spring, air, damper force |
| 0x52f0 | 0x6808, 0x6810 | d | total force; at the shock and as swingarm torque |
| 0x47c0 | 0x5cec | f | spring rate in use **(seen, for example 5000, 44000)** |
| 0x4e38, 0x4e40, 0x4e48 | 0x6360, 0x6368, 0x6370 | d | bump damping slow, fast, faster **(seen first)** |
| 0x5230, 0x5238, 0x5240 | 0x6758, 0x6760, 0x6768 | d | rebound damping **(seen first)** |
| 0x4e28, 0x4e30 / 0x5220, 0x5228 | 0x6350, 0x6358 / 0x6748, 0x6750 | d | speeds where the damping changes |
| 0x52b8, 0x52c0 | 0x67e0, 0x67e8 | d | preload, ride height **(seen)** |
| 0x5278 | | d | air volume **(seen, for example 0.0008)** = (oil + 0xf4 + 0x5258) * 0x5248 |
| | 0x67f0 | d | rod length |
| | 0x6784, 0x6788, 0x6790, 0x6798 | f | bump stop length, spring, damping, squeeze now |
| 0x47d0 (0x18 each) | 0x5cf8, 0x60c0, 0x6380 | d | tables with every clicker step |

## 6. Wheel, `w = bike + 0x6c30`, rear + 0xe310 more. Offsets below are bike offsets of the front wheel

| Offset | Type | Meaning |
|---|---|---|
| 0x12c20 | ptr | tyre in use |
| 0x12c28 | d | bearing friction |
| 0x12c30, 0x12c50 | d | tyre squeeze, pressure now **(seen, for example 85 and 82.5)** |
| 0x12c68, 0x12c70, 0x12c78 | d | best slip ratio, best slip angle, combined slip (1 = limit) |
| 0x12c80, 0x12c88 | d | grip along and across **(seen, for example 0.67, 0.65)** |
| 0x12c90 | f[16] | hub matrix |
| 0x12d10, 0x12d28, 0x12d30, 0x12d40 | d | radius **(seen)**, camber, spring rate, spin in rad/s |
| 0x12d38 | f | torque |
| 0x133a8 | d | stiffness of the soil under it |
| 0x12d48 | 15 x 0x60 | ground rays: depth, point, normal, hit, weight |
| 0x13300, 0x1330c | f[3], i | ground point, surface number **(seen, for example 7 soil)** |
| 0x13310, 0x13318 | f | wetness and water of the track there |
| 0x1331c | | track cell (for ruts and rubber) |
| 0x13340, 0x1334c, 0x1335c | f[3], f[3], i | contact point, normal, touching **(seen)** |
| 0x133a4, 0x133b0, 0x133b8 | i, d, d | soft ground, how deep the wheel sinks (negative) **(seen, for example -0.026)** |
| 0x133f0 | d | load in N **(seen, for example 943 and 910)** |
| 0x133f8 | f[3] | slip speed |
| 0x13410, 0x13418, 0x13428 | d | slip ratio, slip angle, camber |
| 0x13430, 0x13438, 0x13440, 0x13448, 0x13450 | d | force along, force across, tipping torque, rolling resistance, self-aligning torque |
| 0x134a8 + set*0xa8 | | tyre sets: name; tyre number +0x64; surface temperature d[3] +0x68; wear d[3] +0x80; dirt f[4] +0x98 (wet, grass, sand, mud) **(seen, for example 20 degrees, 0, mud 0.18)** |
| 0x14510 | i | set in use |
| 0x14540 | d | inner temperature |
| 0x14568, 0x14570 | d | rider's hand force, lever dead zone |
| 0x14bb8 | d | highest brake pressure **(seen, for example 2309 and 2452)**, from lever ratio, hand force and cylinder at placing |
| 0x14bc0, 0x14bc8, 0x14bd0 | d | brake pressure, brake torque, disc temperature **(seen, for example 0, 0, 20)** |
| 0x14bd8, 0x14be0 | d | height of the wheel above ground **(seen)**, its speed |
| 0x14d68 .. 0x14db0 | f[3] each | force and torque vectors of tyre, soil and normal force |
| 0x14dd8 | 21 | soil shape under the wheel |

Surface numbers: 0-2 asphalt, 3 concrete, 4 grass, 5 sand, 6 kerb, 7 soil, 8 paint, 9 artificial_turf, 10 soft_soil, 11 compact_soil, 12 gravel, 13 rock.
Soil stiffness and depth are fixed numbers in 0x1a5af0: grass and soil 12000 / 0.05, sand 7000 / 0.0857, turf and compact soil 18000 / 0.033, soft soil and gravel 10000 / 0.06.

### Tyre data (0x1330 bytes, read every step)

| Offset | Type | Meaning |
|---|---|---|
| +0x88, +0x90 | d, f[3] | mass, inertia |
| +0xa0, +0xa8, +0xb0, +0xb8 | d | radius, radius of the round tread, width as in the file (90 / 70, not metres), RadiusRPS **(seen)** |
| +0xc0 | f | Magic Formula: Fz0, R0, then p_Cx1 +0xcc, p_Dx1.. +0xd0, p_Ex1-4 +0xd8, p_Kx1-3 +0xe8, p_Hx1-2 +0xf4, p_Vx1-2 +0xfc, p_Cy1-2 +0x10c, p_Dy1-3 +0x114, p_Ey1-5 +0x120, p_Ky1-7 +0x134, p_Hy1-3 +0x150, p_Vy1-4 +0x15c, q_Bz1-6 +0x174, q_Bz9 +0x18c, q_Bz10 +0x190, q_Cz1 +0x194, q_Dz1-4 +0x198, q_Dz6-11 +0x1a8, q_Ez1-5 +0x1c0, q_Hz1-4 +0x1d4, r_Bx1-3 +0x1e4, r_Cx1 +0x1f0, r_Hx1 +0x1f4, r_By1-4 +0x1f8, r_Cy1 +0x208, r_Ey1-2 +0x20c, r_Hy1-2 +0x214, r_Vy1-6 +0x21c, s_Sz1-4 +0x234, q_sy1-2 +0x244 **(first twelve seen)** |
| +0x104, +0x108, +0x16c, +0x170, +0x24c | f | scales the game writes itself while riding (grip and stiffness) |
| +0x2a4 | i | compounds, each 0x2b0 from +0x2a8 |
| +0x12c8 | i[3] | compound of the three tread zones |
| +0x12d4, +0x12d8, +0x12e8, +0x12f0, +0x12f8 | f, f[4], d | best pressure, pressure range, spring base, factor, damper **(seen)** |
| +0x1300, +0x1308, +0x1310, +0x1318, +0x1320, +0x1328 | | drainage, slip sinkage, knobs factor, knobs speed, tyre warmer, number of sets |

Compound: name; 14 surfaces from +0x64, 0x20 each: grip dry, grip wet, stiffness along, stiffness across, resistance dry, resistance wet, compacting, bulldozing (x 10000); +0x248 best temperature, +0x250 / +0x258 width of the bell below / above, +0x260 / +0x268 / +0x270 heating along / across / rolling, +0x278 wear rate, +0x280 key count (up to 5), +0x284 keys {wear, grip}.
The standard tyre here has one compound, best temperature 20, wear rate 0 **(seen)**: wear works in the code but is switched off by the data.
Functions: forces 0x1e2ad0(tyre+0xc0, {slip, angle, camber, load, speed}, out[6]), best slip 0x1e2210.

## 7. Steering, rider, crash

| Offset | Type | Meaning |
|---|---|---|
| 0x3718 | d | rake **(seen, for example 27.3)** |
| 0x3710 | d | steering lock |
| 0x3818-0x3840 | d | balance control: spg0 0x3818 **(seen, for example -50)**, then sdg0 0x3828, sig0 0x3838 and their second values |
| 0x3848, 0x384c | f | steering stiffness and damping in the air, worked out at placing from the front mass |
| 0x3860, 0x3888, 0x3890 | d | lean of bike and rider, to the ground, to the horizon **(seen)** |
| 0x3898 | d | highest lean the grip allows |
| 0x3870, 0x3880 | d | lean error, its sum |
| 0x3dc8, 0x3dd0 | d | bar angle, bar speed **(seen)** |
| 0x40c8 | d | wanted lean |
| 0x40e0, 0x40e8, 0x4100, 0x4108 | d | parts of the balance torque |
| 0x4110, 0x4128, 0x4130 | d | torque of the rider (up to 250), of the steering damper, applied |
| 0x3b00, 0x3b08, 0x3b10 | d | direct steer: least speed, P, D **(seen, for example 3, -50, -5)**; from directsteer.cfg next to the bike cfg |
| 0x23908, 0x23910 | d, f[3] | rider mass **(seen, for example 80)**, box |
| 0x2391c | i | rider type: 0 road, 1 and 2 motocross **(seen, for example 1)** |
| 0x23924, 0x23944 | i, f | fallen **(seen, for example 0)**, seconds since the fall |
| 0x23948, 0x23950 | d | standing 0-1, how far lifted off the seat |
| 0x23968-0x23988 | d | body lean fore-aft and sideways: wanted, now, measured |
| 0x23a0c, 0x23a24, 0x23fc8 | f[3] | place on the bike, speed, force between rider and bike **(seen, for example 775 N at rest)** |
| 0x23be0-0x23bf0 | f | getting ready for a corner (leg out, body over) |
| 0x23f18, 0x23f1c, 0x23f20 | i, i, f | foot out: 0, 1 out, 2 going out, 3 coming back; side; timer |
| 0x23f24, 0x23f2c | i, f | in the air **(seen, for example 0)**, blend |
| 0x23f44-0x23f54 | i, f | gesture number, part, time, phase, blend |
| 0x23fd4, 0x24100, 0x24164 | rings of 25 | forces rider-bike, legs, bottoming, for the crash rule |
| 0x241cc-0x241ec | | lying on the ground, slide distance, scuffed suit, mud on the rider, pose at the fall |
| 0x242b8-0x24358 | f | settings from the rider's params file, read every step; `Standing/Pos` 0x242fc is loaded but nothing reads it |
| 0x2435c, 0x24368 | f[3], f | head point and radius **(seen, 0.31)** |

Crash: one function, `0x1a7ad0(bike)`, called from 0x1a8560 and nowhere else (0x1a86a4, 0x1a8879, 0x1ad3ee). Reasons:
the head ball (0.31 m motocross, 0.35 m road) touches the ground; pitch over 75 degrees (road riders only); average over 25 steps of the force between rider and bike: sideways over 4000 N, along over 10000 N, and only while session +0x613c is 0 upwards over 15000 N or bottoming below -2000 N. The limits are numbers in the code, not settings. After the fall 0x1a7c20 lets the rider body slide.
There is no remount message: the game waits and calls 603. Game side: 0x21d20 (reset key, held 3 s for the start line), fixed wait 0xe62940 / 0xe62944, 0x228e0 stores an own reset place when the key is held for a second (x, y, z, heading at 0x3dfad8-0x3dfae4, valid 0x3e634c).

## 8. Aids and electronics

| Offset | Meaning | Message, option |
|---|---|---|
| 0x24490 bits, 0x24494 f | lean help | 622, aids/leanhelp **(seen equal to the option)** |
| 0x24498, 0x244a0, 0x244b8 | brake help, its speed 8, rate 6 | 615, brakehelp |
| 0x244c0 | traction help | 616, tractionhelp |
| 0x244c4 | auto shift | 614, autoshift |
| 0x244c8 | other curve for fore-aft lean | 618 |
| 0x244cc bits | auto lean: 1 side, 2 fore-aft, 4 in the air | 619 |
| 0x244d0, 0x244d4 | auto foot, auto sit (over 27 degrees) | 620, 621 |
| 0x244d8, 0x244e0 f | stability help, strength | 623 **(seen)** |
| 0x244fc-0x2450c | wheelie help and its settings | 617 |
| 0x24510, 0x24514, 0x24518 | auto clutch, rpm range | 624 **(seen)** |
| 0x2451c, 0x24520-0x24534 | shift help and its six times | 625 **(seen)** |
| 0x24548 | fresh tyres at spawn | 626 **(seen)** |
| 0x2454c | direct steer mode | 627 **(seen)** |
| 0x3850 | steering inverted in the air | 613 **(seen)** |
| 0x23258 + n*0x130 | ECU throttle maps: name, engine map, per gear throttle and 4 rpm | |
| 0x23860, 0x23880, 0x238a0 | traction control, engine brake, anti wheelie level | 600 |
| 0x238ac, 0x238b0 / 0x238e8, 0x238e4 | pit limiter, speed / launch control, rpm | 596, 597 |
| 0x238fc, 0x23900 | ECU page; what acts now: 1 TC, 2 EB, 4 AW | 599 |

Option globals: 0xe557f0 (air_riderlrlean) to 0xe5583c, in the order of the profile loader 0xecc20. 0x6d000 sends inputs and aids every frame, so a value set by message is overwritten on the next frame: hook the message, or write the option.

## 9. Setup, 0x36 ints (571-576); every value is a step number

0 rake, 1 steering offset, 2 fork offset, 3 swingarm pivot, 4 rear length, 5 fuel, 6 clutch ramps, 7 clutch plate, 8 primary ratio, 9-18 gears, 19 front sprocket, 20 rear sprocket, 21 / 22 fork spring left / right, 23 fork bump, 24 fork rebound, 25 fork preload, 26 fork ride height, 27 oil, 28 shock spring, 29 shock bump, 30 shock fast bump, 31 shock rebound, 32 shock preload, 33 shock ride height, 34 rod length, 35 / 36 tyre front / rear, 37 / 38 tyre set, 39 / 40 pressure, 41-43 front brake lever, cylinder, disc, 44-46 the same rear, 47 steering damper, 48 engine map, 49 traction control, 50 engine brake, 51 anti wheelie, 52 launch rpm, 53 launch gear.
The struct is 0x2cc bytes; the bytes after the 54 numbers were not worked out.

Changing a part while riding = write the value the step reads:

| Setup part | Write | How it is worked out (0x196580) |
|---|---|---|
| gear ratio | 0x3168 + gear*4 | first / second number of the pair |
| sprockets | 0x34e0 / 0x3688 (choice) and 0x36d0 | teeth front / teeth rear; radii follow by themselves. Teeth to choose from: front count 0x3348, list 0x334c; rear 0x34f0, 0x34f4 **(seen, for example 13 / 48)** |
| primary | 0x788 | pair 0x754 (0x194ba0) |
| springs | 0x47c0, 0x5cec | range min + step |
| dampers | 0x4e38-48, 0x5230-40, 0x6360-70, 0x6758-68 | copied from the tables |
| preload, ride height, oil, rod | 0x52b8, 0x52c0, 0x5278, 0x67e0, 0x67e8, 0x67f0 | range min + step |
| steering damper | 0x3db0, 0x3db8 | copied from 0x3b28 |
| brakes | 0x14bb8 | lever ratio * hand force / (pi * (diameter / 2)^2 * 1000) |
| tyre | 0x12c1c and pointer 0x12c20 | wheel mass and shape do not follow |
| engine map, ECU levels | 0xd28, 0x23860, 0x23880, 0x238a0 | used directly |
| clutch | 0xe18, 0xe38 | range min + step |
| rake, offsets, pivot | needs a new placing | joints are set there |
| swingarm length | the axle points 0x158 and 0x164 | for now as well: body of the rear wheel to `swingarm frame * (axle - 0x198)`, and the anchor of hinge 0x22fb0 there. The length 0x565c and the ratio table 0x566c can stay: torque = force * length / ratio, and the ratio grows with the length. The next placing works both out again |

## 10. Settings the SDK did not have

"Step" = the physics reads this address every step. "Load" = only used at load or placing; the value to write instead is named.

| Setting | Address | Type | Used |
|---|---|---|---|
| BatteryPack/Capacity | 0x70c | f | load, live 0x710 |
| FuelTank/CapacityRange, CapacitySetting | 0x6f8, 0x704 | f[4], i | load, live 0x710 |
| engine/id | 0x728 | text | |
| engine/mapping%d/name, short_name, curves | 0x7f8, 0x85c, 0x85f + n*0x108 | text | curve points: step |
| engine/mappingsetting | 0xd20 | i | load, live 0xd28 |
| engine/IdleRPM | 0x7a0 | d, turns per s | only sets the speed at spawn; while riding the idle comes from IdleThrottle or, with IdleElectronic, 0x7c0 / 0x7c8 |
| engine/NumLimiter | 0x7d0 | i | step |
| engine/Ratio%d, RatioSetting | 0x754 + n*8, 0x77c | f pairs, i | load, live 0x788 |
| engine/MaxRPM, ShiftRPM | 0xe50, 0xe54 | f, turns per s | shown only, not in the step |
| engine/TemperatureAlarm/min, max | 0xe58, 0xe5c | f | shown only |
| engine/RotationAxis | 0xd50 | i | step |
| engine/CoolingFactor, HeatingFriction | 0xd68, 0xd70 | d | loaded, no read found |
| engine/Clutch/PressurePlate Range, Setting | 0xe00, 0xe10 | f[4], i | load, live 0xe18 |
| engine/Clutch/RampsAngle Range, Setting | 0xe20, 0xe30 | f[4], i | load, live 0xe38 |
| Gearbox/NumGears, Gear%d, Gear%dSet | 0x30f0, 0x311c, 0x30f4 | i | load |
| Gearbox/Gearing/Ratio%d, Gearset%d/Ratio%d | 0xe60, 0x1184 | f pairs | load, live 0x3168 |
| Gearbox/autoshift/gear%d/down, up | 0x32bc, 0x32c0 + gear*8 | f, turns per s | step |
| Gearbox/DisengageMaxTorque | 0x3264 | f | loaded, the step uses 0.8 instead |
| Driveline/FSprocket/gear%d, FSprocketSetting | 0x334c, 0x34dc | i | step for the radius, load for 0x36d0 |
| Driveline/RSprocket/gear%d, RSprocketSetting | 0x34f4, 0x3684 | i | same |
| ECU/ThrottleMapping%d/Gear%d/* | 0x23258 + n*0x130 | f | step |
| ECU/TCS, EngineBraking, AntiWheeling Setting | 0x23858, 0x23878, 0x23898 | i | load, live 0x23860, 0x23880, 0x238a0 |
| ECU/AntiWheeling/WRatioAccFactor | 0x23888 | f | loaded, no read found |
| ECU/LaunchControl RPMRange, RPMSetting, DisableGear | 0x238c8, 0x238d8, 0x238dc | f[4], i, i | load, live 0x238e4, 0x238e0 |
| ECU/PitLimiter, TyresTemperatureSensor | 0x238a8, 0x238f8 | i | has it or not |
| ShiftHelp/DeClutchTime, ReClutchTime, LiftTime, LiftThrottle, BlipTime, BlipThrottle | 0x24520, 24, 28, 2c, 30, 34 | f | step **(seen, for example 0.075, 0.0175, 0.05, 0.05, 0, 0)** |
| Steer/InertiaBox, Front_ and Rear_Suspension/InertiaBox | 0x3700, 0x4140, 0x5638 | f[3] | when the bodies are built |
| Steer/KB | 0x3ad8 | d | loaded, no read found |
| Steer/RakeAngleSetting | 0x3720 | i | load, live 0x3718 |
| Steer/Offset, ForkOffset Range and Setting | 0x3728, 0x3738, 0x3740, 0x3750 | f[4], i | placing, 0x373c, 0x3754 |
| Steer/DamperSetting | 0x3da8 | i | load, live 0x3db0, 0x3db8 |
| Front_Suspension/AirLengthBase, Oil Range, Setting | 0x5258, 0x5260, 0x526c | d, f[3], i | load, live 0x5278 |
| Front_Suspension/Spring/Range, Preload/Range | 0x47a8, 0x5280 | f[4] | load, live 0x47c0, 0x52b8 |
| Front_Suspension/RideHeight Range, Setting, MinDist | 0x5294, 0x52a0, 0x52a8 | f, i, f | load, live 0x52c0; MinDist only for the garage |
| Front_Suspension/Damper Bump-, ReboundSetting | 0x4e18, 0x5218 | i | load, live 0x4e38, 0x5230 |
| .../BumpThreshold0, ReboundThreshold0 | 0x4e28, 0x5220 | d | step |
| Rear_Suspension/Spring, Preload, RideHeight, RodLength Range, Setting | 0x5cd8, 0x679c, 0x67b0, 0x67c4, settings +0xc / +0x10 | f[4], i | load, live 0x5cec, 0x67e0, 0x67e8, 0x67f0 |
| Rear_Suspension/BumpStop/Range, Setting | 0x6770, 0x6780 | f[4], i | load, live 0x6784 |
| Rear_Suspension/Damper Bump-, FastBump-, ReboundSetting | 0x6340, 0x6348, 0x6740 | i | load, live 0x6360, 0x6368, 0x6758 |
| Rear_Suspension/Damper/FastBump/Setting%d | 0x60c0 + n*0x10 | d[2] | load, live 0x6368 |
| Rear_Suspension/Damper/BumpThreshold0, ReboundThreshold0 | 0x6350, 0x6748 | d | step |
| Rear_Suspension/PivotSetting, LengthSetting | 0x5644, 0x5650 | i | placing, 0x564c, 0x5658 |
| Rear_Suspension/TwinShock | 0x5cd4 | i | step |
| wheel%d/Friction, tyresetting | 0x12c28, 0x12c18 | d, i | step; load, live 0x12c1c + 0x12c20 |
| wheel%d/tyre%d/id, Name, refname, numsets | 0x6c38 + n*0x1330, +0x1328 | text, i | |
| wheel%d/Brake/RiderMaxForce | 0x14568 | d | load, live 0x14bb8 |
| wheel%d/Brake/Deadzone | 0x14570 | d | step |
| wheel%d/brake/leverage%d/Name, ratio, setting | 0x14580 + n*0x70, +0x68, 0x146d0 | text, d, i | load, live 0x14bb8 |
| wheel%d/brake/mastercylinder%d/Name, Diameter, setting | 0x146e0 + n*0x70, +0x68, 0x14830 | text, d, i | load, live 0x14bb8 |
| wheel%d/brake/disc%d/* | 0x14840 + n*0xb0: Mass +0x68, Inertia +0x70, OptTemp +0x88, TempFactor +0x90, Heating +0x98, CoolingBase +0xa0, CoolingFactor +0xa8 | d | step, but Mass and Inertia at spawn |
| wheel%d/brake/discsetting | 0x14bb0 | i | in use 0x14bb4 |
| Wing%d/AoA/* | 0x243fc base, 0x24400, 0x24404, 0x24408 | f | step; a real bike reads them as Wings/AoA/* |
| tyres: %s/%s/long_stiffness, lat_stiffness, compacting_factor | compound +0x64 + surface*0x20 + 8, + 0xc, + 0x18 | f | step |
| tyres: Compound%d/* | compound, section 6 | d, f | step |
| tyres: pressure/range, Setting | tyre +0x12d8; 0x12c40 | f[4], i | load, live 0x12c50 |
| PitchSpring/Forward, Backward | 0x242c0 - 0x242cc | f | only when the Seat and Standing names are missing |
| Standing/Pos | 0x242fc | f | loaded, no read found |
| torque/threshold_velocity, angle/P, angle/D | 0x3b00, 0x3b08, 0x3b10 | d | step, direct steer only |

**50 of the 191 names are not read by the bike loader** (0x18ff70 and the functions it calls), so on a real bike they have no effect:
- car and kart loaders 0x16f990, 0x189150 (some also 0x1c1480): brake/numpoints, torque/numpoints, engine/curves, engine/mass, engine/Ratio (without number), engine/Carburetor Range and Setting, RefCarburation, CylinderHeatTransferFactor, CylinderMassFactor, IdleRange, IdleSetting, IntakeScale, Radiator Range and Setting, StaticCoolingFactor, Thermostat, WaterMassFactor, Clutch/Centrifugal, MinRPM, MaxRPM, Driveline/Ratio%d, RatioSetting, Gearbox/Ratio%d, Type, SyncroDamageFactor
- 0x1c0320, another vehicle: the ten Compound/* names without a number
- 0x1b8280, 0x1b83a0, called from 0x171be0, 0x18a10b, 0x1c00c0 and 0x1c3495, never from bike code: the nine detachable/*. Bikes have no parts that break off, only the two wing flags at 0x243f4
- 0x168580, the reader of loaded cfgs for the bikes of other riders: Wing%d/AoA/* and Rider/id

## 11. State block of message 606 (0x760 bytes)

The game keeps a copy for all 50 riders: **`0xf53ee4 + rider*0x5b24`** **(seen: ten values equal to the bike)**. Reading it needs no call and is the same on every frame. Index = 4-byte number:
0 valid; 1-16 chassis matrix; 0x11-0x13 acceleration; 0x14 speed; 0x15 turning speed; 0x18 g-forces; 0x1b steering matrix; 0x2b steer -1..1; 0x2c bar angle; 0x2f fork top matrix; 0x3f front wheel matrix, 0x4f.. its values, 0x32 later the rear wheel; 0xa3 fork matrix; 0xb3-0xb6 fork position, speed, part of the travel, squeeze; 0xb7 swingarm matrix; 0xc7-0xca shock; 0xec throttle; 0xed engine speed; 0xf0 fuel; 0xf1 / 0xf3 temperatures; 0xf5-0xf8 driveline; 0x103 lean; 0x104-0x107 pedals after aids; 0x109 gear; 0x10a shift event; 0x10b mud; 0x10c fallen; 0x10d ms since the fall; 0x10e rider matrix; 0x11e standing; 0x11f / 0x120 body lean; 0x127-0x12a gesture; 0x147 in the air; 0x14d-0x150 foot out; 0x172 time; 0x173 five averages; 0x1a3 wheelbase; 0x1a4 head angle; 0x1a5 trail; 0x1a7 ground clearance; 0x1a8 seat height; 0x1a9 front load %; 0x1aa height of the centre of mass; 0x1ab / 0x1ac discs; 0x1ad engine damage; 0x1ba / 0x1bb natural frequency front, rear in Hz; 0x1bc-0x1c3 damping ratio bump, fast bump, rebound, fast rebound (front, rear) **(seen, for example 2.0 and 1.64 Hz, 1.73 / 0.79 ...)**.
For other riders the copy was not checked, and message 606 only works on real bikes, so it may be filled only partly.

## 12. Built-in recorder (messages 665-668)

bike+0x24c30 on, +0x24c34 room (50000 steps = 100 s, 233 MB), +0x24c38 count, +0x24c3c next, +0x24c40 memory. 0x1234 bytes per step, filled by 0x1b2d10 with the values of sections 3-7 including all 15 rays and the soil shape. File of message 668: count, then the records. The order inside a record was not written down field by field: 0x1b2d10 is one long list of copies.

## 13. Not found out, or not sure

- The bytes after the 54 numbers of a setup, and the full layout of the 577 block (it is in 0x19a850).
- Whether message 576 is good while riding. It recalculates geometry, springs and dampers and the part matrices, but not the bodies; expect a jump. It was never sent by the game.
- Whether a saved copy of a bike plus the seven bodies is enough for an exact rewind. Not covered: the track (ruts), and values the solver keeps.
- A second bike of our own runs in the physics next to the player's, and both lists are as before after 569 (tried). Placed with 604 and given no inputs it still stood upright after 4 s. Its sound, its drawing and the camera on it were not tried.
- No forces, slips or crash values were watched while riding.
- closed: 609-612, 649, 651, 662-664 check files or values of the game. In messages.inc they are all shut now.
