# Ghost Arms Fix

Removes the faint second pair of arms that you see around characters in cutscenes when the upscaler of [SA Proper Shaders](https://www.patreon.com/djjr) is on.

This is one part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). If you have the Steam or the Rockstar version, downgrade it to 1.0 US first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [SA Proper Shaders](https://www.patreon.com/djjr) 12-26 by Junior_Djjr and Jéssica Natália, with its upscaler on.
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), to build the add-on. There is no finished file to download yet.

## Install

1. Install everything under "What you need".
2. Download this repository and build the add-on, see [Build and tests](#build-and-tests). You get the file `AppRecipes.GhostArms.asi`.
3. Close the game. Make a new folder in `modloader`, for example `modloader/Ghost Arms Fix`, and copy `AppRecipes.GhostArms.asi` into it.
4. Start the game. Then open `AppRecipes.GhostArms.log`, which is in the same folder. The line `1.0.0 on.` means that the add-on works.

To remove the add-on, delete that folder.

I normally install my whole game with [App Recipes](https://github.com/Jorl17/app-recipes), my personal installer. You do not need it here.

## How it works

**The problem.** The upscaler needs the motion of each character on the screen. In [Proper Shaders](https://www.patreon.com/djjr), the record of a character has space for 36 bones (112 shader registers). Many characters in cutscenes have more, for example 61. Such a character is recorded without bones, and its motion is drawn as a stiff body with the arms at the sides. The upscaler then blends the wrong pixels there, and you see a second pair of arms.

**The fix.** We change the target of one jump, the one for characters with too many bones. It now leaves the function before the character is marked as recorded. Without that mark no motion is drawn for the character, and the upscaler uses the motion of the camera, as for the rest of the scene.

We make the change only in the version of [Proper Shaders](https://www.patreon.com/djjr) that is listed above.

### Offsets in ProperShaders.asi 12-26

The offsets count from the start of the loaded file:

| Address | Name in the source | What it is |
|---|---|---|
| `0x902C3` | `LIMIT_CHECK` | `cmp edi, 0x70` and the jump that we change, in the function at `0x900B0` that records a mesh. The jump now leads to the end of that function, `0x9030E` |

## Build and tests

Put the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) in `PATH` and run this in a shell such as [Git Bash](https://git-scm.com/downloads):

    sh build.sh

The test runs the function from your own `ProperShaders.asi` for characters with different numbers of bones, before and after our change:

    test_ghost_arms.exe <ProperShaders.asi>

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods belong to their authors. This project has no connection to them.
