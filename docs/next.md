# Coming in 3.27 (not released yet)

**The current version is 3.26. Nothing on this page is in it.** This is what is in the source for
the next version, and it can still change.

There is a [test version](https://github.com/lainejones/ShapeShifter/releases/tag/v3.27-test)
from 17 December 2026 for those who want to try it. It holds only the program and its guide, not
the newer Mac disk tools, and goes over an installed 3.20 or newer.

- **Mac disk tools: MacBrowse 1.5** (was 1.3). They read HFS+ volumes,
  compressed Disk Copy 6 images and Mac CDs straight from the CD drive
  (read-only). The MacBrowse window can open a CD drive, mount the disk it
  shows, copy out several marked files and take files dropped on it, and
  copies out as AppleDouble by default. MacMount finds MacHFS-Handler in its
  own drawer when it is not in `L:`.

- **Control window.** While the Mac runs, a small window "ShapeShifter" sits
  in the lower right corner of the Workbench with "Insert disk image..." and
  "Quit ShapeShifter". The first puts an image into an empty file disk place,
  as dropping it on the "Mac disk" icon does, which cannot be done while the
  Mac's own screen is in front; it is ghosted while all four places hold a
  disk. The second stops the Mac without shutting it down, after a question,
  like Control-Shift-Alt-Esc. Written by Jens Weichert for his ShapeShifter
  3.12 and changed here from his CD-image drive to the file disk places.
- Tested with Mac OS 8.1 on an Amiga 1200 (68030, the Mac on its own AGA
  screen), an Amiga 2000 (68030, Picasso II+ Workbench) and an Amiga 4000
  (68060, PrismRTG Workbench): images put in through the window appeared on
  the Mac desktop, the button was ghosted with all four places in use and
  came back after an eject on the Mac, Cancel in the question kept the Mac
  running, and the window went with ShapeShifter. Quit itself was tried on
  the Amiga 1200, a Mac restart with the window open on the Amiga 2000.
- **Right mouse button is Command + click** (start option `RMBCOMMAND`, on the
  Miscellaneous page): the right button holds the Command key and presses the Mac's
  button until it is released, for games that use Command-click as a second
  mouse button. Asked for by pawelek68k-switch (issue 2).
- **Fixed: the whole Amiga could stop** when a Mac program read from a file
  disk with the Mac's interrupts switched off, as some games do at their
  start. In every version since 3.20; 3.11 did not have it.
- **Fixed: "error of type 12"** when a program opened the Mac's built-in sound
  input, which the same kind of games do for their CD sound.
- The options for the right mouse button moved from the CPU page to
  Miscellaneous, next to the other mouse setting, and "Synced drawer is a
  live disk" to Volumes/Disks. Saved settings and start options are the same.
- **MUI settings window.** When a muimaster.library is installed, the
  settings window is now an MUI window with the same pages and actions as
  before (Create..., Format..., Choose..., Search, AHI mode, configurations,
  the Project menu), plus help bubbles over every setting, a window that can
  be resized, and disk images dropped on it going into the first empty file
  disk place. It is written against the MUI interface and built and tested
  with [Zune68](https://github.com/reinauer/zune68), the open source MUI
  replacement, so it also runs with OpenMUI and with MUI itself. Without
  the library, or with the new start option `NOMUI`, the GadTools window
  opens as before.
