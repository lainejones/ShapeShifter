**
** MacEmulMUIGlue.asm - C calling convention for the routines the MUI settings
** window (src/mui/settings.c) uses, and its entry from DoSettings.
**
** C functions (gcc): arguments on the stack, result in d0, d2-d7/a2-a6 kept.
** The assembler routines take registers and keep what they like; every stub
** saves everything but d0.
**

		INCLUDE	"exec/types.i"
		INCLUDE	"exec/macros.i"
		INCLUDE	"dos/dos.i"
		INCLUDE	"exec/tasks.i"
		INCLUDE	"exec/memory.i"
		INCLUDE	"macros.i"

		XDEF	_SS_GetString
		XDEF	_SS_SaveThePrefs
		XDEF	_SS_SuggestDefaults
		XDEF	_SS_RequestDID
		XDEF	_SS_CPUInfo
		XDEF	_SS_CreateEmptyDisk
		XDEF	_SS_FormatDevDisk
		XDEF	_SS_GetPartName
		XDEF	_SS_SearchFloppys
		XDEF	_SS_ScanConfigs
		XDEF	_SS_LoadConfig
		XDEF	_SS_SaveConfigAs
		XDEF	_SS_OpenPrefsAs
		XDEF	_SS_About
		XDEF	MUISettingsEntry

		XREF	GetString		;Strings.o
		XREF	TheLocale
		XREF	SaveThePrefs		;MacEmulPrefs.asm
		XREF	RequestDID
		XREF	DIDPrefsTab1
		XREF	DIDPrefsTab2
		XREF	CreateEmptyDisk
		XREF	DoGetPartName
		XREF	PartPrefsTab1
		XREF	PartPrefsTab2
		XREF	LoadConfig
		XREF	SaveConfigAs
		XREF	OpenThePrefsAs
		XREF	DoAbout
		XREF	PrefsName
		XREF	SuggestDefaults		;MacEmulSetup.asm
		XREF	MakeCPUInfo		;MacEmulTabs.asm
		XREF	CPUInfoBuf
		XREF	ScanConfigs
		XREF	CfgPath
		XREF	CfgPathBuf
		XREF	CfgCount
		XREF	CfgActive
		XREF	CfgDirName
		XREF	CfgKeepName
		XREF	FormatDevDisk		;MacEmulHFS.asm
		XREF	SearchFloppys		;MacEmulADD.asm
		XREF	_MUI_Settings		;src/mui/settings.c

		SECTION	"CODE",CODE

SAVEALL		MACRO
		movem.l	d1-d7/a0-a6,-(sp)
		ENDM
RESTALL		MACRO
		movem.l	(sp)+,d1-d7/a0-a6
		ENDM
ARG1		= 14*4+4
ARG2		= ARG1+4
ARG3		= ARG1+8
ARG4		= ARG1+12

; STRPTR SS_GetString(LONG id): catalog text, or the built-in English one
_SS_GetString	SAVEALL
		move.l	ARG1(sp),d0
		lea	TheLocale,a0
		jsr	GetString
		RESTALL
		rts

; LONG SS_SaveThePrefs(void): write the settings file. d0 = 0: failed (the
; routine has said so)
_SS_SaveThePrefs SAVEALL
		jsr	SaveThePrefs
		RESTALL
		rts

; void SS_SuggestDefaults(void): ChooseDefaults and the summary requester
_SS_SuggestDefaults SAVEALL
		jsr	SuggestDefaults
		RESTALL
		rts

; LONG SS_RequestDID(LONG monitor): screen mode requester for monitor 1 or 2;
; sets DisplayID, overscan, size and depth of that monitor. d0 = 0: cancelled
_SS_RequestDID	SAVEALL
		lea	DIDPrefsTab1,a5
		move.w	ARG1+2(sp),d1
		cmp.w	#2,d1
		bne	1$
		lea	DIDPrefsTab2,a5
		move.w	VideoType2,d0
		bra	2$
1$		move.w	VideoType1,d0
2$		jsr	RequestDID
		RESTALL
		rts

; STRPTR SS_CPUInfo(void): "68030, FPU, MMU" for the CPU page
_SS_CPUInfo	SAVEALL
		jsr	MakeCPUInfo
		RESTALL
		move.l	#CPUInfoBuf,d0
		rts

; LONG SS_CreateEmptyDisk(STRPTR path, ULONG bytes): a new, formatted Mac disk
; image. d0 = 0: failed (the file is deleted again)
_SS_CreateEmptyDisk SAVEALL
		move.l	ARG1(sp),d1
		move.l	ARG2(sp),d2
		jsr	CreateEmptyDisk
		RESTALL
		rts

; void SS_FormatDevDisk(STRPTR device, ULONG unit, ULONG start, ULONG sectors):
; asks first, formats a device disk as an empty Mac disk
_SS_FormatDevDisk SAVEALL
		move.l	ARG1(sp),a0
		move.l	ARG2(sp),d0
		move.l	ARG3(sp),d1
		move.l	ARG4(sp),d2
		jsr	FormatDevDisk
		RESTALL
		rts

; void SS_GetPartName(LONG n): a partition for device disk 1 or 2 (requester);
; sets ADDName, ADDUnit, ADDStartSector, ADDSectors, ADDMaxTransfer
_SS_GetPartName	SAVEALL
		lea	PartPrefsTab1,a5
		cmp.l	#2,ARG1(sp)
		bne	1$
		lea	PartPrefsTab2,a5
1$		moveq	#0,d4			;(gadget offsets: not used without the GadTools window)
		jsr	DoGetPartName
		RESTALL
		rts

; void SS_SearchFloppys(void): Floppy1/2 from the drives that answer
_SS_SearchFloppys SAVEALL
		jsr	SearchFloppys
		RESTALL
		rts

; LONG SS_ScanConfigs(void): the list of configurations (CfgLabelPtr,
; CfgActive); d0 = how many
_SS_ScanConfigs	SAVEALL
		jsr	ScanConfigs
		RESTALL
		moveq	#0,d0
		move.w	CfgCount,d0
		rts

; void SS_LoadConfig(LONG n): load configuration n of the list
_SS_LoadConfig	SAVEALL
		move.l	ARG1(sp),d0
		move.w	d0,CfgActive
		jsr	CfgPath
		lea	CfgPathBuf,a0
		lea	PrefsName,a1
1$		move.b	(a0)+,(a1)+
		bne	1$
		jsr	LoadConfig
		RESTALL
		rts

; LONG SS_SaveConfigAs(void): as "Save as..." of the GadTools window: the
; Configurations drawer is made if needed, the name in use comes back after a
; cancel, the list is read again. d0 = 0: cancelled or not saved
_SS_SaveConfigAs SAVEALL
		move.l	_DOSBase,a6
		move.l	#CfgDirName,d1
		moveq	#ACCESS_READ,d2
		JSRLIB	Lock
		tst.l	d0
		bne	1$
		move.l	#CfgDirName,d1
		JSRLIB	CreateDir
		tst.l	d0
		beq	2$
1$		move.l	d0,d1
		JSRLIB	UnLock
2$		lea	PrefsName,a0
		lea	CfgKeepName,a1
3$		move.b	(a0)+,(a1)+
		bne	3$
		jsr	SaveConfigAs
		move.l	d0,d7
		bne	5$
		lea	CfgKeepName,a0
		lea	PrefsName,a1
4$		move.b	(a0)+,(a1)+
		bne	4$
5$		jsr	ScanConfigs
		move.l	d7,d0
		RESTALL
		rts

; void SS_OpenPrefsAs(void): menu "Open...": a settings file (requester)
_SS_OpenPrefsAs	SAVEALL
		jsr	OpenThePrefsAs
		RESTALL
		rts

; void SS_About(void)
_SS_About	SAVEALL
		jsr	DoAbout
		RESTALL
		rts

; From DoSettings (registers free): d0 = the result of the MUI window,
; -2 when it cannot be used (no muimaster.library, the window did not open).
; MUI needs more stack than a CLI start gives (4 KB by default): with less
; than MUISTACK free, the window runs on a stack of its own (StackSwap).
MUISTACK	= 32768
MUISettingsEntry SAVEALL
		move.l	4.w,a6
		sub.l	a1,a1
		JSRLIB	FindTask
		move.l	d0,a0
		move.l	sp,d0
		sub.l	TC_SPLOWER(a0),d0
		cmp.l	#MUISTACK,d0
		bhs	1$
		move.l	#MUISTACK,d0
		moveq	#MEMF_PUBLIC,d1
		JSRLIB	AllocVec
		move.l	d0,a2
		tst.l	d0
		beq	1$			;(then as it is)
		lea	MUIStackSwap,a0
		move.l	d0,stk_Lower(a0)
		add.l	#MUISTACK,d0
		move.l	d0,stk_Upper(a0)
		move.l	d0,stk_Pointer(a0)
		JSRLIB	StackSwap
		jsr	_MUI_Settings		;(keeps d2-d7/a2-a6)
		move.l	d0,d7
		lea	MUIStackSwap,a0
		JSRLIB	StackSwap
		move.l	a2,a1
		JSRLIB	FreeVec
		move.l	d7,d0
		RESTALL
		rts
1$		jsr	_MUI_Settings
		RESTALL
		rts

		SECTION	"BSS",BSS
MUIStackSwap	ds.b	StackSwapStruct_SIZEOF

		END
