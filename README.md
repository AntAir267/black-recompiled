# BLACK: Recompiled

A static recompilation of the original Xbox game **BLACK** (Criterion Games /
Electronic Arts, 2006) into a native Linux program. The game's x86 code is
translated to C and compiled for x86-64. The Xbox kernel is replaced by native
code, and the game is drawn with Vulkan. It is built on
[AntBox](https://github.com/AntAir267/antbox), a shared toolkit for original-Xbox
recompilations; this repository holds only the work specific to BLACK.

> You must provide your own copy of the game. No game code or data is included
> here, and none is generated into this repository: the translation is made on
> your computer, from your own `default.xbe`.

## Status: early development, not playable yet

**What works**, in scripted test runs only:

- The game boots, plays its logos and opening movies, and shows its title screen
  and menus.
- Scripted button presses start a new game. The opening credits and intro
  cinematic play, then the Mission 1 briefing movie.
- Mission 1 loads and draws in first person: the HUD, the weapon, lighting and
  effects, with the level's sound streaming. A scripted 8-minute run reaches it
  and runs there without crashing.

**Tested so far:**

- Only automated runs: no window, no person at the controls. Button presses are
  scripted (a fixed timeline of Start and A presses).
- Run on Linux with an AMD integrated GPU (Mesa RADV) and an NVIDIA RTX 4070.
- The project's boot check (`tools/check.sh`): 120 seconds with no crash, no
  missing function reached, and frames drawn.

**Not tested yet:**

- Playing with a real controller or keyboard: moving, aiming and shooting have
  not been exercised.
- Anything past the start of Mission 1. Nobody has played a mission through.
- Sound quality. The sound chip's effects processor still runs in a
  pass-through mode, so effects such as reverb are missing.
- Speed and frame pacing. The menus have been seen running slower than the
  game's frame rate on an AMD integrated GPU.
- Windows, the Steam Deck, and other graphics cards.
- Saving and loading.

Expect crashes, missing effects and wrong behaviour. Bug reports are welcome.

## What's next

1. Play Mission 1 with input: move, aim, shoot.
2. A check that confirms the level loaded, not only that nothing crashed.
3. Fix what playing turns up, mission by mission.
4. Then the port's own options (resolution, widescreen) in the game's options
   screen, and later the graphics upgrades AntBox will offer every Xbox game.

## The game

`default.xbe` from the disc:

| Property | Value |
|----------|-------|
| Title ID | 0x45410083 |
| Built | 2006-01-09, XDK 1.0.5849 |
| Entry point | 0x00025A3F |
| Kernel imports | 115 |
| Libraries | XAPILIB, DSOUND, D3D8LTCG (link-time optimised, so much of Direct3D is inlined into the game's own code) |

## Building (Linux)

Needs Python 3.10+ with `capstone`, CMake, Ninja, Clang 20 and lld, and the
development files for SDL2, OpenSSL, Vulkan, glslang and SPIRV-Tools.

1. Get [AntBox](https://github.com/AntAir267/antbox) at the commit named in `ANTBOX_PIN`, beside this checkout as
   `../antbox-pinned-<first 8 characters of the pin>`, or anywhere with
   `XBOXRECOMP_DIR` pointing at it.
2. Put the game's files (the disc's contents, `default.xbe` at the top) in
   `game/`, or point `BLACK_GAME_DIR` at them.
3. Translate and build:

```bash
python3 -m venv .venv && .venv/bin/pip install capstone
./regen.sh          # default.xbe -> src/game/recomp/gen/*.c (on your computer only)
./build.sh          # -> bin/black
bin/black [--game-dir DIR] [--save-dir DIR] [--headless]
```

`BLACK_SYSROOT` points the build at an unpacked set of development files when
they aren't installed in `/usr`.

## Layout

- `src/game/main.c`: start-up, and the game's facts the runtime needs (entry
  point, Direct3D's device pointer).
- `src/game/recomp/recomp_hooks.c`: hooks on the game's own functions (only
  diagnostics so far, off unless their variable is set).
- `config/seed_functions.json`: function starts the disassembler can't find on
  its own yet, each with the evidence for it.
- `tools/check.sh`: the boot check; `BLACK_PAD_SCRIPT` gives it a timeline of
  button presses.

## Credits

- **portingpete**'s [Black-2006-Recomp](https://github.com/portingpete/Black-2006-Recomp)
  (MIT), the first recompilation of BLACK, which runs on Windows and through
  Wine. This port is a separate one on AntBox. It took one fact from it: the
  function start at 0x0011B890, from that project's list of indirect-call
  targets. Its file-format notes also helped explain the crash fixed in Mission
  1's loading. No code was copied.
- [AntBox](https://github.com/AntAir267/antbox), from sp00nznet's
  [xboxrecomp](https://github.com/sp00nznet/xboxrecomp) by way of the Burnout 3
  port's `takedawn` branch.
- BLACK is © 2006 Electronic Arts Inc. This project is not affiliated with or
  endorsed by Electronic Arts or Criterion Games.

## Licence

This repository's own work is released into the public domain under the
Unlicense (`LICENSE`). AntBox and the projects credited above keep their own
licences.
