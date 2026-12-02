/*
 * extfs_shared.h - ExtFS (Amiga folder as Mac volume), ShapeShifter 3.12
 *
 * Request block between the Mac side (extfs_mac.c, runs in the Mac
 * context and must not call dos.library) and the helper process
 * (extfs_dos.c), which does all AmigaDOS work. One request at a time:
 * the File Manager calls the file system one after the other.
 */
#ifndef EXTFS_SHARED_H
#define EXTFS_SHARED_H

#include <exec/types.h>
#include <dos/dos.h>

#define XPATH_MAX	512	/* full AmigaDOS path */
#define XNAME_MAX	108	/* AmigaDOS name incl. NUL */

/* operations */
#define XOP_STAT	1	/* path -> type, size, mtime, prot */
#define XOP_DIRENT	2	/* path, index (1..n, visible entries) -> name, type */
#define XOP_DIRCOUNT	3	/* path -> actual = number of visible entries */
#define XOP_OPEN	4	/* path, index (0 read, 1 write, 2 write+create
				   incl. parent dir) -> fh, size */
#define XOP_READ	5	/* fh, pos, buf, len -> actual */
#define XOP_CLOSE	6	/* fh */
#define XOP_READFILE	7	/* path, buf, len -> actual (small files) */
#define XOP_LOG		8	/* buf, len: append to the debug log */
#define XOP_WRITE	9	/* fh, pos, buf, len -> actual */
#define XOP_SETSIZE	10	/* fh, len (new size) */
#define XOP_CREATE	11	/* path: new empty file (fails if it exists) */
#define XOP_MKDIR	12	/* path: new directory */
#define XOP_DELETE	13	/* path */
#define XOP_RENAME	14	/* path -> path2 */
#define XOP_WRITEFILE	15	/* path, buf, len (creates the parent dir) */
#define XOP_SETDATE	16	/* path, mtime (Mac time) */
#define XOP_INFO	17	/* path -> size = free bytes, type = 1 if
				   write protected */
#define XOP_CLOSEALL	18	/* close every file that is still open (the Mac
				   was restarted, or the emulation has ended) */

/* types */
#define XTYPE_NONE	0
#define XTYPE_FILE	1
#define XTYPE_DIR	2

struct XReq {
	LONG	op;
	LONG	err;		/* 0 or IoErr() after a failed call */
	char	*path;
	char	*path2;
	APTR	buf;
	LONG	len;
	LONG	pos;
	LONG	index;
	BPTR	fh;
	/* results */
	LONG	type;
	ULONG	size;
	ULONG	mtime;		/* Mac time: seconds since 1.1.1904 (local) */
	LONG	prot;		/* fib_Protection */
	LONG	actual;
	char	name[XNAME_MAX];
};

/* extfs_dos.c, Amiga context (main task of ShapeShifter) */
BOOL ExtFS_Start(const char *folder);
void ExtFS_Stop(void);

/* extfs_mac.c, Mac context */
void ExtFS_Install(void);
/* extfs_mac.c: forget every item (after the emulation, or before the volume
   is mounted again for a restarted Mac) */
void ExtFS_Forget(void);

/* shared state, set up by ExtFS_Start() */
extern struct XReq ExtFSReq;
extern char ExtFSFolder[XPATH_MAX];	/* "" = ExtFS off */
extern struct Task *ExtFSHelperTask;
extern ULONG ExtFSReqSet;		/* signal of the helper */
extern ULONG ExtFSDoneSet;		/* signal of ShapeShifter's main task */
extern BOOL ExtFSLogOn;			/* make EXTFS_LOG=1: log next to the program */

/* MacEmulExtFS.asm: hand ExtFSReq to the helper and wait (Mac context) */
void ExtFSDosCall(void);

#endif
