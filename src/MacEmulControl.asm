**
** Macintosh IIci-Emulator - Steuerfenster (control window)
** ========================================================
**
** Written by Jens Weichert for his ShapeShifter 3.12 (ISC, used with his
** permission); in 3.27 it inserts any disk image into an empty file disk
** place (InsertImage, as a drop on the "Mac disk" AppIcon does), which also
** works while the Mac screen is in front, where nothing can be dropped.
**
** Kleines Fenster auf dem Workbench-Bildschirm, solange die Emulation
** läuft. Eigener Prozess, damit es bedienbar bleibt, während der Mac
** läuft. Nicht schließbar; es verschwindet, wenn ShapeShifter endet.
**
** Knöpfe:
**  - Disk-Image einlegen...: Dateiauswahl, Image in die erste leere
**    FileDisk-Stelle (InsertImage, MacEmulAFD.asm); nur aktiv, solange
**    eine frei ist
**  - ShapeShifter beenden: wie Ctrl-Shift-Alt-Esc (EmergShutDown)
**

DEBUG_DETAIL	SET 0

		INCLUDE	"exec/types.i"
		INCLUDE	"exec/macros.i"
		INCLUDE	"exec/ports.i"
		INCLUDE	"dos/dos.i"
		INCLUDE	"dos/dostags.i"
		INCLUDE	"intuition/intuition.i"
		INCLUDE	"intuition/screens.i"
		INCLUDE	"graphics/text.i"
		INCLUDE	"libraries/gadtools.i"
		INCLUDE	"libraries/asl.i"
		INCLUDE	"macros.i"
CATCOMP_NUMBERS	= 1
		INCLUDE	"Strings.i"

		XDEF	OpenControlWnd
		XDEF	CloseControlWnd
		XDEF	CtlStateChanged

		XREF	InsertImage		;MacEmulAFD.asm
		XREF	AFDFreeSlot
		XREF	PrefsNameTab		;MacEmul.asm
		XREF	EmergShutDown
		XREF	SubtaskSet
		XREF	MyTask
		XREF	TheLocale
		XREF	GetString
		XREF	_ExecBase
		XREF	_DOSBase
		XREF	_IntuitionBase
		XREF	_GfxBase
		XREF	_GadToolsBase
		XREF	_AslBase

		SECTION	"CODE",CODE


**
** Definitionen
**

GID_INSERT	= 1
GID_QUIT	= 2

CTL_MARGIN	= 6		;Rand und Abstand der Knöpfe
CTL_PATHLEN	= 256


**
** Steuerfenster öffnen (Amiga-Kontext, beim Start der Emulation)
** Fehler sind nicht fatal: die Emulation läuft dann ohne Fenster.
**

OpenControlWnd	movem.l	d2/a6,-(sp)
		clr.l	CtlTask
		move.l	_DOSBase,a6
		move.l	#CtlProcTags,d1
		JSRLIB	CreateNewProc
		tst.l	d0
		beq	1$
		move.l	_ExecBase,a6		;Auf Meldung warten
		move.l	SubtaskSet,d0
		JSRLIB	Wait
1$		movem.l	(sp)+,d2/a6
		moveq	#0,d0
		rts


**
** Steuerfenster schließen (Amiga-Kontext, beim Beenden)
** Ist gerade ein Requester des Fensters offen, wartet das Programm, bis
** er geschlossen wird.
**

CloseControlWnd	move.l	a6,-(sp)
		move.l	CtlTask,d0
		beq	1$
		move.l	_ExecBase,a6
		move.l	d0,a1
		move.l	CtlQuitSet,d0
		JSRLIB	Signal
		move.l	SubtaskSet,d0
		JSRLIB	Wait
		clr.l	CtlTask
1$		move.l	(sp)+,a6
		rts


**
** Prozeß des Steuerfensters
**

CtlMain		move.l	_ExecBase,a6
		moveq	#-1,d0
		JSRLIB	AllocSignal
		move.b	d0,CtlQuitSig
		bmi	CtlNoSig
		moveq	#0,d1
		bset	d0,d1
		move.l	d1,CtlQuitSet

		moveq	#-1,d0			;Signal: eine FileDisk-Stelle wurde frei oder belegt
		JSRLIB	AllocSignal
		move.b	d0,CtlStateSig
		bmi	CtlNoSig2
		moveq	#0,d1
		bset	d0,d1
		move.l	d1,CtlStateSet

; Startpfad für die Dateiauswahl: die erste FileDisk der Einstellungen
		lea	PrefsNameTab,a1
		moveq	#4-1,d1
3$		move.l	(a1)+,a0
		tst.b	(a0)
		dbne	d1,3$
1$		lea	CtlPath,a1
		move.w	#CTL_PATHLEN-2,d0
2$		move.b	(a0)+,(a1)+
		dbeq	d0,2$

		bsr	CtlOpenWindow
		tst.l	d0
		beq	CtlNoWindow
		bsr	CtlUpdateInsert		;Zustand kann sich schon geändert haben

		move.l	_ExecBase,a6		;Läuft: Task eintragen
		sub.l	a1,a1
		JSRLIB	FindTask
		move.l	d0,CtlTask

; Dem Emulator Bescheid sagen
		move.l	MyTask,a1
		move.l	SubtaskSet,d0
		JSRLIB	Signal

; Hauptschleife
CtlLoop		move.l	_ExecBase,a6
		move.l	CtlWinSet,d0
		or.l	CtlQuitSet,d0
		or.l	CtlStateSet,d0
		JSRLIB	Wait
		move.l	d0,d2
		and.l	CtlStateSet,d0
		beq	1$
		bsr	CtlUpdateInsert
1$		move.l	d2,d0
		and.l	CtlWinSet,d0
		beq	2$
		bsr	CtlHandleMsgs
2$		and.l	CtlQuitSet,d2
		beq	CtlLoop

; Beenden
		bsr	CtlCloseWindow
CtlNoWindow	move.l	_ExecBase,a6
		clr.l	CtlStateSet		;Keine Signale mehr vom Treiber
		move.b	CtlStateSig,d0
		JSRLIB	FreeSignal
CtlNoSig2	move.l	_ExecBase,a6
		move.b	CtlQuitSig,d0
		JSRLIB	FreeSignal
CtlNoSig	move.l	_ExecBase,a6		;Unter Forbid() melden, damit der
		JSRLIB	Forbid			; Emulator erst danach weitermacht
		move.l	MyTask,a1
		move.l	SubtaskSet,d0
		JSRLIB	Signal
		moveq	#0,d0
		rts


*
* Fenster mit den Knöpfen öffnen
* Rückgabe d0: #0 = OK
*

CtlOpenWindow	movem.l	d2-d7/a2-a5,-(sp)

; Workbench (Default-Public-Screen) sperren
		move.l	_IntuitionBase,a6
		sub.l	a0,a0
		JSRLIB	LockPubScreen
		move.l	d0,CtlScreen
		beq	COWFail
		move.l	d0,a5			;a5: Screen

		move.l	_GadToolsBase,a6
		move.l	a5,a0
		lea	CtlNoTags,a1
		JSRLIB	GetVisualInfoA
		move.l	d0,CtlVI
		beq	COWFail

; Texte holen, Knopfbreite = längster Text + 16, Höhe = Font + 6
		lea	TheLocale,a0
		move.l	#MSG_CTRLINSERT_GAD,d0
		jsr	GetString
		move.l	d0,CtlInsertText
		lea	TheLocale,a0
		move.l	#MSG_CTRLQUIT_GAD,d0
		jsr	GetString
		move.l	d0,CtlQuitText
		lea	TheLocale,a0
		move.l	#MSG_CTRLTITLE,d0
		jsr	GetString
		move.l	d0,CtlTitleText

		move.l	CtlInsertText,a0
		bsr	CtlTextWidth
		move.l	d0,d4
		move.l	CtlQuitText,a0
		bsr	CtlTextWidth
		cmp.l	d4,d0
		bls	1$
		move.l	d0,d4
1$		add.l	#16,d4			;d4: Knopfbreite

		move.l	sc_Font(a5),a0
		moveq	#0,d5
		move.w	ta_YSize(a0),d5
		addq.l	#6,d5			;d5: Knopfhöhe

; Gadgets anlegen
		move.l	_GadToolsBase,a6
		lea	CtlGList,a0
		JSRLIB	CreateContext
		move.l	d0,a3			;a3: letztes Gadget
		tst.l	d0
		beq	COWFail

		lea	CtlNewGad,a4
		moveq	#0,d0
		move.b	sc_WBorLeft(a5),d0
		addq.w	#CTL_MARGIN,d0
		move.w	d0,gng_LeftEdge(a4)
		moveq	#0,d6			;d6: Höhe der Titelleiste
		move.b	sc_WBorTop(a5),d6
		move.l	sc_Font(a5),a0
		add.w	ta_YSize(a0),d6
		addq.w	#1,d6
		move.w	d6,d0
		addq.w	#CTL_MARGIN,d0
		move.w	d0,gng_TopEdge(a4)
		move.w	d4,gng_Width(a4)
		move.w	d5,gng_Height(a4)
		move.l	CtlInsertText,gng_GadgetText(a4)
		move.l	sc_Font(a5),gng_TextAttr(a4)
		move.w	#GID_INSERT,gng_GadgetID(a4)
		move.l	#PLACETEXT_IN,gng_Flags(a4)
		move.l	CtlVI,gng_VisualInfo(a4)
		clr.l	gng_UserData(a4)

		moveq	#BUTTON_KIND,d0
		move.l	a3,a0
		move.l	a4,a1
		lea	CtlDisabledTags,a2	;Aktiv erst bei einer freien FileDisk-Stelle
		JSRLIB	CreateGadgetA
		move.l	d0,a3
		move.l	d0,CtlInsertGad
		tst.l	d0
		beq	COWFail

		move.w	gng_LeftEdge(a4),d0	;Zweiter Knopf rechts daneben
		add.w	d4,d0
		addq.w	#CTL_MARGIN,d0
		move.w	d0,gng_LeftEdge(a4)
		move.l	CtlQuitText,gng_GadgetText(a4)
		move.w	#GID_QUIT,gng_GadgetID(a4)
		moveq	#BUTTON_KIND,d0
		move.l	a3,a0
		move.l	a4,a1
		lea	CtlNoTags,a2
		JSRLIB	CreateGadgetA
		tst.l	d0
		beq	COWFail

; Fensterinhalt: 3 Ränder + 2 Knöpfe breit, 2 Ränder + 1 Knopf hoch
		move.l	d4,d0
		add.l	d0,d0
		add.l	#3*CTL_MARGIN,d0
		move.l	d0,CtlWinTagInnerW
		move.l	d5,d0
		add.l	#2*CTL_MARGIN,d0
		move.l	d0,CtlWinTagInnerH

		moveq	#0,d0			;Rechts unten im Bildschirm: der Mac
		move.w	sc_Width(a5),d0		; (auch im Amiga-Fenster) bleibt frei
		sub.l	CtlWinTagInnerW,d0
		moveq	#0,d1
		move.b	sc_WBorLeft(a5),d1
		sub.l	d1,d0
		move.b	sc_WBorRight(a5),d1
		sub.l	d1,d0
		tst.l	d0
		bpl	2$
		moveq	#0,d0
2$		move.l	d0,CtlWinTagLeft
		moveq	#0,d0
		move.w	sc_Height(a5),d0
		sub.l	CtlWinTagInnerH,d0
		sub.l	d6,d0			;Titelleiste
		moveq	#0,d1
		move.b	sc_WBorBottom(a5),d1
		sub.l	d1,d0
		tst.l	d0
		bpl	3$
		moveq	#0,d0
3$		move.l	d0,CtlWinTagTop

		move.l	CtlGList,CtlWinTagGadgets
		move.l	a5,CtlWinTagScreen
		move.l	CtlTitleText,CtlWinTagTitle

		move.l	_IntuitionBase,a6
		sub.l	a0,a0
		lea	CtlWinTags,a1
		JSRLIB	OpenWindowTagList
		move.l	d0,CtlWindow
		beq	COWFail

		move.l	_GadToolsBase,a6
		move.l	d0,a0
		sub.l	a1,a1
		JSRLIB	GT_RefreshWindow

		move.l	CtlWindow,a0		;Signal des IDCMP-Ports
		move.l	wd_UserPort(a0),a0
		moveq	#0,d0
		move.b	MP_SIGBIT(a0),d1
		bset	d1,d0
		move.l	d0,CtlWinSet

		move.l	_IntuitionBase,a6	;Screen bleibt durchs Fenster offen
		sub.l	a0,a0
		move.l	CtlScreen,a1
		JSRLIB	UnlockPubScreen
		clr.l	CtlScreen

		moveq	#-1,d0
		bra	COWDone

COWFail		bsr	CtlCloseWindow
		moveq	#0,d0
COWDone		movem.l	(sp)+,d2-d7/a2-a5
		rts


*
* Fenster schließen, alles freigeben (auch nach halbem Öffnen)
*

CtlCloseWindow	move.l	_IntuitionBase,a6
		move.l	CtlWindow,d0
		beq	1$
		move.l	d0,a0
		JSRLIB	CloseWindow
		clr.l	CtlWindow
1$		move.l	_GadToolsBase,a6
		move.l	CtlGList,a0		;FreeGadgets(NULL) ist erlaubt
		JSRLIB	FreeGadgets
		clr.l	CtlGList
		move.l	CtlVI,d0
		beq	2$
		move.l	d0,a0
		JSRLIB	FreeVisualInfo
		clr.l	CtlVI
2$		move.l	CtlScreen,d0
		beq	3$
		move.l	_IntuitionBase,a6
		sub.l	a0,a0
		move.l	d0,a1
		JSRLIB	UnlockPubScreen
		clr.l	CtlScreen
3$		rts


*
* Pixelbreite eines Textes im Screen-Font
* a0: Text, a5: Screen
* Rückgabe d0: Breite
*

CtlTextWidth	move.l	a0,a1			;Länge zählen
1$		tst.b	(a1)+
		bne	1$
		move.l	a1,d0
		sub.l	a0,d0
		subq.l	#1,d0
		lea	sc_RastPort(a5),a1
		move.l	a6,-(sp)
		move.l	_GfxBase,a6
		JSRLIB	TextLength
		move.l	(sp)+,a6
		ext.l	d0
		rts


*
* Einlegen-Knopf nur aktiv, solange eine FileDisk-Stelle frei ist
*

CtlUpdateInsert	movem.l	a2-a3/a6,-(sp)
		jsr	AFDFreeSlot
		moveq	#0,d1			;GA_Disabled: TRUE, außer wenn eine frei ist
		tst.l	d0
		bne	1$
		moveq	#-1,d1
1$		move.l	d1,CtlDisTagVal
		move.l	_GadToolsBase,a6
		move.l	CtlInsertGad,a0
		move.l	CtlWindow,a1
		sub.l	a2,a2
		lea	CtlSetDisTags,a3
		JSRLIB	GT_SetGadgetAttrsA
		movem.l	(sp)+,a2-a3/a6
		rts


**
** Eine FileDisk-Stelle wurde frei oder belegt (Auswerfen, Einlegen, Neustart
** des Mac; aus dem FileTask und anderen Prozessen): Steuerfenster
** benachrichtigen.
** Verändert keine Register.
**

CtlStateChanged	movem.l	d0-d1/a0-a1/a6,-(sp)
		move.l	CtlStateSet,d0
		beq	1$
		move.l	CtlTask,d1
		beq	1$
		move.l	d1,a1
		move.l	_ExecBase,a6
		JSRLIB	Signal
1$		movem.l	(sp)+,d0-d1/a0-a1/a6
		rts


*
* IDCMP-Nachrichten bearbeiten
*

CtlHandleMsgs	movem.l	d2-d3/a2,-(sp)
1$		move.l	_GadToolsBase,a6
		move.l	CtlWindow,a0
		move.l	wd_UserPort(a0),a0
		JSRLIB	GT_GetIMsg
		tst.l	d0
		beq	9$
		move.l	d0,a1
		move.l	im_Class(a1),d2
		moveq	#0,d3
		cmp.l	#IDCMP_GADGETUP,d2
		bne	2$
		move.l	im_IAddress(a1),a0
		move.w	gg_GadgetID(a0),d3
2$		JSRLIB	GT_ReplyIMsg

		cmp.l	#IDCMP_REFRESHWINDOW,d2
		bne	3$
		move.l	CtlWindow,a0
		JSRLIB	GT_BeginRefresh
		move.l	CtlWindow,a0
		moveq	#-1,d0
		JSRLIB	GT_EndRefresh
		bra	1$

3$		cmp.w	#GID_INSERT,d3
		bne	4$
		bsr	CtlInsert
		bra	1$
4$		cmp.w	#GID_QUIT,d3
		bne	1$
		bsr	CtlQuit
		bra	1$

9$		movem.l	(sp)+,d2-d3/a2
		rts


*
* Disk-Image einlegen
*

CtlInsert	movem.l	d2-d3/d6/a2-a3/a6,-(sp)
		jsr	AFDFreeSlot		;Eine Stelle frei?
		tst.l	d0
		bne	1$
		move.l	#MSG_CTRLNOSLOT,d0
		bsr	CtlMessage
		bra	CIDone

; Verzeichnis des letzten Images als Startverzeichnis
1$		lea	CtlPath,a0
		lea	CtlDir,a1
		move.w	#CTL_PATHLEN-2,d0
3$		move.b	(a0)+,(a1)+
		dbeq	d0,3$
		move.l	_DOSBase,a6
		move.l	#CtlDir,d1
		JSRLIB	PathPart
		move.l	d0,a0
		clr.b	(a0)

		lea	TheLocale,a0
		move.l	#MSG_CTRLHAIL,d0
		jsr	GetString
		move.l	d0,CtlReqTagHail
		move.l	CtlWindow,CtlReqTagWindow

		move.l	_AslBase,a6
		moveq	#ASL_FileRequest,d0
		lea	CtlReqTags,a0
		JSRLIB	AllocAslRequest
		move.l	d0,d6			;d6: Requester
		beq	CIDone
		move.l	d0,a0
		sub.l	a1,a1
		JSRLIB	AslRequest
		tst.l	d0
		beq	CIFree

		move.l	d6,a0			;Pfad zusammensetzen
		move.l	fr_Drawer(a0),a0
		lea	CtlPath,a1
		move.w	#CTL_PATHLEN-2,d0
4$		move.b	(a0)+,(a1)+
		dbeq	d0,4$
		move.l	_DOSBase,a6
		move.l	#CtlPath,d1
		move.l	d6,a0
		move.l	fr_File(a0),d2
		move.l	#CTL_PATHLEN,d3
		JSRLIB	AddPart

		lea	CtlPath,a0		;Einlegen (meldet die Disk dem Mac)
		jsr	InsertImage
		move.l	d0,d1
		beq	6$
		move.l	#MSG_CTRLNOSLOT,d0	;1: keine Stelle mehr frei
		cmp.l	#1,d1
		beq	5$
		move.l	#MSG_CTRLNOOPEN,d0	;2: Datei nicht zu öffnen
5$		bsr	CtlMessage
6$		bsr	CtlUpdateInsert

CIFree		move.l	_AslBase,a6
		move.l	d6,a0
		JSRLIB	FreeAslRequest
CIDone		movem.l	(sp)+,d2-d3/d6/a2-a3/a6
		rts


*
* ShapeShifter beenden (nach Rückfrage)
*

CtlQuit		movem.l	d2/a2-a3/a6,-(sp)
		lea	TheLocale,a0
		move.l	#MSG_REQTITLE,d0
		jsr	GetString
		move.l	d0,CtlReq+es_Title
		lea	TheLocale,a0
		move.l	#MSG_CTRLQUITREQ,d0
		jsr	GetString
		move.l	d0,CtlReq+es_TextFormat
		lea	TheLocale,a0
		move.l	#MSG_CTRLQUITGADS,d0
		jsr	GetString
		move.l	d0,CtlReq+es_GadgetFormat

		move.l	_IntuitionBase,a6
		move.l	CtlWindow,a0
		lea	CtlReq,a1
		sub.l	a2,a2
		sub.l	a3,a3
		JSRLIB	EasyRequestArgs
		cmp.l	#1,d0			;"Beenden"?
		bne	1$
		st.b	EmergShutDown		;Wie Ctrl-Shift-Alt-Esc
1$		movem.l	(sp)+,d2/a2-a3/a6
		rts


*
* Hinweis-Requester mit OK
* d0: MSG_*
*

CtlMessage	movem.l	d2/a2-a3/a6,-(sp)
		move.l	d0,d2
		lea	TheLocale,a0
		move.l	#MSG_REQTITLE,d0
		jsr	GetString
		move.l	d0,CtlReq+es_Title
		lea	TheLocale,a0
		move.l	d2,d0
		jsr	GetString
		move.l	d0,CtlReq+es_TextFormat
		lea	TheLocale,a0
		move.l	#MSG_REQGADSOK,d0
		jsr	GetString
		move.l	d0,CtlReq+es_GadgetFormat

		move.l	_IntuitionBase,a6
		move.l	CtlWindow,a0
		lea	CtlReq,a1
		sub.l	a2,a2
		sub.l	a3,a3
		JSRLIB	EasyRequestArgs
		movem.l	(sp)+,d2/a2-a3/a6
		rts


**
** Konstanten
**

CtlTaskName	dc.b	"ShapeShifter Control",0
		CNOP	0,4

CtlProcTags	dc.l	NP_Entry,CtlMain
		dc.l	NP_Name,CtlTaskName
		dc.l	NP_Priority,1
		dc.l	TAG_DONE,0

CtlNoTags	dc.l	TAG_DONE,0
CtlDisabledTags	dc.l	GA_Disabled,-1
		dc.l	TAG_DONE,0


**
** Initialisierte Daten
**

		SECTION	"DATA",DATA

CtlReq		dc.l	EasyStruct_SIZEOF,0,0,0,0

CtlSetDisTags	dc.l	GA_Disabled
CtlDisTagVal	dc.l	-1
		dc.l	TAG_DONE,0

CtlWinTags	dc.l	WA_Left
CtlWinTagLeft	dc.l	0
		dc.l	WA_Top
CtlWinTagTop	dc.l	0
		dc.l	WA_InnerWidth
CtlWinTagInnerW	dc.l	0
		dc.l	WA_InnerHeight
CtlWinTagInnerH	dc.l	0
		dc.l	WA_Gadgets
CtlWinTagGadgets dc.l	0
		dc.l	WA_PubScreen
CtlWinTagScreen	dc.l	0
		dc.l	WA_Title
CtlWinTagTitle	dc.l	0
		dc.l	WA_IDCMP,IDCMP_GADGETUP|IDCMP_REFRESHWINDOW
		dc.l	WA_DragBar,-1
		dc.l	WA_DepthGadget,-1
		dc.l	WA_Activate,0
		dc.l	WA_SmartRefresh,-1
		dc.l	TAG_DONE,0

CtlReqTags	dc.l	ASLFR_Window
CtlReqTagWindow	dc.l	0
		dc.l	ASLFR_TitleText
CtlReqTagHail	dc.l	0
		dc.l	ASLFR_InitialDrawer,CtlDir
		dc.l	ASLFR_SleepWindow,-1
		dc.l	TAG_DONE,0


**
** Nicht initialisierte Daten
**

		SECTION	"BSS",BSS

CtlNewGad	ds.b	gng_SIZEOF
		CNOP	0,4
CtlTask		ds.l	1		;Prozeß des Steuerfensters (0: läuft nicht)
CtlScreen	ds.l	1		;Gesperrter Screen (nur beim Öffnen)
CtlVI		ds.l	1		;VisualInfo
CtlGList	ds.l	1		;Gadget-Liste
CtlWindow	ds.l	1		;Fenster
CtlWinSet	ds.l	1		;Signal des IDCMP-Ports
CtlQuitSet	ds.l	1		;Signal: Fenster schließen, Prozeß beenden
CtlStateSet	ds.l	1		;Signal: eine FileDisk-Stelle frei oder belegt
CtlInsertGad	ds.l	1		;Knopf "Disk-Image einlegen"
CtlInsertText	ds.l	1
CtlQuitText	ds.l	1
CtlTitleText	ds.l	1
CtlPath		ds.b	CTL_PATHLEN	;Letztes Image (für die Dateiauswahl)
CtlDir		ds.b	CTL_PATHLEN	;Dessen Verzeichnis
CtlQuitSig	ds.b	1
CtlStateSig	ds.b	1

		END
