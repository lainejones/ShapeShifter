# ShapeShifter: what changed

Newest first. The summary of everything since Christian Bauer's 3.11 is in
[docs/features.md](docs/features.md). "Tested" says what had been tried when that
version came out; the current list is [docs/tested.md](docs/tested.md).

## 3.27 (test version of 17 December 2026)

- **Mac disk tools: MacBrowse 1.5** (was 1.3), for the release; the test
  archive holds only the program and its guide. They read HFS+ volumes,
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

## 3.26

- **Live disk.** With the new option "Synced drawer is a live disk"
  (`LIVEDRAWER`, on the CPU page, from 3.27 on Volumes/Disks) the synced drawer is not copied to a Mac
  disk image: the Mac gets the drawer itself as a disk and works in it
  directly. A file saved on the Mac is in the drawer at once, a file put
  there on the Amiga shows up when the Mac next looks. Nothing is copied at
  the start, there is no limit on the number of files, and MacBrowse is not
  needed. `AMIGAFOLDER=<drawer>` as a start argument does the same for any
  drawer. It needs System 7.5 or newer (it is a file system for Apple's File
  System Manager). Resource forks and Finder information are kept in drawers
  `.rsrc` and `.finf` inside each drawer, the way Basilisk II does it.
- This part was written by Jens Weichert for his ShapeShifter 3.12 and is
  used here with his permission under the same ISC licence
  (`src/MacEmulExtFS.asm`, `src/extfs/`). Added here: the setting, a clean
  start after the Mac was restarted, and closing files the Mac left open.
- Tested: System 7.5.3 and Mac OS 8.1 in WinUAE (read, write, copies
  compared byte for byte, an application copied with its resource fork,
  SimpleText opening and saving a file, names with umlauts, a CD image beside
  it, Shut Down), and Mac OS 8.1 on a real Amiga 1200, Amiga 2000 (both
  68030) and Amiga 4000 (68060): a file added on the Amiga while the Mac ran
  appeared on the Mac, copies made on the Mac were identical in the drawer.
  On the Amiga 4000 a drawer of 4,964 items was ready about a minute after
  the start (the synced drawer needs 13 minutes to copy it), the Mac counted
  the same items and bytes as the Amiga, and a folder of 331 files copied on
  the Mac was complete. Not tested: long sessions, games, System 7.5 on real
  hardware, the live disk together with a synced-drawer image.
- Good to know: every file the Mac's Finder copies gets a small file in
  `.finf` and an empty one in `.rsrc`; the Finder's own "Desktop" and
  "DesktopPrinters DB" files appear in the drawer; Amiga icons (`.info`)
  show on the Mac as plain files; names longer than 31 characters are cut
  on the Mac.
- **"Restart" works again.** Since file disks can be ejected (3.20), the
  Mac's "Restart" did not come back to the desktop: on its way down the Mac
  ejects its disks, an eject closes the image file, and the restarted Mac
  found no disk (the disk icon with the question mark). The file disks of
  the settings are now opened again when the Mac restarts. An image that was
  put in by hand while the Mac ran is not: put it in again. Tested with
  System 7.5 and Mac OS 8.1 in WinUAE and with Mac OS 8.1 on an Amiga 1200,
  also with the live disk, which is set up again after the restart. In 3.20
  to 3.25 use Shut Down and start again.

## 3.25

- **Synced drawer, MacBrowse 1.3:** two faults found with a large drawer and
  fixed. A file whose name begins with a space upset the list of what was
  synced, and every file listed after it came back as an unchanged
  "name (Mac)" copy. And a "name (Mac)" conflict copy was taken for the
  Mac's file of the original name at the next sync, which could overwrite
  the copy and delete the original.
- Tested in WinUAE: a 68EC020 with 24-bit addressing and the OCS chipset.
  Tested on an Amiga 1200: AGA screens 720 and 800 wide with MMU refresh,
  and switching the colour depth from the Mac at 640x480.

## 3.24

- "MMU refresh" on a 68030 is no longer switched on at a first start or by
  "Defaults" (3.23 did that with AGA). It can still be switched on by hand;
  settings that exist are not changed.

## 3.23

- **MMU refresh on the 68030.** The option "MMU refresh" (only the parts of
  the Mac screen that changed are redrawn) was limited to the 68040 and
  68060. It now also works on a 68030 with MMU, in two cases:
  - mmu.library runs the MMU (the usual Amiga OS 3.2 setup with the MMU
    libraries). ShapeShifter asks the library for single pages over the Mac
    screen memory while the Mac runs, and gives them back afterwards.
  - The MMU is off. ShapeShifter switches it on with a table of its own
    while the Mac runs, and off again at the end.

  If something else has switched the MMU on without mmu.library, the option
  is used only when the existing table already has single pages; otherwise,
  and on a 68EC030, ShapeShifter falls back to the normal refresh. On a
  first start the option is now on by default with AGA and a usable 68030
  MMU too.
- Tested in WinUAE (A1200, 68030 with MMU at about 25 MHz, Amiga OS
  3.2.3, System 7.5, 16 MB, AGA screen). Time from start to the Finder in
  Mac ticks (1/60 s), mean of two runs:

  | Screen | Refresh | mmu.library | MMU off |
  |---|---|---|---|
  | 256 colours 512x384 | MMU refresh, rate 1 | 712 | 748 |
  | 256 colours 512x384 | MMU refresh, rate 3 | 705 | 729 |
  | 256 colours 512x384 | normal, rate 1 | 1707 | 1750 |
  | 256 colours 512x384 | normal, rate 3 | 1040 | 1073 |
  | 256 colours 512x384 | Savage030Demo | does not start | 654 |
  | 16 colours 512x342 | MMU refresh, rate 1 | 740 | 837 |
  | 16 colours 512x342 | MMU refresh, rate 3 | 708 | 775 |
  | 16 colours 512x342 | normal, rate 1 | not measured | 984 |
  | 16 colours 512x342 | normal, rate 3 | 799 | 812 |
  | 16 colours 512x342 | FastECS | does not start | 616 |

  In every run the picture was correct, About This Macintosh opened and Shut
  Down worked. Also checked: Mac OS 8.1 in a Workbench window (256 colours,
  16 bit Workbench) with mmu.library draws correctly; after quitting, the
  MMU is off again in the second case and mmu.library's table is back to
  what it was in the first; an emulated 68030 without MMU starts with the
  option set and uses the normal refresh.
- Tested on a real Amiga 2000 (68030 accelerator, Amiga OS 3.2.3,
  mmu.library 47.11, ECS, System 7.5 in 16 colours at 512x342). Ticks to
  the Finder: normal refresh 1169 (rate 3) and 1425 (rate 1); MMU refresh
  1043 (rate 3) and 1077 and 1214 (rate 1, two runs). Picture correct,
  About and Shut Down worked, mmu.library's table was back to what it was
  afterwards. The first try there showed no gain: a real 68030 sets the
  "page was written to" marks in memory without updating its data cache, so
  ShapeShifter read old copies and fell back to the normal refresh. It now
  clears the data cache before it reads them. The emulator does not have
  this effect; the table above was measured before that change, and a
  shorter run after it (256 colours at rate 1, the window, a 68030 without
  MMU) gave the same results.
- Not tested: anything but the boot time, real AGA hardware, the "MMU off"
  case on real hardware, a 68030 whose MMU was set up by another program,
  the new first-start default. The emulator does not model chip memory
  speed exactly, so its figures are a guide only.

## 3.22

- **Amiga window in colour.** With the screen type "Amiga window" and 256,
  thousands or millions of colours selected, the Mac now appears in colour
  in a window on a hi- or truecolour Workbench of a graphics card
  (cybergraphics.library; PrismRTG's own one counts). On other screens, and
  with fewer colours selected, the window stays black and white. With MMU
  refresh on, only the lines the Mac changed are redrawn.
- Fixed: with the Amiga mouse pointer (always used in the Amiga window) the
  Mac's pointer stayed in the top left corner under Mac OS 8.1, so every
  click landed there.
- Fixed: under PrismRTG the Amiga window stayed empty. ShapeShifter first
  tried a Picasso96 video window there and got a window that shows nothing.
- Tested on an Amiga 4000 (68060, PrismRTG, 800x600 Workbench in
  truecolour, Mac OS 8.1): the window in black and white, 256, thousands
  and millions of colours, menus by mouse, Shut Down; the window dragged,
  covered by another window and uncovered again; 16 colours selected
  (black and white, as described).
- Tested in WinUAE (A4000 68060, Picasso96 with the 3.6.2 libraries on
  uaegfx, 800x600 Workbench in 16 and in 24 bit): the window in 256,
  thousands and millions of colours, with and without MMU refresh, Shut
  Down by mouse. The same on an emulated 68030 with MMU (16 bit
  Workbench): the window in 256 and in millions of colours with MMU
  refresh, Shut Down.
- The installer of 3.22 was run over an existing installation in WinUAE:
  settings, ROM and Mac disks were kept.
- Not tested: CyberGraphX, the window on a real 68030, speed, a person at
  the mouse (pointer and clicks were scripted).

## 3.21

- New option **Right mouse button double-clicks** (CPU page, tool type and
  argument `RMBDOUBLE`): one right click is a double-click of the Mac's
  single button. Without it the right button is the Option key, as before.
  Tested in WinUAE and on an Amiga 4000 (68060, Mac OS 8.1): a right click
  on a disk icon opens its window.
- New option **Right mouse button is Control** (`RMBCONTROL`): the right
  button is the Control key, so holding it and clicking opens the
  contextual menu of Mac OS 8. Tested in WinUAE and on the Amiga 4000.
- SCSI devices that report themselves as optical memory (type 7:
  magneto-optical drives) are treated like hard disks, so the Mac can
  start from them. 3.11 needed a patch of the program for this. Not tested
  with a real optical drive.
- Tested in WinUAE and on the Amiga 4000 (with PrismNet as the Amiga's
  TCP/IP software): `shifter-slirp.device` from the ShapeShifter 3.12
  archive on Aminet (a SANA-II driver that reaches the network through the
  Amiga's TCP/IP software, no addresses to set) works as the network
  driver of 3.20: Mac OS 8.1 got its address by DHCP and its browser loaded
  a web page.

## 3.20 (since beta 7)

- Tested: a 4-hour Mac OS 8.1 session on a real Amiga 4000 (68060), with
  Finder windows and About This Computer opened every 10 minutes. The Mac
  kept running, Shut Down returned to Workbench, and no Amiga memory was
  lost per session.
- Tested: Disk First Aid (Mac OS 8.1) on a 200 MB Mac disk made with
  Create... on a real Amiga 4000: Verify and Repair find it OK, also after
  the Finder copied 40 MB of files onto it.
- German catalog: the first-start question about the empty Mac disk says
  what happens now (the disk is formatted, install the system on it); a few
  requester and help texts read better, and no German requester is wider
  than a 640-pixel screen.
- Four English requesters (bad settings file, device disk beyond 4 GB or at
  the start of a drive, synced drawer without a free place) rewrapped so they
  fit a 640-pixel screen.
- Tested in WinUAE: Mac OS 8.1 on a 68040 with MMU and FPU, and System 7.5
  on a 68020 without FPU or MMU (Kickstart 3.1): both boot to the Finder,
  open the About window and shut down back to Workbench with all Amiga
  memory returned.

## 3.20 beta 7

- Installer: a new ShapeShifter drawer gets the icon of the unpacked archive
  drawer; its window opens big enough for the icons in it.
- Guides: new section "Using file servers (AppleShare)": which Mac OS and
  which servers work together, how to connect from the Chooser, and when the
  Amiga's TCP/IP software may share the network card. Tested: Mac OS 8.1
  (AppleShare 3.7) connected as guest to a Drobo 5N (Netatalk 3) over TCP/IP
  and copied a file from it unchanged.
- Tested: the installer in Novice mode (it still asks every question, on
  purpose) and in Expert mode, as an update and as a new install.

## 3.20 beta 6

- Mac OS 7.6 with its AppleShare extension crashed the whole Amiga while
  starting (reported on the English Amiga Board; the workaround there was to
  take AppleShare out). Mac software overwrote the address where the Amiga
  keeps the pointer to its operating system, and the next Amiga interrupt went
  astray. ShapeShifter now puts that pointer back before every Amiga
  interrupt, as Christian Bauer's source could already do as a build option.
  Checked in WinUAE and on a real Amiga 4000: beta 5 crashed with this system
  every time, beta 6 starts it with AppleShare and shuts down cleanly.
  The writer is AppleShare's `.AFPTranslator` driver: once per start it clears
  two words through a pointer that is 0 under ShapeShifter. Mac OS 8.1 never
  touches that address.

## 3.20 beta 5

- Installer: the Mac disk tools drawer is always installed, because the synced
  drawer needs MacBrowse from it. In beta 4, answering "No" to the tools
  question left it out and the synced drawer then failed with "could not be
  made ready". The question is now only whether MacMount goes into `C:` and
  its handler into `L:`.
- Installer: after an update the last page says that settings, ROM and Mac
  disks are as they were.
- The four icons in the unpacked drawer no longer overlap.
- The program is unchanged apart from its version.

If you installed beta 4 and said "No" to the Mac disk tools: run the beta 5
installer over it, or copy the `MacDiskTools` drawer from the archive into your
ShapeShifter drawer.

## 3.20 beta 4

- **Synced drawer** (Volumes/Disks page): name an AmigaDOS drawer there and
  the Mac gets it as a disk named "Amiga". Before the Mac starts, the drawer's
  files are put on that disk; after the Mac has shut down, new and changed
  files come back to the drawer and what was deleted on the Mac is deleted
  there. Details and limits are in
  [docs/known-issues.md](docs/known-issues.md).
- The Mac disk tools are MacBrowse 1.2, which does the syncing (`SYNCIN`,
  `SYNCOUT`) and can create an empty Mac disk image (`CREATE`).

## 3.20 beta 3

- A device disk may lie beyond the first 4 GB of its drive: ShapeShifter uses
  the drive's 64-bit commands (New Style Device or TD64) there. A Mac
  partition no longer has to sit at the start of a large drive. Device disks
  within the first 4 GB are read and written as before.
- Mac disks larger than 4 GB: the Mac's 64-bit read and write requests are
  understood, and **Format...** makes Mac disks of up to 64 GB. Writing past
  4 GB needs Mac OS 8.1 (see [known issues](docs/known-issues.md)).
- On a Mac disk of 2 to 4 GB, reads and writes past 2 GB were refused. Fixed.
- A device disk that starts at the beginning of a drive with an Amiga
  partition table is left out, with a message, before the Mac starts: the Mac
  would take the whole drive for one unreadable disk and offer to erase it.
- The About text names the continuation in all languages.

## 3.20 beta 2

- Settings are saved through a temporary file: a full disk or a failed write
  leaves the old settings as they were.
- **Format...** on a drive with an Amiga partition table: a range typed by hand
  must lie inside one mounted partition, and an Amiga file system on the range
  is switched off while the Mac disk is written.
- **Format...** from sector 1 to 15 of such a drive is refused as well.
- A device disk set to the whole drive on a drive larger than 4 GB gets a
  message before the Mac starts.
- Opening a file that is not a settings file no longer leaves its name as the
  settings file to save to.
- A Mac start with SCSI switched on for IDs without a drive takes seconds
  instead of minutes.
- ReserveLow: on an Amiga where it cannot work it lets the Startup-Sequence go
  on; a fix for boards that are configured into low memory.
- Installer: an update keeps the program icon and its tooltypes; it stops when
  asked to install onto the drawer it runs from; Novice mode asks its
  questions; a low-memory tool named in a commented-out line no longer counts.
- Smaller fixes in the settings window and the network task.
