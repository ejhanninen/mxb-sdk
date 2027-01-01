# MXB SDK

**Make your own mods for MX Bikes.** You write a small C++ file, and the SDK gets it into the game. What can you make with it? Whatever your heart desires.

![Night ride](docs/media/night-ride.png)

![Rider glow](docs/media/rider-glow.png)

## Try it

You need Windows, MX Bikes **beta21g**, and [Visual Studio](https://visualstudio.microsoft.com/) with "Desktop development with C++".

1. Download this page with **Code > Download ZIP** and unpack it.
2. Run `build.bat`.
3. Close the game and run `install.bat -Examples`.
4. Start the game, go on a track and press **Ctrl+F8**.

You now have three mods in the game:

| Mod | What it does |
|---|---|
| [Speedometer](examples/speedometer.cpp) | your speed on the screen. The easiest one to start from |
| [Chams](examples/chams.cpp) | your rider in any colour and material, and in another one where something is in front of you |
| [Bike tuner](examples/bike_tuner.cpp) | sliders for the bike, the physics and the length of the swingarm |

`install.bat` alone puts in only the SDK, `install.bat -Uninstall` takes it out again.

## Make your first mod

This is a whole mod. With it you never fall off:

```cpp
#include <mxb/game.h>

MX_MOD("no-fall", "No Fall", "1.0", "you") {
    mx::hook(fn::rider_fall, [](MxCall& c) { c.handled = 1; }); // the game never gets to do it
    return true;
}
```

Copy the [examples](examples) folder, change something, and run its `build.bat`. The game takes the new version while it runs. The [guide](docs/guide.md) has the rest.

## For those who want to know more

The SDK is low-level on purpose: you hook, replace and call the game's own functions, read and change its memory, talk to its engine, and draw with your own OpenGL and shaders. It has no features of its own. Those are up to the mods.

| | |
|---|---|
| [`include/mxb/mxb.h`](include/mxb/mxb.h) | the whole SDK on one page |
| `include/mxb/game.h` | the map of the game: data, functions, messages, shaders. Written by `tools/make_map.py` |
| `map/` | what the map is made from. Add what you find here |
| `loader/` | `mxbsdk.dlo`, the plugin that loads the mods |
| `docs/` | the [guide](docs/guide.md), [how the game works inside](docs/game-internals.md), [every engine message](docs/messages.md) |

## Good to know

- **Things can be wrong.** The map and the docs come from reading beta21g's code and watching it run. Values differ between bikes, tracks, settings and computers, and an update of the game can change or move anything. Try it offline before you build on it.
- **Not tried in the real game yet:** mirrors, the track's TV screens, its cameras and its marshals, and every engine message without `tried` in [messages.md](docs/messages.md).
- **Online:** what changes how the bike rides works offline only. What you only see or hear works online too. The game's checks against cheating, its network, accounts and copy protection are closed to mods, and the SDK does not touch them. Changes to the bike go back to stock when a session ends. Servers decide for themselves what they allow, so nobody can promise you that they accept a mod.
- **Mods are programs.** Only use ones you trust.

This is a fan project. It is not made or approved by PiBoSo, and there are no files of the game in here.

## License

[MIT](LICENSE). The build also fetches [Dear ImGui](https://github.com/ocornut/imgui) (MIT) and [MinHook](https://github.com/TsudaKageyu/minhook) (BSD), which have their own.
