# ShapeShifter

ShapeShifter is a Macintosh II emulator for the Amiga. It runs System 7 to Mac OS 8.1
as an ordinary AmigaOS task, with Mac code executing directly on the Amiga's
68020-68060.

It was written by Christian Bauer. This repository starts from the 3.11 source he
released under the ISC licence and adds fixes and features. It is **not** his release:
please report problems [here](https://github.com/lainejones/ShapeShifter/issues), not
to him.

**Current version: 3.26** (December 2026).
[Download](https://github.com/lainejones/ShapeShifter/releases/latest) |
[All releases, with test versions](https://github.com/lainejones/ShapeShifter/releases) |
[What changed](CHANGELOG.md) |
[Coming next](docs/next.md)

## What you need

- An Amiga with a 68020 or better and AmigaOS 2.1 or newer.
- 8 MB of fast memory or more; 16 MB or more for Mac OS 8.
- A Macintosh ROM file (512 KB or 1 MB) read from a Mac you own, and a Macintosh
  system to install. Neither is part of this project.

## Installing

1. Unpack the `.lha` on the Amiga.
2. Double-click `Install_ShapeShifter`.
3. Open `ShapeShifter.guide` (German: `ShapeShifter_DE.guide`) and follow **Quick start**.

## What it does

- **Easy to set up:** an installer, a first-start setup that finds the ROM and picks a
  screen and memory, one settings window with tabs, and checks in plain words before
  the Mac starts.
- **Disks:** up to four disk images you can eject and insert while the Mac runs, CD and
  floppy images, whole drives and partitions, also beyond 4 GB.
- **Files shared with the Amiga:** a drawer shows up on the Mac desktop as a disk, copied
  at start and shut down or live.
- **Screens:** AGA, ECS and graphics cards (PrismRTG, Picasso96, CyberGraphX), up to
  millions of colours, or the Mac in a window on the Workbench.
- **Sound and network:** Paula or AHI, Ethernet through SANA-II drivers.
- **Mac disk tools:** [MacBrowse](https://github.com/lainejones/MacBrowse) and MacMount
  read and write Mac disk images from the Amiga side.

The full list of what is new since 3.11 is in [docs/features.md](docs/features.md).

## Tested on

| Real Amigas | Mac systems |
|---|---|
| Amiga 1200, 68030, AGA | Mac OS 8.0 and 8.1 |
| Amiga 2000, 68030, ECS and a Picasso II+ | System 7.5, Mac OS 8.1 |
| Amiga 4000, 68060, graphics card and AGA | System 7.6, Mac OS 8.0 and 8.1 |

The 68020, the 68040 and OCS screens have run in WinUAE only. Details, and which external
video drivers work: [docs/tested.md](docs/tested.md).

## Good to know

- Keep backups of anything you care about.
- With Mac OS 8.0 and older, use Mac disks of up to 4 GB.
- Keep Mac disk images on a PFS3 or SFS partition; on a slow drive with the Fast File
  System the Mac starts very slowly.
- With some network drivers the Mac and the Amiga can't use the network at the same time.

More, with the limits of the synced drawer: [docs/known-issues.md](docs/known-issues.md).

## Building

68k assembler, built with vasm under Linux or WSL: [docs/building.md](docs/building.md).

## Licence and thanks

ISC, see [LICENSE.txt](LICENSE.txt). Copyright (c) 2001 Christian Bauer; the changes since
the 3.11 source release are by Laine Jones, under the same licence. The live disk (used with
his permission) and the control window planned for 3.27 come from Jens Weichert's
ShapeShifter 3.12.
