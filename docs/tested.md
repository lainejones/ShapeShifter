# What ShapeShifter was tested on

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

## External video drivers

MuEVD 47.2 and CardTrickEVD 1.2 (with its patch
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
