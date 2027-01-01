# Physics: ODE in MX Bikes beta21g, and the car and kart code

> **Take this as a good lead, not as a fact.** It comes from reading beta21g's code and watching it run, and it can be wrong or incomplete. Values differ between bikes,
> tracks, settings and computers, and an update of the game can change or move anything. Try it yourself, offline, before you build on it.

Addresses are RVAs. "Live" = read (never written) in the running game.
The full function list is in section 2, all from the code; layouts marked live were confirmed in memory.

## 1. Library
- ODE 0.13, **single precision**, OPCODE, no debug asserts, its own threading without real threads. Config text at `0x3315b0`.
- Code `0x2ab000-0x310000`. Unused functions were dropped, identical ones folded (one address can be several functions).
- Everything runs on the main thread. Never create or destroy inside a contact callback: spaces are locked then.

## 2. ODE functions
### World, joints groups, start
| RVA | Function |
|---|---|
| 2ad720 / 2ad750 | dWorldCreate() / dWorldDestroy(w) |
| 2ad830, 2ad840, 2ad850 | dWorldSetGravity(w,x,y,z), SetERP(w,e), SetCFM(w,c) |
| 2ad860 | dWorldQuickStep(w,dt). dWorldStep does not exist |
| 2ad8f0 | dWorldSetQuickStepNumIterations(w,n) = dGeomSetCategoryBits (same code: writes int at +0x78) |
| 2ad480, 2ad4c0, 2ae160 | dJointGroupCreate, Empty, Destroy |
| 2b8f70, 2b8e70, 2b8f80 | dInitODE, dInitODE2, dCloseODE (the game did it already) |
### Bodies
| RVA | Function |
|---|---|
| 2adda0 / 2ac8b0 | dBodyCreate(w) / dBodyDestroy(b) |
| 2aca10, 2aca60, 2acae0, 2acb00 | SetPosition, SetRotation(R 3x4), SetLinearVel, SetAngularVel |
| 2acb20, 2acb30, 2acb40, 2acb50, 2acb60, 2ad000 | GetPosition, GetRotation, GetQuaternion, GetLinearVel, GetAngularVel, GetTorque (pointers) |
| 2acb70, 2acbe0 | SetMass(b,m), GetMass(b,m) |
| 2acc00, 2acc40, 2acc80, 2acd50, 2ace20 | AddForce, AddTorque, AddRelForce, AddRelTorque, AddForceAtPos(b,f3,p3) |
| 2acf10 | not in stock ODE: torque about a point |
| 2ad010, 2ad0d0, 2ad190, 2ad250 | GetRelPointPos, GetPointVel, GetPosRelPoint, VectorToWorld |
| 2ad300, 2ad320, 2ad330 | Enable, Disable, SetAutoDisableAverageSamplesCount |
### Mass (0x44 bytes: float mass, c[4], I[12])
2ac1c0 Check, 2ac380 SetZero, 2ac3c0 SetParameters, 2ac490 SetCylinderTotal, 2ac540 SetBoxTotal, 2ac5e0 Translate, 2abfe0 Rotate, 2ac0c0 Add
### Joints
| RVA | Function |
|---|---|
| 2ad670, 2ad420, 2ad710 | dJointAttach(j,b1,b2), dJointDestroy, dJointSetFeedback(j,fb) |
| 2ae0c0, 2ae0d0, 2ae0e0 | create Ball (0xb0 bytes), Hinge (0x108), Slider (0xe8): (world, group) |
| 2ae0f0 | create Contact (0x120): (world, group, dContact*) |
| 2ae130, 2ae140, 2ae150 | create Hinge2 (0x150), AMotor (0x180), DBall (0xe0) |
| 2b37d0, 2b3800, 2b0a80 | SetBallAnchor; anchor 1 and anchor 2 getters shared by ball, hinge, hinge2 |
| 2b0da0, 2b0de0, 2b0ab0, 2b0ac0, 2b0aa0, 2b0b10 | hinge SetAnchor, SetAxis, SetParam, GetAngle, GetAxis, AddTorque |
| 2b2340, 2b1ef0, 2b1f00, 2b1620, 2b1f10 | slider SetAxis, GetAxis, SetParam, GetPosition, AddForce |
| 2b4390, 2b43d0, 2b4440, 2b44b0, 2b4500, 2b45c0, 2b4680 | hinge2 SetAnchor, SetAxis1, SetAxis2, SetParam, GetAxis1, GetAxis2, GetAngle1 |
| 2b3270, 2b3400, 2b3430, 2b3460, 2b3490 | amotor SetAxis(j,n,rel,x,y,z), SetParam, SetMode, GetAngle, AddTorques |
| 2b4c50, 2b4d00, 2b4db0, 2b4e00, 2b4e10, 2b4ed0, 2b4f90 | dball SetAnchor1, SetAnchor2, SetDistance, GetDistance, GetAnchor1, GetAnchor2, SetParam (added by PiBoSo) |

Parameters: 0 LoStop, 1 HiStop, 2 Vel, 5 FMax, 6 FudgeFactor, 7 Bounce, 8 CFM, 9 StopERP, 10 StopCFM, 11 SuspensionERP, 12 SuspensionCFM; + 0x100 second axis, + 0x200 third.
### Shapes and spaces
| RVA | Function |
|---|---|
| 2b05a0, 2b00a0, 2b00b0 | dSimpleSpaceCreate(parent), dSpaceAdd, dSpaceRemove |
| 2b57f0, 2b0fb0, 2afb50 | dCreateBox(space,x,y,z), dCreateSphere(space,r), dCreateCylinder(space,r,len; along z) |
| 2bc500, 2bc550, 2bc8a0, 2bca90 | TriMeshDataCreate, BuildSingle(data,verts,12,nv,indices,ni,12), DataDestroy, dCreateTriMesh(space,data,0,0,0) |
| 2ba010, 2ba0a0, 2ba1e0, 2ba210 | HeightfieldDataCreate, BuildShort(d,heights,copy,width,depth,nw,nd,scale,offset,thickness,wrap), SetBounds, dCreateHeightfield(space,d,placeable) |
| 2ae420 | dGeomDestroy = dSpaceDestroy |
| 2ae440, 2ae450, 2ae460, 2aead0, 2ae410 | SetData, GetData, GetBody, SetBody, GetBodyNext |
| 2ae470, 2aeca0, 2aed80, 2aedb0, 2aede0 | SetPosition, SetRotation, GetPosition, GetRotation, GetQuaternion |
| 2aeee0, 2aef50 | SetOffsetPosition, SetOffsetRotation |
| 2ad8f0, 2ae5d0, 2ae5e0, 2ae5f0, 2ae600 | SetCategoryBits, SetCollideBits, Enable, Disable, IsEnabled |
| 2ae5a0, 2ae5c0 | IsSpace, GetSpace |
| 2ae620, 2b00c0, 2b00f0 | dCollide(g1,g2,flags,contacts,stride), dSpaceCollide(space,data,cb), dSpaceCollide2 |
| 2afbb0, 2b5860, 2b1000, 2b5880 | CylinderGetParams, BoxGetLengths, SpherePointDepth, BoxPointDepth |
| 2d8370, 2dbbe0 | constructors only: dxRay(this,space,len), dxPlane(this,space,a,b,c,d); no create function |
| 2d8450, 2d8460, 2d84d0, 2d84f0, 2dbe10 | RayGetLength, RayGet, RayGetParams, RayGetClosestHit, PlaneGetParams |
### Maths, memory
2c5290, 2b8f90, 2abcc0 dMultiply0/1/2_333; 2bd330 dNormalize3; 2bd460 dNormalize4; 2bd530 dPlaneSpace; 2bd680 dOrthogonalizeR; 2bd140 dInvertPDMatrix; 2bf730 dRSetIdentity;
2bf770, 2bf860, 2bf950, 2bfa40 dQMultiply0-3; 2bfb30 dRfromQ; 2bfc80 dQfromR; 2bd7f0 dAlloc; 2bd810 dRealloc; 2bd830 dFree (handlers `0x3d9ac8/ad0/ad8`)
### Not in the program
dWorldStep; dBodySetQuaternion, SetForce, SetTorque, GetForce, AddForceAtRelPos, SetMovedCallback, SetKinematic; dCreateCapsule, Plane, Ray, Convex; Hash, SAP and QuadTree spaces;
joints Fixed, Universal, LMotor, PR, PU, Piston, Plane2D, DHinge, Transmission; dGeomSetQuaternion, dGeomGetAABB; dMassSetSphere, Capsule, Trimesh, Adjust.
Most are one or two field writes. For the rest a mod can compile ODE 0.13 (single precision) itself; untested whether its objects can be mixed with the game's.

## 3. Layouts
**dxWorld (0xa0)**, live
| Offset | Type | Meaning |
|---|---|---|
| +20 / +28 | ptr | first body / first joint |
| +30 / +34 | int | number of bodies / joints |
| +38 | 3 float | gravity |
| +48, +4c | float | ERP, CFM |
| +50 | | auto-disable: idle time, steps, samples, linear, angular limit |
| +64, +68 | int | flags given to new bodies, most island threads |
| +78, +7c | int, float | QuickStep iterations, over-relaxation |
| +80, +84 | float | contact max correcting speed, surface layer |
| +88 | 4 float | damping: linear scale, angular scale, linear limit, angular limit |
| +98 | float | max angular speed |

**dxBody (0x1b8)**, live for the fields used in the reader
| Offset | Type | Meaning |
|---|---|---|
| +08, +10, +28 | ptr | world, next body, user data |
| +30, +40 | ptr | first joint node, first shape |
| +38 | int | flags: 1/2 finite rotation, 4 disabled, 8 no gravity, 10 auto-disable, 20/40 damping, 80 max spin, 100 gyroscopic |
| +48 | dMass | mass, centre, inertia |
| +8c, +bc | 12 float, float | inverse inertia, inverse mass (all 0 = kinematic) |
| +c0, +d0, +100 | | position, 3x4 rotation, quaternion |
| +110, +120 | | speed, spin |
| +130, +140 | | force and torque sums, cleared every step |
| +198 | ptr | moved callback(body) |
| +1a0, +1b0 | | damping, max spin |

**dxJoint**: +0 vtable {dtor, getInfo1, getInfo2, getSureMaxInfo, type, size, setRelativeValues}, +8 world, +10 next, +28 user data, +30 flags (8 disabled), +40/+58 the two bodies, +68 feedback, +70 lambda[6].
Limit block (0x2c): vel, fmax, lostop, histop, fudge, cfm, stop_erp, stop_cfm, bounce, state, error; at hinge +d8, slider +b8, amotor +cc + 2c*n, hinge2 +f0 and +11c, dball +b4 (distance +b0, erp +a8, cfm +ac).

**dxGeom (0x80 + sizes)**, live: +8 class (0 ball, 1 box, 2 capsule, 3 cylinder, 4 plane, 5 ray, 6 convex, 8 mesh, 9 height field, **10 simple space**, 14-17 free), +c flags (8 placeable, 10 enabled), +10 data, +18 body, +20 next shape of the body, +28 position block, +30 offset block, +38 next in space, +58 space, +60 box min/max x, y, z, +78 category, +7c collide, +80 sizes. Space: +80 count, +88 first, +a8 lock.

**dContact (0x90)**: mode, +4 mu, +8 mu2, +18 bounce, +1c bounce speed, +20 soft erp, +24 soft cfm, +28 motion 1, +2c motion 2, +30 motion n; +40 position, +50 normal, +60 depth, +68 / +70 shapes, +78 / +7c triangle numbers; +80 direction 1.

**Collider table** `0x3d8670`: 18 x 18 x {function, reversed}, writable. Missing pairs: cylinder-cylinder, cylinder-capsule, height field-plane. Empty stub: convex-box, convex-capsule.

## 4. Worlds of the game
Three groups at `0x5677a0 + (n-1) * 0x6160`; messages take the number 1-3. Live: 1 the player, 2 the host side in the same process with a one-body copy of the bike, 3 empty.
Settings made in `0x1b9560` (called from `0x133e50`), live: gravity -9.81, ERP 0.4, CFM 2e-6, 30 iterations, 2 ms (`0x396b48`).
| Group offset | Meaning |
|---|---|
| +8, +10, +18, +20, +28, +30 | tables of cars, remote cars, karts, remote karts, bikes, remote bikes |
| +40, +48, +50 | dWorld, root space, contact joint group |
| +60 | 20 records of 0xa0 of running touches (message 418) |
| +ce8 | the track object (`0x568488` for world 1) |
| +32e0 | static root space; ground +32e8/f0/f8, terrain +3318/20/28, solid objects +3348/50/58, placed objects +3378 |
| +3398, +339c | weather, air temperature (live 20.0) |
| +516c, +5170, +5940 | boxes 1: count, entries of 0x28 {pos, heading, size, pad, geom}, space. The second set has the same shape |
| +6140 | riders pass through each other |
| +6144, +6148 | contact log mode, clock in ms |
| +614c, +6150, +6154, +6158 | log: room, count, active, pointer (0x24 each) |

**The worlds live as long as the program**: made at the start (0x1b9560), destroyed at the end (0x1b9890). Between sessions the game only takes out its own spaces and bodies.
A world's own settings: +38 gravity .. +68, and +78 iterations .. +9c. In between is a pointer.
dWorldQuickStep and 0x1be3e0 have no callback before the solver. The root space is an ordinary object whose virtual table (0x331948, entry 9: collide) can be another one: that is the SDK's step event.

### Tags (data pointer of a space): int kind, void* object at +8, int index at +10
1/2 bike body/wheel, 8/10 remote bike, 20 ground mesh, 40 solid objects, 80 placed object, 100/200 car, 400/800 remote car, 1000/2000 kart, 4000/8000 remote kart, 10000 the rider, 20000 terrain (hex)
### Bits (live for bike, remote bike, rider and track)
| Thing | Category | Collides with |
|---|---|---|
| Static root, ground and terrain, objects | 3, 1, 2 | 0 |
| Vehicle, its body parts, its wheels | 300, 100, 200 | f03, f03, f02 (303 and 302 when riders pass through each other) |
| Remote vehicle, body, wheels | c00, 400, 800 | 300; for remote bikes f00 when the log mode has bit 1, and 2 added when it has bit 2 |
| Rider (ball of 0.3 m) | 1000 | 2 |
| New shape | ffffffff | ffffffff |

A pair is tested when a.cat & b.col or b.cat & a.col is not 0. Wheels do not touch bit 1 here: the tyre code asks the track itself (see the bike area).
### Materials `0x396b50 + 12*i` {friction, bounce, stiffness}
1 {1000,.1,200} 2 {10000,0,25} 3 {10000,0,25} 4 {20000,0,25} 5 {200,.2,100} 6 {1000,.8,25} 7 {2000,.4,50} 8 {10000,0,25} 9 {50,.2,100} 10 vehicle {10,.4,50} 11 rider {100,.1,25}

### One step, `0x1be3e0(world, dt)`
1. forces of every vehicle: cars 1cf1c0, remote cars 1df020, karts 17b4a0, remote karts 186250, bikes 1adb20, remote bikes 166470
2. only if a vehicle is active: 1bcaa0, **dSpaceCollide at 1be736** with 1be1c0, **dWorldQuickStep at 1be742**, group emptied at 1be74b, 1bcae0
3. results of every vehicle: cars 1d2470 + 1d0800, karts 1844d0 + 17dba0, bikes 1b2d10 + 1afcf0, remote ones 1e0b40, 187ac0, 1682d0

`0x1be8e0(world, ms)` repeats this and calls the pointer at `0x396b40` each 10 ms: that call is what becomes RunTelemetry.
Contact callback `0x1be1c0(group,g1,g2)`: 0x1bd880 returns -1 ignore, 0 material contact (mode 1c), 1 plain contact (mode 18, mu 300, soft erp .005, cfm 5e-5). **A space without data gives a plain contact**, so mods should leave the data of their spaces at 0.

### An own body, in order
1. Between two frames: space = dSimpleSpaceCreate(root space), geom = dCreateBox(space,...), body = dBodyCreate(world), mass with dMassSetBoxTotal + dBodySetMass, dGeomSetBody, dBodySetPosition.
2. The game then does contacts with ground, objects and bike by itself while a vehicle is active.
3. Read position and rotation each frame, or set the moved callback, and move a scene object.
4. Destroy body and space before the track or world goes: `0x1b9890` destroys the worlds at the end; leaving a track removes only the track's spaces (`0x1baf50`).
5. Offline only: bodies push the player's bike.

## 5. Cars and karts
Both simulations are complete in code and hang in the same step loop. The game only uses messages 418-423 of 405-566.
**What the program has**: files, setups, engine, gears, tyres (Magic Formula), aero, damage, pit stops, aids, telemetry, states for drawing.
**What is missing**: any code of the game around it: input, camera, 3D model, sounds, dust, timing and race entry. Whether any car or kart file ships with the game was not checked.
### Drive a car
1. Files: car `.cfg` (type "car", with ID, geom, engine/id, engine/curves, tyres/id), its `.geom`, the curve file, a tyre set file with its tyre files. The ids must match, else it refuses.
2. 424 (out, 1, car, tyres, 0, 0, 0), then 426 place, 427 reset; aids 464-469; 455 starter.
3. Each game step: 442 steer, 444 gas, 445 brake, 446 clutch, 448/449 gears.
4. Each frame: 458 state, move the parts of an own scene object. End: 425.
### Drive a kart
Same with 480 (ten files), 482, 483, 495-502, 508, 513, 481. The ids inside the kart file must match chassis, engine, tyres and driver; bodywork is checked by type.
### A second bike
567 (out, 1, bike, rules or 0, tyres, 0, rider, int, 1, 1) as in `0x6ab60` (files put together from 0x6b002 on; tried), place with 603, inputs 582-602, delete 569. Cheaper: remote bike 643, 644, 646.
Making them from loaded parts (557, 558) needs parts that read the licence file: closed.
### Car object (0x3ea78; in a remote car it starts at +0x550)
| Offset | Meaning |
|---|---|
| +10, +30, +38 | id, closed wheel, asymmetrical |
| +3c, +22e44 | tyre types of 0x5d00 bytes, chosen type |
| +22f44, +22f48 | number of axles, axles of 0x348: type 0 solid, 1 double wishbone, 2 strut, 3 rigid |
| +23cc8, +24058, +24eec, +24e3c | fuel, engine speed, gear, number of gears |
| +257b8, +257c0, +257d0 | space, chassis body, matrix |
| +2581c.. +25834 | inputs: steer, rear steer, gas, brake, clutch, hand brake, shift |
| +25848.. +2585c | the same after the aids |
| +2a520 + 908*n | wheels |
| +3df88, +3e018, +3e438, +3e440 | distance, speed, on track, time |

Car state (458): +4 two values per side front and rear, +14 int 1 when valid, +18 matrix, +58 steer, +68 speed vector, +74 speed, +78 and +84 more vectors, +f4 + 170*n axle matrix, +13c and +17c + 98*side wheel matrices, +1808 wing, +1810, +1814 wiper.
### Kart object (0x38168; in a remote kart at +0x2e0)
| Offset | Meaning |
|---|---|
| +23c00, +24254, +23978 | engine speed, gear, fuel |
| +24b60.. +24b78 | driver gestures |
| +24bc0, +24bc8, +24ca0 | space, three frame bodies, two joints |
| +24d48 | matrix |
| +24dd4.. +24e38 | inputs of 495-511 |
| +24df0.. +24e00 | the same after the aids: steer, gas, brake, second brake, clutch |
| +25598 + 868*n | four wheels |
| +37be8, +37bf4, +37c1c | speed vector, speed, acceleration |
| +37f28 + 30*n | five averages: used, what, samples, -, count, buffer, result +20 |
| +38018 | on track |

Kart state (513): +18 matrix, +58 steer, +64 speed vector, +70 speed, +74 and +80 vectors (the second is the acceleration), +8c gas, +90 brake, +94 second brake, +98 clutch, +a4 engine speed, +b8 gear, +c0 fuel, wheels from +e4, bc bytes each, +12dc wing, +1364 duck, +136c gestures.
### Setting names, by reader
- Car `0x1c1480`: engine (with turbo, Clutch, Starter, OilPressure, TemperatureAlarm), FuelTank, Driveline, Gearbox (Gearing%d, autoshift, SemiAutomatic, Synchromesh), Differential, front_differential, rear_differential, tyresettype%d, wheel%d, brake (bias, leverage%d, mastercylinder%d, handbrake), axle%d (shock%d, rollbar, thirdelement, side%d, RideHeight%d, toein, spacers), steer (ratio, rack, pitmanarm%d, pistons%d, rear), Aero (Diffuser), Wing%d, Chassis (ballast), ECU, AutoClutch, ShiftHelp
- Car geom `0x1bfd90`: num_axles, axle%d, chassis, chassis_mass, driver, driver_eyes, driver_mass, steercolumn, t-cam, b-box, diffuser, pressure_center(2), wing_*, bottom_*
- Shapes `0x1b7a20`: coll/<part>/numboxes, box%d/{pos,size,yaw,pitch}, numspheres, sphere%d/{pos,radius}. Breaking parts `0x1b8280`, `0x1b83a0`: detachable/part%d/...
- Tyre `0x1c0320`: Magic Formula p_*, q_*, r_*, s_*, g_*, Compound/*, pressure, <surface>/{dry_grip,wet_grip,resistance_dry,resistance_wet}
- Curves `0x1b7900`: torque and brake: numpoints, point%d
- Kart `0x171f00`: chassis/id, ballast, engine/id, BatteryPack, tyres/type or id, bodywork/type, driver/id, airchoking, AutoIdle, AutoClutch, ShiftHelp. Bodywork: type, id, frontbumper/id, sidepods/id, rearbumper/id
- Kart chassis `0x170860`: torsion and flex of the frame, spindle%d, steer/ratio%d and ackermann%d, rearaxle/axletype%d, seat, rideheight%d, spacers%d, toein, brake, frontbrakes, Wing, Aero. Geom `0x16f680`. Engine `0x16f990`: also carburettor, radiator, sprockets, electric

## 6. Not found out
- How tyres grip on a mod's own ramp or mesh. Wheels hit it as rigid cylinders with the plain contact; the tyre code asks the track for the ground and was not followed here.
- What world 3 is for: nothing in the messages checked uses it.
- Meaning of tag kind 4 (tested in 0x1bd6a0, never set in the code read).
- Messages 467 and 523 are stored and never read.
- Guesses: 443, 451, 457, 459, 509, and 566, whose handler was not in the list.
- Order of the values in 426 and 482, and the fields of 459, 460, 473 and 530 in detail.
- Whether bike constants survive another step length, and how many extra bodies the 2 ms step can carry.
- Tried in the game and good: loose and fixed boxes, a mesh, a ball joint, forces, gravity, stopping the steps, a ghost, a second bike. Not tried: everything for cars and karts. Their code never runs in this game, so it may hide errors.
- Closed: 463, 516, 519, 539, 543 (licence file); 517, 518, 559-562 (file checks).
