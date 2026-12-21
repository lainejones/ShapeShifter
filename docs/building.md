# Building ShapeShifter

The sources are 68k assembler in Latin-1. They build under Linux or WSL with
[vasm](http://sun.hasenbraten.de/vasm/) (`vasmm68k_mot`), Bebbo's amiga-gcc
(for `ld` and the NDK includes in `/opt/amiga`) and Python 3:

```
./build.sh          # out/ShapeShifter, out/ReserveLow, out/Catalogs
python3 mkdist.py   # dist/ShapeShifter-3.26.lha
```

`mkdist.py` takes the Mac disk tools from a checkout of
[MacBrowse](https://github.com/lainejones/MacBrowse) next to this one
(`../MacBrowse/out` after `make` there, or set `MACBROWSE`).

Texts live in `src/Catalogs/ShapeShifter.cd`; `tools/catcomp.py` turns them
into `src/Strings.i` and the catalogs. `tools/mkhfs.py` is the reference for
the built-in HFS formatter (`src/MacEmulHFS.asm`).
