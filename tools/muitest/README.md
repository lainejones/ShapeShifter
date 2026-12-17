# muitest

First test of a MUI settings window for ShapeShifter (not part of the program).
Built against the SDK headers of Zune68 (github.com/reinauer/zune68); runs on any
muimaster.library (Zune68, OpenMUI, MUI). Without one it says so and returns 5.

Build (WSL, amiga-gcc), with Zune68's release unpacked in $Z and its five varargs
stubs (Source/workbench/libs/muimaster/staticlib/*.c) compiled into $L/libmui.a:

    m68k-amigaos-gcc -O2 -noixemul -Wall -Wno-pointer-sign -fno-auto-inc-dec \
        -I$Z/SDK/include -o muitest muitest.c -L$L -lmui

    muitest [SECS=n] [LOG=file]
