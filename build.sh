#!/bin/sh
# Builds AppRecipes.GhostArms.asi and its test. The 32-bit clang of llvm-mingw must be in PATH.
set -e
cd "$(dirname "$0")"
i686-w64-mingw32-clang -O2 -Wall -Wextra -Werror -shared -static -s -o AppRecipes.GhostArms.asi ghost_arms.c
i686-w64-mingw32-clang -O1 -masm=intel -Wall -Wextra -static -Wl,--image-base=0x400000,--no-dynamicbase -o test_ghost_arms.exe test_ghost_arms.c
