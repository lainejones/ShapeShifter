#!/bin/bash
# build.sh - assemble and link ShapeShifter. Run inside WSL from the project root.
set -e
export PATH=/opt/amiga/bin:$PATH
mkdir -p build out
MODS="MacEmul MacEmulPatches MacEmulADD MacEmulAFD MacEmulClip MacEmulNet MacEmulPrefs MacEmulSCSI MacEmulSERD MacEmulSlot MacEmulSound MacEmulVideo MacEmulTabs MacEmulCheck MacEmulPRam MacEmulHelp MacEmulLoc MacEmulSetup MacEmulHFS MacEmulShare MacEmulMMU30 MacEmulExtFS MacEmulControl MacEmulMUIGlue"
# MacEmulTCP.asm (unfinished MacTCP emulation of 3.11) is not part of the build.
# Strings: the MSG_ numbers, GetString with the built-in English text, and the
# catalogs, all from src/Catalogs (tools/catcomp.py replaces CatComp)
python3 -I tools/catcomp.py header src/Catalogs/ShapeShifter.cd src/Strings.i
python3 -I tools/catcomp.py code src/Catalogs/ShapeShifter.cd build/Strings.asm
vasmm68k_mot -quiet -phxass -Fhunk -o build/Strings.o build/Strings.asm
for d in src/Catalogs/*/; do
  [ -f "$d/ShapeShifter.ct" ] || continue
  mkdir -p "out/Catalogs/$(basename "$d")"
  python3 -I tools/catcomp.py catalog src/Catalogs/ShapeShifter.cd "$d/ShapeShifter.ct" "out/Catalogs/$(basename "$d")/ShapeShifter.catalog"
done
./asm.sh startup.asm
# MacEmulSERD was assembled without optimisation (ShapeShifter-Startup: "Keine PEA-Optimierung!").
# MacEmulVideo patches instruction displacements at run time (m8a/m8b/madd), so its
# encodings must be exactly what is written, not what the optimiser prefers.
for m in $MODS; do case $m in MacEmulSERD|MacEmulVideo) ./asm.sh $m.asm -no-opt;; MacEmulExtFS) ./asm.sh $m.asm -nowarn=62;; *) ./asm.sh $m.asm;; esac; done
./asm.sh MacEmulGUI.s
# Live folder (ExtFS): the two C modules. Arguments on the stack, result in d0,
# d2-d7/a2-a6 kept: what the stubs in MacEmulExtFS.asm expect (written for vbcc).
CFLAGS="-m68020 -O2 -noixemul -Uamiga -fno-strict-aliasing -fomit-frame-pointer -fno-builtin -fno-auto-inc-dec -fno-tree-loop-distribute-patterns -Wall -Wno-pointer-sign -Isrc/extfs"
for c in extfs_mac extfs_dos; do m68k-amigaos-gcc $CFLAGS $EXTFS_DEFS -c -o build/$c.o src/extfs/$c.c; done
# MUI settings window: Zune68's MUI headers (include/zune68), the settings offsets and
# string numbers generated from the source, and Zune68's five varargs stubs
python3 -I tools/prefsoffsets.py src/MacEmul.asm src/Strings.i build/prefs_offsets.h
MCFLAGS="$CFLAGS -Iinclude/zune68 -Ibuild"
m68k-amigaos-gcc $MCFLAGS -c -o build/mui_settings.o src/mui/settings.c
MUIOBJS="build/mui_settings.o"
for c in mui_newobject mui_makeobject mui_request mui_allocaslrequesttags mui_aslrequesttags; do
  m68k-amigaos-gcc $MCFLAGS -c -o build/$c.o src/mui/staticlib/$c.c; MUIOBJS="$MUIOBJS build/$c.o"
done
OBJS="build/startup.o"
for m in $MODS; do OBJS="$OBJS build/$m.o"; done
OBJS="$OBJS build/MacEmulGUI.o build/Strings.o src/Boopsi.o build/extfs_mac.o build/extfs_dos.o $MUIOBJS"
# unresolved names -> linker definitions (library offsets, hardware addresses)
for o in $OBJS; do m68k-amigaos-nm $o; done > build/syms.txt
awk '$1=="U"{print $2}' build/syms.txt | sort -u > build/undef.txt
awk 'NF==3 && $2 ~ /[TDBAC]/ {print $3}' build/syms.txt | sort -u > build/def.txt
# what amiga.lib provides (DoMethod for the MUI window) is linked from it, not looked up as an LVO
m68k-amigaos-nm -g /opt/amiga/m68k-amigaos/lib/libamiga.a | awk '$2=="T" {print $3}' | sort -u > build/alib.txt
comm -23 build/undef.txt build/def.txt | comm -23 - build/alib.txt > build/need.txt
python3 -I mklvo.py build/need.txt build/defsyms.txt
mkdir -p out
m68k-amigaos-ld -nostdlib -T shapeshifter.ld -Map build/ShapeShifter.map -o out/ShapeShifter $OBJS /opt/amiga/m68k-amigaos/lib/libamiga.a $(cat build/defsyms.txt)
python3 -I fixchip.py out/ShapeShifter build/ShapeShifter.map
python3 -I hunks.py out/ShapeShifter
# ReserveLow: one source file, no linker
vasmm68k_mot -quiet -Fhunkexe -kick1hunks -nosym -I /opt/amiga/m68k-amigaos/ndk-include -o out/ReserveLow src/ReserveLow.asm
ls -la out/ShapeShifter out/ReserveLow
