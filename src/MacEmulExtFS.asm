**
** Macintosh IIci-Emulator - ExtFS: Amiga-Ordner als Mac-Laufwerk
** ===============================================================
**
** ShapeShifter 3.12
**
** Verbindung zwischen Mac OS / ShapeShifter und dem C-Teil
** (src/extfs/extfs_mac.c, extfs_dos.c):
**  - Pascal-Einsprünge für den File System Manager (Comm- und HFS-Proc)
**  - Mac-Traps und FSM-Hilfsfunktionen mit C-Aufrufkonvention (vbcc:
**    Argumente als LONG auf dem Stack, Ergebnis in d0)
**  - Aufträge an den ExtFS-Hilfsprozess (Mac-Kontext, wie CDImageRead)
**  - Start/Stop und Installation aus dem übrigen ShapeShifter-Code
**
** Mac-Pascal-Code darf d0-d2/a0-a1 verändern, vbcc erwartet d2-d7/a2-a6
** unverändert: die Stubs retten daher d2-d7/a2-a6.
**

		INCLUDE	"exec/types.i"
		INCLUDE	"exec/macros.i"
		INCLUDE	"macros.i"

		XDEF	_ExtFSCommEntry
		XDEF	_ExtFSHFSEntry
		XDEF	_ExtFSDosCall
		XDEF	_Mac_Gestalt
		XDEF	_Mac_AddDrive
		XDEF	_Mac_FSMDispatch
		XDEF	_Mac_HFSDispatch
		XDEF	_Mac_PostEvent
		XDEF	_UT_AllocateVCB
		XDEF	_UT_AddNewVCB
		XDEF	_UT_DisposeVCB
		XDEF	_UT_DetermineVol
		XDEF	_UT_ResolveWDCB
		XDEF	_UT_GetDefaultVol
		XDEF	_UT_SetDefaultVol
		XDEF	_UT_CheckWDRefNum
		XDEF	_UT_ParsePathname
		XDEF	_UT_GetPathComponentName
		XDEF	_UT_AllocateFCB
		XDEF	_UT_ReleaseFCB
		XDEF	_UT_IndexFCB
		XDEF	_UT_ResolveFCB
		XDEF	_UT_AllocateWDCB
		XDEF	_UT_ReleaseWDCB
		XDEF	_UT_AdjustEOF
		XDEF	StartExtFS
		XDEF	StopExtFS
		XDEF	InstallExtFS

		XREF	_ExtFS_Comm		;extfs_mac.c
		XREF	_ExtFS_HFS
		XREF	_ExtFS_Install
		XREF	_ExtFS_Start		;extfs_dos.c
		XREF	_ExtFS_Stop
		XREF	_ExtFSHelperTask
		XREF	_ExtFSReqSet
		XREF	_ExtFSDoneSet
		XREF	ExtFolderArg		;MacEmul.asm
		XREF	SharedDrawer
		XREF	LiveDrawer
		XREF	_ExecBase

		SECTION	"CODE",CODE

SAVEREGS	MACRO
		movem.l	d2-d7/a2-a6,-(sp)
		ENDM
RESTREGS	MACRO
		movem.l	(sp)+,d2-d7/a2-a6
		ENDM
REGSIZE		= 44			;Größe von d2-d7/a2-a6 auf dem Stack
ARG1		= REGSIZE+4		;Erstes C-Argument nach SAVEREGS
ARG2		= REGSIZE+8
ARG3		= REGSIZE+12
ARG4		= REGSIZE+16
ARG5		= REGSIZE+20


**
** Pascal-Einsprünge für den FSM
**

; FUNCTION CommProc(message: INTEGER; paramBlock: Ptr; globalsPtr: Ptr): OSErr
; Stack: 0 Rücksprung, 4 globals, 8 pb, 12 message, 14 Ergebnis
_ExtFSCommEntry	SAVEREGS
		move.l	REGSIZE+8(sp),-(sp)	;pb
		move.w	REGSIZE+12+4(sp),d0	;message
		ext.l	d0
		move.l	d0,-(sp)
		jsr	_ExtFS_Comm
		addq.l	#8,sp
		move.w	d0,REGSIZE+14(sp)	;Ergebnis
		RESTREGS
		rtd	#10

; FUNCTION HFSCIProc(theVCB: VCBPtr; selectCode: INTEGER; paramBlock: Ptr;
;                    fsdGlobalPtr: Ptr; fsid: INTEGER): OSErr
; Stack: 0 Rücksprung, 4 fsid, 6 globals, 10 pb, 14 selectCode, 16 vcb,
;        20 Ergebnis
_ExtFSHFSEntry	SAVEREGS
		move.l	REGSIZE+10(sp),-(sp)	;pb
		moveq	#0,d0
		move.w	REGSIZE+14+4(sp),d0	;selectCode (ohne Vorzeichen)
		move.l	d0,-(sp)
		move.l	REGSIZE+16+8(sp),-(sp)	;vcb
		jsr	_ExtFS_HFS
		lea	12(sp),sp
		move.w	d0,REGSIZE+20(sp)	;Ergebnis
		RESTREGS
		rtd	#16


**
** Auftrag an den Hilfsprozess (Mac-Kontext), wie CDImageRead
** void ExtFSDosCall(void)
**

_ExtFSDosCall	SAVEREGS
		move.l	_ExecBase,a6
		move.l	_ExtFSHelperTask,a1
		move.l	_ExtFSReqSet,d0
		JSRLIB	Signal
		move.l	_ExtFSDoneSet,d0
		EJSRLIB	Wait
		RESTREGS
		rts


**
** Mac-Traps (registerbasiert)
**

; LONG Mac_Gestalt(LONG selector, LONG *response)
_Mac_Gestalt	SAVEREGS
		move.l	ARG1(sp),d0
		dc.w	$a1ad			;_Gestalt
		move.l	ARG2(sp),a1
		move.l	a0,(a1)
		ext.l	d0
		RESTREGS
		rts

; LONG Mac_AddDrive(LONG drvnum<<16|refnum, APTR qlink)
_Mac_AddDrive	SAVEREGS
		move.l	ARG1(sp),d0
		move.l	ARG2(sp),a0
		dc.w	$a04e			;_AddDrive
		moveq	#0,d0
		RESTREGS
		rts

; LONG Mac_FSMDispatch(LONG selector, APTR fsd, LONG d3, LONG d4)
_Mac_FSMDispatch SAVEREGS
		move.l	ARG1(sp),d0
		move.l	ARG2(sp),a0
		move.l	ARG3(sp),d3
		move.l	ARG4(sp),d4
		dc.w	$a0ac			;_FSMDispatch
		ext.l	d0
		RESTREGS
		rts

; LONG Mac_HFSDispatch(LONG selector, APTR pb)
_Mac_HFSDispatch SAVEREGS
		move.l	ARG1(sp),d0
		move.l	ARG2(sp),a0
		dc.w	$a260			;_HFSDispatch
		ext.l	d0
		RESTREGS
		rts

; void Mac_PostEvent(LONG what, LONG message)
_Mac_PostEvent	SAVEREGS
		move.l	ARG1(sp),a0
		move.l	ARG2(sp),d0
		dc.w	$a02f			;_PostEvent
		RESTREGS
		rts


**
** FSM-Hilfsfunktionen (Pascal über _FSMgr $A824, Selektor in d0)
**

FSMGR		MACRO	;Selektor
		moveq	#\1,d0
		dc.w	$a824
		move.w	(sp)+,d0
		ext.l	d0
		RESTREGS
		rts
		ENDM

; UTAllocateVCB(VAR sysVCBLength: INTEGER; VAR vcb: VCBPtr; addSize: INTEGER)
_UT_AllocateVCB	SAVEREGS
		move.l	ARG1(sp),a0
		move.l	ARG2(sp),a1
		clr.w	-(sp)
		move.l	a0,-(sp)
		move.l	a1,-(sp)
		clr.w	-(sp)
		FSMGR	$06

; UTAddNewVCB(driveNum: INTEGER; VAR vRefNum: INTEGER; vcb: VCBPtr)
_UT_AddNewVCB	SAVEREGS
		move.l	ARG1(sp),d0
		move.l	ARG2(sp),a0
		move.l	ARG3(sp),a1
		clr.w	-(sp)
		move.w	d0,-(sp)
		move.l	a0,-(sp)
		move.l	a1,-(sp)
		FSMGR	$07

; UTDisposeVCB(vcb: VCBPtr)
_UT_DisposeVCB	SAVEREGS
		move.l	ARG1(sp),a0
		clr.w	-(sp)
		move.l	a0,-(sp)
		FSMGR	$08

; UTDetermineVol(pb; VAR status, moreMatches, vRefNum: INTEGER; VAR vcb)
_UT_DetermineVol SAVEREGS
		movem.l	ARG1(sp),a0-a4
		clr.w	-(sp)
		move.l	a0,-(sp)
		move.l	a1,-(sp)
		move.l	a2,-(sp)
		move.l	a3,-(sp)
		move.l	a4,-(sp)
		FSMGR	$1d

; UTResolveWDCB(procID: LONGINT; index, vRefNum: INTEGER; VAR wdcb)
_UT_ResolveWDCB	SAVEREGS
		movem.l	ARG1(sp),d0-d2/a0
		move.l	d0,d3
		clr.w	-(sp)
		move.l	d3,-(sp)
		move.w	d1,-(sp)
		move.w	d2,-(sp)
		move.l	a0,-(sp)
		FSMGR	$0e

; UTGetDefaultVol(wdpb)
_UT_GetDefaultVol SAVEREGS
		move.l	ARG1(sp),a0
		clr.w	-(sp)
		move.l	a0,-(sp)
		FSMGR	$12

; UTSetDefaultVol(dummy: LONGINT; dirID: LONGINT; refNum: INTEGER)
_UT_SetDefaultVol SAVEREGS
		movem.l	ARG1(sp),d0-d2
		move.l	d0,d3
		clr.w	-(sp)
		move.l	d3,-(sp)
		move.l	d1,-(sp)
		move.w	d2,-(sp)
		FSMGR	$11

; UTCheckWDRefNum(refNum: INTEGER)
_UT_CheckWDRefNum SAVEREGS
		move.l	ARG1(sp),d1
		clr.w	-(sp)
		move.w	d1,-(sp)
		FSMGR	$13

; UTParsePathname(VAR volNamelength: INTEGER; namePtr: StringPtr)
_UT_ParsePathname SAVEREGS
		move.l	ARG1(sp),a0
		move.l	ARG2(sp),a1
		clr.w	-(sp)
		move.l	a0,-(sp)
		move.l	a1,-(sp)
		FSMGR	$1b

; UTGetPathComponentName(parseRec)
_UT_GetPathComponentName SAVEREGS
		move.l	ARG1(sp),a0
		clr.w	-(sp)
		move.l	a0,-(sp)
		FSMGR	$1c

; UTAllocateFCB(VAR refNum: INTEGER; VAR fcb)
_UT_AllocateFCB	SAVEREGS
		move.l	ARG1(sp),a0
		move.l	ARG2(sp),a1
		clr.w	-(sp)
		move.l	a0,-(sp)
		move.l	a1,-(sp)
		FSMGR	$00

; UTReleaseFCB(refNum: INTEGER)
_UT_ReleaseFCB	SAVEREGS
		move.l	ARG1(sp),d1
		clr.w	-(sp)
		move.w	d1,-(sp)
		FSMGR	$01

; UTIndexFCB(vcb; VAR refNum: INTEGER; VAR fcb)
_UT_IndexFCB	SAVEREGS
		movem.l	ARG1(sp),a0-a2
		clr.w	-(sp)
		move.l	a0,-(sp)
		move.l	a1,-(sp)
		move.l	a2,-(sp)
		FSMGR	$04

; UTResolveFCB(refNum: INTEGER; VAR fcb)
_UT_ResolveFCB	SAVEREGS
		move.l	ARG1(sp),d1
		move.l	ARG2(sp),a0
		clr.w	-(sp)
		move.w	d1,-(sp)
		move.l	a0,-(sp)
		FSMGR	$05

; UTAllocateWDCB(pb)
_UT_AllocateWDCB SAVEREGS
		move.l	ARG1(sp),a0
		clr.w	-(sp)
		move.l	a0,-(sp)
		FSMGR	$0c

; UTAdjustEOF(refNum: INTEGER)
_UT_AdjustEOF	SAVEREGS
		move.l	ARG1(sp),d1
		clr.w	-(sp)
		move.w	d1,-(sp)
		FSMGR	$10

; UTReleaseWDCB(vRefNum: INTEGER)
_UT_ReleaseWDCB	SAVEREGS
		move.l	ARG1(sp),d1
		clr.w	-(sp)
		move.w	d1,-(sp)
		FSMGR	$0d


**
** Aus dem ShapeShifter-Code
**

; Hilfsprozess starten (Amiga-Kontext, vor der Emulation)
; Ordner: CLI/ToolType AMIGAFOLDER hat Vorrang vor den Einstellungen
; (ShapeShifter 3.26: the folder is the argument AMIGAFOLDER, or the synced
; drawer of the settings when LIVEDRAWER is on; otherwise there is none)
StartExtFS	movem.l	d0-d1/a0-a1/a6,-(sp)
		lea	ExtFolderArg,a0
		tst.b	(a0)
		bne	1$
		lea	SharedDrawer,a0
		tst.l	LiveDrawer
		bne	1$
		lea	NoFolder,a0
1$		move.l	a0,-(sp)
		jsr	_ExtFS_Start
		addq.l	#4,sp
		movem.l	(sp)+,d0-d1/a0-a1/a6
		rts

; Hilfsprozess beenden (Amiga-Kontext, nach der Emulation)
StopExtFS	movem.l	d0-d1/a0-a1/a6,-(sp)
		jsr	_ExtFS_Stop
		movem.l	(sp)+,d0-d1/a0-a1/a6
		rts

; Dateisystem installieren und Volume mounten (Mac-Kontext, einmal nach
; dem Start von Mac OS, aus PatchAfterFinder)
InstallExtFS	movem.l	d0-d7/a0-a6,-(sp)
		jsr	_ExtFS_Install
		movem.l	(sp)+,d0-d7/a0-a6
		rts

NoFolder	dc.b	0
		EVEN

		END
