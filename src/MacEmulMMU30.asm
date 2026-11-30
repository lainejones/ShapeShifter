**
** MacEmulMMU30.asm - MMU refresh on the 68030
**
** The refresh code only wants one thing from the MMU: for every page of the
** Mac's graphics memory the address of the byte with the "modified" bit
** (bit 4, as on the 68040), and a way to flush the ATC. On the 68030 the
** page size and the shape of the table are free, and a table usually maps
** whole megabytes with one descriptor ("early termination"), so the pages
** have to be made first. Three cases:
**
**  LIB   The MMU is on and mmu.library runs it: the pages of the graphics
**        memory are marked MAPP_SINGLEPAGE in the user and the supervisor
**        context, which makes the library build a descriptor for each.
**  OWN   The MMU is off: an own table that maps everything to itself, with
**        4K pages where the graphics memory is. Switched on when the first
**        screen wants it, switched off again in ExitMMU30.
**  WALK  The MMU is on without mmu.library: the table is used as it is if
**        it has a descriptor for each page, otherwise there is no MMU
**        refresh.
**
** The Mac runs in supervisor mode, so the table that counts is the one the
** supervisor uses (SRP when TC has SRE set, else CRP). The registers are
** read again on every walk: mmu.library may rebuild its tables at any time.
**

		INCLUDE	"exec/types.i"
		INCLUDE	"exec/macros.i"
		INCLUDE	"exec/memory.i"
		INCLUDE	"macros.i"

		XDEF	InitMMU30
		XDEF	ExitMMU30
		XDEF	PrepMMU30
		XDEF	UnprepMMU30
		XDEF	GetMMUPage30
		XDEF	FlushMMU30
		XDEF	HasMMU30
		XDEF	DummyDesc

		XREF	PageSize
		XREF	PageOffsetMask
		XREF	PageIndexMask

; mmu.library
_LVOGetPageSize		= -48
_LVOGetMMUType		= -54
_LVOLockMMUContext	= -72
_LVOUnlockMMUContext	= -78
_LVOSetPropertiesA	= -84
_LVORebuildTree		= -96
_LVOSuperContext	= -144
_LVODefaultContext	= -150
MAPP_SINGLEPAGE		= 1<<12
MUTYPE_68030		= $33

MODE_LIB	= 1
MODE_OWN	= 2
MODE_WALK	= 3

OWNTC		= $80c08660	;E, 4K pages, 8/6/6 bits (16M, 256K, 4K)
ROOTSIZE	= 256*4
TABSIZE		= 64*4

		MACHINE	68030

		SECTION	"CODE",CODE

*
* Is there a 68030 MMU we can use? (CPUType = 3 only.) Sets HasMMU30 and the
* page size
*

InitMMU30	movem.l	d0-d7/a0-a6,-(sp)
		move.l	_ExecBase,a6
		lea	ReadTCProc,a5
		JSRLIB	Supervisor
		cmp.l	d0,d1			;A 68EC030 ignores the instruction:
		bne	9$			; then the two reads differ
		move.l	d0,d7			;d7: TC
		bpl	5$

; The MMU is on: with mmu.library?
		lea	MMUName,a1
		moveq	#41,d0
		JSRLIB	OpenLibrary
		move.l	d0,MMUBase30
		beq	3$
		move.l	d0,a6
		jsr	_LVOGetMMUType(a6)
		cmp.b	#MUTYPE_68030,d0
		bne	8$
		jsr	_LVODefaultContext(a6)
		move.l	d0,UserCtx
		beq	8$
		move.l	d0,a0
		jsr	_LVOSuperContext(a6)
		move.l	d0,SuperCtx
		move.l	UserCtx,a0
		jsr	_LVOGetPageSize(a6)
		move.b	#MODE_LIB,Mode30
		bra	6$

; Somebody else's table
3$		btst	#24,d7			;Function code lookup: not for us
		bne	9$
		bfextu	d7{8:4},d1		;PS
		moveq	#1,d0
		lsl.l	d1,d0
		move.b	#MODE_WALK,Mode30
		bra	6$

; The MMU is off: does it work with a table of our own?
5$		bsr	ProbeOwn
		tst.l	d0
		beq	9$
		move.b	#MODE_OWN,Mode30
		move.l	#$1000,d0

6$		cmp.l	#$400,d0		;The refresh code divides a page by 16
		blo	8$
		move.l	d0,PageSize
		subq.l	#1,d0
		move.l	d0,PageOffsetMask
		not.l	d0
		move.l	d0,PageIndexMask
		st.b	HasMMU30
		bra	9$

8$		clr.b	Mode30
		bsr	CloseMMULib
9$		movem.l	(sp)+,d0-d7/a0-a6
		rts

CloseMMULib	move.l	MMUBase30,d0
		beq	1$
		move.l	d0,a1
		move.l	_ExecBase,a6
		JSRLIB	CloseLibrary
		clr.l	MMUBase30
1$		rts


*
* At the end: our own table off and away, mmu.library closed.
* (Called on every CPU: nothing but 68000 code before the test.)
*

		MACHINE	68000

ExitMMU30	tst.b	HasMMU30
		bne	ExitMMU30B
		rts

		MACHINE	68030

ExitMMU30B	movem.l	d0-d7/a0-a6,-(sp)
		clr.b	HasMMU30
		cmp.b	#MODE_OWN,Mode30
		bne	8$
		tst.b	OwnIsOn
		beq	1$
		move.l	_ExecBase,a6
		lea	OwnOffProc,a5
		moveq	#0,d0
		JSRLIB	Supervisor
		tst.l	d0			;Not our table any more: leave it alone
		beq	9$
1$		bsr	FreeOwn
8$		bsr	CloseMMULib
9$		clr.b	Mode30
		movem.l	(sp)+,d0-d7/a0-a6
		rts


*
* Make page descriptors for a piece of memory and try them out
* d0: address (on a page boundary), d1: bytes (whole pages)
* Returns d0: 0 = MMU refresh possible
*

PrepMMU30	movem.l	d1-d7/a0-a6,-(sp)
		move.l	d0,d6			;d6: address
		move.l	d1,d7			;d7: bytes
		beq	PrepFail
		tst.b	HasMMU30
		beq	PrepFail

		cmp.b	#MODE_LIB,Mode30
		bne	1$
		move.l	#MAPP_SINGLEPAGE,d5
		bsr	SetSingle
		tst.l	d0
		beq	PrepUndo
		bra	2$
1$		cmp.b	#MODE_OWN,Mode30
		bne	2$
		bsr	PrepOwn
		tst.l	d0
		beq	PrepFail

; A descriptor for the first and for the last page, and the "modified" bit
; really appears when the page is written to?
2$		move.l	d6,d0
		bsr	TryPage
		beq	PrepUndo
		move.l	d6,d0
		add.l	d7,d0
		sub.l	PageSize,d0
		bsr	TryPage
		beq	PrepUndo
		moveq	#0,d0
		bra	PrepDone

PrepUndo	move.l	d6,d0
		move.l	d7,d1
		bsr	UnprepMMU30
PrepFail	moveq	#-1,d0
PrepDone	movem.l	(sp)+,d1-d7/a0-a6
		rts

; d0: address. Z set: no good
TryPage		move.l	d0,d3
		bsr	GetMMUPage30
		beq	1$
		move.l	d3,a1
		move.l	_ExecBase,a6
		lea	TryProc,a5
		JSRLIB	Supervisor
		tst.b	d0
1$		rts


*
* The pages are not needed any more
* d0: address, d1: bytes
*

UnprepMMU30	movem.l	d0-d7/a0-a6,-(sp)
		cmp.b	#MODE_LIB,Mode30	;Our own table simply stays as it is
		bne	1$
		move.l	d0,d6
		move.l	d1,d7
		beq	1$
		moveq	#0,d5
		bsr	SetSingle
1$		movem.l	(sp)+,d0-d7/a0-a6
		rts


*
* mmu.library: set or clear MAPP_SINGLEPAGE (d5) for d7 bytes from d6 in
* both contexts. Returns d0: 0 = failed
*

SetSingle	move.l	MMUBase30,a6
		move.l	UserCtx,a3
		bsr	1$
		tst.l	d0
		beq	3$
		move.l	SuperCtx,d1
		beq	3$
		cmp.l	UserCtx,d1
		beq	3$
		move.l	d1,a3
1$		move.l	a3,a0
		jsr	_LVOLockMMUContext(a6)
		move.l	a3,a0
		move.l	d5,d1
		move.l	#MAPP_SINGLEPAGE,d2
		move.l	d6,a1
		move.l	d7,d0
		lea	NoTags,a2
		jsr	_LVOSetPropertiesA(a6)
		move.l	d0,d4
		beq	2$
		move.l	a3,a0
		jsr	_LVORebuildTree(a6)
		move.l	d0,d4
2$		move.l	a3,a0
		jsr	_LVOUnlockMMUContext(a6)
		move.l	d4,d0
3$		rts


*
* Our own table: 4K pages for d7 bytes from d6. Returns d0: 0 = failed
*

PrepOwn		movem.l	d2-d7/a2-a3,-(sp)
		add.l	d6,d7			;d7: end
		and.l	#$fffc0000,d6		;d6: start of the 256K piece
1$		cmp.l	d7,d6
		bhs	6$
		move.l	RootTab,a0
		bfextu	d6{0:8},d0
		lea	(a0,d0.l*4),a2		;a2: the entry for these 16M
		move.l	d6,d3
		and.l	#$ff000000,d3
		move.l	#$40000,d4
		bsr	SplitEntry
		beq	8$
		bfextu	d6{8:6},d0
		lea	(a0,d0.l*4),a2		;a2: the entry for these 256K
		move.l	d6,d3
		move.l	#$1000,d4
		bsr	SplitEntry
		beq	8$
		add.l	#$40000,d6
		bcc	1$
6$		tst.b	OwnIsOn
		bne	7$
		move.l	_ExecBase,a6
		lea	OwnOnProc,a5
		JSRLIB	Supervisor
7$		moveq	#0,d0
		bsr	FlushMMU30
		moveq	#-1,d0
		bra	9$
8$		moveq	#0,d0
9$		movem.l	(sp)+,d2-d7/a2-a3
		rts

; The entry a2 gets a table of 64 entries if it has none yet: memory from d3
; in steps of d4, mapped to itself. Returns a0: the table, Z set: no memory
SplitEntry	moveq	#3,d0
		and.l	(a2),d0
		cmp.w	#2,d0
		beq	2$
		move.l	#TABSIZE,d0
		bsr	AllocTab
		tst.l	d0
		beq	4$
		move.l	d0,a0
		move.l	d3,d1
		or.b	#$19,d1			;Page, used, modified
		moveq	#64-1,d2
1$		move.l	d1,(a0)+
		add.l	d4,d1
		dbra	d2,1$
		or.b	#$0a,d0			;Table of short descriptors, used
		move.l	d0,(a2)
2$		move.l	(a2),d0
		and.b	#$f0,d0
		move.l	d0,a0
		moveq	#1,d0
		rts
4$		moveq	#0,d0
		rts

; Does the MMU work? Makes the root table and leaves the MMU off.
; Returns d0: 0 = no
ProbeOwn	movem.l	d2-d3/a2/a5-a6,-(sp)
		move.l	#ROOTSIZE,d0
		bsr	AllocTab
		move.l	d0,RootTab
		beq	9$
		move.l	d0,OwnCRP+4
		move.l	d0,a0
		moveq	#$19,d1
		move.w	#256-1,d2
1$		move.l	d1,(a0)+
		add.l	#$01000000,d1
		dbra	d2,1$

		lea	ProbeVar,a1		;The 16M with ProbeVar: not modified
		move.l	a1,d0
		move.l	RootTab,a0
		bfextu	d0{0:8},d1
		lea	(a0,d1.l*4),a2
		move.l	_ExecBase,a6
		JSRLIB	Disable
		bclr	#4,3(a2)
		lea	OwnOnProc,a5
		JSRLIB	Supervisor
		addq.l	#1,ProbeVar
		btst	#4,3(a2)
		sne	d3
		bset	#4,3(a2)
		lea	OwnOffProc,a5
		moveq	#0,d0
		JSRLIB	Supervisor
		move.l	d0,d2
		JSRLIB	Enable
		tst.l	d2			;Could not switch it off again?!
		beq	8$			; Then the table has to stay
		tst.b	d3
		bne	8$
		bsr	FreeOwn
8$		moveq	#0,d0
		tst.b	d3
		beq	9$
		moveq	#-1,d0
9$		movem.l	(sp)+,d2-d3/a2/a5-a6
		rts

; Free our tables
FreeOwn		movem.l	d2-d3/a2-a3,-(sp)
		move.l	RootTab,d0
		beq	9$
		move.l	d0,a2
		move.w	#256-1,d2
1$		move.l	(a2)+,d0
		moveq	#3,d1
		and.l	d0,d1
		cmp.w	#2,d1
		bne	4$
		and.b	#$f0,d0
		move.l	d0,a3
		moveq	#64-1,d3
2$		move.l	(a3)+,d0
		moveq	#3,d1
		and.l	d0,d1
		cmp.w	#2,d1
		bne	3$
		and.b	#$f0,d0
		move.l	d0,a1
		move.l	#TABSIZE,d0
		bsr	FreeTab
3$		dbra	d3,2$
		lea	-TABSIZE(a3),a1
		move.l	#TABSIZE,d0
		bsr	FreeTab
4$		dbra	d2,1$
		move.l	RootTab,a1
		move.l	#ROOTSIZE,d0
		bsr	FreeTab
		clr.l	RootTab
9$		movem.l	(sp)+,d2-d3/a2-a3
		rts

; d0 bytes on a 16 byte boundary (the low four bits of a table address are
; flags). The real address is kept in front of the table
AllocTab	movem.l	d1/a0-a1/a6,-(sp)
		add.l	#24,d0
		move.l	#MEMF_PUBLIC,d1
		move.l	_ExecBase,a6
		JSRLIB	AllocMem
		tst.l	d0
		beq	1$
		move.l	d0,a0
		add.l	#4+15,d0
		and.b	#$f0,d0
		move.l	d0,a1
		move.l	a0,-4(a1)
1$		movem.l	(sp)+,d1/a0-a1/a6
		rts

; a1: table, d0: bytes
FreeTab		movem.l	d0-d1/a0-a1/a6,-(sp)
		move.l	-4(a1),a1
		add.l	#24,d0
		move.l	_ExecBase,a6
		JSRLIB	FreeMem
		movem.l	(sp)+,d0-d1/a0-a1/a6
		rts


*
* Pointer to the MMU descriptor of an address
* d0: address
* Returns a0: pointer to the descriptor (the "modified" bit is bit 4 of the
* byte at 3(a0)), 0 and Z set: there is none for a single page
*

GetMMUPage30	movem.l	d0-d5/a1/a5-a6,-(sp)
		move.l	_ExecBase,a6
		lea	WalkProc,a5
		JSRLIB	Supervisor
		movem.l	(sp)+,d0-d5/a1/a5-a6
		move.l	a0,d1
		rts


*
* Flush the ATC
* d0: an address
* Returns a0: as GetMMUPage30 (to see whether the table has moved)
*

FlushMMU30	movem.l	d0-d5/a1/a5-a6,-(sp)
		move.l	_ExecBase,a6
		lea	FlushWalkProc,a5
		JSRLIB	Supervisor
		movem.l	(sp)+,d0-d5/a1/a5-a6
		rts



*
* Supervisor routines
*

ReadTCProc	move.l	#$5a5a5a5a,-(sp)
		pmove	tc,(sp)
		move.l	(sp),d0
		move.l	#$a5a5a5a5,(sp)
		pmove	tc,(sp)
		move.l	(sp)+,d1
		rte

; Walk the supervisor's table for the address d0
; A real 68030 sets the "modified" bits in memory without telling its data
; cache, so the cache has to forget what it knows about the descriptors
FlushWalkProc	pflusha
		movec	cacr,d1
		or.w	#$0800,d1		;Clear the data cache
		movec	d1,cacr
WalkProc	lea	-12(sp),sp		;(sp): TC, 4(sp): root pointer
		sub.l	a1,a1
		pmove	tc,(sp)
		move.l	(sp),d4
		bpl	WalkEnd			;MMU off
		btst	#24,d4			;Function code lookup
		bne	WalkEnd
		btst	#25,d4			;The supervisor has a root pointer of its own?
		beq	1$
		pmove	srp,4(sp)
		bra	2$
1$		pmove	crp,4(sp)
2$		moveq	#3,d3
		and.l	4(sp),d3		;d3: kind of table (2: short, 3: long descriptors)
		move.l	8(sp),d1
		and.b	#$f0,d1
		move.l	d1,a0			;a0: table
		bfextu	d4{12:4},d1		;IS: address bits that do not count
		lsl.l	d1,d0
		moveq	#4-1,d5			;d5: levels left
3$		cmp.w	#2,d3
		blo	WalkNone
		rol.w	#4,d4
		moveq	#15,d2
		and.w	d4,d2			;d2: address bits of this level
		beq	WalkNone
		bfextu	d0{0:d2},d1
		lsl.l	d2,d0
		cmp.w	#3,d3
		beq	4$
		lea	(a0,d1.l*4),a1		;a1: descriptor
		move.l	(a1),d1
		move.l	d1,d3
		bra	5$
4$		lea	(a0,d1.l*8),a1
		move.l	(a1),d3
		move.l	4(a1),d1
5$		and.l	#3,d3			;d3: its kind, d1: where it points
		tst.w	d5			;Was that the last level?
		beq	6$
		move.w	d4,d2
		rol.w	#4,d2
		and.w	#15,d2
		beq	6$
		and.b	#$f0,d1			;No: on to the next table
		move.l	d1,a0
		dbra	d5,3$
6$		cmp.w	#1,d3			;The last level: a page?
		beq	WalkEnd
		blo	WalkNone
		and.b	#$fc,d1			;Indirect: the descriptor is elsewhere
		move.l	d1,a1
		moveq	#3,d3
		and.l	(a1),d3
		cmp.w	#1,d3
		beq	WalkEnd
WalkNone	sub.l	a1,a1
WalkEnd		move.l	a1,a0
		lea	12(sp),sp
		rte

; Is the "modified" bit of the descriptor a0 set when the page a1 is written
; to? Returns d0.b: 0 = no. The page counts as modified afterwards
TryProc		or.w	#$0700,sr
		bclr	#4,3(a0)
		pflusha
		move.b	(a1),d0
		move.b	d0,(a1)
		movec	cacr,d1
		or.w	#$0800,d1		;Clear the data cache (see FlushWalkProc)
		movec	d1,cacr
		btst	#4,3(a0)
		sne	d0
		bset	#4,3(a0)
		rte

; Our own table on
OwnOnProc	or.w	#$0700,sr
		lea	OldTC,a0
		pmove	tc,(a0)
		lea	OldCRP,a0
		pmove	crp,(a0)
		lea	OwnCRP,a0
		pmove	(a0),crp
		lea	OwnTC,a0
		pmove	(a0),tc
		st.b	OwnIsOn
		rte

; And off, if it is still ours. Returns d0: 0 = it is not
OwnOffProc	or.w	#$0700,sr
		subq.l	#8,sp
		moveq	#0,d0
		pmove	tc,(sp)
		move.l	(sp),d1
		cmp.l	OwnTC,d1
		bne	2$
		pmove	crp,(sp)
		move.l	4(sp),d1
		cmp.l	RootTab,d1
		bne	2$
		lea	OldTC,a0
		bclr	#7,(a0)
		pmove	(a0),tc
		lea	OldCRP,a0
		moveq	#3,d1
		and.l	(a0),d1			;A root pointer without a kind cannot be loaded
		beq	1$
		pmove	(a0),crp
1$		pflusha
		clr.b	OwnIsOn
		moveq	#-1,d0
2$		addq.l	#8,sp
		rte

		MACHINE	68020


		SECTION	"DATA",DATA

OwnTC		dc.l	OWNTC
OwnCRP		dc.l	$80000002,0
NoTags		dc.l	0,0
MMUName		dc.b	"mmu.library",0
		CNOP	0,4


		SECTION	"BSS",BSS

MMUBase30	ds.l	1
UserCtx		ds.l	1	;mmu.library: the default context
SuperCtx	ds.l	1	; and its supervisor context
RootTab		ds.l	1	;Our own table
OldTC		ds.l	1	;What was there before our own table
OldCRP		ds.l	2
ProbeVar	ds.l	1
HasMMU30	ds.b	1	;#0: 68030 MMU usable for MMU refresh
Mode30		ds.b	1	;MODE_
OwnIsOn		ds.b	1	;#0: the MMU runs with our own table
DummyDesc	ds.b	1	;A descriptor for pages that have none

		END
