# What is new since ShapeShifter 3.11

Version by version: [CHANGELOG.md](../CHANGELOG.md).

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
- Or as a **live disk** (3.26): the Mac works in the drawer itself, nothing is
  copied, and files added on the Amiga show up while the Mac runs. Needs System
  7.5 or newer. Written by Jens Weichert for his ShapeShifter 3.12.
- Device disks may be a whole drive, may lie anywhere on a large drive and may
  be larger than 4 GB, when the drive's driver knows the 64-bit commands (NSD
  or TD64). Without them a disk beyond the first 4 GB of its drive is refused
  (3.11 wrote over the start of the drive instead).

**Video**
- Thousands of colours on 16-bit RTG screens; PrismRTG support.
- The Mac can switch colour depth itself (DEPTHSWITCH).
- The Mac in a colour window on a hi- or truecolour Workbench (3.22).
- MMU refresh, which redraws only what changed, on a 68030 with MMU too (3.23).

**Mouse**
- The right button can be a double-click or the Control key (3.21), or
  Command + click (3.27 test).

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
