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

**Download:** an early alpha for Linux is on the
[Releases page](https://github.com/AntAir267/black-recompiled/releases), one
AppImage that sets the game up from your own copy of the USA Xbox release. It is
there for testing, not for playing: it gets as far as the first room of Mission 1.
To play BLACK on Linux today, see
[Katon17/black-linux](https://github.com/Katon17/black-linux), which is much
further along.

**What works**, in scripted test runs only:

- The game boots, plays its logos and opening movies, and shows its title screen
  and menus.
- Scripted button presses start a new game. The opening credits and intro
  cinematic play, then the Mission 1 briefing movie.
- Mission 1 loads and draws in first person: the first room, the weapon and the
  HUD. A scripted 8-minute run reaches it and stays there without crashing.
- The game's own options menus have a VIDEO SETTINGS page (resolution, 16:9,
  antialiasing, texture filtering and frame pacing). Its settings are kept
  between runs. The main menu has QUIT GAME.
- Standing in that first room, it held a steady 30 frames a second on a Steam
  Deck.

**Tested so far:** only automated runs, with scripted button presses and no
person at the controls, on Linux with NVIDIA and AMD graphics.
`tools/release/smoke.sh PROGRAM GAMEFOLDER` plays to Mission 1 and fails on a
crash, a hang or a picture that stops changing.

**Known faults:**

- The films and menus are drawn at about half their brightness. Mission 1 itself
  isn't affected.
- Left and right are probably swapped in the sound.
- The sound chip's effects processor runs in a pass-through mode, so effects
  such as reverb are missing.
- The SFX and music volumes go back to their defaults at every start.
- There is no mouse aiming, and the game runs at 30 frames a second, as on the
  Xbox.

**Not tested yet:**

- Moving, aiming and shooting with a real controller or keyboard.
- Anything past the first room of Mission 1. Nobody has played a mission through.
- Saving and loading.
- Windows.

Expect crashes, missing effects and wrong behaviour. Bug reports are welcome.

## What's next

1. Films and menus at full brightness, left and right the correct way round, and
   sound volumes that are kept.
2. Play Mission 1 with input: move, aim, shoot.
3. Fix what playing turns up, mission by mission.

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
- `src/game/recomp/recomp_hooks.c`: hooks on the game's own functions, for the
  added menu pages and for diagnostics.
- `src/game/options_page.c`: VIDEO SETTINGS and QUIT GAME in the game's menus.
- `config/seed_functions.json`: function starts the disassembler can't find on
  its own yet, each with the evidence for it.
- `tools/release/smoke.sh`: the scripted check, to Mission 1's first room;
  `tools/pad-level00.txt` is its timeline of button presses.

## Credits

- **portingpete**'s [Black-2006-Recomp](https://github.com/portingpete/Black-2006-Recomp)
  (MIT), the first recompilation of BLACK, which runs on Windows and through
  Wine. This port is a separate one on AntBox. It took from it: the function
  start at 0x0011B890, from that project's list of indirect-call targets; and,
  for the added menu pages, the offsets of the game's front end and the way its
  menu functions are called. Its file-format notes also helped explain the crash
  fixed in Mission 1's loading. Its licence is in
  `licenses/Black-2006-Recomp-MIT.txt`.
- [AntBox](https://github.com/AntAir267/antbox), from sp00nznet's
  [xboxrecomp](https://github.com/sp00nznet/xboxrecomp) by way of the Burnout 3
  port's `takedawn` branch.
- BLACK is © 2006 Electronic Arts Inc. This project is not affiliated with or
  endorsed by Electronic Arts or Criterion Games.

## Licence

This repository's own work is released into the public domain under the
Unlicense (`LICENSE`). AntBox and the projects credited above keep their own
licences.
