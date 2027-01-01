# Sound and input: layouts and open questions

> **Take this as a good lead, not as a fact.** It comes from reading beta21g's code and watching it run, and it can be wrong or incomplete. Values differ between bikes,
> tracks, settings and computers, and an update of the game can change or move anything. Try it yourself, offline, before you build on it.

MX Bikes beta21g. Addresses are RVAs (image base 0x140000000). "Seen" = read in the running game; everything else is from the code.

## 1. Sound library

| Address | Type | Meaning |
|---|---|---|
| 0x399640 | HMODULE | soft_oal.dll, else openal32.dll |
| 0x3995d8 / 0x3995c8 | pointer | OpenAL device / context (seen) |
| 0x585938 | int | EFX in use (seen) |
| 0x399568 | uint | OpenAL effect slot of the reverb |
| 0x399604 | float | overall volume (seen) |
| 0x399608, 0x399614, 0x399620 | float[3], [3], [6] | ear: place, speed, forward + up (seen) |
| 0x585ae0, count 0x585aa8 | 0x44 each, max 10 | output devices: name[0x40], default flag +0x40 |
| 0x3995a0, made 0x39963c, limit 0x3995d4 | 0x10 each | channels: OpenAL source +0, reserved for the stream +4, source object +8 (seen) |

Game z is turned round only on the way to OpenAL. The mixer step is 0x289ef0(ms), called from the main loop 0x135ca0 after the game's frame.

### Tables (message ids are looked up in these; first an int count, then 16 bytes per entry: id +4, object +12)

Source, ptr 0x399598, 0x60 bytes (seen)

| Offset | Type | Meaning |
|---|---|---|
| +0x00..0x1c | | last values given to OpenAL |
| +0x20 / +0x2c | float[3] | place / speed |
| +0x38 / +0x3c | float | volume / pitch |
| +0x40 / +0x44 | int | playing / loop |
| +0x48 / +0x4c | float | min distance / rolloff |
| +0x50 | int | buffer id |
| +0x58 | pointer | channel, or null when not heard |

Buffer, 0x399588, 8 bytes: flags +0 (1 = no place, 2 = play at once, no reverb), data id +4.
Data, 0x399578, 0x28 bytes: channels +0, bits +4, rate +8, bytes +0xc, OpenAL format +0x10, samples +0x18, OpenAL buffer +0x20, users +0x24. Equal samples are shared.
Wav in memory, 0x399650, 0x20 bytes: bytes +0, samples +8, channels +0x10, bits +0x14, rate +0x18.
Sound set, 0x399648, 0x20 bytes: files +0, room +4, list +8 of {buffer id, name[0x20]}, sources +0x10, source ids +0x18.

### OpenAL functions (writable pointers)

| | |
|---|---|
| 585940 | alBufferData |
| 585948 / 585950 / 585958 | alGenBuffers / alGenSources / alDeleteSources |
| 585960 / 585968 / 585970 | alSourceStop / alSourcei / alSourceQueueBuffers |
| 585978 / 585980 / 585988 | alSourcef / alSource3f / alSourcePlay |
| 585990 / 585998 | alSourceUnqueueBuffers / alDeleteBuffers |
| 5859a0 / 5859a8 / 5859b0 | alGetSourcei / alGetSourcef / alSourcePause |
| 5859b8 / 5859c0 | alGetString / alGetError |
| 5859c8 / 5859d0 / 5859d8 | alListener3f / alListenerfv / alSource3i |
| 5859e0 / 5859e8 / 5859f0 | alcOpenDevice / alcIsExtensionPresent / alcGetIntegerv |
| 5859f8 / 585a00 / 585a08 | alcCreateContext / alcMakeContextCurrent / alcGetError |
| 585a10 / 585a18 / 585a20 / 585a28 | alcDestroyContext / alcCloseDevice / alcGetString / alGetProcAddress |
| 585a30 / 585a38 / 585a40 / 585a48 / 585a50 | alGenEffects / alDeleteEffects / alIsEffect / alEffecti / alEffectf |
| 585a58 / 585a60 / 585a68 / 585a70 / 585a78 | alGenFilters / alDeleteFilters / alIsFilter / alFilteri / alFilterf (never used by the game) |
| 585a80 / 585a88 / 585a90 / 585a98 | alGen / Delete / Is AuxiliaryEffectSlot(s), alAuxiliaryEffectSloti |

### Functions a mod can call

| Address | Meaning |
|---|---|
| 0x288760 | fill a buffer: (buffer, channels, bits, data, bytes, rate, flags) |
| 0x286d30 | open the one stream: (channels, rate, int read(buf, bytes, user), user); 7 x 0x8000 bytes, 16 bit |
| 0x286f60 / 0x286fa0 / 0x287060 | stream play / pause / stop |
| 0x286fe0 / 0x287040 / 0x287090 | stream volume / still playing / seconds |
| 0x287e00 | loudness of a source: min / ((d - min) * rolloff + min) * volume; under 0.001 it gets no channel |
| 0x2870f0 | open the device |

### Reverb

Environment, ptr 0x585aa0, count 0x585aac, 0x58 bytes: ID text +0, OpenAL effect +0x20, Density +0x24, Diffusion +0x28, Gain +0x2c, GainHF +0x30, DecayTime +0x34, DecayHFRatio +0x38, ReflectionsGain +0x3c, ReflectionsDelay +0x40, LateReverbGain +0x44, LateReverbDelay +0x48, AirAbsorptionGainHF +0x4c, RoomRolloffFactor +0x50, DecayHFLimit +0x54.
Box, ptr 0x585ab0, count 0x585ab8, 0x34 bytes: environment index +0, centre +4, three half axes +0x10.

## 2. Bike sound (seen, except where marked)

M = rider slot + 0x274. S = rider slot + 0x50c4. Slots start at 0xf4ee20, stride 0x5b24.

| M offset | Meaning |
|---|---|
| +0x7b4 / +0x7b8 / +0x7bc / +0x7c0 | loaded / on / volume / brake volume |
| +0x7c4 | engine (SoundSource, 0xd48 bytes) |
| +0x150c / +0x1510 | has a first person engine / that SoundSource (code) |
| +0x2258 / +0x225c | idle throttle / transmission SoundSource |
| +0x2fa4, +0x2fa8 | transmission torque min, max (code) |
| +0x2fac, +0x2fb0 / +0x2fb4, +0x2fb8 / +0x2fbc | shift source, buffer / out of gear source, buffer / gearbox place (code) |
| +0x2fc8, +0x2fcc / +0x2fd0 | starter source, buffer / place (code) |
| +0x2fdc / +0x2fe0 / +0x3080 / +0x3090 | brake samples: count / [2] / sources [2 wheels][2] / max rev/s (code) |
| +0x3094 | tyres: 12 x 0x250 (asphalt, kerb, soil, gravel, grass, sand; dry then wet): active int[2], roll +8, slide +0x12c (code) |

SoundSource: place +0, max_rpm +0xc, on throttle count +0x10, samples[20] +0x14, sources[20] +0x654; off throttle count +0x6a4, samples[20] +0x6a8, sources[20] +0xce8; blend_exp +0xd38, limiter volume +0xd3c, source +0xd40, buffer +0xd44.
Sample (0x50): buffer +0, points +4 (up to 8), value[8] +8 (rpm / max_rpm), volume[8] +0x28, minpitch +0x48, maxpitch +0x4c.
Tyre part (0x124): kind +0, count +4, samples[3] +8, sources[2][3] +0xf8, speed_factor +0x110, ref_speed +0x114, pitch_factor +0x118, longslip_factor +0x11c, latslip_factor +0x120.
Mix (0x39530): on layer = throttle^blend_exp * (1 - limiter) * volume, off layer = the rest. Pitch runs from min to max over the sample's value range.

| S offset | Type | Meaning |
|---|---|---|
| +0x04 | float[16] | matrix |
| +0x44 / +0x50 | float[3] / float | speed vector / speed |
| +0xb4 | float | force for the steering wheel (message 748); 13.1 while standing still |
| +0x13c + w*200 | float | wheel spin |
| +0x140 + w*200 | float | wheel radius: 0.339 front, 0.328 rear |
| +0x148, +0x14c, +0x158 | int, float[3], float[3] | on ground, contact place, contact speed |
| +0x170, +0x174 | int, float | ground kind, wetness |
| +0x178, +0x17c, +0x180 | float | slip lengthwise, slip sideways, load (names from their use) |
| +0x2d0 | float | value that makes the pad rumble below -1.5; -0.006 while standing still |
| +0x3b0, +0x3b4, +0x3b8, +0x3bc | float, float, int, float | throttle, engine rev/s, engine dead, limiter 0..1 |
| +0x3d0, +0x3dc, +0x3e0 | | starter, output shaft rev/s, torque |
| +0x414, +0x418 | float | front, rear brake |
| +0x428 | int | gear event: 1-2 shift, 3 out |
| +0x430 | int | while set, no force and no rumble (meaning unknown) |

Functions: 0x51a80(M, S, first person) step; 0x3d210 load from sfx.cfg; 0x47a10 fill the cache; 0x49e70 build from the cache; 0x4f480 start and volume; 0x4f4d0 stop; 0x4dfc0 free.
Cache of bike kinds: ptr 0xf4ede8, stride 0x4334, at most 10: loaded +0xf70, engine +0xf74, idle throttle +0x1c20, transmission +0x1c24, torque +0x28d0, gears +0x28d8, starter +0x28f0, brakes +0x2904, tyres +0x29b0 (0x220 each).

Impacts (seen), 0xef8494, 7 x 0x34 (concrete, grass, sand, armco, tyre wall, wire fence, vehicle): count +0, buffers[4] +4, min distance +0x14, volume factor +0x18, volume max +0x1c, scrape buffer +0x20, min distance +0x24, volume factor +0x28, pitch reference speed +0x2c, pitch factor +0x30.
Contact of message 418, 0x3c bytes: id +0, kind +4 (0 hit, 1 scrape), materials +8 and +0xc, place +0x10, velocity +0x28, strength +0x34.
Wind (seen), 0x3dfb50, two layers of 0x100: count +0, samples[3] +4, sources[3] +0xf4.
Menu sounds (seen), 100 pointers at 0x57a9d0: name[0x40], buffer +0x40, source +0x44, users +0x48.
Music: list 0xf48680 (0x108: random key, name +4), count 0xf3dc84, current 0xf432b0, music id 0xe54360, playing 0xe54370, pause 0xe55c7c.
Volumes (seen): 0xe557b8 master, bc ui, c0 music, c4 brakes, c8 aero, cc remote bikes (floats), d0 pit surroundings (int).

## 3. Video

Table 0x561308, object 0x570 bytes: width +0x340, height +0x344, channels +0x3ec, rate +0x3f0, has picture +0x540, has sound +0x544, time +0x548 (double), frame time +0x550, new frame +0x558, ended +0x55c, RGBA pixels +0x560, loop +0x568. Step 0x11ffc0(ms), opening 0x11f090, decoder 0x120c40, colours 0x11e560. No code puts the pixels on a texture.

## 4. Physics recorder (messages 665-668)

Bike object: on +0x24c30, room +0x24c34 (50000), count +0x24c38, next index +0x24c3c, records +0x24c40. Written by 0x1b2d10(bike), called for every bike in each step of the physics, 0x1be3e0(world, dt); a step is 2 ms (0x396b48), so 50000 records are 100 seconds.
A saved file is an int count, then the records, 0x1234 bytes each. Where each value comes from (record offset <- bike offset, names not worked out):

| Record | Bike | Record | Bike |
|---|---|---|---|
| 0x24 | 0xda4 * 0x788 | 0x28, 0x2c, 0x30 | 0x3698, 0x36b0, 0x790 |
| 0x34 | 0xd30 / 0x788 | 0x38, 0x3c, 0x78 | 0xdd8, 0xde8, 0xde0 |
| 0x40, 0x44 | 0x21048, 0x2104c | 0x48..0x5c | 0x3220, 0x324c, 0x3250, 0x3318, 0x331c, 0x3320 |
| 0x68, 0x6c, 0x70, 0x74, 0x7c, 0x80 | 0x2d8, 0xd40, 0x2e8, 0x2f0, 0x300, 0x308 | 0x84 + w*0x5c4 | wheel block: matrix, then values from 0x13418 + w*0xe310 |
| 0xc0c (matrix) | 0x3758 | 0xc4c..0xcb4 | 0x3860-0x4128 |
| 0xd7c (matrix) | 0x5324 | 0xdd4..0xde8 | 0x52c8-0x52f0 |
| 0xe3c (matrix) | 0x6818 | 0xe94, 0xe98 | 0x67f8, 0x6800 |
| 0xfc4..0xfe4 | 0x23948-0x23fd0 | 0x1028 (matrix) | 0x24bb0 |
| 0x1090 (matrix) | 0x3b0 (the bike's own) | 0x111c..0x1130 | 0x24560-0x24574 |
| 0x1138..0x1144 | 0x24a0c-0x24a18 | 0x1148..0x1154 | 0x264, 0x24a60-0x24a68 |
| 0x1158..0x1178 | 0x245c0, 0x245c8, 0x246a0, 0x246a8, 0x24780, 0x24788, 0x24790, 0x24868, 0x24938 | 0x117c, 0x11bc (matrices) | 0x24940, 0x24980 |
| 0x11fc..0x1230 | 0x24bf8-0x24c2c | | |

## 5. Keyboard and mouse

| Address | Type | Meaning |
|---|---|---|
| 0x399670 / 0x399770 / 0x399870 / 0x399970 | byte[256] | held / frame before / pressed / released, by scancode |
| 0x5869e8 | byte[256] | straight from DirectInput (0x80 = down) |
| 0x585dc0 | 12 bytes each | key: virtual key, printable, character |
| 0x586c80, count 0x586c70 | short[256] | typed text of this frame; special keys are VK + 0x100 |
| 0x399660 | int | typing mode, set by 0x28de30(on) |
| 0x39966c / 0x399668 | int | controls frozen / ms without input (seen) |
| 0x586e80 | float[4] | pointer area: left, width, top, height |
| 0x586e90 | float[2] | pointer 0..1 (seen) |
| 0x586e98 / 0x586e9c | | wheel, summed / this frame |
| 0x586ea0 / 0x586ea3 / 0x586ea6 | byte[3] | buttons now / before / clicked |
| 0x399b28..0x399b38 | | mouse stick: stopped, range, dead zone, linearity, smoothing |
| 0x399b3c, 0x399b4c, 0x399b5c | 2, 2, int[3] | mouse stick: movement, value, buttons |

The input step of a frame is 0x28d880; window messages arrive at 0x28e250 (keys) and 0x28e470 (mouse).

## 6. Controls (seen)

Table 0x586ec0, 200 x 0x150 bytes. Id = index + 1. In use: 1-28 CTRL_, 29-43 RPLY_, 44-48 SYST_.

| Offset | Type | Meaning |
|---|---|---|
| +0x00 / +0x04 / +0x08 | int | used / temporary / also works while frozen |
| +0x0c | char[32] | name |
| +0x2c | int | kind: 1 one way 0..1, 2 two ways -1..1, 3 one frame per press, 4 while held |
| +0x30 | int | inputs bound: 0, 1 or 2 |
| +0x34 | int | device: 1 keyboard, 2 DirectInput, 3 .dli |
| +0x38 / +0x60 | text / int | device id / device index |
| +0x64 | int | DirectInput: 0 axis, 1 button, 2 hat; .dli: 0 axis, 1 slider, 2 button, 3 hat, 4 dial |
| +0x68 | int | direction (1 = turned round) |
| +0x6c, +0x70 | int | input numbers (hat: number * 4 + direction) |
| +0x78, +0x7c, +0x80, +0x84 | int, float x3 | smoothing on, press, release, present state |
| +0x88, +0x8c, +0x90 | float | linearity, dead zone, gain |
| +0x94, +0x98 | int | force feedback on, two axes |
| +0x9c, +0xa0, +0xa4 | float | max force, dead zone, linearity |
| +0xa8, +0xb0 | int, float[2] | effect state, wanted force |
| +0xc0, +0xc4 | int, [2][3] x 0x10 | rumble on; per motor three {used, time, elapsed, strength} |
| +0x134, +0x138 | int, float[3] | message 772 waiting, its numbers |
| +0x144 | int | 1 when bound to something that can be half pressed |
| +0x148, +0x14c | float | value before smoothing and curve, final value |

Order of the work (0x28ba70): raw 0x290f80, dead zone, smoothing, to the power (1 + linearity), times 2^gain, limited.

Binding of messages 752/753, 0xb8 bytes: kind +0, half pressable +4, device +8, device index +0xc, device name +0x10, class +0x74, direction +0x78, inputs +0x7c, then two of 0x1c bytes at +0x80: input number +0, hat direction +4 (byte), name +5.
Default list entry, 32 bytes: name ptr, kind +8, smoothing +0xc, speeds +0x10/+0x14, key +0x18, second key +0x1c.
A controls.txt line: name; KEY n [n2] | AXIS id n dir | BUTTON id n [n2] | POV id n | C_AXIS id n dir | C_SLIDER id n | C_BUTTON id n [n2] | C_POV id n | C_DIAL id n; then dead zone, linearity, gain, smoothing on, press, release, force on, max force, force dead zone, force linearity.

## 7. Devices

DirectInput device, 0x39a650, 0x780 bytes, count 0x39a640, at most 16 (seen): GUID +8, name +0x5c, unique name +0x9c, 6 axes +0x120 (0x50 each), slider count +0x300 and sliders +0x308, axis count +0x3a8, force feedback +0x3cc, IDirectInputDevice8 +0x3d0, DIJOYSTATE +0x3d8, axes of the state before +0x428.
Axis record, 0x50 bytes: exists +0, range in use +8 -> {min, max, centre}, own range +0x10, range while calibrating +0x1c, IDirectInputEffect +0x30, name +0x38.
Saved calibration 0x3a8340, 0xd4 each, count 0x399b64.
Every 2000 ms (counter 0x39a648) 0x28ecd0 asks all plugins again what they have, and knows a controller by its id text. It never forgets one; each frame it asks for the data of all it ever saw, connected or not. So an entry written into the plugin table while the game runs is picked up: that is how the SDK makes controllers.
.dli controller, 0x3a1fc0, 0x638 bytes, count 0x39a638, at most 16 (seen): connected +0, plugin +4, info +8, data +0xd8, still +0x160.
.dli plugin table 0x3a1e50, 0x48 bytes, count 0x39a644 (seen; room for 5, not checked): module, Startup, Shutdown, Update, Reset, GetNumControllers, GetControllerInfo, GetControllerData, SetControllerRumble. Version is only called while loading.

    int  Version();                 // 3 or 4
    int  Startup();                 // 0 = ok
    void Shutdown();
    void Update();                  // each frame, may be missing
    void Reset();                   // may be missing
    int  GetNumControllers();
    int  GetControllerInfo(int index, Info*);
    int  GetControllerData(int id, Data*);
    int  SetControllerRumble(int id, float, float);   // version 4

    Info, 0xd0 bytes: name[100]; id text @0x64; int id @0x8c; char axes @0x90; short range[6][3] (min, max, centre) @0x92;
                      char sliders @0xb6; short slider range[6] @0xb8; char buttons @0xc4, hats @0xc5, dials @0xc6; char dial range[8] @0xc7   (all counts)
    Data, 0x44 bytes: short axis[6]; short slider[6]; char button[32] @0x18; ushort hat[2] @0x38 (0 = middle, else degrees * 100 + 1); char dial[8] @0x3c

The return types of the void ones were not checked.

Files: joysticks.cfg (inputs to ignore), controllers\*.cfg (layouts for known pads, table 0x3a90f0, 0x3874 each, at most 10), core.ini [input] ffupdateperiod (10), ledsupdateperiod (30), ffspring (0).

## 8. Head tracking and VR

| Message | Program | Raw data | Library, poll function |
|---|---|---|---|
| 733 | Freetrack (FreeTrackClient64.dll) | 0x586b20 | 0x586b88, 0x295030 |
| 734 | kinect.dll (KinectInit, KinectGetData, KinectDeinit, KinectSetGestures) | 0x586c00 | 0x586ae8, 0x2951c0 |
| 735 | TrackIR (NPClient64.dll) | 0x586ba0 | 0x585da8, 0x295600 |
| 736 | Oculus.dll / OpenVR.dll (own small libraries, 11 exports each) | 0x3991e0, 0x399210 / 0x399290, 0x3992c0 | 0x57c068 / 0x57b2b0 |

None of these libraries was loaded in the running game, so nothing here was seen working.
Free look: source 0xe55a08 (0 mouse, 1 Freetrack, 2 Kinect, 3 joystick axes, 4 TrackIR), on 0xe55a04.
VR controllers are not asked for anywhere.

## 9. Not found out

- Physics recorder: the names of nearly all values in a record.
- The second argument of message 749.
- Message 772: what the three numbers mean and which wheels answer.
- S +0x430 (stops force and rumble) and S +0x2d0 (makes the pad rumble): the real names. S +0xb4: the unit.
- +0x74 of a control. KinectSetGestures is loaded but its use was not found.
- Whether freezing the controls (706) also stops the game's fixed hotkeys: they are read with 721, which does not look at the freeze.
- Whether plugins may be loaded twice (705) and whether the sound device can be opened again while playing (670).
- No reverb, sound set, wav, video or music was loaded while the game was read, so those layouts come from the code only.
- No code for voice chat or crowd sounds was found by searching the texts of the program.
