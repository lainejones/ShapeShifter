# ShapeShifter 3.26

ShapeShifter is Christian Bauer's Macintosh II emulator for the Amiga. It runs
System 7 to Mac OS 8.1 as an ordinary AmigaOS task, with Mac code executing
directly on the Amiga's 68020-68060.

This repository starts from the ShapeShifter 3.11 source that Christian Bauer
released under the ISC licence, and adds fixes and features. Version 3.26 is
continued by Laine Jones. It is **not** Christian Bauer's release; please do not
send him bug reports for it, report them here.

**Status: 3.26, released 2 December 2026.** It has run on three real Amigas and in WinUAE. See
[Tested](#tested) and [Known issues](#known-issues) before trusting it with anything you care about.

## What is new since 3.11

**Getting started**
- An installer (Commodore Installer script) and a first-start setup that finds
  the ROM, picks a screen and memory for the Amiga and creates an empty Mac disk.
- One settings window with tabs instead of nine windows, a line of help for the
  gadget under the mouse, named configurations, a **Defaults** button, and an
  **Advanced** switch: without it only the four everyday pages are shown.
- Checks before the Mac starts, in plain words: missing disk image, no disk at
  all, too little memory, a screen mode that does not exist, ROM in chip
  memory, 68060 under UAE without NOCOPYBACK.

**Disks**
- Four file disks, removable: eject on the Mac, insert by dropping an image.
- CD and hard disk images as file disks: raw `.bin`/`.cue` (with the audio
  track table), Toast/`.cdr`/hybrid `.iso` with an Apple partition map, and
  DiskCopy 4.2 floppy images. The Mac boots from them.
- Empty Mac disks are formatted by ShapeShifter itself in seconds (Create...,
  and Format... for device disks) instead of the Mac's Initialise.
- A **synced drawer**: an AmigaDOS drawer shows up on the Mac desktop as a disk
  named "Amiga". It is brought up to date when the Mac starts, and what the
  Mac changed goes back to the drawer when the Mac shuts down.
- Device disks may be a whole drive, may lie anywhere on a large drive and may
  be larger than 4 GB, when the drive's driver knows the 64-bit commands (NSD
  or TD64). Without them a disk beyond the first 4 GB of its drive is refused
  (3.11 wrote over the start of the drive instead).

**Video**
- Thousands of colours on 16-bit RTG screens; PrismRTG support.
- The Mac can switch colour depth itself (DEPTHSWITCH).

**Fixes**
- Mac OS 8.1 on a 68060 (its second Process Manager was not patched).
- The Mac OS 8.1 Setup Assistant froze (LocalTalk waiting for a serial chip
  that is not there).
- A program that disposes a handle twice could free a whole block of master
  pointers and crash the Mac; such a DisposeHandle is now refused.
- "Unimplemented trap" at boot with MacsBug; Ethernet packets 4 bytes short;
  minutes of grey screen with SCSI on for IDs without a drive; floppy close
  through mfm.device; and about two dozen defects from a source
  review.
- Settings are saved through a temporary file, so a failed write keeps the old
  ones; **Format...** checks the Amiga partitions on the drive first.

**Alongside**
- `ReserveLow`: keeps the lowest memory free for ShapeShifter, replacing
  PrepareEmul (no longer in the archive). Holding the left mouse button at
  start or reset skips it.
- The Mac disk tools from the MacBrowse project: `MacBrowse`, `MacMount` and
  `L:MacHFS-Handler` read and write Mac HFS disk images from the Amiga side,
  and read HFS+ and compressed Disk Copy 6 images and Mac CDs in the Amiga's
  CD drive.

## After 3.26 (not released yet)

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

## New in 3.26

- **Live disk.** With the new option "Synced drawer is a live disk"
  (`LIVEDRAWER`, on the CPU page) the synced drawer is not copied to a Mac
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

## New in 3.25

- **Synced drawer, MacBrowse 1.3:** two faults found with a large drawer and
  fixed. A file whose name begins with a space upset the list of what was
  synced, and every file listed after it came back as an unchanged
  "name (Mac)" copy. And a "name (Mac)" conflict copy was taken for the
  Mac's file of the original name at the next sync, which could overwrite
  the copy and delete the original.
- Tested in WinUAE: a 68EC020 with 24-bit addressing and the OCS chipset.
  Tested on an Amiga 1200: AGA screens 720 and 800 wide with MMU refresh,
  and switching the colour depth from the Mac at 640x480.

## New in 3.24

- "MMU refresh" on a 68030 is no longer switched on at a first start or by
  "Defaults" (3.23 did that with AGA). It can still be switched on by hand;
  settings that exist are not changed.

## New in 3.23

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

## New in 3.22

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

## New in 3.21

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

## New in 3.20 (since beta 7)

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

## New in beta 7

- Installer: a new ShapeShifter drawer gets the icon of the unpacked archive
  drawer; its window opens big enough for the icons in it.
- Guides: new section "Using file servers (AppleShare)": which Mac OS and
  which servers work together, how to connect from the Chooser, and when the
  Amiga's TCP/IP software may share the network card. Tested: Mac OS 8.1
  (AppleShare 3.7) connected as guest to a Drobo 5N (Netatalk 3) over TCP/IP
  and copied a file from it unchanged.
- Tested: the installer in Novice mode (it still asks every question, on
  purpose) and in Expert mode, as an update and as a new install.

## New in beta 6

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

## New in beta 5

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

## New in beta 4

- **Synced drawer** (Volumes/Disks page): name an AmigaDOS drawer there and
  the Mac gets it as a disk named "Amiga". Before the Mac starts, the drawer's
  files are put on that disk; after the Mac has shut down, new and changed
  files come back to the drawer and what was deleted on the Mac is deleted
  there. Details and limits are under "Using it" below.
- The Mac disk tools are MacBrowse 1.3, which does the syncing (`SYNCIN`,
  `SYNCOUT`) and can create an empty Mac disk image (`CREATE`).

## New in beta 3

- A device disk may lie beyond the first 4 GB of its drive: ShapeShifter uses
  the drive's 64-bit commands (New Style Device or TD64) there. A Mac
  partition no longer has to sit at the start of a large drive. Device disks
  within the first 4 GB are read and written as before.
- Mac disks larger than 4 GB: the Mac's 64-bit read and write requests are
  understood, and **Format...** makes Mac disks of up to 64 GB. Writing past
  4 GB needs Mac OS 8.1 (see Known issues).
- On a Mac disk of 2 to 4 GB, reads and writes past 2 GB were refused. Fixed.
- A device disk that starts at the beginning of a drive with an Amiga
  partition table is left out, with a message, before the Mac starts: the Mac
  would take the whole drive for one unreadable disk and offer to erase it.
- The About text names the continuation in all languages.

## New in beta 2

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

## Using it

Unpack `ShapeShifter-3.26.lha` on the Amiga and double-click
`Install_ShapeShifter`. The manual is `ShapeShifter.guide` (English) and
`ShapeShifter_DE.guide` (German); start with **Quick start**. You need a Macintosh
ROM file from a Mac you own and a Macintosh system to install; neither is part
of this project.

## Building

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

## Tested

| Machine | What ran |
|---|---|
| Amiga 1200, 68030 + 68882, Kickstart 3.2.3, AGA | Mac OS 8.0 and 8.1, Marathon with sound (Paula, heard), POV-Ray, device disk on SCSI, installer, ReserveLow |
| Amiga 4000, 68060, Kickstart 3.2.3, RTG card and AGA | System 7.6 with AppleShare, Mac OS 8.0 and 8.1, AppleShare to a file server (8.1), a 4-hour Mac OS 8.1 session, sound through AHI (recorded to a file), TCP/IP, ReserveLow |
| The same Amiga 4000, Kickstart 3.1, AGA | Mac OS 8.1, POV-Ray |
| Amiga 2000, 68030 accelerator (no FPU), Kickstart 3.2.3, ECS and a Picasso II+ | System 7.5 in 2, 4 and 16 colours on the ECS screen; System 7.5 and Mac OS 8.1 in 256 and thousands of colours on the graphics card; sound (Paula, heard); TCP/IP with DHCP through a SANA-II driver shared with the Amiga's own stack; installer, ReserveLow, Mac disk tools |
| WinUAE A1200 68030, Kickstart 3.1 and 3.2.3 | System 7.5 and 7.6, Mac OS 8.0 and 8.1, installer |
| WinUAE A4000 68060, Kickstart 3.2.3 | Mac OS 8.0 and 8.1 |
| WinUAE A1200 68040 with MMU and FPU, Kickstart 3.1 | Mac OS 8.1 |
| WinUAE A1200 68020 (no FPU, no MMU), Kickstart 3.1 | System 7.5 |
| WinUAE A1200 68EC020 (24-bit addressing, 8 MB Zorro II memory), Kickstart 3.2.3 | System 7.5 with 4 MB, 256 colours |
| WinUAE A2000 68030 with the OCS chipset, Kickstart 3.2.3 | System 7.5 in 2 and 16 colours |
| WinUAE A4000 68060, Kickstart 3.2.3, RTG card with PrismRTG and with Picasso96 3.6.2 | Mac OS 8.1 through the external video drivers MuEVD 47.2 and CardTrickEVD 1.2 |

**External video drivers.** MuEVD 47.2 and CardTrickEVD 1.2 (with its patch
for 3.11) run Mac OS 8.1 on a 256-colour screen of the graphics card, under
PrismRTG and under Picasso96 3.6.2. CardTrickEVD was tested both with a
direct display and with MMU refresh. Two things to know:
- CardTrickEVD's blitter acceleration stays off with 3.20: its patch looks
  for ShapeShifter 3.11. The display works, without acceleration.
- Under Picasso96 3.6.2, CardTrickEVD's direct display needs the option
  `NOREMAP` in `ENVARC:CardTrickEVD.config`; without it CardTrickEVD stops
  with "Could not remap direct display". ShapeShifter 3.11 does the same.

On an AGA screen (640x480, 256 colours, same emulated 68060) Mac OS 8.1 also
runs through MuEVD 47.2, the Savage040-060 2.41 demo drivers, AGABoost 0.94
and AmigaAGA-EVD 1.2. TurboEVD 2.0 does not start there: it reports "MMU
tables incompatible" with mmu.library 47, under ShapeShifter 3.11 as well.
None of these runs measured speed.

WinnerEVD 1.2 (the Mac in a window, in colour) does not start with 3.21: it
reports "Unsupported ShapeShifter version". It changes ShapeShifter's code
in memory and knows versions 3.2 to 3.10 only. PippinEVD 1.1 needs a
graphics card with a hardware video window and was not run.

More of the old drivers were run once after 3.21, in WinUAE (A4000,
Kickstart 3.2.3, Mac OS 8.1, 640x480):

- Savage060Demo (68060, AGA, 256 colours) and AGABoost 0.94 for the
  68EC030 (68030, AGA, 256 colours) work.
- P96_TurboSVD 1.4 works in 256 colours under Picasso96 3.6.2. In thousands
  and millions of colours it reports "Can not open emulation screen" on the
  emulated card, under ShapeShifter 3.11 as well.
- CyberWB 1.0 (an alpha for ShapeShifter 3.5, the Mac in a window in 256
  colours) opens a window that stays grey and does not end with the Mac,
  under 3.11 as well. The built-in colour window replaces it.
- Savage030Demo 1.3 (68030, AGA, 256 colours, 512x384) and FastECS 1.2
  (68030, 16 colours, 512x342) want the 68030's MMU for themselves. On a
  system where mmu.library has switched the MMU on (the usual Amiga OS 3.2
  setup with the MMU libraries) they do not start: Savage030Demo reports
  "The MMU is already in use", FastECS that the screen cannot be created,
  under 3.11 as well. FastECS did the same on a real Amiga 2000 with a
  68030. Started on the emulated 68030 without the CPU and MMU libraries,
  both work. The built-in screens need no such change, and from 3.23
  on "MMU refresh" gives them nearly the same speed on a 68030.

## Known issues

**Not tested**
- 68020 and 68040 processors, the 68EC020 with its 24-bit address space and
  OCS screens on real hardware (all tested in WinUAE only), the DraCo.
- CD music on real hardware.
- Drivers that know TD64 but are not New Style Devices. The 64-bit commands
  were tested with New Style Devices only: in WinUAE, and on a real Amiga 4000
  with a 32 GB CompactFlash card on the built-in IDE port (Mac disks of 1.9,
  3 and 5.7 GB beyond the card's first 4 GB, formatted, mounted and written
  under Mac OS 8.1, also past the 2 GB point of the 3 GB disk and past the
  4 GB point of the 5.7 GB disk; copied files compared sector by sector).
- ReserveLow's left mouse button with a real button on anything but the
  Amiga 4000, and a cold start of ReserveLow under Kickstart 3.1 on real
  hardware.

**Synced drawer: how it behaves**
- It is not live. Files you add to the drawer on the Amiga while the Mac runs
  appear on the Mac at its next start; what the Mac changes reaches the
  drawer when the Mac is shut down (not on Restart).
- A file changed on both sides is kept twice: the Mac's version appears in
  the drawer as "name (Mac)". A file deleted on one side but changed on the
  other is kept.
- Mac files with a resource fork, or with a type the name does not give, come
  back with a second file "._name" beside them. Leave it there: it is what
  makes the file complete on the Mac again.
- Not carried over: Amiga icons (.info), AmigaDOS names longer than 31
  characters, and the Mac's invisible items. A drawer may hold up to 2 GB.
- The disk is the file `SyncedDrawer.hfv` beside ShapeShifter and uses one of
  the four file disk places; one has to be empty. It needs `MacBrowse` in the
  `MacDiskTools` drawer beside ShapeShifter, or in the command path.
- Tested on an Amiga 4000 with Mac OS 8.1: a small drawer both ways over two
  Mac sessions, and a drawer of 4,509 files in 470 drawers (508 MB): 13
  minutes to put it on the Mac disk, a folder of 324 files duplicated on the
  Mac came back complete.
- A drawer can hold about 4,000 files and drawers together: the catalog of
  the Mac disk that MacBrowse makes has a fixed size. Beyond that the start
  stops with a message.
- With MacBrowse 1.2 (the one in 3.20 to 3.24) two things went wrong; both
  are fixed in 3.25 (see "New in 3.25"): a file whose name begins with a
  space made unchanged files come back a second time as "name (Mac)"; and
  after a file was changed on both sides, the next start and shut down could
  overwrite the "name (Mac)" copy and delete the file itself.

**Seen**
- On an AGA screen whose width is not a multiple of 64 (720 or 800, for one)
  depth switching offers only the depth the screen was opened in: the Mac's
  Monitors control panel lists one entry. MMU refresh works on such screens
  (tested on an Amiga 1200 with 720x540 and 800x600 in 256 colours).
- Mac OS 8.0 does not write past the first 4 GB of a Mac disk: a copy that
  would land there ends with error -127 and nothing is written. Mac OS 8.1
  does. Use Mac disks of up to 4 GB with Mac OS 8.0 and older.
- A Mac system whose TCP/IP is set to load at start-up (TCP/IP control panel,
  Options) stalled in the Finder when no network device was set in
  ShapeShifter. Seen on one Amiga with Mac OS 8.1. Set a network device, or
  leave "Load only when needed" ticked on the Mac.
- A Mac disk image on a Fast File System partition of a slow drive makes the
  Mac start extremely slowly. ShapeShifter measures this and warns; use a
  PFS3 or SFS partition, or a device disk.
- A settings file from 3.11 may name a screen mode that no longer exists.
  ShapeShifter says so and opens the settings.
- Each SCSI ID that is switched on but has no drive adds a few seconds of
  grey screen before the Mac starts (3.11 took minutes). Switch unused IDs
  off on the SCSI tab.
- Some network drivers hand each incoming packet to one program only
  (ZZ9000Net.device does). With such a driver the Mac and the Amiga's own
  TCP/IP stack cannot use the network at the same time: while the Mac's
  TCP/IP is active the Amiga side stops answering, and it comes back when
  the Mac is shut down. Stop the Amiga's stack before you use the network
  on the Mac.
- The extras of the 3.11 archive (PrepareEmul, SaveROM, KickShifter,
  Mac-Handler, the external video drivers) are not in this archive; those of
  3.11 still work (see [Tested](#tested) for the video drivers tried). An Amiga whose only fast memory is on Zorro cards still
  needs PrepareEmul from there, because ReserveLow cannot work on it.

## Licence

ISC, see `LICENSE.txt`. Copyright (c) 2001 Christian Bauer; the changes since the
3.11 source release are by Laine Jones, under the same licence.
