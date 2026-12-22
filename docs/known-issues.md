# Known issues

## Not tested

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

## Synced drawer: how it behaves

- It is not live (the live disk is: switch on "Synced drawer is a live disk",
  System 7.5 or newer). Files you add to the drawer on the Amiga while the Mac runs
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
  are fixed in 3.25 (see the [changelog](../CHANGELOG.md)): a file whose name begins with a
  space made unchanged files come back a second time as "name (Mac)"; and
  after a file was changed on both sides, the next start and shut down could
  overwrite the "name (Mac)" copy and delete the file itself.

## Seen

- In 3.20 to 3.26 the whole Amiga can stop when a Mac program reads from a file
  disk with the Mac's interrupts switched off, as some games do at their start,
  and a program that opens the Mac's sound input can end with "error of type 12".
  Both are fixed for [3.27](next.md), which is not released yet.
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
  3.11 still work (see [tested.md](tested.md) for the video drivers tried). An Amiga whose only fast memory is on Zorro cards still
  needs PrepareEmul from there, because ReserveLow cannot work on it.
