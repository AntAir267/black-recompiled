# BLACK: Recompiled 0.1.0-alpha

**This isn't playable yet: please don't download it expecting to play BLACK.** In scripted tests it starts, plays its films, goes
through the menus into a new game, and stands in the first room of Mission 1. As far as we know nobody has played it by
hand, and nothing past that room has been tried.

An unofficial native Linux version of BLACK (Xbox, 2006) with Vulkan graphics. It has no connection to Criterion Games,
Electronic Arts or Microsoft. If you want to play BLACK on Linux today,
[Katon17/black-linux](https://github.com/Katon17/black-linux) is much further along.

## What you need
- Your own copy of the **USA Xbox release**: a disc image (.iso or .xiso) or a folder with the disc's files. The European
  and PlayStation 2 versions won't work. Nothing of the game is in this download.
- 64-bit Linux with glibc 2.38 or newer (Ubuntu 24.04, Fedora 39 or later) and a Vulkan driver.
- About 4 GB of free disk space.

## Setting it up
1. Make the AppImage executable and run it.
2. Show it your copy. It checks the files, then builds the game on your computer. This happens once and needs no internet. It took
   about 6 minutes on a fast desktop PC; a laptop or a Steam Deck takes longer.
3. After that, the same file starts the game.

## What the tests have shown
- It starts, and its films, title screen and menus are drawn.
- A new game starts, and Mission 1 loads and draws: the first room, the weapon and the HUD.
- It ran for 8 minutes that way without a crash, on NVIDIA and AMD cards.
- The installer set it up from scratch on a clean Ubuntu 24.04 with an NVIDIA card, and that copy reached Mission 1 too.
- Standing in that room it held a steady 30 frames a second on a Steam Deck.
- VIDEO SETTINGS and QUIT GAME, added to the game's own menus, work, and the video settings are kept.

## Known faults
- The films and menus are drawn at about half their brightness. Mission 1 itself isn't affected.
- Left and right are probably swapped in the sound.
- Effects such as reverb are missing.
- The SFX and music volumes go back to their defaults at every start.
- There is no mouse aiming. The game runs at 30 frames a second, as on the Xbox.

## What nobody has tried
- Moving, aiming and shooting with a real controller.
- Anything past the first room of Mission 1.
- Saving the game and loading it again.
