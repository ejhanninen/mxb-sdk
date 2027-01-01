# render: how a frame is made (MX Bikes beta21g)

> **Take this as a good lead, not as a fact.** It comes from reading beta21g's code and watching it run, and it can be wrong or incomplete. Values differ between bikes,
> tracks, settings and computers, and an update of the game can change or move anything. Try it yourself, offline, before you build on it.

All addresses are offsets from the program's base (0x140000000). "seen" = read in the running game, "code" = read in the program, "guess" = not proven.
Message numbers are engine messages (the dispatcher at `*0x566c48`).

## 1. One turn of the main loop: 0x135ca0(dt)

| order | function | what | good place for |
|---|---|---|---|
| 1 | 0x243680 | begin frame: VR begin, or clear the window with 0x57cc50/54/58 | before anything is drawn |
| 2 | 0x200190(dt) | menu windows: input and callbacks | |
| 3 | 0x243ca0(dt) | moves the time of 2D pictures with several frames (0x23d4c0, table 0x399060) | |
| 4 | 0x27490(dt,0,1) | the game: moves everything, sends message 66 (scene), then draws its 2D and screens | |
| 5 | 0x289ef0(dt), 0x11ffc0(dt) | sound mixing; then a table of timed players that follow the sound clock (0x561308; guess: films) | |
| 6 | 0x200540 | draws the menu windows | after the game's 2D, before the menu |
| 7 | 0x134780(dt) | the built-in overlays: frames per second, version, draw statistics | |
| 8 | 0x134cc0(dt) | connection overlay (network: closed, not studied) | |
| 9 | 0x132750 | F11 screenshot when 0x565e28 is set | last moment before the picture goes out |
| 10 | 0x25aa50(HDC) | VR end, SwapBuffers, copies to extra monitors (0x259380) | |
| 11 | 0x135ed0 | makes window and OpenGL context again when flag 0x394e14 is set | **"graphics lost / back" event** |

When the window is made again: 0x243d60 frees the graphics-card objects of nine subsystems (0x241450 live surroundings, 0x241670 fixed surroundings, 0x20dd90 textures and models, 0x244b10 shadows, 0x2099a0 fonts, 0x23d410 2D pictures, 0x2482f0 camera-facing pictures, 0x241200 marks/particles, 0x242e10 lens effects), then the window is opened (0x25a2d0), then 0x243d20 builds them again in the same order. A mod with its own OpenGL objects has to do the same between these calls.

## 2. The scene: message 66 = 0x252e30(time_ms)

| order | function | what |
|---|---|---|
| 1 | 0x222810 | per object: prepare |
| 2 | inside 0x252e30 | builds the list of pictures to draw: game views, both eyes in VR (local copies, 0x848 bytes each) |
| 3 | 0x250da0, 0x250f10 | mirrors: which are seen, and their camera |
| 4 | 0x221e10 | animation, objects without a parent first, then the others |
| 5 | 0x261ba0, 0x261f60, 0x251a60 | terrain: what is seen |
| 6 | **0x2520a0(entry)** | live surroundings: six pictures (0x24f9c0 with flags 0x1f, detail value 0) |
| 7 | **0x245110(entry, sun direction)** | shadow casters: copies the poses, works out a box around them, as seen from the sun |
| 8 | **0x251800** | screens inside the scene (flags 0x20) |
| 9 | **0x239410** | HDR: draw into the float picture from here |
| 10 | per view: **0x2513a0(view)** | mirrors of this view |
| 11 | 0x22fdd0, 0x230130 | clear colour and depth |
| 12 | **0x24f9c0(view, flags, flat, detail)** | the scene, see below |
| 13 | **0x252790(view)** | visor dirt and drops |
| 14 | **0x239510** | bloom and copy of the HDR picture to the window |
| 15 | from 0x5836dc | extra monitors |
| 16 | 0x5844d0 | VR: target for the flat 2D drawing |

### Inside one view: 0x24f9c0(view, flags, flat mirror pass, detail)

| order | function | what |
|---|---|---|
| 1 | 0x261fc0 | terrain: choose the detail |
| 2 | 0x245f30(caster group, view) | draws the shadow pictures needed by this view |
| 3 | 0x238a70 ... 0x238b00 | **shadow mask**: track shadows 0x24a250, 0x24b6b0, 0x263030; moving objects 0x24b4c0, 0x263610; turned over by a full-screen quad 0x238e90; then 0x24b5a0, 0x2636b0. Result: one screen-size texture (block 0x5843f0) that every material reads as `shadowMap` |
| 4 | 0x24f9c0(view, 0x1b, 1) | wet ground: the scene again, upside down, into the track's mirror picture (only with wet values at track_model +0x1540) |
| 5 | 0x24f200 pass 1 | sky (object flag 0x20) |
| 6 | 0x24f200 pass 2 | background model (object flag 0x40), then 0x2301c0 clears the depth |
| 7 | 0x2614a0 | terrain (0x263xxx/0x260xxx layers) |
| 8 | 0x24a4d0 + 0x24e9c0 | everything else: fill the queue, sort, draw solid pieces |
| 9 | **0x24e7b0** | between solid and see-through: particles 0x241040, marbles 0x25bfe0, 3D grass 0x264d40 / 0x25e120 |
| 10 | 0x24e9c0 (rest) | see-through pieces, far to near |
| 11 | table 0x584880 | wire boxes (GL_LINES): left over, no code ever fills this table, so nothing is drawn |
| 12 | 0x227d80 | floating text in the world (messages 204-209) |
| 13 | 0x23bdb0 | glow spots (messages 229-231; the game never sends them) |
| 14 | 0x2471c0 | camera-facing pictures (messages 191-197) |

Flags: 1 no track shadows, 2 and 4 no object shadows, 8 no special materials, 0x10 no particles/marbles/grass and nothing after them, 0x20 no floating text (used for screens).

## 3. Draw calls

* **0x24b960(piece, material block, view, noShadow, noShaders)**: per piece; sets the material and picks one of about 55 drawing functions (0x232390-0x238870).
* Lines table 0x579c00 can hold leftovers whose memory is freed: go by its count. A reflection probe keeps the object it is made around at +4.
* **0x2321b0(gpu mesh, first, triangles, first vertex, vertices)**: every mesh drawing ends here (glDrawRangeElementsBaseVertex, or the EXT form, or glDrawElements).
* Queue: pointer list 0x57cb58, count 0x57cb50, room 0x57cb54.

Queue piece (0x80 bytes):

| offset | type | meaning | sure |
|---|---|---|---|
| +0x00 | ptr | object | code |
| +0x08 | int | flags: 1 takes shadows, 2 wet mirror, 8 terrain layer | code |
| +0x10 | ptr | surface (its material block) | code |
| +0x18 | ptr | node | code |
| +0x28, +0x2c | int | extra textures | code |
| +0x30 | int | sort key | code |
| +0x34 | int | 0 solid, more = see-through | code |
| +0x38 | float[3] | centre | code |
| +0x50 | float | distance | code |
| +0x60 | ptr | mesh on the graphics card | code |
| +0x6c, +0x70 | int | first index, triangles | code |
| +0x78, +0x7c | int | first vertex, vertices | code |

Draw statistics (message 22 turns them on, 0x24b7e0 reads them; 0x134780 prints them):

| address | meaning |
|---|---|
| 0x3990ac | on |
| 0x3990b0 | triangles ("Tris") |
| 0x3990a8, 0x399094, 0x3990b4 | draw calls of three kinds ("Batches a / b / c") |
| 0x399088 | terrain pieces ("Heightmap Batches") |
| 0x3990a0 | texture changes ("Texture Switches") |
| 0x39908c; 0x39909c, 0x399084, 0x3990b8 | different textures, and per kind |

## 4. Light, shadows, fog, sky

| address | type | meaning | sure |
|---|---|---|---|
| 0x57cc40, 44, 48 | float | light in the shade (message 71) | seen |
| 0x57cb70, 0x57cb74 | float, int | fog density, fog on | seen |
| 0x57cc10, 14, 18, 1c | float | fog colour | seen |
| 0x57cc20 | int | sky on | seen |
| 0x57cc24, 0x57cc28 | int | object numbers of sky and background model | seen |
| 0x57cc2c, 30, 34 | float | sky colour | seen |
| 0x57cc50, 54, 58 | float | clear colour | code |
| 0x581718, 1c, 20 | float | sun direction, turned round for shadows | code |
| object +0x270 | float[3] | sun direction used for this object, worked out again in each pass by 0x23f530 | code |
| object +0x27c | float[3] | sun colour used for this object | code |
| object +0x2d0, +0x2d4 | int | live surroundings number, fixed surroundings number (tables 0x581580, 0x581588) | code |
| material +0x2c | float[3] | probably the shine colour | guess |
| material +0x38, +0x40 | int, ptr | count and list of extra layers (0x60 bytes each) | code |
| shader block flag 0x80, +0x3c | | glow colour of its own | code |

Fog in all shaders: colour = mix(fog, colour, exp(-density * distance)).

**Shadow caster group** (tables 0x57cb68 made by message 218 and 0x57cb60 made by message 223; 0x3f0 bytes; pictures made by 0x23ab20):

| offset | type | meaning |
|---|---|---|
| +0x00 | int | 1 when no picture could be made |
| +0x04 | int | quality by distance: 0, 1, 2 (2 = none) |
| +0x08 | int | something to draw |
| +0x0c | int | already drawn for this view |
| +0x10 | int | size of the shadow picture (bikes: 512 and 256) |
| +0x14 | int | number of casters, 20 at most |
| +0x18 | 0x20 each | caster: model ptr, object id (+8), node list (+0x10), skipped (+0x18), off (+0x1c, message 221) |
| +0x2d8 | int | number of pictures: 2 (message 218), 1 (message 223), each half the size of the one before |
| +0x2e0 | 0x28 each | pictures (target record) |
| +0x330 | float[3] x 8 | box of the shadow in the world |
| +0x390 | float[6] | box as seen from the sun |
| +0x3a8 | float[16] | view from the sun |
| +0x3ec | int | second kind (message 223): the soft contact shadow, `ambientshadow` in the model's text file; also works out how far each piece is above the ground |

**Live surroundings** (table 0x581580, message 210, 0x138 bytes): +0 size, +4 on (message 211), +0x10 needed this frame, +0x14 float[3] place, +0x38 picture block. The size comes from `global.ini [core] bike_reflections` (normally 128, 0xe54018). All six sides are drawn again each frame with the scene at low detail.

**Fixed surroundings** (table 0x581588, message 214, never sent by the game; message 216(object, number) puts it in object +0x2d4): six files named in a text file, keys `environment/right, left, top, bottom, front, rear`; all square and of one size.

## 5. Pictures drawn into (targets)

Target record, 0x28 bytes: +0 kind (0 window, 1 framebuffer object, 2 pbuffer), +4 number, +8 texture, +0x10 state ptr, +0x18 width, +0x1c height, +0x20 width/height.
Stack 0x398760 (10 x 0x18), depth 0x398654, current 0x584540. Push 0x2288c0 / 0x2388d0 / 0x238890, pop 0x2289a0 / 0x238c00, choose side 0x238920, resolve multisample 0x238960. Make 0x23ab20(target, texture, w, h, cube, samples, float, depth, mipmaps). Full-screen quad with a texture: 0x238cb0.

| address | what | colour | size |
|---|---|---|---|
| 0x5843c8 | the window | | 0x5843e0 x 0x5843e4 |
| 0x5843f0 | shadow mask | RGBA8 | window |
| 0x584420 (0x584418: HDR on) | HDR scene | RGBA16F | window |
| 0x584448 | half-size copy | RGBA16F | 1/2 |
| 0x584470, 0x584498 | bloom, two pictures for the blur | RGBA16F | 1/4 |
| 0x5844d0 | flat 2D screen in VR | RGBA8 | VR size |
| 0x583200 + 0x40*i | eye pictures (VR) | RGBA8 | 0x3991ec.. (Oculus), 0x39929c.. (OpenVR) |
| 0x5846a0 | big screenshot (F10) | RGBA8 | core.ini [hrs] |
| object +0x2e0 + 0x1d8*i | mirror | RGBA8 | object +0x3e0/+0x3e4 (+0x1d8*i), width in the world +0x3e8 |
| object +0xa48 + 0x178*i | screen in the scene | RGBA8 | set by the model |

Depth is always a renderbuffer (24 bit), **never a texture**: a mod that wants depth has to copy it (glCopyTexImage2D / blit) before 0x239510.
Framebuffer list 0x5847a0, record 0x2c: w, h, FBO +8, multisample FBO +0xc, colour renderbuffers +0x10/+0x14, depth renderbuffer +0x18, cube +0x20, texture +0x28.

## 6. Settings

Message 67 copies 19 values to:

| message offset | address | profile.ini [gfx] name | meaning |
|---|---|---|---|
| +0x00 | 0x57cb80 | (global.ini [core] texture_quality) | 4 S3TC, 3 driver's compression, 2 16 bit, 1 RGBA8, 0 driver's choice |
| +0x04 | 0x57cb84 | texturesize | texture size setting |
| +0x08 | 0x57cb88 | texturefilter | 0 two levels nearest, 1 smooth between levels |
| +0x0c | 0x57cb8c | anisotropic | 2 to the power of the setting |
| +0x10 | 0x57cb90 | detail_bias | |
| +0x14 | 0x57cb94 | terrain_detail_bias | |
| +0x18 | 0x57cb98 | (always 0) | mirrors off |
| +0x1c | 0x57cb9c | screens_disable | |
| +0x20 | 0x57cba0 | reflection_disable | |
| +0x24 | 0x57cba4 | shaders_disable | |
| +0x28 | 0x57cba8 | map_shadow_disable | |
| +0x2c | 0x57cbac | shadow_disable | |
| +0x30 | 0x57cbb0 | (always 0) | mirror picture on wet ground off |
| +0x34 | 0x57cbb4 | 3d_grass (turned round) | 3D grass off |
| +0x38 | 0x57cbb8 | marbles_disable | |
| +0x3c | 0x57cbbc | hdr_enable | |
| +0x40, 44, 48 | 0x57cbc0, c4, c8 | (none) | inside mirrors: no wet mirror, no 3D grass, no marbles (copied to view +0x190, +0x194, +0x198) |

Files:

* **global.ini** (in the user's folder): `[cache] folder, textures, models`; `[core] texture_quality, bike_shadow (512), bike_reflections (128), replay`; `[edit] groove, deformation`; `[debug] render_stats, physics, links`.
* **core.ini** (not in any manual, read by 0x133e50): `[hacks] colormipmaps, norendertotexture, nopbuffer, nofbo, nopbo, novbo, force32ib, interleavedvb, interleavedvbpadding, mapvb` (0x57cbe0-0x57cc04); `[framerate] cap` 10-1000, normally 200, as milliseconds in 0x566778, on in 0x565cfc; `[screenshot] format` TGA or JPEG; `[hrs] width, height, multisample` (0x565ff8, 0x566274, 0x565d1c) for the F10 picture; `[display] monitor, setup`; `[windows] compatibility`; `[input] ffupdateperiod, ledsupdateperiod, ffspring`.
* **mxbikes.ini** `[gfx_default] width, height, bpp, fullscreen`.
* Multi-monitor file (named by `[display] setup`, read by 0x22ef40): `primary/screen_distance, screen_width, screen_height, width, height`; `global/angle_x, angle_y`; `monitor%d/ display, res_x, res_y, bpp, refresh, multisample, width, height, pos_x, pos_y, shift_x/y/z, angle_x/y`. Count 0x5836dc (10 at most), entries 0x5836e0 x 0x148.
* Command line: `-vr` (any headset), `-vro` (Oculus), `-vrs` (OpenVR) -> 0x565cf4 = 1, 2, 3.
* Texture cache (message 68): folder `<cache>textures\`, index file `main` ("CCH", version 0x100, entries 0x128), data files with random 8-letter names ("CFL", version 0x100, 9-byte name, count, entries: name[100], w, h, two 8-byte check values, format, mipmaps, size, data). Data: ready S3TC levels, each with a 4-byte size before it.

## 7. Keys the game already knows (0xf11f0)

| keys | message | what |
|---|---|---|
| Ctrl+F | 20(on, corner) | frames per second overlay (0x565e3c, corner 0x565e38: bit 0 right, bit 1 bottom) |
| Ctrl+V | 21(on, corner) | version overlay "beta21g" (0x565cec, 0x566384) |
| Ctrl+R | 22(on, corner) | draw statistics (0x565e2c, 0x565e34); only when global.ini has `[debug] render_stats=1` |
| F11 | 29(folder) | screenshot, `scrshots\screen%03d.tga` or `.jpg` |
| F10 | 30(folder) | big picture drawn apart from the window, `hrsshots\screen%03d.tga`, size from core.ini `[hrs]` |

## 8. Views and lens effects

More of the view record (0x57cc60, 0x750 bytes): +0x10 matrices ready, +0x38..0x44 tangents (VR), +0x48..0x54 near rectangle, +0x58..0x64 far rectangle, +0x68/+0x6c/+0x70 near, used near, far, +0x74 view-projection matrix (given to shaders as TexCoordProj), +0xbc mirrored, +0xc0 kind (0 angle, 1 rectangle, 2 tangents), +0xc4 flat (ortho), +0xc8 half its width, +0xd0 float[3] x 8 corners, +0x130 6 planes, +0x190 no wet mirror, +0x194 no grass, +0x198 no marbles.

**Lens effect**: two slots per view, at view +0x1a0 + slot*0x2d8 (0 = dirt, 1 = rain). Loaded by message 171(view, slot, file) from `effects\visor\dirt.cfg` and `effects\visor\rain.cfg` (0xaff0); 172(file, out) bytes needed, 173(view, slot, out) bytes used, 174(view, slot, opacity, n, drops, m, trails) fills it each frame, 175(view, slot) (0xf270).

| offset in the slot | type | meaning |
|---|---|---|
| +0x00 | int | kind from the file: 1 flat pictures, 2 drops that bend the scene |
| +0x04, 08, 0c, 10 | float | threshold, factormin, factormax, factorexp (kind 2) |
| +0x14 | int | filled this frame |
| +0x18 | int | full picture texture |
| +0x1c | float | opacity |
| +0x20, +0x24 | int, int[10] | number of drop textures, the textures (`tex0`..`tex9`) |
| +0x4c, 50, 58, 60 | | trail picture: w, h, pixels, texture (`trail`) |
| +0x68, +0x70 | int, ptr | drops, 0x18 bytes each: x, y, angle, size, texture number (sent as 0..1), one more value (guess: opacity) |
| +0x7c, +0x80 | int, ptr | trails, 0x30 bytes each (12 floats, corners; not worked out further) |
| +0x88, +0x8c | int | buffer_width, buffer_height (256, 128) |
| +0x90, +0xb8, +0x1b8, +0x1e8, +0x210 | targets | height picture, blur |

## 9. VR

`Oculus.dll` (0x258390) and `OpenVR.dll` (0x25ab80) in the game folder are thin wrappers with simple exports: OculusInit/Setup/Shutdown/Stereo/Mono/2D/Reset/BeginFrame/EndFrame/GetTracking/Deinit; OpenVRInit/Setup/Shutdown/3D/2D/Reset/BeginFrame/EndFrame/GetTracking/Deinit.

| address | meaning |
|---|---|
| 0x565cf4 | wish from the command line, 0x565e30 which one runs (message 63) |
| 0x57c068, 0x57c030-0x57c088 | Oculus module and its function pointers |
| 0x57b2b0, 0x57b288-0x57b2d0 | OpenVR module and its function pointers |
| 0x58362c | headset in use, 0x583630 kind of projection, 0x583634 number of eyes |
| 0x583638 + 0x20*i | eye: side, up, down, left, right tangents, eye offset |
| 0x583628 | picture index of the swap chain |
| 0x5844c0, c4, c8 | flat 2D picture in use, stereo on, ... |
| 0x5844f8, 0x5844fc, 0x58453c | place of the flat screen set, matrix, size (message 80) |

No controller functions exist in the wrappers: only the head is tracked. VR was off in the running game, so this whole part is "code".

## 10. OpenGL function pointers (8 bytes each; filled by 0x229f50, wgl by 0x2589b0)

All were filled in the running game (seen). Changing a pointer catches every call the game makes through it. OpenGL 1.1 functions are not here: they go through the import table of the program (OPENGL32.dll), e.g. glClearColor 0x321648, glTexParameteri 0x3216a8.

| address | function | address | function | address | function |
|---|---|---|---|---|---|
| 0x398ee0 | glBlendEquation | 0x398ee8 | glCompressedTexImage2D | 0x398ef0 | glLockArraysEXT |
| 0x398ef8 | glUnlockArraysEXT | 0x398f00 | glDrawRangeElements | 0x398f08 | glDrawRangeElementsBaseVertex |
| 0x398f10 | glBindBuffer | 0x398f18 | glGenBuffers | 0x398f20 | glDeleteBuffers |
| 0x398f28 | glBufferData | 0x398f30 | glBufferSubData | 0x398f38 | glMapBuffer |
| 0x398f40 | glUnmapBuffer | 0x398f48 | glGenFramebuffers | 0x398f50 | glBindFramebuffer |
| 0x398f58 | glFramebufferTexture2D | 0x398f60 | glDeleteFramebuffers | 0x398f68 | glGenRenderbuffers |
| 0x398f70 | glBindRenderbuffer | 0x398f78 | glRenderbufferStorage | 0x398f80 | glFramebufferRenderbuffer |
| 0x398f88 | glDeleteRenderbuffers | 0x398f90 | glRenderbufferStorageMultisample | 0x398f98 | glBlitFramebuffer |
| 0x398fa0 | glActiveTexture | 0x398fa8 | glClientActiveTexture | 0x398fb0 | glMultiTexCoord2fv |
| 0x398fb8 | glCreateProgramObject | 0x398fc0 | glCreateShaderObject | 0x398fc8 | glShaderSource |
| 0x398fd0 | glCompileShader | 0x398fd8 | glGetInfoLog | 0x398fe0 | glAttachObject |
| 0x398fe8 | glLinkProgram | 0x398ff0 | glUseProgramObject | 0x398ff8 | glGetUniformLocation |
| 0x399000 | glGetAttribLocation | 0x399008 | glUniform1i | 0x399010 | glUniform1f |
| 0x399018 | glUniform2fv | 0x399020 | glUniform3f | 0x399028 | glUniformMatrix3fv |
| 0x399030 | glUniformMatrix4fv | 0x399038 | glEnableVertexAttribArray | 0x399040 | glDisableVertexAttribArray |
| 0x399048 | glVertexAttribPointer | 0x399050 | glDeleteObject | 0x399058 | glClampColor |
| 0x399240 | wglGetExtensionsStringARB | 0x399248 | wglGetPixelFormatAttribivARB | 0x399250 | wglChoosePixelFormatARB |
| 0x399258 | wglCreatePbufferARB | 0x399260 | wglReleasePbufferDCARB | 0x399268 | wglGetPbufferDCARB |
| 0x399270 | wglDestroyPbufferARB | 0x399278 | wglSetPbufferAttribARB | 0x399280 | wglBindTexImageARB |
| 0x399288 | wglReleaseTexImageARB | 0x57b2d8 | wglSwapIntervalEXT | 0x57b2e0 | wglGetSwapIntervalEXT |

## 11. All shader sources (90: 87 with a #version line, 3 without; 60 programs)

| address | type | what it is for | uniforms | attributes | varyings | program number at | built in | drawn by |
|---|---|---|---|---|---|---|---|---|
| 0x37c520 | fragment | blur towards the left and right edge of the picture; never switched on by the game | tex (sampler2D), blurFactor (float) | - | - | 0x398c48 | 0x23b310 | 0x239510 |
| 0x37c710 | vertex | vertex half for 1 program(s): bump map, no shadow | LightPosition (vec3) | Tangent (vec4) | LightDir (vec3), EyeDir (vec3) | 0x398c58 | 0x22b7a0 | see its programs |
| 0x37c980 | fragment | bump map, no shadow | tex (sampler2D), bumpMap (sampler2D), repetitions (float) | - | LightDir (vec3), EyeDir (vec3) | 0x398c58 | 0x22b7a0 | 0x234040 |
| 0x37ce40 | vertex | vertex half shared by 4 programs (bump map with shadow group) | LightPosition (vec3), TexCoordProj (mat4) | Tangent (vec4) | LightDir (vec3), EyeDir (vec3) | 0x3985e0, 0x398880, 0x398480, 0x3989d8 | 0x22b7a0 | see its programs |
| 0x37d0f0 | fragment | bump map with shadow | tex (sampler2D), bumpMap (sampler2D), shadowMap (sampler2D), repetitions (float) | - | LightDir (vec3), EyeDir (vec3) | 0x3985e0 | 0x22b7a0 | 0x2341d0 |
| 0x37d620 | vertex | vertex half for 2 program(s): bump map, two textures multiplied, no shadow; bump map, second texture over by alpha, no shadow | LightPosition (vec3) | Tangent (vec4) | LightDir (vec3), EyeDir (vec3) | 0x398eb8, 0x398ce8 | 0x22b7a0 | see its programs |
| 0x37d8b0 | fragment | bump map, two textures multiplied, no shadow | tex (sampler2D), tex2 (sampler2D), bumpMap (sampler2D), repetitions (float) | - | LightDir (vec3), EyeDir (vec3) | 0x398eb8 | 0x22b7a0 | 0x236170 |
| 0x37dda0 | fragment | bump map, second texture over by alpha, no shadow | tex (sampler2D), tex2 (sampler2D), bumpMap (sampler2D), repetitions (float) | - | LightDir (vec3), EyeDir (vec3) | 0x398ce8 | 0x22b7a0 | 0x236170 |
| 0x37e2a0 | vertex | vertex half for 2 program(s): bump map, two textures multiplied, shadow; bump map, second texture over by alpha, shadow | LightPosition (vec3), TexCoordProj (mat4) | Tangent (vec4) | LightDir (vec3), EyeDir (vec3) | 0x3984d8, 0x398608 | 0x22b7a0 | see its programs |
| 0x37e570 | fragment | bump map, two textures multiplied, shadow | tex (sampler2D), tex2 (sampler2D), bumpMap (sampler2D), shadowMap (sampler2D), repetitions (float) | - | LightDir (vec3), EyeDir (vec3) | 0x3984d8 | 0x22b7a0 | 0x236360 |
| 0x37eb10 | fragment | bump map, second texture over by alpha, shadow | tex (sampler2D), tex2 (sampler2D), bumpMap (sampler2D), shadowMap (sampler2D), repetitions (float) | - | LightDir (vec3), EyeDir (vec3) | 0x398608 | 0x22b7a0 | 0x236360 |
| 0x37f0b0 | vertex | vertex half shared by 5 programs (terrain group) | LightPosition (vec3) | - | diffuse (float) | 0x3988b0, 0x398ae8, 0x398aa0, 0x398ac0, 0x398658 | 0x22dd40 | see its programs |
| 0x37f200 | vertex | vertex half shared by 5 programs (terrain group) | LightPosition (vec3), TexCoordProj (mat4) | - | diffuse (float) | 0x398540, 0x398e08, 0x398bd0, 0x398850, 0x398ca8 | 0x22dd40 | see its programs |
| 0x37f3a0 | fragment | terrain: bottom layer, no shadow | tex (sampler2D), repetitions (vec2) | - | diffuse (float) | 0x3988b0 | 0x22dd40 | 0x236550 |
| 0x37f5f0 | fragment | terrain: bottom layer with shadow | tex (sampler2D), repetitions (vec2), shadowMap (sampler2D) | - | diffuse (float) | 0x398540 | 0x22dd40 | 0x236650 |
| 0x37f8d0 | fragment | terrain: layer with one mask, no shadow | tex (sampler2D), repetitions (vec2), mask (sampler2D) | - | diffuse (float) | 0x398ae8 | 0x22dd40 | 0x2367a0 |
| 0x37fb80 | fragment | terrain: layer with two masks, no shadow | tex (sampler2D), repetitions (vec2), mask (sampler2D), mask2 (sampler2D) | - | diffuse (float) | 0x398aa0 | 0x22dd40 | 0x2368d0 |
| 0x37fea0 | fragment | terrain: layer with one mask and shadow | tex (sampler2D), repetitions (vec2), mask (sampler2D), shadowMap (sampler2D) | - | diffuse (float) | 0x398e08 | 0x22dd40 | 0x236a30 |
| 0x3801f0 | fragment | terrain: layer with two masks and shadow | tex (sampler2D), repetitions (vec2), mask (sampler2D), mask2 (sampler2D), shadowMap (sampler2D) | - | diffuse (float) | 0x398bd0 | 0x22dd40 | 0x236ba0 |
| 0x3805b0 | fragment | terrain: layer mixed with the base texture by one mask, no shadow | tex (sampler2D), basetex (sampler2D), repetitions (vec2), baserepetitions (vec2), mask (sampler2D) | - | diffuse (float) | 0x398ac0 | 0x22dd40 | 0x236d40 |
| 0x380910 | fragment | terrain: layer mixed with the base texture by two masks, no shadow | tex (sampler2D), basetex (sampler2D), repetitions (vec2), baserepetitions (vec2), mask (sampler2D), mask2 (sampler2D) | - | diffuse (float) | 0x398658 | 0x22dd40 | 0x236ec0 |
| 0x380cd0 | fragment | terrain: mixed with base texture, one mask, shadow | tex (sampler2D), basetex (sampler2D), repetitions (vec2), baserepetitions (vec2), mask (sampler2D), shadowMap (sampler2D) | - | diffuse (float) | 0x398850 | 0x22dd40 | 0x237070 |
| 0x3810c0 | fragment | terrain: mixed with base texture, two masks, shadow | tex (sampler2D), basetex (sampler2D), repetitions (vec2), baserepetitions (vec2), mask (sampler2D), mask2 (sampler2D), shadowMap (sampler2D) | - | diffuse (float) | 0x398ca8 | 0x22dd40 | 0x237230 |
| 0x381510 | fragment | terrain: bump map, one mask, shadow | tex (sampler2D), repetitions (vec2), mask (sampler2D), bumpMap (sampler2D), shadowMap (sampler2D), bumpRepetitions (vec2) | - | LightDir (vec3), EyeDir (vec3) | 0x398880 | 0x22b7a0 | 0x237640 |
| 0x381ae0 | fragment | terrain: bump map, two masks, shadow | tex (sampler2D), repetitions (vec2), mask (sampler2D), mask2 (sampler2D), bumpMap (sampler2D), shadowMap (sampler2D), bumpRepetitions (vec2) | - | LightDir (vec3), EyeDir (vec3) | 0x398480 | 0x22b7a0 | 0x2378a0 |
| 0x382110 | fragment | terrain: bump map, no mask, shadow | tex (sampler2D), repetitions (vec2), bumpMap (sampler2D), shadowMap (sampler2D), bumpRepetitions (vec2) | - | LightDir (vec3), EyeDir (vec3) | 0x3989d8 | 0x22b7a0 | 0x237420 |
| 0x382670 | vertex | vertex half shared by 3 programs (terrain group) | LightPosition (vec3), ObjToCubeSpace (mat4), TexCoordProj (mat4) | Tangent (vec4) | LightDir (vec3), EyeDir (vec3), TangentToCubeSpace0 (vec3), TangentToCubeSpace1 (vec3), TangentToCubeSpace2 (vec3) | 0x398c00, 0x398b80, 0x398700 | 0x22b7a0 | see its programs |
| 0x382b50 | fragment | terrain: bump map and cube reflection, one mask, shadow | tex (sampler2D), repetitions (vec2), mask (sampler2D), bumpMap (sampler2D), shadowMap (sampler2D), bumpRepetitions (vec2), cubeMap (samplerCube), RefFactor (float), RefFactorMin (float), FresExp (float), RefMap (sampler2D) | - | LightDir (vec3), EyeDir (vec3), TangentToCubeSpace0 (vec3), TangentToCubeSpace1 (vec3), TangentToCubeSpace2 (vec3) | 0x398c00 | 0x22b7a0 | 0x237e20 |
| 0x3834b0 | fragment | terrain: bump map and cube reflection, two masks, shadow | tex (sampler2D), repetitions (vec2), mask (sampler2D), mask2 (sampler2D), bumpMap (sampler2D), shadowMap (sampler2D), bumpRepetitions (vec2), cubeMap (samplerCube), RefFactor (float), RefFactorMin (float), FresExp (float), RefMap (sampler2D) | - | LightDir (vec3), EyeDir (vec3), TangentToCubeSpace0 (vec3), TangentToCubeSpace1 (vec3), TangentToCubeSpace2 (vec3) | 0x398b80 | 0x22b7a0 | 0x238140 |
| 0x383e80 | fragment | terrain: bump map and cube reflection, no mask, shadow | tex (sampler2D), repetitions (vec2), bumpMap (sampler2D), shadowMap (sampler2D), bumpRepetitions (vec2), cubeMap (samplerCube), RefFactor (float), RefFactorMin (float), FresExp (float), RefMap (sampler2D) | - | LightDir (vec3), EyeDir (vec3), TangentToCubeSpace0 (vec3), TangentToCubeSpace1 (vec3), TangentToCubeSpace2 (vec3) | 0x398700 | 0x22b7a0 | 0x237b30 |
| 0x384770 | vertex | vertex half for 2 program(s): bump map and cube reflection (reflection mixed in); bump map and cube reflection (reflection added) | LightPosition (vec3), ObjToCubeSpace (mat4) | Tangent (vec4) | LightDir (vec3), EyeDir (vec3), TangentToCubeSpace0 (vec3), TangentToCubeSpace1 (vec3), TangentToCubeSpace2 (vec3) | 0x398a08, 0x398d30 | 0x22b7a0 | see its programs |
| 0x384c10 | fragment | bump map and cube reflection (reflection mixed in) | tex (sampler2D), bumpMap (sampler2D), repetitions (float), cubeMap (samplerCube), RefFactor (float), RefFactorMin (float), FresExp (float), RefMap (sampler2D) | - | LightDir (vec3), EyeDir (vec3), TangentToCubeSpace0 (vec3), TangentToCubeSpace1 (vec3), TangentToCubeSpace2 (vec3) | 0x398a08 | 0x22b7a0 | 0x2343d0 |
| 0x385460 | fragment | bump map and cube reflection (reflection added) | tex (sampler2D), bumpMap (sampler2D), repetitions (float), cubeMap (samplerCube), RefFactor (float), RefFactorMin (float), FresExp (float), RefMap (sampler2D) | - | LightDir (vec3), EyeDir (vec3), TangentToCubeSpace0 (vec3), TangentToCubeSpace1 (vec3), TangentToCubeSpace2 (vec3) | 0x398d30 | 0x22b7a0 | 0x234600 |
| 0x385cb0 | vertex | vertex half shared by 6 programs (shine map and cube reflection group) | - | - | EyeDir (vec3), Normal (vec3) | 0x398a58, 0x3986d0, 0x398a88, 0x398c78, 0x398c90, 0x398e40 | 0x22f700 | see its programs |
| 0x385dd0 | fragment | shine map, no shadow | LightPosition (vec3), tex (sampler2D), specMap (sampler2D) | - | EyeDir (vec3), Normal (vec3) | 0x398a88 | 0x22f700 | 0x234a00 |
| 0x386270 | fragment | shine map, no shadow (same text as 0x385dd0) | LightPosition (vec3), tex (sampler2D), specMap (sampler2D) | - | EyeDir (vec3), Normal (vec3) | 0x398c78 | 0x22f700 | 0x234b20 |
| 0x386710 | vertex | vertex half for 1 program(s): shine map with shadow | TexCoordProj (mat4) | - | EyeDir (vec3), Normal (vec3) | 0x398560 | 0x22f700 | see its programs |
| 0x386870 | fragment | shine map with shadow | LightPosition (vec3), tex (sampler2D), specMap (sampler2D), shadowMap (sampler2D) | - | EyeDir (vec3), Normal (vec3) | 0x398560 | 0x22f700 | 0x234c40 |
| 0x386d90 | fragment | only the shine (extra drawing on top) | LightPosition (vec3), specMap (sampler2D) | - | EyeDir (vec3), Normal (vec3) | 0x398c90 | 0x22f700 | 0x234830, 0x234db0 |
| 0x3870a0 | fragment | only the cube reflection (extra drawing on top) | CameraRot (mat3), cubeMap (samplerCube), RefFactor (float), RefFactorMin (float), FresExp (float), RefMap (sampler2D) | - | EyeDir (vec3), Normal (vec3) | 0x398e40 | 0x22f700 | 0x234db0 |
| 0x387440 | fragment | shine map and cube reflection | CameraRot (mat3), LightPosition (vec3), tex (sampler2D), specMap (sampler2D), cubeMap (samplerCube), RefFactor (float), RefFactorMin (float), FresExp (float), RefMap (sampler2D) | - | EyeDir (vec3), Normal (vec3) | 0x398a58 | 0x22f700 | 0x235120 |
| 0x387b40 | fragment | shine map and cube reflection (same text as 0x387440) | CameraRot (mat3), LightPosition (vec3), tex (sampler2D), specMap (sampler2D), cubeMap (samplerCube), RefFactor (float), RefFactorMin (float), FresExp (float), RefMap (sampler2D) | - | EyeDir (vec3), Normal (vec3) | 0x3986d0 | 0x22f700 | 0x235380 |
| 0x388240 | vertex | vertex half for 1 program(s): bump map with flat mirror picture; built but NEVER drawn with | TexCoordProj (mat4) | - | EyeDir (vec3), Normal (vec3) | 0x3984c8 | 0x22b7a0 | see its programs |
| 0x3883e0 | fragment | bump map with flat mirror picture; built but NEVER drawn with | tex (sampler2D), bumpMap (sampler2D), reflectionMap (sampler2D), glossMap (sampler2D), repetitions (float), RefFactorMin (float), RefFactor (float), FresExp (float) | - | EyeDir (vec3), Normal (vec3) | 0x3984c8 | 0x22b7a0 | never |
| 0x388850 | vertex | vertex half for 1 program(s): wet surface with flat mirror picture, no light (vertex colour) | TexCoordProj (mat4) | - | - | 0x398de0 | 0x22dd40 | see its programs |
| 0x388950 | fragment | wet surface with flat mirror picture, no light (vertex colour) | tex (sampler2D), reflectionMap (sampler2D), glossMap (sampler2D), Wet (float), WetFactor (float), RefFactor (float) | - | - | 0x398de0 | 0x22dd40 | 0x2327f0 |
| 0x388c70 | vertex | vertex half for 1 program(s): wet surface with flat mirror picture, light and shadow | LightPosition (vec3), TexCoordProj (mat4) | - | diffuse (float) | 0x3985b0 | 0x22dd40 | see its programs |
| 0x388e40 | fragment | wet surface with flat mirror picture, light and shadow | tex (sampler2D), shadowMap (sampler2D), reflectionMap (sampler2D), glossMap (sampler2D), Wet (float), WetFactor (float), RefFactor (float) | - | diffuse (float) | 0x3985b0 | 0x22dd40 | 0x232970 |
| 0x3892f0 | vertex | vertex half for 1 program(s): wet surface: bump map, flat mirror picture, shadow | LightPosition (vec3), TexCoordProj (mat4) | Tangent (vec4) | LightDir (vec3), EyeDir (vec3) | 0x3988d0 | 0x22b7a0 | see its programs |
| 0x3895e0 | fragment | wet surface: bump map, flat mirror picture, shadow | tex (sampler2D), bumpMap (sampler2D), shadowMap (sampler2D), reflectionMap (sampler2D), glossMap (sampler2D), Wet (float), WetFactor (float), repetitions (float), RefFactorMin (float), RefFactor (float), FresExp (float) | - | LightDir (vec3), EyeDir (vec3) | 0x3988d0 | 0x22b7a0 | 0x232b40 |
| 0x389dd0 | vertex | vertex half for 2 program(s): wet surface: bump, two textures multiplied, mirror picture, shadow; wet surface: bump, second texture over by alpha, mirror picture, shadow | LightPosition (vec3), TexCoordProj (mat4) | Tangent (vec4) | LightDir (vec3), EyeDir (vec3) | 0x398e70, 0x398b10 | 0x22b7a0 | see its programs |
| 0x38a0e0 | fragment | wet surface: bump, two textures multiplied, mirror picture, shadow | tex (sampler2D), tex2 (sampler2D), bumpMap (sampler2D), shadowMap (sampler2D), reflectionMap (sampler2D), glossMap (sampler2D), Wet (float), WetFactor (float), repetitions (float), RefFactorMin (float), RefFactor (float), FresExp (float) | - | LightDir (vec3), EyeDir (vec3) | 0x398e70 | 0x22b7a0 | 0x232e70 |
| 0x38a930 | fragment | wet surface: bump, second texture over by alpha, mirror picture, shadow | tex (sampler2D), tex2 (sampler2D), bumpMap (sampler2D), shadowMap (sampler2D), reflectionMap (sampler2D), glossMap (sampler2D), Wet (float), WetFactor (float), repetitions (float), RefFactorMin (float), RefFactor (float), FresExp (float) | - | LightDir (vec3), EyeDir (vec3) | 0x398b10 | 0x22b7a0 | 0x232e70 |
| 0x38b190 | fragment | same idea with one fixed factor; built but NEVER drawn with | tex (sampler2D), bumpMap (sampler2D), reflectionMap (sampler2D), repetitions (float), factor (float) | - | - | 0x3989c8 | 0x22b7a0 | never |
| 0x38b480 | vertex | no code uses it (left over): vertex half | TexCoordProj (mat4) | - | - | - | - | - |
| 0x38b580 | fragment | no code uses it (left over): darkening texture with shadow, vertex colour | tex (sampler2D), alphaMul (sampler2D), shadowMap (sampler2D) | - | - | - | - | - |
| 0x38b7c0 | vertex | vertex half for 1 program(s): bump map with darkening texture (alphaMul) and shadow | LightPosition (vec3), TexCoordProj (mat4) | Tangent (vec4) | LightDir (vec3), EyeDir (vec3) | 0x398580 | 0x22b7a0 | see its programs |
| 0x38ba90 | fragment | bump map with darkening texture (alphaMul) and shadow | tex (sampler2D), alphaMul (sampler2D), bumpMap (sampler2D), shadowMap (sampler2D), repetitions (float) | - | LightDir (vec3), EyeDir (vec3) | 0x398580 | 0x22b7a0 | 0x233290 |
| 0x38c040 | vertex | vertex half for 2 program(s): same, two textures multiplied; same, second texture over by alpha | LightPosition (vec3), TexCoordProj (mat4) | Tangent (vec4) | LightDir (vec3), EyeDir (vec3) | 0x584840, 0x583680 | 0x22b7a0 | see its programs |
| 0x38c330 | fragment | same, two textures multiplied | tex (sampler2D), tex2 (sampler2D), alphaMul (sampler2D), bumpMap (sampler2D), shadowMap (sampler2D), repetitions (float) | - | LightDir (vec3), EyeDir (vec3) | 0x584840 | 0x22b7a0 | 0x233480 |
| 0x38c940 | fragment | same, second texture over by alpha | tex (sampler2D), tex2 (sampler2D), alphaMul (sampler2D), bumpMap (sampler2D), shadowMap (sampler2D), repetitions (float) | - | LightDir (vec3), EyeDir (vec3) | 0x583680 | 0x22b7a0 | 0x233480 |
| 0x38cf60 | vertex | vertex half for 1 program(s): wet: darkening texture, wet map, mirror picture, shadow | LightPosition (vec3), TexCoordProj (mat4) | - | diffuse (float) | 0x398508 | 0x22b500 | see its programs |
| 0x38d140 | fragment | wet: darkening texture, wet map, mirror picture, shadow | tex (sampler2D), alphaMul (sampler2D), shadowMap (sampler2D), reflectionMap (sampler2D), glossMap (sampler2D), WetMap (sampler2D), WetFactor (float), RefFactor (float) | - | diffuse (float) | 0x398508 | 0x22b500 | 0x2336a0 |
| 0x38d690 | vertex | vertex half for 1 program(s): wet: bump, darkening texture, wet map, mirror picture, shadow | LightPosition (vec3), TexCoordProj (mat4) | Tangent (vec4) | LightDir (vec3), EyeDir (vec3) | 0x398970 | 0x22b7a0 | see its programs |
| 0x38d9a0 | fragment | wet: bump, darkening texture, wet map, mirror picture, shadow | tex (sampler2D), alphaMul (sampler2D), bumpMap (sampler2D), shadowMap (sampler2D), reflectionMap (sampler2D), glossMap (sampler2D), WetMap (sampler2D), WetFactor (float), repetitions (float), RefFactorMin (float), RefFactor (float), FresExp (float) | - | LightDir (vec3), EyeDir (vec3) | 0x398970 | 0x22b7a0 | 0x233990 |
| 0x38e260 | vertex | vertex half for 2 program(s): same, two textures multiplied; same, second texture over by alpha | LightPosition (vec3), TexCoordProj (mat4) | Tangent (vec4) | LightDir (vec3), EyeDir (vec3) | 0x398d70, 0x398680 | 0x22b7a0 | see its programs |
| 0x38e590 | fragment | same, two textures multiplied | tex (sampler2D), tex2 (sampler2D), alphaMul (sampler2D), bumpMap (sampler2D), shadowMap (sampler2D), reflectionMap (sampler2D), glossMap (sampler2D), WetMap (sampler2D), WetFactor (float), repetitions (float), RefFactorMin (float), RefFactor (float), FresExp (float) | - | LightDir (vec3), EyeDir (vec3) | 0x398d70 | 0x22b7a0 | 0x233d30 |
| 0x38eec0 | fragment | same, second texture over by alpha | tex (sampler2D), tex2 (sampler2D), alphaMul (sampler2D), bumpMap (sampler2D), shadowMap (sampler2D), reflectionMap (sampler2D), glossMap (sampler2D), WetMap (sampler2D), WetFactor (float), repetitions (float), RefFactorMin (float), RefFactor (float), FresExp (float) | - | LightDir (vec3), EyeDir (vec3) | 0x398680 | 0x22b7a0 | 0x233d30 |
| 0x38f800 | vertex | vertex half for 1 program(s): visor drops: bends the scene behind the drops | - | - | - | 0x398918 | 0x23a9d0 | see its programs |
| 0x38f880 | fragment | visor drops: draws one drop into the height picture | drop (sampler2D), threshold (float) | - | - | 0x3989b8 | 0x23a9d0 | 0x22d970 |
| 0x38f960 | fragment (#version 130) | visor drops: bends the scene behind the drops | drop (sampler2D), background (sampler2D), threshold (float), RefFactorMin (float), RefFactor (float), FresExp (float) | - | - | 0x398918 | 0x23a9d0 | 0x22d9c0 |
| 0x38fe60 | vertex | vertex half for 1 program(s): texture times colour; built but NEVER drawn with | TexCoordProj (mat4) | - | - | 0x398748 | 0x22dd40 | see its programs |
| 0x38ff00 | fragment | texture times colour; built but NEVER drawn with | tex (sampler2D) | - | - | 0x398748 | 0x22dd40 | never |
| 0x38ffe0 | vertex | vertex half for 1 program(s): plain surface, sun light and shadow | LightPosition (vec3), TexCoordProj (mat4) | - | diffuse (float) | 0x398d10 | 0x22dd40 | see its programs |
| 0x390180 | fragment | plain surface, sun light and shadow | tex (sampler2D), shadowMap (sampler2D) | - | diffuse (float) | 0x398d10 | 0x22dd40 | 0x232440 |
| 0x390440 | vertex | vertex half for 2 program(s): two textures multiplied, no light (vertex colour); second texture laid over the first by its alpha, no light | - | - | - | 0x398a40, 0x398640 | 0x22dd40 | see its programs |
| 0x390500 | fragment | two textures multiplied, no light (vertex colour) | tex (sampler2D), tex2 (sampler2D) | - | - | 0x398a40 | 0x22dd40 | 0x236050 |
| 0x390690 | fragment | second texture laid over the first by its alpha, no light | tex (sampler2D), tex2 (sampler2D) | - | - | 0x398640 | 0x22dd40 | 0x236050 |
| 0x390840 | vertex | vertex half for 2 program(s): two textures multiplied, light and shadow; second texture over the first by its alpha, light and shadow | LightPosition (vec3), TexCoordProj (mat4) | - | diffuse (float) | 0x398948, 0x398dc0 | 0x22dd40 | see its programs |
| 0x390a00 | fragment | two textures multiplied, light and shadow | tex (sampler2D), tex2 (sampler2D), shadowMap (sampler2D) | - | diffuse (float) | 0x398948 | 0x22dd40 | 0x232570 |
| 0x390d20 | fragment | second texture over the first by its alpha, light and shadow | tex (sampler2D), tex2 (sampler2D), shadowMap (sampler2D) | - | diffuse (float) | 0x398dc0 | 0x22dd40 | 0x232570 |
| 0x391050 | vertex | vertex half for 1 program(s): darkening texture (alphaMul), light and shadow | LightPosition (vec3), TexCoordProj (mat4) | - | diffuse (float) | 0x5831a0 | 0x22b500 | see its programs |
| 0x391210 | fragment | darkening texture (alphaMul), light and shadow | tex (sampler2D), alphaMul (sampler2D), shadowMap (sampler2D) | - | diffuse (float) | 0x5831a0 | 0x22b500 | 0x233120 |
| 0x391550 | vertex | vertex half for 1 program(s): particles, light and shadow | LightPosition (vec3), TexCoordProj (mat4) | - | diffuse (float) | 0x398b58 | 0x22dd40 | see its programs |
| 0x391700 | fragment | particles, light and shadow | tex (sampler2D), shadowMap (sampler2D) | - | diffuse (float) | 0x398b58 | 0x22dd40 | 0x2385c0 |
| 0x3919a0 | vertex | vertex half for 1 program(s): 3D grass, light per pixel and shadow | TexCoordProj (mat4) | - | Normal (vec3) | 0x398928 | 0x22dd40 | see its programs |
| 0x391ad0 | fragment | 3D grass, light per pixel and shadow | LightPosition (vec3), tex (sampler2D), shadowMap (sampler2D) | - | Normal (vec3) | 0x398928 | 0x22dd40 | 0x2386f0 |
| 0x391e20 | fragment (no #version line) | bloom: keeps only what is brighter than 1.0 | baseImage (sampler2D) | - | - | 0x398e30 | 0x22dc70 | 0x239510 |
| 0x391fb0 | fragment (no #version line) | blur sideways (bloom, visor drops) | tex (sampler2D), texel_size (float) | - | - | 0x3984b8 | 0x22db60 | 0x239510, 0x23a030 |
| 0x392310 | fragment (no #version line) | blur up and down (bloom, visor drops) | tex (sampler2D), texel_size (float) | - | - | 0x398cd8 | 0x22db60 | 0x239510, 0x23a030 |

Notes on the table: the same source can serve several programs; only fragment sources name their drawing function. All programs use the old built-in values too: gl_LightSource[0] (ambient, diffuse, specular), gl_FrontMaterial (ambient, diffuse, specular, shininess), gl_Color, gl_Fog. `TexCoordProj` is the view-projection matrix (view +0x74), used to look up the screen-size `shadowMap` and `reflectionMap`. `LightPosition` is the sun direction. `tex`, `tex2`, ... are texture units, set at each draw.

How to replace or add a shader (all "code"):

1. **0x22b380(out, vertex text, fragment text)** makes a program: out = {program, vertex shader, fragment shader}, three ints. It returns with the program linked. Hooking it lets a mod swap the text by address. It runs when the renderer starts, when "shaders" are switched, and again after each new window (functions "built in"; each keeps a use counter).
2. The places of the uniforms are asked right after it and stored behind the program number (table below). A new text must keep the names, or the value is simply not set (place -1).
3. Swapping later: compile an own program, write its number to "program number at" **and** its uniform places to the addresses of the table; the game uses both at the next draw. Delete functions free whatever number stands there.
4. Per piece: hook 0x24b960 or 0x2321b0, look at the piece, change the program there with 0x398ff0 (glUseProgramObject) and call on. The state record remembers the program at *0x5843b0 +0x138: put the old number back.
5. Shaders and Tangent: bump map vertex halves need the attribute `Tangent` (vec4), number stored with the uniforms (marked @).

## 12. All programs and where their uniform places are stored

| program at | vertex text | fragment text | what for | uniform places (address of the location number) |
|---|---|---|---|---|
| 0x5831a0 | 0x391050 | 0x391210 | darkening texture (alphaMul), light and shadow | tex=0x5831ac alphaMul=0x5831b0 LightPosition=0x5831b4 shadowMap=0x5831b8 TexCoordProj=0x5831bc |
| 0x398508 | 0x38cf60 | 0x38d140 | wet: darkening texture, wet map, mirror picture, shadow | tex=0x398514 alphaMul=0x398518 LightPosition=0x39851c shadowMap=0x398520 glossMap=0x398524 WetMap=0x398528 WetFactor=0x39852c reflectionMap=0x398530 RefFactor=0x398534 TexCoordProj=0x398538 |
| 0x3984b8 | none | 0x391fb0 | blur sideways (bloom, visor drops) | asked by name at each use |
| 0x398cd8 | none | 0x392310 | blur up and down (bloom, visor drops) | asked by name at each use |
| 0x398e30 | none | 0x391e20 | bloom: keeps only what is brighter than 1.0 | asked by name at each use |
| 0x398a58 | 0x385cb0 | 0x387440 | shine map and cube reflection | tex=0x398a64 specMap=0x398a68 cubeMap=0x398a6c RefMap=0x398a70 CameraRot=0x398a74 LightPosition=0x398a78 RefFactor=0x398a7c RefFactorMin=0x398a80 FresExp=0x398a84 |
| 0x3986d0 | 0x385cb0 | 0x387b40 | shine map and cube reflection (same text as 0x387440) | tex=0x3986dc specMap=0x3986e0 cubeMap=0x3986e4 RefMap=0x3986e8 CameraRot=0x3986ec LightPosition=0x3986f0 RefFactor=0x3986f4 RefFactorMin=0x3986f8 FresExp=0x3986fc |
| 0x398a88 | 0x385cb0 | 0x385dd0 | shine map, no shadow | tex=0x398a94 specMap=0x398a98 LightPosition=0x398a9c |
| 0x398c78 | 0x385cb0 | 0x386270 | shine map, no shadow (same text as 0x385dd0) | tex=0x398c84 specMap=0x398c88 LightPosition=0x398c8c |
| 0x398560 | 0x386710 | 0x386870 | shine map with shadow | tex=0x39856c specMap=0x398570 LightPosition=0x398574 shadowMap=0x398578 TexCoordProj=0x39857c |
| 0x398c90 | 0x385cb0 | 0x386d90 | only the shine (extra drawing on top) | specMap=0x398c9c LightPosition=0x398ca0 |
| 0x398e40 | 0x385cb0 | 0x3870a0 | only the cube reflection (extra drawing on top) | CameraRot=0x398e4c cubeMap=0x398e50 RefMap=0x398e54 RefFactor=0x398e58 RefFactorMin=0x398e5c FresExp=0x398e60 |
| 0x398d10 | 0x38ffe0 | 0x390180 | plain surface, sun light and shadow | tex=0x398d1c LightPosition=0x398d20 shadowMap=0x398d24 TexCoordProj=0x398d28 |
| 0x398a40 | 0x390440 | 0x390500 | two textures multiplied, no light (vertex colour) | tex=0x398a4c tex2=0x398a50 |
| 0x398640 | 0x390440 | 0x390690 | second texture laid over the first by its alpha, no light | tex=0x39864c tex2=0x398650 |
| 0x398948 | 0x390840 | 0x390a00 | two textures multiplied, light and shadow | tex=0x398954 tex2=0x398958 LightPosition=0x39895c shadowMap=0x398960 TexCoordProj=0x398964 |
| 0x398dc0 | 0x390840 | 0x390d20 | second texture over the first by its alpha, light and shadow | tex=0x398dcc tex2=0x398dd0 LightPosition=0x398dd4 shadowMap=0x398dd8 TexCoordProj=0x398ddc |
| 0x398de0 | 0x388850 | 0x388950 | wet surface with flat mirror picture, no light (vertex colour) | tex=0x398dec reflectionMap=0x398df0 glossMap=0x398df4 TexCoordProj=0x398df8 Wet=0x398dfc WetFactor=0x398e00 RefFactor=0x398e04 |
| 0x3985b0 | 0x388c70 | 0x388e40 | wet surface with flat mirror picture, light and shadow | tex=0x3985bc shadowMap=0x3985c0 reflectionMap=0x3985c4 glossMap=0x3985c8 LightPosition=0x3985cc TexCoordProj=0x3985d0 Wet=0x3985d4 WetFactor=0x3985d8 RefFactor=0x3985dc |
| 0x398b58 | 0x391550 | 0x391700 | particles, light and shadow | tex=0x398b64 LightPosition=0x398b68 shadowMap=0x398b6c TexCoordProj=0x398b70 |
| 0x398928 | 0x3919a0 | 0x391ad0 | 3D grass, light per pixel and shadow | tex=0x398934 LightPosition=0x398938 shadowMap=0x39893c TexCoordProj=0x398940 |
| 0x398748 | 0x38fe60 | 0x38ff00 | texture times colour; built but NEVER drawn with | tex=0x398754 TexCoordProj=0x398758 |
| 0x3988b0 | 0x37f0b0 | 0x37f3a0 | terrain: bottom layer, no shadow | tex=0x3988bc repetitions=0x3988c0 LightPosition=0x3988c4 |
| 0x398540 | 0x37f200 | 0x37f5f0 | terrain: bottom layer with shadow | tex=0x39854c repetitions=0x398550 LightPosition=0x398554 shadowMap=0x398558 TexCoordProj=0x39855c |
| 0x398ae8 | 0x37f0b0 | 0x37f8d0 | terrain: layer with one mask, no shadow | tex=0x398af4 repetitions=0x398af8 mask=0x398afc LightPosition=0x398b00 |
| 0x398aa0 | 0x37f0b0 | 0x37fb80 | terrain: layer with two masks, no shadow | tex=0x398aac repetitions=0x398ab0 mask=0x398ab4 mask2=0x398ab8 LightPosition=0x398abc |
| 0x398e08 | 0x37f200 | 0x37fea0 | terrain: layer with one mask and shadow | tex=0x398e14 repetitions=0x398e18 mask=0x398e1c LightPosition=0x398e20 shadowMap=0x398e24 TexCoordProj=0x398e28 |
| 0x398bd0 | 0x37f200 | 0x3801f0 | terrain: layer with two masks and shadow | tex=0x398bdc repetitions=0x398be0 mask=0x398be4 mask2=0x398be8 LightPosition=0x398bec shadowMap=0x398bf0 TexCoordProj=0x398bf4 |
| 0x398ac0 | 0x37f0b0 | 0x3805b0 | terrain: layer mixed with the base texture by one mask, no shadow | tex=0x398acc basetex=0x398ad0 repetitions=0x398ad4 baserepetitions=0x398ad8 mask=0x398adc LightPosition=0x398ae0 |
| 0x398658 | 0x37f0b0 | 0x380910 | terrain: layer mixed with the base texture by two masks, no shadow | tex=0x398664 basetex=0x398668 repetitions=0x39866c baserepetitions=0x398670 mask=0x398674 mask2=0x398678 LightPosition=0x39867c |
| 0x398850 | 0x37f200 | 0x380cd0 | terrain: mixed with base texture, one mask, shadow | tex=0x39885c basetex=0x398860 repetitions=0x398864 baserepetitions=0x398868 mask=0x39886c LightPosition=0x398870 shadowMap=0x398874 TexCoordProj=0x398878 |
| 0x398ca8 | 0x37f200 | 0x3810c0 | terrain: mixed with base texture, two masks, shadow | tex=0x398cb4 basetex=0x398cb8 repetitions=0x398cbc baserepetitions=0x398cc0 mask=0x398cc4 mask2=0x398cc8 LightPosition=0x398ccc shadowMap=0x398cd0 TexCoordProj=0x398cd4 |
| 0x3989b8 | none | 0x38f880 | visor drops: draws one drop into the height picture | asked by name at each use |
| 0x398918 | 0x38f800 | 0x38f960 | visor drops: bends the scene behind the drops | asked by name at each use |
| 0x398c48 | none | 0x37c520 | blur towards the left and right edge of the picture; never switched on by the game | asked by name at each use |
| 0x398c58 | 0x37c710 | 0x37c980 | bump map, no shadow | tex=0x398c64 bumpMap=0x398c68 LightPosition=0x398c6c repetitions=0x398c70 Tangent@=0x398c74 |
| 0x3985e0 | 0x37ce40 | 0x37d0f0 | bump map with shadow | tex=0x3985ec bumpMap=0x3985f0 shadowMap=0x3985f4 LightPosition=0x3985f8 repetitions=0x3985fc TexCoordProj=0x398600 Tangent@=0x398604 |
| 0x398eb8 | 0x37d620 | 0x37d8b0 | bump map, two textures multiplied, no shadow | tex=0x398ec4 tex2=0x398ec8 bumpMap=0x398ecc LightPosition=0x398ed0 repetitions=0x398ed4 Tangent@=0x398ed8 |
| 0x398ce8 | 0x37d620 | 0x37dda0 | bump map, second texture over by alpha, no shadow | tex=0x398cf4 tex2=0x398cf8 bumpMap=0x398cfc LightPosition=0x398d00 repetitions=0x398d04 Tangent@=0x398d08 |
| 0x3984d8 | 0x37e2a0 | 0x37e570 | bump map, two textures multiplied, shadow | tex=0x3984e4 tex2=0x3984e8 bumpMap=0x3984ec shadowMap=0x3984f0 LightPosition=0x3984f4 repetitions=0x3984f8 TexCoordProj=0x3984fc Tangent@=0x398500 |
| 0x398608 | 0x37e2a0 | 0x37eb10 | bump map, second texture over by alpha, shadow | tex=0x398614 tex2=0x398618 bumpMap=0x39861c shadowMap=0x398620 LightPosition=0x398624 repetitions=0x398628 TexCoordProj=0x39862c Tangent@=0x398630 |
| 0x398880 | 0x37ce40 | 0x381510 | terrain: bump map, one mask, shadow | tex=0x39888c repetitions=0x398890 mask=0x398894 bumpMap=0x398898 shadowMap=0x39889c LightPosition=0x3988a0 bumpRepetitions=0x3988a4 TexCoordProj=0x3988a8 Tangent@=0x3988ac |
| 0x398480 | 0x37ce40 | 0x381ae0 | terrain: bump map, two masks, shadow | tex=0x39848c repetitions=0x398490 mask=0x398494 mask2=0x398498 bumpMap=0x39849c shadowMap=0x3984a0 LightPosition=0x3984a4 bumpRepetitions=0x3984a8 TexCoordProj=0x3984ac Tangent@=0x3984b0 |
| 0x3989d8 | 0x37ce40 | 0x382110 | terrain: bump map, no mask, shadow | tex=0x3989e4 repetitions=0x3989e8 bumpMap=0x3989ec shadowMap=0x3989f0 LightPosition=0x3989f4 bumpRepetitions=0x3989f8 TexCoordProj=0x3989fc Tangent@=0x398a00 |
| 0x398c00 | 0x382670 | 0x382b50 | terrain: bump map and cube reflection, one mask, shadow | tex=0x398c0c repetitions=0x398c10 mask=0x398c14 bumpMap=0x398c18 cubeMap=0x398c1c RefMap=0x398c20 shadowMap=0x398c24 LightPosition=0x398c28 bumpRepetitions=0x398c2c RefFactor=0x398c30 RefFactorMin=0x398c34 FresExp=0x398c38 ObjToCubeSpace=0x398c3c TexCoordProj=0x398c40 Tangent@=0x398c44 |
| 0x398b80 | 0x382670 | 0x3834b0 | terrain: bump map and cube reflection, two masks, shadow | tex=0x398b8c repetitions=0x398b90 mask=0x398b94 mask2=0x398b98 bumpMap=0x398b9c cubeMap=0x398ba0 RefMap=0x398ba4 shadowMap=0x398ba8 LightPosition=0x398bac bumpRepetitions=0x398bb0 RefFactor=0x398bb4 RefFactorMin=0x398bb8 FresExp=0x398bbc ObjToCubeSpace=0x398bc0 TexCoordProj=0x398bc4 Tangent@=0x398bc8 |
| 0x398700 | 0x382670 | 0x383e80 | terrain: bump map and cube reflection, no mask, shadow | tex=0x39870c repetitions=0x398710 bumpMap=0x398714 cubeMap=0x398718 RefMap=0x39871c shadowMap=0x398720 LightPosition=0x398724 bumpRepetitions=0x398728 RefFactor=0x39872c RefFactorMin=0x398730 FresExp=0x398734 ObjToCubeSpace=0x398738 TexCoordProj=0x39873c Tangent@=0x398740 |
| 0x398a08 | 0x384770 | 0x384c10 | bump map and cube reflection (reflection mixed in) | tex=0x398a14 bumpMap=0x398a18 cubeMap=0x398a1c RefMap=0x398a20 LightPosition=0x398a24 repetitions=0x398a28 RefFactor=0x398a2c RefFactorMin=0x398a30 FresExp=0x398a34 ObjToCubeSpace=0x398a38 Tangent@=0x398a3c |
| 0x398d30 | 0x384770 | 0x385460 | bump map and cube reflection (reflection added) | tex=0x398d3c bumpMap=0x398d40 cubeMap=0x398d44 RefMap=0x398d48 LightPosition=0x398d4c repetitions=0x398d50 RefFactor=0x398d54 RefFactorMin=0x398d58 FresExp=0x398d5c ObjToCubeSpace=0x398d60 Tangent@=0x398d64 |
| 0x3984c8 | 0x388240 | 0x3883e0 | bump map with flat mirror picture; built but NEVER drawn with | asked by name at each use |
| 0x3988d0 | 0x3892f0 | 0x3895e0 | wet surface: bump map, flat mirror picture, shadow | tex=0x3988dc shadowMap=0x3988e0 reflectionMap=0x3988e4 glossMap=0x3988e8 bumpMap=0x3988ec LightPosition=0x3988f0 repetitions=0x3988f4 TexCoordProj=0x3988f8 Wet=0x3988fc WetFactor=0x398900 RefFactorMin=0x398904 RefFactor=0x398908 FresExp=0x39890c Tangent@=0x398910 |
| 0x398e70 | 0x389dd0 | 0x38a0e0 | wet surface: bump, two textures multiplied, mirror picture, shadow | tex=0x398e7c tex2=0x398e80 shadowMap=0x398e84 reflectionMap=0x398e88 glossMap=0x398e8c bumpMap=0x398e90 LightPosition=0x398e94 repetitions=0x398e98 TexCoordProj=0x398e9c Wet=0x398ea0 WetFactor=0x398ea4 RefFactorMin=0x398ea8 RefFactor=0x398eac FresExp=0x398eb0 Tangent@=0x398eb4 |
| 0x398b10 | 0x389dd0 | 0x38a930 | wet surface: bump, second texture over by alpha, mirror picture, shadow | tex=0x398b1c tex2=0x398b20 shadowMap=0x398b24 reflectionMap=0x398b28 glossMap=0x398b2c bumpMap=0x398b30 LightPosition=0x398b34 repetitions=0x398b38 TexCoordProj=0x398b3c Wet=0x398b40 WetFactor=0x398b44 RefFactorMin=0x398b48 RefFactor=0x398b4c FresExp=0x398b50 Tangent@=0x398b54 |
| 0x3989c8 | none | 0x38b190 | same idea with one fixed factor; built but NEVER drawn with | asked by name at each use |
| 0x398580 | 0x38b7c0 | 0x38ba90 | bump map with darkening texture (alphaMul) and shadow | tex=0x39858c alphaMul=0x398590 bumpMap=0x398594 shadowMap=0x398598 LightPosition=0x39859c repetitions=0x3985a0 TexCoordProj=0x3985a4 Tangent@=0x3985a8 |
| 0x584840 | 0x38c040 | 0x38c330 | same, two textures multiplied | tex=0x58484c tex2=0x584850 alphaMul=0x584854 bumpMap=0x584858 shadowMap=0x58485c LightPosition=0x584860 repetitions=0x584864 TexCoordProj=0x584868 Tangent@=0x58486c |
| 0x583680 | 0x38c040 | 0x38c940 | same, second texture over by alpha | tex=0x58368c tex2=0x583690 alphaMul=0x583694 bumpMap=0x583698 shadowMap=0x58369c LightPosition=0x5836a0 repetitions=0x5836a4 TexCoordProj=0x5836a8 Tangent@=0x5836ac |
| 0x398970 | 0x38d690 | 0x38d9a0 | wet: bump, darkening texture, wet map, mirror picture, shadow | tex=0x39897c alphaMul=0x398980 bumpMap=0x398984 LightPosition=0x398988 shadowMap=0x39898c glossMap=0x398990 WetMap=0x398994 WetFactor=0x398998 reflectionMap=0x39899c repetitions=0x3989a0 RefFactorMin=0x3989a4 RefFactor=0x3989a8 FresExp=0x3989ac TexCoordProj=0x3989b0 Tangent@=0x3989b4 |
| 0x398d70 | 0x38e260 | 0x38e590 | same, two textures multiplied | tex=0x398d7c tex2=0x398d80 alphaMul=0x398d84 bumpMap=0x398d88 LightPosition=0x398d8c shadowMap=0x398d90 glossMap=0x398d94 WetMap=0x398d98 WetFactor=0x398d9c reflectionMap=0x398da0 repetitions=0x398da4 RefFactorMin=0x398da8 RefFactor=0x398dac FresExp=0x398db0 TexCoordProj=0x398db4 Tangent@=0x398db8 |
| 0x398680 | 0x38e260 | 0x38eec0 | same, second texture over by alpha | tex=0x39868c tex2=0x398690 alphaMul=0x398694 bumpMap=0x398698 LightPosition=0x39869c shadowMap=0x3986a0 glossMap=0x3986a4 WetMap=0x3986a8 WetFactor=0x3986ac reflectionMap=0x3986b0 repetitions=0x3986b4 RefFactorMin=0x3986b8 RefFactor=0x3986bc FresExp=0x3986c0 TexCoordProj=0x3986c4 Tangent@=0x3986c8 |

Program parts: the functions that build and free them: 0x22dd40 / 0x22ea40 (basic and terrain, counter 0x3984b4), 0x22b7a0 / 0x22d3b0 (bump maps, 0x398744), 0x22b500 / 0x22b700 (alphaMul, 0x398634), 0x22f700 / 0x22fba0 (shine and mirror), 0x23a9d0 / 0x23aa50 (visor drops, 0x3984d4), 0x22db60 / 0x22dbd0 (blur, 0x39853c), 0x22dc70 / 0x22dcd0 (bright part), 0x23b310 / 0x23b820 (HDR setup, side blur).

## 13. After effects

* HDR (0x239510): scene (float) -> half copy -> bright part (limit 1.0, fixed in the text of shader 0x391e20) -> quarter picture, blur H and V (9 points, weights fixed in the text) -> added to the scene -> window. No exposure, no tone curve, no colour grading exist: values above 1 are cut. Glow strength can only be changed in the shader text.
* Side blur (program 0x398c48): sharp in the middle, blurred towards the left and right edge. Strength 0x3985ac (float), on switch 0x398504. The switch is only ever written with 0, and 0x239510 sets it back to 0 after each use, so a mod has to set both before each frame. Works only with HDR on. Not tried in the game.
* There is no other after effect: no edge smoothing apart from multisample, no darkening in corners, no depth blur, no motion blur.

## 14. Textures

| function | what |
|---|---|
| 0x231a00 | make a 2D texture (size, format by texture_quality, repeat or clamp, mipmaps) |
| 0x230420, 0x230580 | upload one level, upload with all smaller levels |
| 0x142230, 0x1425b0 | the game's own S3TC compressor, and the size it needs |
| 0x231d30, 0x232030 | ready compressed textures |
| 0x2308c0, 0x230a00 | cube texture, one side of it |
| 0x230c80, 0x230db0 | empty texture, RGBA8 texture |
| 0x231590, 0x231730 | update by pixel buffer, part of a texture |
| 0x2319a0 | delete |
| 0x257670, 0x257f70 | texture from a model file through the cache; put it on the card |
| 0x257510 | unpack the pixels of a model's texture (zlib): first int is the kind: 0/4 RGBA, 1/5 RGB, 2/3 one channel, 4/5 six sides |
| 0x269180, 0x2694c0, 0x269ab0 | open a picture file, read its pixels, close |
| 0x269b10 | save a picture file |

Smaller levels are made by averaging, in 0x256040 / 0x2560b0 / 0x256120. No sRGB format was found in these functions: colours are used as they are in the file.

## 15. What the graphics card can do: 0x5847c0-0x584838 (int each, read at start)

7c0 biggest texture, 7c4 multitexture, 7c8 units, 7cc combine, 7d0 locked arrays, 7d4 compression, 7d8 S3TC, 7dc anisotropy, 7e0 most anisotropy (float), 7e4 separate shine, 7e8 any texture size, 7ec float target, 7f0 float texture, 7f4 pbuffer, 7f8 draw to texture, 7fc framebuffer objects, 800 with multisample, 804 most samples, 808 pixel buffers, 80c window multisample, 810 cube, 814 biggest cube, 818 automatic mipmaps, 81c clamp to edge, 820 rescale normals, 824 and 828 most vertices and indices, 82c vertex buffers, 830 shaders, 834 image units, 838 texture coordinates.

## 16. OpenGL state the game remembers

Current record pointer 0x5843b0 (main 0x584560, 0x13c bytes; each target has its own). A mod that changes OpenGL state behind the game's back must put it back, or change these too: +0x00 clear colour, +0x10 light, +0x24 depth test off, +0x28 depth write off, +0x2c blend, +0x30 alpha test, +0x34 both sides, +0x58 texture, +0x64 + 0x1c*unit units, +0x138 program.
Setters: 0x228aa0 texture on, 0x228ca0 bind texture, 0x228d00 blend, 0x228d70 alpha test, 0x228df0 depth write, 0x228e50 depth test off, 0x228eb0 light, 0x228f10 fog, 0x228f70 fog colour, 0x228fc0 program.

## 17. Window and timing

| address | meaning |
|---|---|
| 0xe4b238 | window handle; class name at 0x394e18; window procedure 0x132190; made by 0x132320 |
| 0xe4add4, 0xe4b248 | width, height |
| 0x399228, 0x399230 | HDC, OpenGL context |
| 0x565cf0, 0x565e68, 0x565ff4, 0x565e60, 0x565e4c, 0x565cd0, 0x565e44 | asked: width, height, bpp, fullscreen, refresh, vsync, multisample |
| 0x398638, 0x3986cc | screen mode list (5 ints each), count |
| 0x565cfc, 0x566778 | limiter on, milliseconds per frame |
| 0x22fd40, 0x25ab50 | vsync: 0x25ab50(1) on, (0) off; only called when a window is made |
| 0x57b280 | FILE* of e3dlog.txt: maker, version, extensions, limits |

## 18. Screenshots without a file

0x1328d0(folder) shows how to draw a frame at any size: 0x23b270(w, h, samples), 0x238b70, 0x243680, 0x252e30(time), 0x238c30(w, h, pixels), 0x238c00, 0x23b290. The same calls with an own buffer give a mod a clean picture without 2D. It does only what 66 does, so it can be called where the game would draw.

## 19. Not found out

* What exactly 0x11ffc0 plays (guess: films).
* The step 1 function 0x222810 and the queue field +0x30 (how the sort key is made).
* The trails of the visor drops (0x30 bytes each) and the sixth value of a drop.
* Which places decide that live surroundings are drawn (+0x10): chosen near the view, rule not worked out.
* Whether two identical shader texts (0x385dd0 / 0x386270, 0x387440 / 0x387b40) were meant to differ: they are the same to the letter; the second set is used by other drawing functions.
* VR, HDR and rain on the visor: only read in the code.
* The side blur and the glow spots (229-231) were never seen working; that they still work is a guess.
* No shader was replaced and nothing was written to the game: section 11 is a plan from the code.
