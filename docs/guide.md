# Making a mod

> **Take this as a good lead, not as a fact.** It comes from reading beta21g's code and watching it run, and it can be wrong or incomplete. Values differ between bikes,
> tracks, settings and computers, and an update of the game can change or move anything. Try it yourself, offline, before you build on it.

A mod is a DLL. You get the game itself: its functions, its memory, its engine and its files. Nothing decides for you what a mod can be.

## Start

1. Copy the folder `examples` to wherever you like. If that is outside this folder, set `MXB_SDK` in its `CMakeLists.txt`. `MODS` in there says which ones are built.
2. Run its `build.bat`. The mods are now in the game, in `plugins\mxbsdk\mods`.
3. Change something and run it again. The game takes the new one while it runs.

`plugins\mxbsdk\mxbsdk.log` tells what was loaded, what you wrote with `mx::log`, and why a hook was refused. A mod that crashes is switched off, and the game goes on.

The examples:

| File | Shows |
|---|---|
| [speedometer.cpp](../examples/speedometer.cpp) | the one to start from: text on the screen, and settings in the SDK's window |
| [chams.cpp](../examples/chams.cpp) | your rider in materials and colours of your own, and in others where something is in front of you |
| [bike_tuner.cpp](../examples/bike_tuner.cpp) | a window with sliders that change the bike and the physics, and make the swingarm longer |

`examples/shared` has files to copy into your mod: OpenGL, settings, Dear ImGui.

## What you have

Everything is on one page, [mxb.h](../include/mxb/mxb.h). What it leads to is in [game.h](../include/mxb/game.h).

| You want to | Use |
|---|---|
| see or change a call, or stop it | `mx::hook(fn::rider_fall, before, after)` |
| do it in your own way | `mx::replace(address, yours, &original)` |
| step in halfway through a function | `mx::inside(address, [](MxRegisters& r) {...})` |
| call a function of the game | `mx::function<void(void*, float)>(fn::name)(a, b)` |
| read and change its memory | `game::camera()->mode`, `game::rider_pose()`, or `mx::base() + address` |
| change something that has to come back by itself | `mx::patch(&thing, value)`, code as well |
| tell the engine something: load, draw, play | `mx::engine(msg::object_load, ...)`, `mx::engine_hook` to listen |
| change settings files as they are read | `mx::file_hook` |
| run at a moment | `mx::on(MX_FRAME, ...)`: see the list of `MxEvent` |
| work with other mods | `mx::core->share`, `shared` and `send` |
| come back from a thread of your own | `mx::core->later` |

`fn::` is a function by name (3,029 of them), `msg::` a message, `game::` data, `globals::` single numbers and lists. `driver::` and `windows::` are where the game keeps the functions it takes from OpenGL,
the sound library, Windows and the C runtime. `shaders::` lists its shader programs. A function without a name works by its address in the same way.

## Finding what you need

1. **Search game.h.** Every line says what it is. Then look at the subject in [layouts](layouts), which tells how things hang together, and at [messages.md](messages.md).
2. **Listen.** `mx::engine_hook(msg::sound_play, [](MxMessage& m) {...})` tells who does what and when. In a hook, `c.caller` is where the call came from:
   take `mx::base()` off and you have the address of the next function to look at.
3. **Look at the memory.** `python tools/check_map.py rider.pose` shows what the running game has at every place the map knows. It only reads.
4. **Find it by its bytes.** `mx::find("48 8B 05 ?? ?? ?? ?? 85 C0")` gives the address if there is exactly one such place. Write them down for what you
   use: after an update of the game the addresses are others, the bytes often are not.

Found something? Write it into `map/values.inc` or `map/functions.inc` and run `python tools/make_map.py`. Then it is in game.h for everybody.

## Rules of the house

- **Ask again every frame.** The game frees and moves things. Keep numbers of objects, not pointers.
- **Everything runs on one thread**, yours too. Something slow makes the game slow.
- **What you make, you take away**: objects, bodies, sounds. The game never clears its physics worlds: a body you forget is still there in the next session, online too. `MX_EVENT_DEINIT` is the last moment before the game frees its scene, `mx_stop` the one before your mod goes.
  Hooks and patches end by themselves.
- **What you write through a pointer stays.** Use `mx::patch`, or change it in `MX_BEFORE_RENDER` and put it back in `MX_RENDER`.
- **Decimals.** The first four arguments of a call are in `c.decimals` if they are decimals. `mx::arg<float>(c, i)` finds them either way. Messages take
  every decimal as a double: `mx::engine` does that for you, in `m.args` you do it yourself.
- **Types.** `mx::function` and `mx::replace` believe the type you give them. A wrong one crashes the game.
- **Matrices** have the place at 3, 7 and 11. y is up, z ahead, all in metres. Angles are in degrees.
- **Texts in menus** have a fixed room, and the game does not look: 100 letters at most. The same goes for other lists of the game: count before you add.
- **Texts from the game** (`fn::path_folder`, `fn::path_name`, `fn::number_text`) share one place: copy them before the next call.
- **Memory the game is to free** comes from its own `windows::malloc` or `windows::operator_new`.
- **Physics.** Make and destroy nothing while a step runs, so not in a hook of `fn::physics_step` or of what it calls. Between two steps all is well.

## Online

What changes how a bike rides, or what the server is told, works offline only: the bike, the physics, the ground, the controls, the clock, the race, the files.
There `mx::base()` is NULL, `mx::looks()` is not, and hooks in those parts sleep until the next offline session. What you only see and hear works everywhere.
In game.h a `+` marks the functions and messages that work online too, `Seen` the single places, and `game::` simply gives NULL where it is not.

Some things stay closed at all times, 0 to call and refused to hook: checks against cheating, the network, accounts, copy protection.

A server can still remove a player for what it does not like, such as other view settings. Nobody can promise you that it accepts a mod.
[What the game checks](game-internals.md#what-the-game-checks) says what was found. Put a word next to a setting that comes near it.

## Short ways

Offline, and read from the game's own code. What says `tried` in `messages.md` has worked in the real game at least once; the rest was not tried. `out` is an `int` whose address you give.

| You want | How |
|---|---|
| Another sky | `msg::sky_remove`, then `msg::sky_load` with two model files. The game puts its own back at the next session |
| A wet, shiny track | `msg::track_set_wet_reflection` |
| Shadows that fall on your object | `msg::object_receive_shadows` |
| A soft shadow under your object | `msg::ambient_shadow_new`, then `msg::ambient_shadow_add`; `msg::ambient_shadow_delete` at the end |
| A picture on the screen | `msg::sprite_load` once, `msg::sprite_draw` in `MX_RENDER`, `msg::sprite_release` at the end |
| Write on number plates and shirts | textures whose name starts with `W_`: `msg::material_add_stencil`, `msg::texture_stamp_over`, `msg::texture_fill`, and `msg::texture_restore_rect` for the original |
| Bend a model | `msg::object_set_morph`, or `msg::node_set_morph` for one of its parts |
| Other name tags | hook `msg::text3d_set`: the game writes them again itself |
| Start gates and pit stalls elsewhere | `msg::gate_boxes_create` and `msg::pit_boxes_create`, 7 floats each: place, heading, size |
| Another track, or any other button of the game's pages | a page of the game is a function, `fn::page_..._message`: call it as `(0, 9, 0, "ID_START")` with the name of the button. In the main menu there is no session: use `mx::menus()`, `game::installed_track`, `game::page_path`; only pages and menu messages are open there |
| A second camera, as a picture in the picture | `camera_new(&camera)`, `camera_set_fov`, `camera_set_matrix`; `view_new(&view)`, `view_set_area(view, left, right, top, bottom, near, far)`, `view_set_camera(view, camera)`. Take near, far and the first matrix from `game::view(0)`. Away again: `view_delete`, then `camera_delete` |
| A bike that others can hit, without simulating it | `msg::ghost_new`, `msg::ghost_set` every frame, `msg::ghost_free`; `msg::ghost_no_contact` lets it pass |
| A longer recording | `game::replay()->room`, before the next event starts, in megabytes |
| Raise the ground you see | `game::drawn_ground()->heights`; the ground you ride on is `game::ground()` |
| Push the bike | `fn::dBodyAddForce` with `game::bike_body(0)`, in a hook of `fn::physics_step`: a force counts for one step |
| Joints, motors, springs | the `dJoint...` functions, with `game::world(0)->handle`. The [ODE manual](https://ode.org/wiki/index.php/Manual) explains them all |
| Know when something happens | hook the function that does it |
| A key of the player's controls | `game::control(i)`, by its name |
| Freeze the physics, but not the picture | hook `fn::physics_step`, `c.handled = 1` |
| Other controls than the player gave | hook `fn::inputs_frame` and write after it: it fills them anew every frame |
| Another setup on the bike | `fn::setup_use_named` with the name of a saved one |
| See a changed paint without a restart | `fn::home_models_update` with 1, in the main menu |
| A mirror, or a screen with the live picture on it | textures called `MIRROR` (5 on an object) and `SCREEN_LIVE` (11 on a track) |
| Change what the results show | the `fn::race_...` functions. The game has the race twice: these change the copy that is shown, not what counts |
| See how the game builds its menus | `*globals::menu_show_frames() = 1` draws a frame round every part |
