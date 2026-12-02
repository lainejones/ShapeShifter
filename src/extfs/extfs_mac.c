/*
 * extfs_mac.c - ExtFS: an Amiga folder as Mac volume, ShapeShifter 3.12
 *
 * Runs in the Mac context: called by the Mac OS File System Manager (FSM,
 * Mac OS 7.5+) through the Pascal entry stubs in MacEmulExtFS.asm, on our
 * own file system stack. All AmigaDOS work goes to the helper process
 * (extfs_dos.c) through ExtFSDosCall().
 *
 * Concept as in Basilisk II's ExtFS (FSM file system, CNIDs assigned in
 * memory, resource fork in .rsrc/<name>, Finder info in .finf/<name>);
 * written anew for ShapeShifter (Basilisk II is GPL).
 *
 * Read and write; the volume is locked only if the Amiga volume is.
 */

#include "extfs_shared.h"

#include <exec/memory.h>
#include <proto/exec.h>

/* ------------------------------------------------------------------ */
/* Mac definitions (Inside Macintosh: Files, File System Manager)      */

#define B(p, o)		(*(UBYTE *)((UBYTE *)(p) + (o)))
#define W(p, o)		(*(UWORD *)((UBYTE *)(p) + (o)))
#define L(p, o)		(*(ULONG *)((UBYTE *)(p) + (o)))
#define P(p, o)		(*(UBYTE **)((UBYTE *)(p) + (o)))

/* OSErr */
#define noErr		0
#define dskFulErr	(-34)
#define nsvErr		(-35)
#define ioErr		(-36)
#define bdNamErr	(-37)
#define fnOpnErr	(-38)
#define eofErr		(-39)
#define posErr		(-40)
#define fnfErr		(-43)
#define fLckdErr	(-45)
#define fBsyErr		(-47)
#define dupFNErr	(-48)
#define wPrErr		(-44)
#define paramErr	(-50)
#define wrPermErr	(-61)
#define rfNumErr	(-51)
#define extFSErr	(-58)
#define dirNFErr	(-120)
#define afpItemNotFound	(-5012)
#define fsmUnknownFSMMessageErr (-438)

/* ParamBlock (IOParam, HFileParam, DirInfo, HVolumeParam, WDParam) */
#define ioResult	16
#define ioNamePtr	18
#define ioVRefNum	22
#define ioRefNum	24
#define ioPermssn	27
#define ioMisc		28
#define ioBuffer	32
#define ioReqCount	36
#define ioActCount	40
#define ioPosMode	44
#define ioPosOffset	46
#define ioFRefNum	24
#define ioFDirIndex	28
#define ioFlAttrib	30
#define ioACUser	31
#define ioFlFndrInfo	32
#define ioDirID		48
#define ioFlStBlk	52
#define ioFlLgLen	54
#define ioFlPyLen	58
#define ioFlRStBlk	62
#define ioFlRLgLen	64
#define ioFlRPyLen	68
#define ioFlCrDat	72
#define ioFlMdDat	76
#define ioFlBkDat	80
#define ioFlXFndrInfo	84
#define ioFlParID	100
#define ioFlClpSiz	104
#define ioDrDirID	48
#define ioDrNmFls	52
#define ioVolIndex	28
#define ioVCrDate	30
#define ioVLsMod	34
#define ioVAtrb		38
#define ioVNmFls	40
#define ioVBitMap	42
#define ioAllocPtr	44
#define ioVNmAlBlks	46
#define ioVAlBlkSiz	48
#define ioVClpSiz	52
#define ioAlBlSt	56
#define ioVNxtCNID	58
#define ioVFrBlk	62
#define ioVSigWord	64
#define ioVDrvInfo	66
#define ioVDRefNum	68
#define ioVFSID		70
#define ioVBkUp		72
#define ioVSeqNum	76
#define ioVWrCnt	78
#define ioVFilCnt	82
#define ioVDirCnt	86
#define ioVFndrInfo	90
#define ioWDIndex	26
#define ioWDProcID	28
#define ioWDVRefNum	32
#define ioWDDirID	48
#define ioFCBIndx	28
#define ioFCBFlNm	32
#define ioFCBFlags	36
#define ioFCBStBlk	38
#define ioFCBEOF	40
#define ioFCBPLen	44
#define ioFCBCrPs	48
#define ioFCBVRefNum	52
#define ioFCBClpSiz	54
#define ioFCBParID	58
#define PB_SIZE		128

/* positioning modes */
#define fsAtMark	0
#define fsFromStart	1
#define fsFromLEOF	2
#define fsFromMark	3

/* permissions */
#define fsCurPerm	0
#define fsRdPerm	1
#define ioNewName	28
#define ioNewDirID	36

/* attributes */
#define faLocked	0x01
#define faIsDir		0x10
#define vaHardLock	0x0080

/* VCB */
#define vcbSigWord	8
#define vcbCrDate	10
#define vcbLsMod	14
#define vcbAtrb		18
#define vcbNmFls	20
#define vcbNmAlBlks	26
#define vcbAlBlkSiz	28
#define vcbClpSiz	32
#define vcbNxtCNID	38
#define vcbFreeBks	42
#define vcbVN		44
#define vcbFSID		76
#define vcbVRefNum	78
#define vcbNmRtDirs	112
#define vcbFilCnt	114
#define vcbDirCnt	118

/* FCB */
#define fcbFlNm		0
#define fcbFlags	4
#define fcbSBlk		6
#define fcbEOF		8
#define fcbPLen		12
#define fcbCrPs		16
#define fcbVPtr		20
#define fcbClmpSize	30
#define fcbFType	50
#define fcbCatPos	54
#define fcbDirID	58
#define fcbCName	62
#define fcbResourceMask	0x02
#define fcbWriteMask	0x01

/* WDCB */
#define wdVCBPtr	0
#define wdDirID		4
#define wdProcID	12

/* selectors (selectCode & 0xf0ff) */
#define kHFSMask		0x0200
#define kFSMOpen		0xA000
#define kFSMClose		0xA001
#define kFSMRead		0xA002
#define kFSMWrite		0xA003
#define kFSMGetVolInfo		0xA007
#define kFSMCreate		0xA008
#define kFSMDelete		0xA009
#define kFSMOpenRF		0xA00A
#define kFSMRename		0xA00B
#define kFSMGetFileInfo		0xA00C
#define kFSMSetFileInfo		0xA00D
#define kFSMUnmountVol		0xA00E
#define kFSMMountVol		0xA00F
#define kFSMAllocate		0xA010
#define kFSMGetEOF		0xA011
#define kFSMSetEOF		0xA012
#define kFSMFlushVol		0xA013
#define kFSMGetVol		0xA014
#define kFSMSetVol		0xA015
#define kFSMEject		0xA017
#define kFSMGetFPos		0xA018
#define kFSMOffline		0xA035
#define kFSMSetFilLock		0xA041
#define kFSMRstFilLock		0xA042
#define kFSMSetFilType		0xA043
#define kFSMSetFPos		0xA044
#define kFSMFlushFile		0xA045
#define kFSMOpenWD		0x0001
#define kFSMCloseWD		0x0002
#define kFSMCatMove		0x0005
#define kFSMDirCreate		0x0006
#define kFSMGetWDInfo		0x0007
#define kFSMGetFCBInfo		0x0008
#define kFSMGetCatInfo		0x0009
#define kFSMSetCatInfo		0x000A
#define kFSMSetVolInfo		0x000B
#define kFSMGetVolParms		0x0030
#define kFSMVolumeMount		0x0041

/* FSM messages */
#define ffsNopMessage		0
#define ffsGetIconMessage	1
#define ffsIDDiskMessage	2
#define ffsLoadMessage		3
#define ffsUnloadMessage	4
#define ffsIDVolMountMessage	5

/* UTDetermineVol status */
#define dtmvFullPathname	1
#define dtmvVRefNum		2
#define dtmvWDRefNum		3
#define dtmvDriveNum		4
#define dtmvDefault		5

/* GetVolParms attributes */
#define kNoMiniFndr	(1UL << 29)
#define kNoVNEdit	(1UL << 28)
#define kNoLclSync	(1UL << 27)
#define kTrshOffLine	(1UL << 26)
#define kNoSwitchTo	(1UL << 25)
#define kNoBootBlks	(1UL << 19)
#define kNoSysDir	(1UL << 17)
#define kHasExtFSVol	(1UL << 16)

/* Finder flags */
#define kHasBeenInited	0x0100

#define fsRtParID	1
#define fsRtDirID	2
#define fsUsrCNID	16

#define AL_BLK_SIZE	0x4000
#define MY_FSID		0x5353		/* 'SS' */
#define MY_MEDIA	0x53537846	/* 'SSxF' */
#define AFD_REFNUM	(-63)		/* .AmigaFileDisk driver (MacEmulAFD.asm),
					   owner of our fake drive */

/* ------------------------------------------------------------------ */
/* MacEmulExtFS.asm: Mac traps and FSM utilities (C calling convention) */

LONG Mac_Gestalt(LONG selector, LONG *response);
LONG Mac_AddDrive(LONG drvnum_refnum, APTR qlink);
LONG Mac_FSMDispatch(LONG selector, APTR fsd, LONG d3, LONG d4);
LONG Mac_HFSDispatch(LONG selector, APTR pb);
void Mac_PostEvent(LONG what, LONG message);
LONG UT_AllocateVCB(UWORD *sysVCBLength, APTR *vcb);
LONG UT_AddNewVCB(LONG drive, UWORD *vRefNum, APTR vcb);
LONG UT_DisposeVCB(APTR vcb);
LONG UT_DetermineVol(APTR pb, UWORD *status, UWORD *more, UWORD *vRefNum, APTR *vcb);
LONG UT_ResolveWDCB(LONG procID, LONG index, LONG vRefNum, APTR *wdcb);
LONG UT_GetDefaultVol(APTR wdpb);
LONG UT_SetDefaultVol(LONG dummy, LONG dirID, LONG refNum);
LONG UT_CheckWDRefNum(LONG refNum);
LONG UT_ParsePathname(UWORD *start, APTR name);
LONG UT_GetPathComponentName(APTR parserec);
LONG UT_AllocateFCB(UWORD *refNum, APTR *fcb);
LONG UT_ReleaseFCB(LONG refNum);
LONG UT_IndexFCB(APTR vcb, UWORD *refNum, APTR *fcb);
LONG UT_ResolveFCB(LONG refNum, APTR *fcb);
LONG UT_AllocateWDCB(APTR pb);
LONG UT_ReleaseWDCB(LONG vRefNum);
LONG UT_AdjustEOF(LONG refNum);

/* Volume icon (own drawing: flat drive with two slashes, in the style
   of the classic Mac drive icons), 32x32
   icon + mask, returned for ffsGetIconMessage */
static const ULONG VolIcon[64] = {
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0x00000000, 0x7FFFFFFE,
	0x80000221, 0x80000221, 0x80000441, 0x80000441,
	0x80000881, 0x98000881, 0x80001101, 0x80001101,
	0x7FFFFFFE, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
	0x00000000, 0x00000000, 0x00000000, 0x7FFFFFFE,
	0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
	0x7FFFFFFE, 0x00000000, 0x00000000, 0x00000000,
};

/* entry stubs (Pascal) for the FSDRec */
extern UBYTE ExtFSCommEntry[], ExtFSHFSEntry[];

/* character tables of MacEmul.asm (128 bytes for $80..$ff) */
extern UBYTE MacToIso[], IsoToMac[];

/* ------------------------------------------------------------------ */
/* Items: files and directories that have been seen, by CNID           */

struct Item {
	struct Item *next;
	struct Item *parent;
	ULONG id;
	char *aname;			/* AmigaDOS name ("" for the root) */
	char gname[32];			/* Mac name, C string, max 31 chars */
};

static struct Item *Items;
static ULONG NextCNID = fsUsrCNID;

static struct Item *RootItem;
static WORD DriveNum;
WORD ExtFSDrive;			/* the same for MacEmulAFD.asm, 0 = no live disk */
static BOOL Installed;
static BOOL VolLocked;		/* Amiga volume write protected */
static char PathBuf[XPATH_MAX];		/* result of item_path() etc. */
static char AuxPath[XPATH_MAX];		/* .rsrc/.finf paths */

/* file system data in our own memory (the Mac sees all of it) */
static UBYTE FSDRec[196];
static UBYTE DrvSts[28];
static UBYTE MountPB[PB_SIZE];
static UBYTE VMI[8];
static UBYTE WDPB[PB_SIZE];
#define FS_STACK_SIZE	32768
static ULONG FSStack[FS_STACK_SIZE / 4];

/* ------------------------------------------------------------------ */
/* little helpers (no C library in the Mac context)                    */

static LONG StrLen(const char *s)
{
	const char *p = s;
	while (*p)
		p++;
	return p - s;
}

static void MemSet(APTR d, LONG len)
{
	UBYTE *p = d;
	while (len-- > 0)
		*p++ = 0;
}

static void MemCopy(APTR d, const void *s, LONG len)
{
	UBYTE *p = d;
	const UBYTE *q = s;
	while (len-- > 0)
		*p++ = *q++;
}

static UBYTE Lower(UBYTE c)
{
	return (c >= 'A' && c <= 'Z') ? c + 32 : c;
}

static BOOL NameEq(const char *a, const char *b)
{
	while (*a && Lower(*a) == Lower(*b))
		a++, b++;
	return *a == *b;
}

/* Amiga name (Latin-1) -> Mac name (Mac Roman, max 31, ':' -> '/'
   cannot occur on the Amiga) */
static void AmigaToMacName(char *mac, const char *amiga)
{
	int i;
	for (i = 0; i < 31 && amiga[i]; i++) {
		UBYTE c = amiga[i];
		mac[i] = c >= 0x80 ? IsoToMac[c - 0x80] : c;
	}
	mac[i] = '\0';
}

/* Mac name -> Amiga name; '/' is not allowed on the Amiga: '_' */
static void MacToAmigaName(char *amiga, const UBYTE *mac, LONG len)
{
	LONG i;
	for (i = 0; i < len && i < XNAME_MAX - 1; i++) {
		UBYTE c = mac[i];
		if (c == '/')
			c = '_';
		amiga[i] = c >= 0x80 ? MacToIso[c - 0x80] : c;
	}
	amiga[i] = '\0';
}

/* C string -> Pascal string */
static void PStr(UBYTE *p, const char *s, LONG max)
{
	LONG n = StrLen(s);
	if (n > max)
		n = max;
	p[0] = (UBYTE)n;
	MemCopy(p + 1, s, n);
}

/* append an AmigaDOS path component */
static void AddComp(char *path, const char *comp)
{
	LONG n = StrLen(path);
	if (n > 0 && path[n - 1] != ':' && path[n - 1] != '/' && n < XPATH_MAX - 1)
		path[n++] = '/';
	while (*comp && n < XPATH_MAX - 1)
		path[n++] = *comp++;
	path[n] = '\0';
}

static LONG DosCall(LONG op)
{
	ExtFSReq.op = op;
	ExtFSDosCall();
	return ExtFSReq.err;
}

/* AmigaDOS error -> OSErr */
static LONG MacErr(LONG e)
{
	switch (e) {
	case 0:					return noErr;
	case ERROR_OBJECT_NOT_FOUND:		return fnfErr;
	case ERROR_DIR_NOT_FOUND:		return dirNFErr;
	case ERROR_OBJECT_EXISTS:		return dupFNErr;
	case ERROR_DISK_FULL:			return dskFulErr;
	case ERROR_DISK_WRITE_PROTECTED:	return wPrErr;
	case ERROR_WRITE_PROTECTED:
	case ERROR_DELETE_PROTECTED:		return fLckdErr;
	case ERROR_DIRECTORY_NOT_EMPTY:
	case ERROR_OBJECT_IN_USE:		return fBsyErr;
	case ERROR_INVALID_COMPONENT_NAME:	return bdNamErr;
	default:				return ioErr;
	}
}

/* ------------------------------------------------------------------ */
/* Diagnostic log (test build, next to the program), written by the    */
/* helper. Only between requests: it uses ExtFSReq itself.              */

static char LogBuf[256];
static LONG LogLen;

static void LogS(const char *t)
{
	while (*t && LogLen < (LONG)sizeof(LogBuf) - 2)
		LogBuf[LogLen++] = *t++;
}

static void LogP(const UBYTE *p)		/* Pascal string */
{
	LONG i, n;
	if (!p) {
		LogS("NULL");
		return;
	}
	n = p[0] > 63 ? 63 : p[0];
	LogS("'");
	for (i = 1; i <= n && LogLen < (LONG)sizeof(LogBuf) - 2; i++)
		LogBuf[LogLen++] = p[i] >= 32 && p[i] < 127 ? p[i] : '?';
	LogS("'");
}

static void LogN(LONG v)			/* decimal */
{
	char t[12];
	int i = 11;
	BOOL neg = v < 0;
	ULONG u = neg ? -v : v;
	t[i] = '\0';
	do {
		t[--i] = '0' + u % 10;
		u /= 10;
	} while (u);
	if (neg)
		t[--i] = '-';
	LogS(t + i);
}

static void LogX(ULONG v)			/* hex */
{
	char t[10];
	int i;
	t[0] = '$';
	for (i = 0; i < 8; i++)
		t[1 + i] = "0123456789abcdef"[(v >> (28 - 4 * i)) & 15];
	t[9] = '\0';
	LogS(t);
}

static void LogEnd(void)
{
	LogBuf[LogLen++] = '\n';
	ExtFSReq.buf = LogBuf;
	ExtFSReq.len = LogLen;
	DosCall(XOP_LOG);
	LogLen = 0;
}

/* ------------------------------------------------------------------ */

static struct Item *new_item(struct Item *parent, const char *aname)
{
	struct Item *it = AllocVec(sizeof(struct Item), MEMF_PUBLIC | MEMF_CLEAR);
	LONG n = StrLen(aname);
	if (!it)
		return NULL;
	it->aname = AllocVec(n + 1, MEMF_PUBLIC);
	if (!it->aname) {
		FreeVec(it);
		return NULL;
	}
	MemCopy(it->aname, aname, n + 1);
	AmigaToMacName(it->gname, aname);
	it->parent = parent;
	it->id = parent ? NextCNID++ : fsRtDirID;
	it->next = Items;
	Items = it;
	return it;
}

static struct Item *item_by_id(ULONG id)
{
	struct Item *it;
	for (it = Items; it; it = it->next)
		if (it->id == id)
			return it;
	return NULL;
}

static ULONG parent_id(struct Item *it)
{
	return it->parent ? it->parent->id : fsRtParID;
}

/* child by AmigaDOS name, created if not known yet */
static struct Item *item_by_aname(struct Item *parent, const char *aname)
{
	struct Item *it;
	for (it = Items; it; it = it->next)
		if (it->parent == parent && NameEq(it->aname, aname))
			return it;
	return new_item(parent, aname);
}

/* child by Mac name (len bytes at mac), created if not known yet */
static struct Item *item_by_gname(struct Item *parent, const UBYTE *mac, LONG len)
{
	struct Item *it;
	char name[32];
	char aname[XNAME_MAX];

	if (len > 31)
		len = 31;
	MemCopy(name, mac, len);
	name[len] = '\0';
	for (it = Items; it; it = it->next)
		if (it->parent == parent && NameEq(it->gname, name))
			return it;
	MacToAmigaName(aname, mac, len);
	return item_by_aname(parent, aname);
}

static void build_path(struct Item *it, char *buf)
{
	if (!it->parent) {
		LONG n = StrLen(ExtFSFolder);
		MemCopy(buf, ExtFSFolder, n + 1);
		return;
	}
	build_path(it->parent, buf);
	AddComp(buf, it->aname);
}

/* full path of an item in PathBuf */
static char *item_path(struct Item *it)
{
	build_path(it, PathBuf);
	return PathBuf;
}

/* path of the helper file .rsrc/<name> or .finf/<name> in AuxPath */
static char *aux_path(struct Item *it, const char *dir)
{
	if (!it->parent)
		return NULL;
	build_path(it->parent, AuxPath);
	AddComp(AuxPath, dir);
	AddComp(AuxPath, it->aname);
	return AuxPath;
}

/* XOP_STAT of an item; type XTYPE_NONE if it does not exist */
static LONG stat_item(struct Item *it)
{
	ExtFSReq.path = item_path(it);
	DosCall(XOP_STAT);
	return ExtFSReq.type;
}

/* ------------------------------------------------------------------ */
/* Finder info and resource fork                                       */

struct TypeMap {
	const char *ext;
	ULONG type, creator;
};

static const struct TypeMap TypeMaps[] = {
	{ ".txt",  0x54455854, 0x74747874 },	/* TEXT ttxt */
	{ ".doc",  0x54455854, 0x74747874 },
	{ ".readme", 0x54455854, 0x74747874 },
	{ ".guide", 0x54455854, 0x74747874 },
	{ ".c",    0x54455854, 0x74747874 },
	{ ".h",    0x54455854, 0x74747874 },
	{ ".asm",  0x54455854, 0x74747874 },
	{ ".htm",  0x54455854, 0x4D4F5353 },	/* TEXT MOSS */
	{ ".html", 0x54455854, 0x4D4F5353 },
	{ ".gif",  0x47494666, 0x6F676C65 },	/* GIFf ogle */
	{ ".jpg",  0x4A504547, 0x6F676C65 },	/* JPEG ogle */
	{ ".jpeg", 0x4A504547, 0x6F676C65 },
	{ ".pict", 0x50494354, 0x74747874 },	/* PICT ttxt */
	{ ".sit",  0x53495421, 0x53495478 },	/* SIT! SITx */
	{ ".hqx",  0x54455854, 0x53495478 },	/* TEXT SITx */
	{ ".bin",  0x42494E41, 0x53495478 },	/* BINA SITx */
	{ ".zip",  0x5A495020, 0x53495478 },	/* ZIP  SITx */
	{ ".cpt",  0x50414354, 0x434D5054 },	/* PACT CMPT */
	{ ".pdf",  0x50444620, 0x4341524F },	/* PDF  CARO */
	{ ".aif",  0x41494646, 0x534E504C },	/* AIFF SNPL */
	{ ".aiff", 0x41494646, 0x534E504C },
	{ ".mov",  0x4D6F6F56, 0x54564F44 },	/* MooV TVOD */
	{ NULL, 0, 0 }
};

static void default_finfo(struct Item *it, BOOL isdir, UBYTE *finfo, UBYTE *fxinfo)
{
	MemSet(finfo, 16);
	if (fxinfo)
		MemSet(fxinfo, 16);
	if (!isdir) {
		const struct TypeMap *m;
		LONG n = StrLen(it->aname);
		for (m = TypeMaps; m->ext; m++) {
			LONG e = StrLen(m->ext);
			if (n > e && NameEq(it->aname + n - e, m->ext)) {
				L(finfo, 0) = m->type;
				L(finfo, 4) = m->creator;
				break;
			}
		}
		W(finfo, 8) = kHasBeenInited;		/* fdFlags */
		L(finfo, 10) = 0xFFFFFFFF;		/* fdLocation */
	} else {
		W(finfo, 8) = kHasBeenInited;		/* frFlags */
		L(finfo, 10) = 0xFFFFFFFF;		/* frLocation */
	}
}

/* Finder info (16 bytes) and extended info (16 bytes, may be NULL) from
   .finf/<name>, defaults if there is none */
static void get_finfo(struct Item *it, BOOL isdir, UBYTE *finfo, UBYTE *fxinfo)
{
	UBYTE buf[32];

	if (it->parent) {
		ExtFSReq.path = aux_path(it, ".finf");
		ExtFSReq.buf = buf;
		ExtFSReq.len = 32;
		if (DosCall(XOP_READFILE) == 0 && ExtFSReq.actual >= 16) {
			MemCopy(finfo, buf, 16);
			if (fxinfo) {
				if (ExtFSReq.actual >= 32)
					MemCopy(fxinfo, buf + 16, 16);
				else
					MemSet(fxinfo, 16);
			}
			return;
		}
	}
	default_finfo(it, isdir, finfo, fxinfo);
}

static ULONG rfork_size(struct Item *it)
{
	if (!it->parent)
		return 0;
	ExtFSReq.path = aux_path(it, ".rsrc");
	DosCall(XOP_STAT);
	return ExtFSReq.type == XTYPE_FILE ? ExtFSReq.size : 0;
}

static ULONG phys_len(ULONG len)
{
	return (len + AL_BLK_SIZE - 1) & ~(ULONG)(AL_BLK_SIZE - 1);
}

/* free allocation blocks of the Amiga volume (max 0xffff) */
static UWORD free_blocks(void)
{
	ULONG n;
	if (VolLocked)
		return 0;
	ExtFSReq.path = ExtFSFolder;
	if (DosCall(XOP_INFO))
		return 0;
	n = ExtFSReq.size / AL_BLK_SIZE;
	return n > 0xffff ? 0xffff : (UWORD)n;
}

/* ------------------------------------------------------------------ */
/* Locating items from a parameter block                               */

/* directory given by ioVRefNum (volume, WD, default) and dirID */
static LONG get_current_dir(UBYTE *pb, ULONG dirID, ULONG *dir, BOOL no_vol_name)
{
	UWORD status = 0, more = 0, vref = 0;
	APTR vcb = NULL, wdcb = NULL;
	UBYTE *name = NULL;
	LONG res;

	if (no_vol_name) {
		name = P(pb, ioNamePtr);
		P(pb, ioNamePtr) = NULL;
	}
	res = UT_DetermineVol(pb, &status, &more, &vref, &vcb);
	if (no_vol_name)
		P(pb, ioNamePtr) = name;
	if (res != noErr)
		return res;

	switch (status) {
	case dtmvFullPathname:
		*dir = fsRtDirID;
		break;
	case dtmvVRefNum:
	case dtmvDriveNum:
		*dir = dirID ? dirID : fsRtDirID;
		break;
	case dtmvWDRefNum:
		if (dirID)
			*dir = dirID;
		else {
			res = UT_ResolveWDCB(0, 0, (WORD)W(pb, ioVRefNum), &wdcb);
			if (res == noErr)
				*dir = L(wdcb, wdDirID);
		}
		break;
	case dtmvDefault:
		if (dirID)
			*dir = dirID;
		else {
			MemSet(WDPB, PB_SIZE);
			res = UT_GetDefaultVol(WDPB);
			if (res == noErr)
				*dir = L(WDPB, ioWDDirID);
		}
		break;
	default:
		res = paramErr;
	}
	return res;
}

/* ParsePathRec of the FSM */
struct ParsePathRec {
	UBYTE *ppNamePtr;
	WORD ppStartOffset;
	WORD ppComponentLength;
	UBYTE ppMoreName;
	UBYTE ppFoundDelimiter;
};

/* item named by ioNamePtr relative to the directory of ioVRefNum/dirID */
static LONG get_item(UBYTE *pb, ULONG dirID, struct Item **item, BOOL no_vol_name)
{
	struct ParsePathRec pr;
	struct Item *p;
	ULONG cur;
	LONG res;

	if ((res = get_current_dir(pb, dirID, &cur, no_vol_name)) != noErr)
		return res;
	p = item_by_id(cur);
	if (!p)
		return dirNFErr;

	pr.ppNamePtr = P(pb, ioNamePtr);
	pr.ppStartOffset = 0;
	pr.ppComponentLength = 0;
	pr.ppMoreName = 0;
	pr.ppFoundDelimiter = 0;

	res = UT_ParsePathname((UWORD *)&pr.ppStartOffset, pr.ppNamePtr);
	if (res != noErr) {
		/* empty name: the directory itself */
		if (!pr.ppNamePtr || pr.ppNamePtr[0] == 0) {
			*item = p;
			return noErr;
		}
		return bdNamErr;
	}

	res = UT_GetPathComponentName(&pr);
	if (res != noErr)
		return res;
	if (pr.ppComponentLength == 0 && pr.ppFoundDelimiter)
		pr.ppStartOffset++;		/* leading ':' */

	while (res == noErr && pr.ppMoreName) {
		res = UT_GetPathComponentName(&pr);
		if (res != noErr)
			break;
		if (pr.ppComponentLength == 0) {
			/* '::': parent */
			if (p->parent)
				p = p->parent;
			else
				res = bdNamErr;
			pr.ppStartOffset++;
		} else if (pr.ppMoreName) {
			p = item_by_gname(p, pr.ppNamePtr + pr.ppStartOffset + 1,
					  pr.ppComponentLength);
			if (!p)
				return ioErr;
			pr.ppStartOffset += pr.ppComponentLength + 1;
		}
	}
	if (res != noErr)
		return res;

	if (pr.ppComponentLength == 0)
		*item = p;
	else {
		*item = item_by_gname(p, pr.ppNamePtr + pr.ppStartOffset + 1,
				      pr.ppComponentLength);
		if (!*item)
			return ioErr;
	}
	return noErr;
}

/* n-th visible entry (1..) of a directory; files_only skips folders.
   The helper keeps its directory scan, so index n+1 after n is cheap. */
static LONG get_indexed(struct Item *dir, LONG index, BOOL files_only, struct Item **item)
{
	ExtFSReq.path = item_path(dir);
	if (!files_only) {
		ExtFSReq.index = index;
		if (DosCall(XOP_DIRENT))
			return fnfErr;
	} else {
		LONG i = 0, n = 0;
		for (;;) {
			ExtFSReq.path = item_path(dir);
			ExtFSReq.index = ++i;
			if (DosCall(XOP_DIRENT))
				return fnfErr;
			if (ExtFSReq.type != XTYPE_DIR && ++n == index)
				break;
		}
	}
	*item = item_by_aname(dir, ExtFSReq.name);
	return *item ? noErr : ioErr;
}

static UBYTE *find_fcb(UBYTE *pb)
{
	APTR fcb = NULL;
	if (UT_ResolveFCB((WORD)W(pb, ioRefNum), &fcb) != noErr)
		return NULL;
	return fcb;
}

/* ------------------------------------------------------------------ */
/* Volume                                                              */

static void volume_name(UBYTE *pstr)
{
	char name[32], tmp[XNAME_MAX];
	const char *s = ExtFSFolder, *last = ExtFSFolder;
	LONG n;

	/* last component of the path, else the device name */
	for (; *s; s++)
		if ((*s == '/' || *s == ':') && s[1])
			last = s + 1;
	n = StrLen(last);
	if (n > 0 && (last[n - 1] == ':' || last[n - 1] == '/'))
		n--;
	if (n > XNAME_MAX - 1)
		n = XNAME_MAX - 1;
	MemCopy(tmp, last, n);
	tmp[n] = '\0';
	AmigaToMacName(name, tmp);
	PStr(pstr, name[0] ? name : "Amiga", 27);
}

static LONG fs_volume_mount(UBYTE *pb)
{
	UWORD len = 0, vref = 0;
	APTR v = NULL;
	UBYTE *vcb;
	LONG res;
	ULONG mtime;

	if (stat_item(RootItem) != XTYPE_DIR)
		return nsvErr;
	mtime = ExtFSReq.mtime;

	ExtFSReq.path = ExtFSFolder;
	VolLocked = DosCall(XOP_INFO) == 0 && ExtFSReq.type;

	res = UT_AllocateVCB(&len, &v);
	if (res != noErr)
		return res;
	vcb = v;
	W(vcb, vcbSigWord) = 0x4244;
	L(vcb, vcbCrDate) = mtime;
	L(vcb, vcbLsMod) = mtime;
	W(vcb, vcbAtrb) = VolLocked ? vaHardLock : 0;
	W(vcb, vcbNmFls) = 1;
	W(vcb, vcbNmRtDirs) = 1;
	W(vcb, vcbNmAlBlks) = 0xffff;
	L(vcb, vcbAlBlkSiz) = AL_BLK_SIZE;
	L(vcb, vcbClpSiz) = AL_BLK_SIZE;
	L(vcb, vcbNxtCNID) = NextCNID;
	W(vcb, vcbFreeBks) = free_blocks();
	volume_name(vcb + vcbVN);
	W(vcb, vcbFSID) = MY_FSID;
	L(vcb, vcbFilCnt) = 1;
	L(vcb, vcbDirCnt) = 1;

	res = UT_AddNewVCB(DriveNum, &vref, vcb);
	if (res != noErr)
		return res;
	Mac_PostEvent(7, DriveNum);		/* diskEvt */
	W(pb, ioVRefNum) = vref;
	return noErr;
}

static LONG fs_get_vol_info(UBYTE *pb, UBYTE *vcb, BOOL hfs)
{
	if (P(pb, ioNamePtr))
		MemCopy(P(pb, ioNamePtr), vcb + vcbVN, 28);
	L(pb, ioVCrDate) = L(vcb, vcbCrDate);
	L(pb, ioVLsMod) = L(vcb, vcbLsMod);
	W(pb, ioVAtrb) = W(vcb, vcbAtrb);
	W(pb, ioVNmFls) = 1;
	W(pb, ioVBitMap) = 0;
	W(pb, ioAllocPtr) = 0;
	W(pb, ioVNmAlBlks) = 0xffff;
	L(pb, ioVAlBlkSiz) = AL_BLK_SIZE;
	L(pb, ioVClpSiz) = AL_BLK_SIZE;
	W(pb, ioAlBlSt) = 0;
	L(pb, ioVNxtCNID) = NextCNID;
	W(vcb, vcbFreeBks) = free_blocks();
	W(pb, ioVFrBlk) = W(vcb, vcbFreeBks);
	if (hfs) {
		W(pb, ioVSigWord) = 0x4244;
		W(pb, ioVDrvInfo) = DriveNum;
		W(pb, ioVDRefNum) = AFD_REFNUM;
		W(pb, ioVFSID) = MY_FSID;
		L(pb, ioVBkUp) = 0;
		W(pb, ioVSeqNum) = 0;
		L(pb, ioVWrCnt) = 0;
		L(pb, ioVFilCnt) = 1;
		L(pb, ioVDirCnt) = 1;
		MemSet(pb + ioVFndrInfo, 32);
	}
	return noErr;
}

static LONG fs_get_vol_parms(UBYTE *pb)
{
	UBYTE buf[20];
	ULONG n = L(pb, ioReqCount);

	MemSet(buf, 20);
	W(buf, 0) = 2;				/* vMVersion */
	L(buf, 2) = kNoMiniFndr | kNoVNEdit | kNoLclSync | kTrshOffLine |
		    kNoSwitchTo | kNoBootBlks | kNoSysDir | kHasExtFSVol;
	if (n > 20)
		n = 20;
	MemCopy(P(pb, ioBuffer), buf, n);
	L(pb, ioActCount) = n;
	return noErr;
}

static LONG fs_set_vol(UBYTE *pb, UBYTE *vcb, BOOL hfs)
{
	ULONG dirID;
	LONG refNum;

	if (hfs) {
		struct Item *it;
		LONG res = get_item(pb, L(pb, ioWDDirID), &it, FALSE);
		if (res != noErr)
			return res;
		if (stat_item(it) != XTYPE_DIR)
			return dirNFErr;
		dirID = it->id;
		refNum = (WORD)W(vcb, vcbVRefNum);
	} else if (UT_CheckWDRefNum((WORD)W(pb, ioVRefNum)) != noErr) {
		dirID = fsRtDirID;		/* volume refNum */
		refNum = (WORD)W(vcb, vcbVRefNum);
	} else {
		dirID = 0;			/* WD refNum */
		refNum = (WORD)W(pb, ioVRefNum);
	}
	return UT_SetDefaultVol(0, dirID, refNum);
}

static LONG fs_get_wd_info(UBYTE *pb, UBYTE *vcb)
{
	APTR wdcb = NULL;
	LONG res;

	if (W(pb, ioWDIndex) == 0 && W(pb, ioVRefNum) == W(vcb, vcbVRefNum)) {
		L(pb, ioWDProcID) = 0;
		W(pb, ioWDVRefNum) = W(vcb, vcbVRefNum);
		if (P(pb, ioNamePtr))
			MemCopy(P(pb, ioNamePtr), vcb + vcbVN, 28);
		L(pb, ioWDDirID) = fsRtDirID;
		return noErr;
	}
	res = UT_ResolveWDCB(L(pb, ioWDProcID), (WORD)W(pb, ioWDIndex),
			     (WORD)W(pb, ioVRefNum), &wdcb);
	if (res != noErr)
		return res;
	L(pb, ioWDProcID) = L(wdcb, wdProcID);
	W(pb, ioWDVRefNum) = W(P(wdcb, wdVCBPtr), vcbVRefNum);
	if (P(pb, ioNamePtr))
		MemCopy(P(pb, ioNamePtr), P(wdcb, wdVCBPtr) + vcbVN, 28);
	L(pb, ioWDDirID) = L(wdcb, wdDirID);
	return noErr;
}

/* ------------------------------------------------------------------ */
/* Catalog information                                                 */

/* common part of GetFileInfo/GetCatInfo for files */
static void fill_file_info(UBYTE *pb, struct Item *it, BOOL hfs)
{
	ULONG size = ExtFSReq.size, mtime = ExtFSReq.mtime, rsize;
	BOOL locked = VolLocked || (ExtFSReq.prot & FIBF_WRITE);

	if (P(pb, ioNamePtr))
		PStr(P(pb, ioNamePtr), it->gname, 31);
	W(pb, ioFRefNum) = 0;
	B(pb, ioFlAttrib) = locked ? faLocked : 0;
	B(pb, ioACUser) = 0;
	L(pb, ioDirID) = it->id;
	L(pb, ioFlCrDat) = mtime;
	L(pb, ioFlMdDat) = mtime;
	W(pb, ioFlStBlk) = 0;
	L(pb, ioFlLgLen) = size;
	L(pb, ioFlPyLen) = phys_len(size);
	W(pb, ioFlRStBlk) = 0;
	rsize = rfork_size(it);
	L(pb, ioFlRLgLen) = rsize;
	L(pb, ioFlRPyLen) = phys_len(rsize);
	get_finfo(it, FALSE, pb + ioFlFndrInfo, hfs ? pb + ioFlXFndrInfo : NULL);
	if (hfs) {
		L(pb, ioFlBkDat) = 0;
		L(pb, ioFlParID) = parent_id(it);
		L(pb, ioFlClpSiz) = 0;
	}
}

static LONG fs_get_file_info(UBYTE *pb, BOOL hfs, ULONG dirID)
{
	struct Item *it;
	WORD index = (WORD)W(pb, ioFDirIndex);
	LONG res;

	if (index <= 0)
		res = get_item(pb, dirID, &it, FALSE);
	else {
		ULONG cur;
		struct Item *dir;
		if ((res = get_current_dir(pb, dirID, &cur, TRUE)) != noErr)
			return res;
		if (!(dir = item_by_id(cur)))
			return dirNFErr;
		res = get_indexed(dir, index, TRUE, &it);
	}
	if (res != noErr)
		return res;
	if (stat_item(it) != XTYPE_FILE)
		return fnfErr;
	fill_file_info(pb, it, hfs);
	return noErr;
}

static LONG fs_get_cat_info(UBYTE *pb)
{
	struct Item *it;
	WORD index = (WORD)W(pb, ioFDirIndex);
	LONG res = noErr, type;

	if (index < 0) {
		it = item_by_id(L(pb, ioDrDirID));
		if (!it)
			return dirNFErr;
	} else if (index == 0)
		res = get_item(pb, L(pb, ioDirID), &it, FALSE);
	else {
		ULONG cur;
		struct Item *dir;
		if ((res = get_current_dir(pb, L(pb, ioDirID), &cur, TRUE)) != noErr)
			return res;
		if (!(dir = item_by_id(cur)))
			return dirNFErr;
		res = get_indexed(dir, index, FALSE, &it);
	}
	if (res != noErr)
		return res;

	type = stat_item(it);
	if (type == XTYPE_NONE)
		return index < 0 ? dirNFErr : fnfErr;
	if (index < 0 && type != XTYPE_DIR)
		return dirNFErr;

	if (type == XTYPE_FILE) {
		fill_file_info(pb, it, TRUE);
		return noErr;
	}

	/* directory */
	{
		ULONG mtime = ExtFSReq.mtime;
		if (P(pb, ioNamePtr)) {
			if (it->parent)
				PStr(P(pb, ioNamePtr), it->gname, 31);
			else {
				UBYTE vn[28];
				volume_name(vn);
				MemCopy(P(pb, ioNamePtr), vn, vn[0] + 1);
			}
		}
		W(pb, ioFRefNum) = 0;
		B(pb, ioFlAttrib) = faIsDir;
		B(pb, ioACUser) = 0;
		L(pb, ioDrDirID) = it->id;
		L(pb, ioFlParID) = parent_id(it);
		L(pb, ioFlCrDat) = mtime;
		L(pb, ioFlMdDat) = mtime;
		L(pb, ioFlBkDat) = 0;
		get_finfo(it, TRUE, pb + ioFlFndrInfo, pb + ioFlXFndrInfo);
		ExtFSReq.path = item_path(it);
		W(pb, ioDrNmFls) = DosCall(XOP_DIRCOUNT) ? 0 : ExtFSReq.actual;
	}
	return noErr;
}

/* ------------------------------------------------------------------ */
/* Files                                                               */

static LONG fs_open(UBYTE *pb, ULONG dirID, UBYTE *vcb, BOOL rsrc)
{
	struct Item *it;
	APTR f = NULL;
	UBYTE *fcb;
	UBYTE finfo[16];
	BPTR fh = 0;
	ULONG size = 0;
	UWORD refNum = 0;
	UBYTE perm = B(pb, ioPermssn);
	BOOL write, locked;
	LONG res;

	if ((res = get_item(pb, dirID, &it, FALSE)) != noErr)
		return res;
	if (stat_item(it) != XTYPE_FILE)
		return fnfErr;
	locked = VolLocked || (ExtFSReq.prot & FIBF_WRITE);
	if (!rsrc)
		size = ExtFSReq.size;

	/* fsCurPerm: write if possible; fsRdPerm: read; else write */
	write = perm != fsRdPerm;
	if (write && locked) {
		if (perm != fsCurPerm)
			return VolLocked ? wPrErr : fLckdErr;
		write = FALSE;
	}

	ExtFSReq.path = rsrc ? aux_path(it, ".rsrc") : item_path(it);
	ExtFSReq.index = write ? (rsrc ? 2 : 1) : 0;
	if (DosCall(XOP_OPEN) == 0) {
		fh = ExtFSReq.fh;
		size = ExtFSReq.size;
	} else if (!rsrc || write)
		return MacErr(ExtFSReq.err);
	/* else: no resource fork to read, an empty "pseudo" fork */

	res = UT_AllocateFCB(&refNum, &f);
	if (res != noErr) {
		if (fh) {
			ExtFSReq.fh = fh;
			DosCall(XOP_CLOSE);
		}
		return res;
	}
	fcb = f;
	W(pb, ioRefNum) = refNum;
	L(fcb, fcbFlNm) = it->id;
	B(fcb, fcbFlags) = (rsrc ? fcbResourceMask : 0) | (write ? fcbWriteMask : 0);
	L(fcb, fcbEOF) = size;
	L(fcb, fcbPLen) = phys_len(size);
	L(fcb, fcbCrPs) = 0;
	P(fcb, fcbVPtr) = vcb;
	L(fcb, fcbClmpSize) = AL_BLK_SIZE;
	get_finfo(it, FALSE, finfo, NULL);
	L(fcb, fcbFType) = L(finfo, 0);
	L(fcb, fcbCatPos) = (ULONG)fh;		/* 0: pseudo resource fork */
	L(fcb, fcbDirID) = parent_id(it);
	PStr(fcb + fcbCName, it->gname, 31);
	return noErr;
}

static LONG fs_close(UBYTE *pb)
{
	UBYTE *fcb = find_fcb(pb);

	if (!fcb)
		return rfNumErr;
	if (L(fcb, fcbFlNm) == 0)
		return fnOpnErr;
	if (L(fcb, fcbCatPos)) {
		ExtFSReq.fh = (BPTR)L(fcb, fcbCatPos);
		DosCall(XOP_CLOSE);
	}
	L(fcb, fcbCatPos) = 0;
	return UT_ReleaseFCB((WORD)W(pb, ioRefNum));
}

/* new position from ioPosMode/ioPosOffset; -1 if invalid */
static LONG new_pos(UBYTE *pb, UBYTE *fcb)
{
	LONG off = (LONG)L(pb, ioPosOffset);

	switch (W(pb, ioPosMode) & 3) {
	case fsFromStart:	return off;
	case fsFromLEOF:	return (LONG)L(fcb, fcbEOF) + off;
	case fsFromMark:	return (LONG)L(fcb, fcbCrPs) + off;
	default:		return (LONG)L(fcb, fcbCrPs);	/* fsAtMark */
	}
}

static LONG fs_read(UBYTE *pb)
{
	UBYTE *fcb = find_fcb(pb);
	LONG pos, req, avail;

	L(pb, ioActCount) = 0;
	if (!fcb)
		return rfNumErr;
	if (L(fcb, fcbFlNm) == 0)
		return fnOpnErr;
	req = (LONG)L(pb, ioReqCount);
	if (req < 0)
		return paramErr;
	pos = new_pos(pb, fcb);
	if (pos < 0)
		return posErr;
	if ((ULONG)pos > L(fcb, fcbEOF)) {
		L(pb, ioPosOffset) = L(fcb, fcbCrPs);
		return eofErr;
	}
	avail = (LONG)L(fcb, fcbEOF) - pos;
	if (req > avail)
		req = avail;
	if (req > 0 && L(fcb, fcbCatPos)) {
		ExtFSReq.fh = (BPTR)L(fcb, fcbCatPos);
		ExtFSReq.pos = pos;
		ExtFSReq.buf = P(pb, ioBuffer);
		ExtFSReq.len = req;
		if (DosCall(XOP_READ))
			return ioErr;
		req = ExtFSReq.actual;
	} else if (!L(fcb, fcbCatPos))
		req = 0;
	pos += req;
	L(fcb, fcbCrPs) = pos;
	L(pb, ioPosOffset) = pos;
	L(pb, ioActCount) = req;
	return req == (LONG)L(pb, ioReqCount) ? noErr : eofErr;
}

static LONG fs_write(UBYTE *pb)
{
	UBYTE *fcb = find_fcb(pb);
	LONG pos, req, done = 0;

	L(pb, ioActCount) = 0;
	if (!fcb)
		return rfNumErr;
	if (L(fcb, fcbFlNm) == 0)
		return fnOpnErr;
	if (!(B(fcb, fcbFlags) & fcbWriteMask) || !L(fcb, fcbCatPos))
		return wrPermErr;
	req = (LONG)L(pb, ioReqCount);
	if (req < 0)
		return paramErr;
	pos = new_pos(pb, fcb);
	if (pos < 0)
		return posErr;
	if (req > 0) {
		ExtFSReq.fh = (BPTR)L(fcb, fcbCatPos);
		ExtFSReq.pos = pos;
		ExtFSReq.buf = P(pb, ioBuffer);
		ExtFSReq.len = req;
		if (DosCall(XOP_WRITE))
			return MacErr(ExtFSReq.err);
		done = ExtFSReq.actual;
	}
	pos += done;
	L(fcb, fcbCrPs) = pos;
	L(pb, ioPosOffset) = pos;
	L(pb, ioActCount) = done;
	if ((ULONG)pos > L(fcb, fcbEOF)) {
		L(fcb, fcbEOF) = pos;
		L(fcb, fcbPLen) = phys_len(pos);
		UT_AdjustEOF((WORD)W(pb, ioRefNum));
	}
	return done == req ? noErr : dskFulErr;
}

static LONG fs_set_eof(UBYTE *pb)
{
	UBYTE *fcb = find_fcb(pb);
	ULONG size = L(pb, ioMisc);

	if (!fcb)
		return rfNumErr;
	if (L(fcb, fcbFlNm) == 0)
		return fnOpnErr;
	if (!(B(fcb, fcbFlags) & fcbWriteMask) || !L(fcb, fcbCatPos))
		return wrPermErr;
	ExtFSReq.fh = (BPTR)L(fcb, fcbCatPos);
	ExtFSReq.len = size;
	if (DosCall(XOP_SETSIZE))
		return MacErr(ExtFSReq.err);
	L(fcb, fcbEOF) = size;
	L(fcb, fcbPLen) = phys_len(size);
	if (L(fcb, fcbCrPs) > size)
		L(fcb, fcbCrPs) = size;
	UT_AdjustEOF((WORD)W(pb, ioRefNum));
	return noErr;
}

static LONG fs_get_eof(UBYTE *pb)
{
	UBYTE *fcb = find_fcb(pb);
	if (!fcb)
		return rfNumErr;
	if (L(fcb, fcbFlNm) == 0)
		return fnOpnErr;
	L(pb, ioMisc) = L(fcb, fcbEOF);
	return noErr;
}

static LONG fs_get_fpos(UBYTE *pb)
{
	UBYTE *fcb = find_fcb(pb);
	L(pb, ioReqCount) = 0;
	L(pb, ioActCount) = 0;
	W(pb, ioPosMode) = 0;
	if (!fcb)
		return rfNumErr;
	if (L(fcb, fcbFlNm) == 0)
		return fnOpnErr;
	L(pb, ioPosOffset) = L(fcb, fcbCrPs);
	return noErr;
}

static LONG fs_set_fpos(UBYTE *pb)
{
	UBYTE *fcb = find_fcb(pb);
	LONG pos;
	if (!fcb)
		return rfNumErr;
	if (L(fcb, fcbFlNm) == 0)
		return fnOpnErr;
	pos = new_pos(pb, fcb);
	if (pos < 0)
		return posErr;
	if ((ULONG)pos > L(fcb, fcbEOF))
		return eofErr;
	L(fcb, fcbCrPs) = pos;
	L(pb, ioPosOffset) = pos;
	return noErr;
}

static LONG fs_get_fcb_info(UBYTE *pb, UBYTE *vcb)
{
	UBYTE *fcb = NULL;
	WORD index = (WORD)W(pb, ioFCBIndx);

	if (index == 0)
		fcb = find_fcb(pb);
	else {
		UWORD ref = 0;
		APTR f = NULL;
		WORD i;
		LONG res;
		for (i = 0; i < index; i++) {
			res = UT_IndexFCB(vcb, &ref, &f);
			if (res != noErr)
				return res;
		}
		W(pb, ioRefNum) = ref;
		fcb = f;
	}
	if (!fcb)
		return rfNumErr;
	if (P(pb, ioNamePtr))
		MemCopy(P(pb, ioNamePtr), fcb + fcbCName, fcb[fcbCName] + 1);
	L(pb, ioFCBFlNm) = L(fcb, fcbFlNm);
	B(pb, ioFCBFlags) = B(fcb, fcbFlags);
	W(pb, ioFCBStBlk) = W(fcb, fcbSBlk);
	L(pb, ioFCBEOF) = L(fcb, fcbEOF);
	L(pb, ioFCBPLen) = L(fcb, fcbPLen);
	L(pb, ioFCBCrPs) = L(fcb, fcbCrPs);
	W(pb, ioFCBVRefNum) = W(P(fcb, fcbVPtr), vcbVRefNum);
	L(pb, ioFCBClpSiz) = L(fcb, fcbClmpSize);
	L(pb, ioFCBParID) = L(fcb, fcbDirID);
	return noErr;
}

/* ------------------------------------------------------------------ */
/* Changing the catalog                                                */

static void set_item_name(struct Item *it, const char *aname);

static LONG fs_create(UBYTE *pb, ULONG dirID, BOOL dir)
{
	struct Item *it;
	LONG res;

	if (VolLocked)
		return wPrErr;
	if ((res = get_item(pb, dirID, &it, FALSE)) != noErr)
		return res;
	if (!it->parent)
		return bdNamErr;
	if (stat_item(it) != XTYPE_NONE)
		return dupFNErr;
	/* The item may be known from an earlier question about this name in
	   another spelling (items are found without regard to case, and one
	   that does not exist yet is noted as it was asked for). Seen with the
	   Finder of Mac OS 8.1 copying a folder: it asks for "CruncH" and then
	   creates "Crunch". The new file gets the spelling of this request. */
	{
		UBYTE *np = P(pb, ioNamePtr);
		if (np && np[0]) {
			static char want[XNAME_MAX];
			LONG len = np[0], st = 0, i;
			if (np[len] == ':')
				len--;			/* "name:" */
			for (i = 1; i <= len; i++)
				if (np[i] == ':')
					st = i;		/* after the last ':' */
			if (len > st) {
				MacToAmigaName(want, np + st + 1, len - st);
				for (i = 0; want[i] && want[i] == it->aname[i]; i++)
					;
				if ((want[i] || it->aname[i]) && NameEq(want, it->aname))
					set_item_name(it, want);
			}
		}
	}
	ExtFSReq.path = item_path(it);
	if (DosCall(dir ? XOP_MKDIR : XOP_CREATE))
		return MacErr(ExtFSReq.err);
	if (dir)
		L(pb, ioDirID) = it->id;
	return noErr;
}

/* remove the .finf/.rsrc companions of an item (errors ignored) */
static void delete_aux(struct Item *it)
{
	ExtFSReq.path = aux_path(it, ".finf");
	DosCall(XOP_DELETE);
	ExtFSReq.path = aux_path(it, ".rsrc");
	DosCall(XOP_DELETE);
}

static LONG fs_delete(UBYTE *pb, ULONG dirID)
{
	struct Item *it;
	LONG res, type;

	if (VolLocked)
		return wPrErr;
	if ((res = get_item(pb, dirID, &it, FALSE)) != noErr)
		return res;
	if (!it->parent)
		return fBsyErr;
	type = stat_item(it);
	if (type == XTYPE_NONE)
		return fnfErr;
	if (type == XTYPE_DIR) {
		/* the hidden helper directories inside (empty if the folder is) */
		char *p = item_path(it);
		AddComp(p, ".finf");
		ExtFSReq.path = p;
		DosCall(XOP_DELETE);
		p = item_path(it);
		AddComp(p, ".rsrc");
		ExtFSReq.path = p;
		DosCall(XOP_DELETE);
	}
	ExtFSReq.path = item_path(it);
	if (DosCall(XOP_DELETE))
		return MacErr(ExtFSReq.err);
	delete_aux(it);
	return noErr;
}

/* a lookup of a not (yet) existing name leaves an item behind; take it
   out of the way before another item gets that name */
static void forget_item(struct Item *keep, struct Item *parent, const char *aname)
{
	struct Item *it;
	for (it = Items; it; it = it->next)
		if (it != keep && it->parent == parent && NameEq(it->aname, aname)) {
			it->aname[0] = '\0';
			it->gname[0] = '\0';
		}
}

/* give an item a new AmigaDOS name (after a successful rename) */
static void set_item_name(struct Item *it, const char *aname)
{
	LONG n = StrLen(aname);
	char *s = AllocVec(n + 1, MEMF_PUBLIC);
	if (!s)
		return;
	MemCopy(s, aname, n + 1);
	forget_item(it, it->parent, aname);
	FreeVec(it->aname);
	it->aname = s;
	AmigaToMacName(it->gname, aname);
}

/* move the companion file of it (in dir "aux") to newparent/newname */
static void move_aux(struct Item *it, struct Item *newparent, const char *newname,
		     const char *aux)
{
	static char dest[XPATH_MAX];

	ExtFSReq.path = aux_path(it, aux);
	if (DosCall(XOP_STAT))
		return;				/* no companion file */
	build_path(newparent, dest);
	AddComp(dest, aux);
	ExtFSReq.path = dest;
	DosCall(XOP_MKDIR);			/* may exist already */
	AddComp(dest, newname);
	ExtFSReq.path = aux_path(it, aux);
	ExtFSReq.path2 = dest;
	DosCall(XOP_RENAME);
}

static LONG fs_rename(UBYTE *pb, ULONG dirID)
{
	struct Item *it;
	UBYTE *newname = P(pb, ioMisc);
	char aname[XNAME_MAX];
	static char dest[XPATH_MAX];
	LONG res;

	if (VolLocked)
		return wPrErr;
	if (!newname || !newname[0])
		return bdNamErr;
	if ((res = get_item(pb, dirID, &it, FALSE)) != noErr)
		return res;
	if (!it->parent)
		return paramErr;			/* volume name: kNoVNEdit */
	if (stat_item(it) == XTYPE_NONE)
		return fnfErr;
	MacToAmigaName(aname, newname + 1, newname[0]);
	build_path(it->parent, dest);
	AddComp(dest, aname);
	ExtFSReq.path = item_path(it);
	ExtFSReq.path2 = dest;
	if (DosCall(XOP_RENAME))
		return MacErr(ExtFSReq.err);
	move_aux(it, it->parent, aname, ".finf");
	move_aux(it, it->parent, aname, ".rsrc");
	set_item_name(it, aname);
	return noErr;
}

static LONG fs_cat_move(UBYTE *pb)
{
	struct Item *it, *dir;
	UBYTE *name = P(pb, ioNamePtr);
	static char dest[XPATH_MAX];
	LONG res;

	if (VolLocked)
		return wPrErr;
	if ((res = get_item(pb, L(pb, ioDirID), &it, FALSE)) != noErr)
		return res;
	/* destination: ioNewName relative to ioNewDirID */
	P(pb, ioNamePtr) = P(pb, ioNewName);
	res = get_item(pb, L(pb, ioNewDirID), &dir, FALSE);
	P(pb, ioNamePtr) = name;
	if (res != noErr)
		return res;
	if (!it->parent)
		return bdNamErr;
	if (stat_item(it) == XTYPE_NONE)
		return fnfErr;
	if (stat_item(dir) != XTYPE_DIR)
		return dirNFErr;
	build_path(dir, dest);
	AddComp(dest, it->aname);
	ExtFSReq.path = item_path(it);
	ExtFSReq.path2 = dest;
	if (DosCall(XOP_RENAME))
		return MacErr(ExtFSReq.err);
	move_aux(it, dir, it->aname, ".finf");
	move_aux(it, dir, it->aname, ".rsrc");
	forget_item(it, dir, it->aname);
	it->parent = dir;
	return noErr;
}

/* Finder info (16 bytes at pb+32) and extended info (16 bytes at pb+84,
   only for HFS calls) into .finf/<name>; modification date */
static LONG set_info(UBYTE *pb, struct Item *it, BOOL isdir, BOOL hfs)
{
	UBYTE buf[32];
	ULONG mtime = L(pb, ioFlMdDat);

	if (VolLocked)
		return wPrErr;
	if (it->parent) {
		get_finfo(it, isdir, buf, buf + 16);
		MemCopy(buf, pb + ioFlFndrInfo, 16);
		if (hfs)
			MemCopy(buf + 16, pb + ioFlXFndrInfo, 16);
		ExtFSReq.path = aux_path(it, ".finf");
		ExtFSReq.buf = buf;
		ExtFSReq.len = 32;
		if (DosCall(XOP_WRITEFILE))
			return MacErr(ExtFSReq.err);
	}
	if (mtime) {
		ExtFSReq.path = item_path(it);
		ExtFSReq.mtime = mtime;
		DosCall(XOP_SETDATE);			/* errors ignored */
	}
	return noErr;
}

static LONG fs_set_file_info(UBYTE *pb, BOOL hfs, ULONG dirID)
{
	struct Item *it;
	LONG res;

	if ((res = get_item(pb, dirID, &it, FALSE)) != noErr)
		return res;
	if (stat_item(it) != XTYPE_FILE)
		return fnfErr;
	return set_info(pb, it, FALSE, hfs);
}

static LONG fs_set_cat_info(UBYTE *pb)
{
	struct Item *it;
	LONG res, type;

	if ((res = get_item(pb, L(pb, ioDirID), &it, FALSE)) != noErr)
		return res;
	type = stat_item(it);
	if (type == XTYPE_NONE)
		return fnfErr;
	return set_info(pb, it, type == XTYPE_DIR, TRUE);
}

/* ------------------------------------------------------------------ */
/* Entry points (called by the stubs in MacEmulExtFS.asm)              */

LONG ExtFS_Comm(LONG message, UBYTE *pb)
{
	if (ExtFSLogOn) {
		LogS("Comm ");
		LogN(message);
		LogEnd();
	}
	switch (message) {
	case ffsNopMessage:
	case ffsLoadMessage:
	case ffsUnloadMessage:
		return noErr;
	case ffsGetIconMessage:
		/* FSMGetIconRec: iconBufferPtr +2, requestSize +6, actualSize
		   +10, iconType +14 */
		if (B(pb, 14) == 1 && L(pb, 6) >= sizeof(VolIcon)) {	/* kLargeIcon */
			MemCopy(P(pb, 2), VolIcon, sizeof(VolIcon));
			L(pb, 10) = sizeof(VolIcon);
			return noErr;
		}
		return afpItemNotFound;
	case ffsIDDiskMessage:
		return (WORD)W(pb, ioVRefNum) == DriveNum ? noErr : extFSErr;
	case ffsIDVolMountMessage:
		return L(P(pb, ioBuffer), 2) == MY_MEDIA ? noErr : extFSErr;
	default:
		return fsmUnknownFSMMessageErr;
	}
}

static LONG do_hfs(UBYTE *vcb, LONG select, UBYTE *pb)
{
	UWORD trap = (UWORD)select & 0xf0ff;
	BOOL hfs = (select & kHFSMask) != 0;
	ULONG dirID = hfs ? L(pb, ioDirID) : 0;

	switch (trap) {
	case kFSMOpen:		return fs_open(pb, dirID, vcb, FALSE);
	case kFSMOpenRF:	return fs_open(pb, dirID, vcb, TRUE);
	case kFSMClose:		return fs_close(pb);
	case kFSMRead:		return fs_read(pb);
	case kFSMWrite:		return fs_write(pb);
	case kFSMSetEOF:	return fs_set_eof(pb);
	case kFSMCreate:	return fs_create(pb, dirID, FALSE);
	case kFSMDirCreate:	return fs_create(pb, L(pb, ioDirID), TRUE);
	case kFSMDelete:	return fs_delete(pb, dirID);
	case kFSMRename:	return fs_rename(pb, dirID);
	case kFSMCatMove:	return fs_cat_move(pb);
	case kFSMSetFileInfo:	return fs_set_file_info(pb, hfs, dirID);
	case kFSMSetCatInfo:	return fs_set_cat_info(pb);
	case kFSMAllocate:
		L(pb, ioActCount) = L(pb, ioReqCount);
		return VolLocked ? wPrErr : noErr;
	case kFSMGetVolInfo:	return fs_get_vol_info(pb, vcb, hfs);
	case kFSMGetFileInfo:	return fs_get_file_info(pb, hfs, dirID);
	case kFSMUnmountVol:	return UT_DisposeVCB(vcb);
	case kFSMMountVol:
		return (WORD)W(pb, ioVRefNum) == DriveNum ? noErr : extFSErr;
	case kFSMGetEOF:	return fs_get_eof(pb);
	case kFSMGetVol:	return UT_GetDefaultVol(pb);
	case kFSMSetVol:	return fs_set_vol(pb, vcb, hfs);
	case kFSMGetFPos:	return fs_get_fpos(pb);
	case kFSMSetFPos:	return fs_set_fpos(pb);
	case kFSMOpenWD:	return UT_AllocateWDCB(pb);
	case kFSMCloseWD:	return UT_ReleaseWDCB((WORD)W(pb, ioVRefNum));
	case kFSMGetWDInfo:	return fs_get_wd_info(pb, vcb);
	case kFSMGetFCBInfo:	return fs_get_fcb_info(pb, vcb);
	case kFSMGetCatInfo:	return fs_get_cat_info(pb);
	case kFSMGetVolParms:	return fs_get_vol_parms(pb);
	case kFSMVolumeMount:	return fs_volume_mount(pb);
	case kFSMEject:
	case kFSMOffline:
	case kFSMFlushVol:
	case kFSMFlushFile:
		return noErr;
	case kFSMSetFilLock:
	case kFSMRstFilLock:
	case kFSMSetFilType:
	case kFSMSetVolInfo:
		return VolLocked ? wPrErr : noErr;
	default:
		return paramErr;
	}
}

LONG ExtFS_HFS(UBYTE *vcb, LONG select, UBYTE *pb)
{
	LONG res;

	if (ExtFSLogOn) {
		LogS("HFS ");
		LogX(select & 0xffff);
		LogS(" vref ");
		LogN((WORD)W(pb, ioVRefNum));
		LogS(" w24 ");
		LogN((WORD)W(pb, 24));
		LogS(" w28 ");
		LogN((WORD)W(pb, 28));
		LogS(" l48 ");
		LogN((LONG)L(pb, 48));
		LogS(" name ");
		LogP(P(pb, ioNamePtr));
		LogEnd();
	}
	res = do_hfs(vcb, select, pb);
	if (ExtFSLogOn) {
		LogS("  -> ");
		LogN(res);
		if (res == noErr) {
			LogS(" l48 ");
			LogN((LONG)L(pb, 48));
			LogS(" b30 ");
			LogX(B(pb, 30));
			LogS(" l100 ");
			LogN((LONG)L(pb, 100));
			LogS(" name ");
			LogP(P(pb, ioNamePtr));
		}
		LogEnd();
	}
	return res;
}

/* first free drive number from 8 on (drive queue at $308) */
static WORD free_drive_number(void)
{
	WORD n;
	for (n = 8; n < 64; n++) {
		UBYTE *q = *(UBYTE **)0x30A;		/* DrvQHdr.qHead */
		BOOL used = FALSE;
		for (; q; q = *(UBYTE **)q)
			if ((WORD)W(q, 6) == n)		/* dQDrive */
				used = TRUE;
		if (!used)
			return n;
	}
	return 0;
}

/* Forget every item: the list is freed and the numbering starts again.
   Amiga context after the emulation, or Mac context before a new mount. */
void ExtFS_Forget(void)
{
	struct Item *it, *next;
	for (it = Items; it; it = next) {
		next = it->next;
		FreeVec(it->aname);
		FreeVec(it);
	}
	Items = NULL;
	RootItem = NULL;
	NextCNID = fsUsrCNID;
	Installed = FALSE;
	ExtFSDrive = 0;
}

/* Install the file system and mount the volume (Mac context, once after
   Mac OS has started; called from PatchAfterFinder). The Mac calls it again
   after a restart (Special > Restart, or a reset): the old Mac has left
   nothing behind but our own lists and the files it had open. */
void ExtFS_Install(void)
{
	LONG resp = 0;

	if (!ExtFSFolder[0] || !ExtFSHelperTask)
		return;
	if (Installed) {
		DosCall(XOP_CLOSEALL);
		ExtFS_Forget();
	}
	Installed = TRUE;
	if (ExtFSLogOn) { LogS("Install: start"); LogEnd(); }

	/* File System Manager 1.2 or newer (Mac OS 7.5) */
	if (Mac_Gestalt(0x66732020, &resp) != noErr || !(resp & (1 << 2))) {
		if (ExtFSLogOn) { LogS("Install: no FSM, 'fs  ' "); LogX(resp); LogEnd(); }
		return;					/* 'fs  ': HasFSM */
	}
	if (Mac_Gestalt(0x66736D20, &resp) != noErr || resp < 0x0120) {
		if (ExtFSLogOn) { LogS("Install: FSM too old "); LogX(resp); LogEnd(); }
		return;					/* 'fsm ' version */
	}
	if (ExtFSLogOn) { LogS("Install: FSM "); LogX(resp); LogEnd(); }

	RootItem = new_item(NULL, "");
	if (!RootItem || stat_item(RootItem) != XTYPE_DIR) {
		if (ExtFSLogOn) { LogS("Install: folder not found, IoErr "); LogN(ExtFSReq.err); LogEnd(); }
		return;
	}

	/* fake drive (HD20 type, locked, our FSID) */
	DriveNum = free_drive_number();
	if (!DriveNum)
		return;
	ExtFSDrive = DriveNum;
	MemSet(DrvSts, sizeof(DrvSts));
	B(DrvSts, 2) = 0x80;			/* dsWriteProt */
	B(DrvSts, 3) = 8;			/* dsDiskInPlace: fixed disk */
	B(DrvSts, 4) = 1;			/* dsInstalled */
	W(DrvSts, 10) = 1;			/* dsQType: HD20 */
	W(DrvSts, 16) = MY_FSID;		/* dsQFSID */
	W(DrvSts, 18) = 0xffff;			/* dsDriveSize */
	Mac_AddDrive(((LONG)DriveNum << 16) | (AFD_REFNUM & 0xffff), DrvSts + 6);

	/* FSDRec */
	MemSet(FSDRec, sizeof(FSDRec));
	W(FSDRec, 4) = sizeof(FSDRec);		/* fsdLength */
	W(FSDRec, 6) = 1;			/* fsdVersion1 */
	W(FSDRec, 8) = MY_FSID;
	PStr(FSDRec + 10, "ShapeShifter ExtFS", 31);
	P(FSDRec, 116) = ExtFSCommEntry;	/* fileSystemCommProc */
	P(FSDRec, 132 + 4) = ExtFSHFSEntry;	/* compInterfProc */
	P(FSDRec, 132 + 12) = (UBYTE *)FSStack + FS_STACK_SIZE;	/* stackTop */
	L(FSDRec, 132 + 16) = FS_STACK_SIZE;	/* stackSize */
	L(FSDRec, 132 + 28) = 0xFFFFFFFF;	/* idSector */
	{
		LONG r = Mac_FSMDispatch(0, FSDRec, 0, 0);	/* InstallFS */
		if (ExtFSLogOn) { LogS("Install: drive "); LogN(DriveNum); LogS(", InstallFS "); LogN(r); LogEnd(); }
		if (r != noErr)
			return;
	}
	L(FSDRec, 132) |= 0x80000000 | 0x00080000 | 0x00800000;
					/* enable, resource loaded, does HFS */
	{
		LONG r = Mac_FSMDispatch(5, FSDRec, sizeof(FSDRec), MY_FSID);	/* SetFSInfo */
		if (ExtFSLogOn) { LogS("Install: SetFSInfo "); LogN(r); LogEnd(); }
	}

	/* mount */
	MemSet(MountPB, PB_SIZE);
	MemSet(VMI, sizeof(VMI));
	W(VMI, 0) = sizeof(VMI);		/* vmiLength */
	L(VMI, 2) = MY_MEDIA;			/* vmiMedia */
	P(MountPB, ioBuffer) = VMI;
	{
		LONG r = Mac_HFSDispatch(0x41, MountPB);	/* PBVolumeMount */
		if (ExtFSLogOn) { LogS("Install: VolumeMount "); LogN(r); LogS(" vref "); LogN((WORD)W(MountPB, ioVRefNum)); LogEnd(); }
	}
}
