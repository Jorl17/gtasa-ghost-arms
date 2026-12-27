# Ghost Arms Fix

Removes the faint second pair of arms around characters in cutscenes.

An add-on for GTA San Andreas. It is part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game. That repository lists all the parts.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). Other versions have other addresses, and Steam and Rockstar copies must be downgraded first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [SA Proper Shaders](https://www.patreon.com/djjr) 12-26 by Junior_Djjr and Jéssica Natália, with its upscaler on.

## Install

1. Install everything under "What you need".
2. Build the add-on, see "Build". There are no ready builds here yet.
3. Close the game and put the `.asi` file into a new folder in `modloader`, for example `modloader/Ghost Arms Fix/`.
4. Start the game. The `.log` file next to the add-on says whether it works. To remove the add-on, delete the file again.

I install my own setup with [App Recipes](https://github.com/Jorl17/app-recipes), my personal tool that puts a whole modded game together from a recipe. You do not need it for this add-on.

## How it works

AppRecipes.GhostArms.asi 1.0.0: removes the faint second pair of arms around characters in the cutscenes of GTA San
Andreas with SA Proper Shaders 12-26 and its upscaler.

Proper Shaders draws the motion of each character for the upscaler. The record of a character has space for 112
shader registers of bones, which is 36 bones. Many cutscene characters have more, for example 61. Proper Shaders then
records them without bones and draws their motion as a stiff body with the arms at the sides, so the upscaler blends
the wrong pixels there.

We change the jump that is taken for too many bones, so that it leaves the function before the character is marked as
recorded in this frame. Proper Shaders draws no motion for a character without that mark, and the upscaler uses the
motion of the camera, as for the rest of the scene.

AppRecipes.GhostArms.log, next to the .asi, says whether the change was made.

## Addresses

What we read, call or change in `gta_sa.exe` 1.0 US, with the names from the source:

| Address | Name | |
|---|---|---|
| `0x48D000` | `PS_IMAGE_SIZE` |  |

## Build

`sh build.sh`, with the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (i686) in `PATH`.

Tests: `test_ghost_arms.c`. The comment at the top of each one says how to run it.

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods to their authors. This project has no connection to them.
