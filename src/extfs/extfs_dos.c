/*
 * extfs_dos.c - ExtFS helper process (Amiga context), ShapeShifter 3.12
 *
 * Does all AmigaDOS work for the Mac side: the File Manager code runs in
 * the Mac context, where dos.library must not be called. Same pattern as
 * the CDImageTask (MacEmulCDImage.asm): one request block, a signal to
 * the helper, a signal back to ShapeShifter's main task.
 *
 * Names beginning with '.' are hidden from the Mac (.rsrc and .finf hold
 * resource forks and Finder info, like Basilisk II).
 */

#include "extfs_shared.h"

#include <exec/memory.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <proto/exec.h>
#include <proto/dos.h>

struct XReq ExtFSReq;
char ExtFSFolder[XPATH_MAX];
struct Task *ExtFSHelperTask;
ULONG ExtFSReqSet;
ULONG ExtFSDoneSet;
BOOL ExtFSLogOn;

/* log file: opened, appended and closed for every line, so the lines
   survive a crash of the machine */
static char LogName[120];

static void LogWrite(const char *buf, LONG len)
{
	BPTR fh = Open(LogName, MODE_READWRITE);
	if (fh) {
		Seek(fh, 0, OFFSET_END);
		Write(fh, (APTR)buf, len);
		Close(fh);
	}
}

static void LogStr(const char *t)
{
	const char *e = t;
	while (*e)
		e++;
	LogWrite(t, e - t);
}

static void LogNum(LONG v)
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
	LogStr(t + i);
}

static struct Task *MainTask;
static BYTE DoneSig = -1;
static BYTE StartSig = -1;	/* handshake start/stop (main task) */
static ULONG QuitSet;
static volatile BOOL HelperOK;

/* directory enumeration cache: consecutive indices are cheap */
static BPTR DirLock;
static struct FileInfoBlock *DirFIB;
static char DirPath[XPATH_MAX];
static LONG DirIndex;		/* index of the entry in DirFIB, 0 = none */

#define MAC_EPOCH_DIFF	2335305600UL	/* 1.1.1904 -> 1.1.1978 in seconds */

static ULONG MacTime(const struct DateStamp *ds)
{
	return MAC_EPOCH_DIFF + (ULONG)ds->ds_Days * 86400UL +
	       (ULONG)ds->ds_Minute * 60UL + (ULONG)ds->ds_Tick / TICKS_PER_SECOND;
}

static BOOL StrEq(const char *a, const char *b)
{
	while (*a && *a == *b)
		a++, b++;
	return *a == *b;
}

static void StrCpy(char *d, const char *s, LONG max)
{
	while (--max > 0 && *s)
		*d++ = *s++;
	*d = '\0';
}

/* ------------------------------------------------------------------ */

/* Files the Mac has open. The Mac keeps the handle in its FCB; when it is
   restarted or crashes it never closes them, so the helper keeps its own
   list and closes what is left (ShapeShifter 3.26). A file beyond the list
   still works, it just is not closed for the Mac. */
#define MAX_OPEN	128
static BPTR OpenFh[MAX_OPEN];

static void OpenAdd(BPTR fh)
{
	int i;
	for (i = 0; i < MAX_OPEN; i++)
		if (!OpenFh[i]) { OpenFh[i] = fh; return; }
}

static void OpenRemove(BPTR fh)
{
	int i;
	for (i = 0; i < MAX_OPEN; i++)
		if (OpenFh[i] == fh) { OpenFh[i] = 0; return; }
}

static void CloseAll(void)
{
	int i;
	for (i = 0; i < MAX_OPEN; i++)
		if (OpenFh[i]) { Close(OpenFh[i]); OpenFh[i] = 0; }
}

static void DirReset(void)
{
	if (DirLock) {
		UnLock(DirLock);
		DirLock = 0;
	}
	DirIndex = 0;
	DirPath[0] = '\0';
}

/* next visible entry of the cached directory; FALSE at the end */
static BOOL DirNext(void)
{
	while (ExNext(DirLock, DirFIB)) {
		if (DirFIB->fib_FileName[0] != '.')
			return TRUE;
	}
	return FALSE;
}

static void OpDirent(struct XReq *r)
{
	if (r->index < 1) {
		r->err = ERROR_OBJECT_NOT_FOUND;
		return;
	}
	if (!DirLock || !StrEq(DirPath, r->path) || r->index <= DirIndex) {
		DirReset();
		DirLock = Lock((STRPTR)r->path, SHARED_LOCK);
		if (!DirLock || !Examine(DirLock, DirFIB) || DirFIB->fib_DirEntryType <= 0) {
			r->err = DirLock ? ERROR_OBJECT_WRONG_TYPE : IoErr();
			DirReset();
			return;
		}
		StrCpy(DirPath, r->path, XPATH_MAX);
	}
	while (DirIndex < r->index) {
		if (!DirNext()) {
			r->err = ERROR_NO_MORE_ENTRIES;
			DirReset();
			return;
		}
		DirIndex++;
	}
	StrCpy(r->name, DirFIB->fib_FileName, XNAME_MAX);
	r->type = DirFIB->fib_DirEntryType > 0 ? XTYPE_DIR : XTYPE_FILE;
	r->size = DirFIB->fib_Size;
	r->mtime = MacTime(&DirFIB->fib_Date);
	r->prot = DirFIB->fib_Protection;
}

static void OpDircount(struct XReq *r)
{
	BPTR lock = Lock((STRPTR)r->path, SHARED_LOCK);
	LONG n = 0;

	if (!lock) {
		r->err = IoErr();
		return;
	}
	DirReset();		/* DirFIB is reused here */
	if (Examine(lock, DirFIB) && DirFIB->fib_DirEntryType > 0) {
		while (ExNext(lock, DirFIB))
			if (DirFIB->fib_FileName[0] != '.')
				n++;
	} else
		r->err = ERROR_OBJECT_WRONG_TYPE;
	UnLock(lock);
	r->actual = n;
}

static void OpStat(struct XReq *r)
{
	BPTR lock = Lock((STRPTR)r->path, SHARED_LOCK);
	struct FileInfoBlock *fib;

	r->type = XTYPE_NONE;
	if (!lock) {
		r->err = IoErr();
		return;
	}
	fib = AllocDosObject(DOS_FIB, NULL);
	if (fib && Examine(lock, fib)) {
		r->type = fib->fib_DirEntryType > 0 ? XTYPE_DIR : XTYPE_FILE;
		r->size = fib->fib_Size;
		r->mtime = MacTime(&fib->fib_Date);
		r->prot = fib->fib_Protection;
	} else
		r->err = fib ? IoErr() : ERROR_NO_FREE_STORE;
	if (fib)
		FreeDosObject(DOS_FIB, fib);
	UnLock(lock);
}

/* create the parent directory of path (one level, e.g. .rsrc) */
static void MakeParent(const char *path)
{
	char dir[XPATH_MAX];
	char *p;
	BPTR lock;

	StrCpy(dir, path, XPATH_MAX);
	p = PathPart(dir);
	if (p == dir || p[-1] == ':')
		return;
	*p = '\0';
	lock = CreateDir(dir);
	if (lock)
		UnLock(lock);
}

static void OpOpen(struct XReq *r)
{
	BPTR fh;
	struct FileInfoBlock *fib;

	/* MODE_OLDFILE for writing too: it allows read and write with a
	   shared lock. MODE_READWRITE locks exclusively on some file systems
	   (seen on target: Lock() of the open file -> ERROR_OBJECT_IN_USE),
	   and the Mac side must still examine the file while it is open. */
	fh = Open((STRPTR)r->path, MODE_OLDFILE);
	if (!fh && r->index != 0 && IoErr() == ERROR_OBJECT_NOT_FOUND) {
		BPTR nf = Open((STRPTR)r->path, MODE_NEWFILE);
		if (!nf && r->index == 2) {	/* parent (.rsrc) missing? */
			MakeParent(r->path);
			nf = Open((STRPTR)r->path, MODE_NEWFILE);
		}
		if (nf) {
			Close(nf);
			fh = Open((STRPTR)r->path, MODE_OLDFILE);
		}
	}

	r->fh = 0;
	if (!fh) {
		r->err = IoErr();
		return;
	}
	fib = AllocDosObject(DOS_FIB, NULL);
	if (fib && ExamineFH(fh, fib)) {
		r->size = fib->fib_Size;
		r->fh = fh;
		OpenAdd(fh);
	} else {
		r->err = fib ? IoErr() : ERROR_NO_FREE_STORE;
		Close(fh);
	}
	if (fib)
		FreeDosObject(DOS_FIB, fib);
}

static void OpRead(struct XReq *r)
{
	LONG n;

	r->actual = 0;
	if (Seek(r->fh, r->pos, OFFSET_BEGINNING) < 0 && IoErr()) {
		r->err = IoErr();
		return;
	}
	n = Read(r->fh, r->buf, r->len);
	if (n < 0)
		r->err = IoErr();
	else
		r->actual = n;
}

static void OpWrite(struct XReq *r)
{
	LONG n;

	r->actual = 0;
	if (Seek(r->fh, r->pos, OFFSET_BEGINNING) < 0 && IoErr()) {
		r->err = IoErr();
		return;
	}
	n = Write(r->fh, r->buf, r->len);
	if (n < 0)
		r->err = IoErr();
	else
		r->actual = n;
}

static void OpWriteFile(struct XReq *r)
{
	BPTR fh = Open((STRPTR)r->path, MODE_NEWFILE);

	if (!fh) {			/* parent (.finf) missing? */
		MakeParent(r->path);
		fh = Open((STRPTR)r->path, MODE_NEWFILE);
	}
	if (!fh) {
		r->err = IoErr();
		return;
	}
	if (Write(fh, r->buf, r->len) != r->len)
		r->err = IoErr();
	Close(fh);
}

static void OpCreate(struct XReq *r)
{
	BPTR fh, lock = Lock((STRPTR)r->path, SHARED_LOCK);

	if (lock) {
		UnLock(lock);
		r->err = ERROR_OBJECT_EXISTS;
		return;
	}
	fh = Open((STRPTR)r->path, MODE_NEWFILE);
	if (fh)
		Close(fh);
	else
		r->err = IoErr();
}

static void OpMkdir(struct XReq *r)
{
	BPTR lock = CreateDir((STRPTR)r->path);
	if (lock)
		UnLock(lock);
	else
		r->err = IoErr();
}

static void OpSetDate(struct XReq *r)
{
	struct DateStamp ds;
	ULONG t = r->mtime - MAC_EPOCH_DIFF;

	ds.ds_Days = t / 86400;
	t %= 86400;
	ds.ds_Minute = t / 60;
	ds.ds_Tick = (t % 60) * TICKS_PER_SECOND;
	if (!SetFileDate((STRPTR)r->path, &ds))
		r->err = IoErr();
}

static void OpInfo(struct XReq *r)
{
	BPTR lock = Lock((STRPTR)r->path, SHARED_LOCK);
	struct InfoData *id = AllocVec(sizeof(struct InfoData), MEMF_PUBLIC | MEMF_CLEAR);

	r->size = 0;
	r->type = 0;
	if (lock && id && Info(lock, id)) {
		ULONG freeblk = id->id_NumBlocks - id->id_NumBlocksUsed;
		ULONG bpb = id->id_BytesPerBlock;
		/* free bytes, limited to 2 GB */
		r->size = (bpb && freeblk > 0x7fffffffUL / bpb) ? 0x7fffffffUL : freeblk * bpb;
		r->type = id->id_DiskState == ID_WRITE_PROTECTED;
	} else
		r->err = id ? IoErr() : ERROR_NO_FREE_STORE;
	if (id)
		FreeVec(id);
	if (lock)
		UnLock(lock);
}

static void OpReadFile(struct XReq *r)
{
	BPTR fh = Open((STRPTR)r->path, MODE_OLDFILE);
	LONG n;

	r->actual = 0;
	if (!fh) {
		r->err = IoErr();
		return;
	}
	n = Read(fh, r->buf, r->len);
	if (n < 0)
		r->err = IoErr();
	else
		r->actual = n;
	Close(fh);
}

static void DoRequest(struct XReq *r)
{
	if (ExtFSLogOn && r->op != XOP_LOG) {
		LogStr("  dos op ");
		LogNum(r->op);
		if (r->op != XOP_READ && r->op != XOP_CLOSE && r->op != XOP_WRITE &&
		    r->op != XOP_SETSIZE) {
			LogStr(" '");
			LogStr(r->path ? r->path : "");
			LogStr("'");
		}
		LogStr(" index ");
		LogNum(r->index);
		LogStr("\n");
	}
	r->err = 0;
	switch (r->op) {
	case XOP_STAT:		OpStat(r);	break;
	case XOP_DIRENT:	OpDirent(r);	break;
	case XOP_DIRCOUNT:	OpDircount(r);	break;
	case XOP_OPEN:		OpOpen(r);	break;
	case XOP_READ:		OpRead(r);	break;
	case XOP_CLOSE:		OpenRemove(r->fh); Close(r->fh);	break;
	case XOP_CLOSEALL:	DirReset(); CloseAll();	break;
	case XOP_READFILE:	OpReadFile(r);	break;
	case XOP_LOG:
		LogWrite(r->buf, r->len);
		break;
	case XOP_WRITE:		OpWrite(r);	break;
	case XOP_SETSIZE:
		if (SetFileSize(r->fh, r->len, OFFSET_BEGINNING) < 0)
			r->err = IoErr();
		break;
	case XOP_CREATE:	DirReset(); OpCreate(r);	break;
	case XOP_MKDIR:		DirReset(); OpMkdir(r);	break;
	case XOP_DELETE:
		DirReset();
		if (!DeleteFile((STRPTR)r->path))
			r->err = IoErr();
		break;
	case XOP_RENAME:
		DirReset();
		if (!Rename((STRPTR)r->path, (STRPTR)r->path2))
			r->err = IoErr();
		break;
	case XOP_WRITEFILE:	OpWriteFile(r);	break;
	case XOP_SETDATE:	OpSetDate(r);	break;
	case XOP_INFO:		OpInfo(r);	break;
	default:		r->err = ERROR_ACTION_NOT_KNOWN;
	}
	if (ExtFSLogOn && r->op != XOP_LOG) {
		LogStr("    err ");
		LogNum(r->err);
		LogStr(" type ");
		LogNum(r->type);
		LogStr(" actual ");
		LogNum(r->actual);
		LogStr("\n");
	}
}

/* ------------------------------------------------------------------ */
/* The process                                                         */

static void HelperMain(void)
{
	BYTE reqsig, quitsig = -1;

	reqsig = AllocSignal(-1);
	if (reqsig >= 0)
		quitsig = AllocSignal(-1);
	DirFIB = AllocDosObject(DOS_FIB, NULL);
	if (reqsig >= 0 && quitsig >= 0 && DirFIB) {
		ExtFSReqSet = 1UL << reqsig;
		QuitSet = 1UL << quitsig;
		ExtFSHelperTask = FindTask(NULL);
		HelperOK = TRUE;
		if (ExtFSLogOn)
			LogStr("helper running\n");
		Signal(MainTask, 1UL << StartSig);

		for (;;) {
			ULONG sigs = Wait(ExtFSReqSet | QuitSet);
			if (sigs & ExtFSReqSet) {
				DoRequest(&ExtFSReq);
				Signal(MainTask, ExtFSDoneSet);
			}
			if (sigs & QuitSet)
				break;
		}
		DirReset();
		CloseAll();
	}
	if (DirFIB)
		FreeDosObject(DOS_FIB, DirFIB);
	DirFIB = NULL;
	if (quitsig >= 0)
		FreeSignal(quitsig);
	if (reqsig >= 0)
		FreeSignal(reqsig);

	/* leave under Forbid: ShapeShifter may unload the code right after */
	Forbid();
	ExtFSHelperTask = NULL;
	Signal(MainTask, 1UL << StartSig);
}

/* Start the helper (main task, before the emulation starts).
   folder: AmigaDOS path of the folder, "" or NULL = ExtFS off. */
BOOL ExtFS_Start(const char *folder)
{
	struct Process *proc;
	BYTE done;

	ExtFSFolder[0] = '\0';

#ifdef EXTFS_LOG
	/* diagnostic build (make EXTFS_LOG=1): log every request to
	   ShapeShifter-ExtFS.log next to the program; absolute path, the
	   helper process has no PROGDIR: */
	if (!ExtFSLogOn) {
		BPTR fh;
		if (!GetProgramDir() ||
		    !NameFromLock(GetProgramDir(), LogName, sizeof(LogName)) ||
		    !AddPart(LogName, "ShapeShifter-ExtFS.log", sizeof(LogName)))
			StrCpy(LogName, "RAM:ShapeShifter-ExtFS.log", sizeof(LogName));
		fh = Open(LogName, MODE_READWRITE);	/* appended: keeps old runs */
		if (fh) {
			Close(fh);
			ExtFSLogOn = TRUE;
			LogStr("\n=== ShapeShifter ExtFS log\nfolder: '");
			LogStr(folder ? folder : "(none)");
			LogStr("'\n");
		}
	}
#endif

	if (!folder || !folder[0])
		return FALSE;
	MainTask = FindTask(NULL);
	done = AllocSignal(-1);
	StartSig = AllocSignal(-1);
	if (done < 0 || StartSig < 0)
		goto fail;
	DoneSig = done;
	ExtFSDoneSet = 1UL << done;
	SetSignal(0, 1UL << StartSig);
	HelperOK = FALSE;

	proc = CreateNewProcTags(NP_Entry, (ULONG)HelperMain,
				 NP_Name, (ULONG)"ShapeShifter ExtFS",
				 NP_StackSize, 16384,
				 NP_Priority, 1,
				 TAG_DONE);
	if (!proc)
		goto fail;
	Wait(1UL << StartSig);
	if (!HelperOK)
		goto fail;
	StrCpy(ExtFSFolder, folder, XPATH_MAX);
	return TRUE;

fail:
	if (StartSig >= 0)
		FreeSignal(StartSig);
	if (done >= 0)
		FreeSignal(done);
	StartSig = DoneSig = -1;
	return FALSE;
}

/* Stop the helper (main task, after the emulation has ended) */
void ExtFS_Stop(void)
{
	if (!ExtFSHelperTask)
		return;
	SetSignal(0, 1UL << StartSig);
	Signal(ExtFSHelperTask, QuitSet);
	Wait(1UL << StartSig);
	FreeSignal(StartSig);
	FreeSignal(DoneSig);
	StartSig = DoneSig = -1;
	ExtFSFolder[0] = '\0';
	ExtFS_Forget();
	if (ExtFSLogOn)
		LogStr("ExtFS stopped\n");
	ExtFSLogOn = FALSE;
}
