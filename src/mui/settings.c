/*
 * settings.c - ShapeShifter's settings window for MUI (Zune68, OpenMUI or MUI)
 *
 * The same settings and actions as the GadTools window of MacEmulPrefs.asm /
 * MacEmulTabs.asm, which stays the fallback when no muimaster.library can be
 * opened. Built against Zune68's SDK headers (include/zune68).
 *
 * The window works on the settings block of MacEmul.asm directly (EmulPrefs,
 * offsets from build/prefs_offsets.h, generated from the source). The pages
 * are filled from it when they are made (prefs_to_gui) and read back into it
 * before anything uses it (gui_to_prefs): Start, Save, Defaults, the Advanced
 * switch. Booleans in the block are words holding 0 or -1, as the assembler
 * code toggles them with not.w.
 *
 * MUI_Settings() returns what DoSettings returns: 1 Start, 0 Exit, -1 error;
 * -2 when MUI cannot be used, and the GadTools window opens instead.
 *
 * The actions are the assembler routines (MacEmulMUIGlue.asm gives them C
 * calls): Create... and Format... for the disks, Choose... for a device
 * disk's partition, Search for floppies, the screen mode requester, the
 * configurations, Open/Save As/About. The help texts of MacEmulHelp.asm are
 * bubbles here, found by the settings field a gadget shows. Disk images
 * dropped on the window go into the first empty FileDisk, as in the
 * GadTools window.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>
#include <libraries/asl.h>
#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <graphics/displayinfo.h>
#include <proto/muimaster.h>
#include <workbench/workbench.h>
#include <libraries/gadtools.h>
#include <devices/ahi.h>
#include <proto/ahi.h>
#include <libraries/locale.h>
/* LocaleBase and the catalog: TheLocale in MacEmul.asm (GetString's LocaleInfo) */
extern ULONG TheLocale[2] __asm__("TheLocale");
#define LOCALE_BASE_NAME ((struct LocaleBase *)TheLocale[0])
#include <inline/locale.h>

#include "prefs_offsets.h"

/* ------------------------------------------------------------------ */
/* the emulator's side                                                 */

extern UBYTE EmulPrefs[] __asm__("EmulPrefs");
extern UBYTE HasMMU __asm__("HasMMU");
extern UBYTE HasMMU30 __asm__("HasMMU30");
extern UBYTE HasRealSCC __asm__("HasRealSCC");
extern ULONG ROMSize __asm__("ROMSize");
/* the list of configurations (MacEmulTabs.asm): labels, how many, the one in use */
extern STRPTR *CfgLabelPtr __asm__("CfgLabelPtr");
extern UWORD CfgActive __asm__("CfgActive");
/* start options given as arguments or tooltypes (longs, #0 = set) */
extern LONG NoCopyBack __asm__("NoCopyBack"), Remap8K __asm__("Remap8K"),
	EnforcerCompat __asm__("EnforcerCompat"), USKeyMap __asm__("USKeyMap"),
	NoQDAccel __asm__("NoQDAccel"), Kludge720K __asm__("Kludge720K"),
	DebugMode __asm__("DebugMode"), DepthSwitch __asm__("DepthSwitch"),
	RMBDouble __asm__("RMBDouble"), RMBControl __asm__("RMBControl"),
	RMBCommand __asm__("RMBCommand"),
	LiveDrawer __asm__("LiveDrawer");

STRPTR SS_GetString(LONG id);
LONG SS_SaveThePrefs(void);
void SS_SuggestDefaults(void);
LONG SS_RequestDID(LONG monitor);
STRPTR SS_CPUInfo(void);
LONG SS_CreateEmptyDisk(STRPTR path, ULONG bytes);
void SS_FormatDevDisk(STRPTR device, ULONG unit, ULONG start, ULONG sectors);
void SS_GetPartName(LONG n);
void SS_SearchFloppys(void);
LONG SS_ScanConfigs(void);
void SS_LoadConfig(LONG n);
LONG SS_SaveConfigAs(void);
void SS_OpenPrefsAs(void);
void SS_About(void);

#define PW(o)	(*(UWORD *)(EmulPrefs + (o)))
#define PWS(o)	(*(WORD *)(EmulPrefs + (o)))
#define PL(o)	(*(ULONG *)(EmulPrefs + (o)))
#define PS(o)	((char *)(EmulPrefs + (o)))
#define PB(o)	(*(UBYTE *)(EmulPrefs + (o)))
#define S(id)	((char *)SS_GetString(id))

struct Library *MUIMasterBase;


/* ------------------------------------------------------------------ */
/* the gadgets                                                         */

enum { ID_START = 1, ID_SAVE, ID_DEFAULTS, ID_EXIT, ID_ADVANCED, ID_GHOST,
       ID_MODE1, ID_MODE2, ID_FORMAT1, ID_FORMAT2, ID_CHOOSE1, ID_CHOOSE2,
       ID_SEARCH, ID_AHIMODE, ID_CFG, ID_SAVEAS, ID_OPEN, ID_ABOUT,
       ID_SIZEOK, ID_SIZECANCEL,
       ID_CREATE = 40 /* + FileDisk 0..3 */ };

/* help bubbles: the MacEmulHelp.asm text of the field a gadget shows */
static const struct { UWORD off, msg; } HelpTab[] = {
	{ P_NumMonitors, MSG_HELP_NUMMON }, { P_VideoMode1, MSG_HELP_DEPTH }, { P_VideoMode2, MSG_HELP_DEPTH },
	{ P_VideoType1, MSG_HELP_TYPE }, { P_VideoType2, MSG_HELP_TYPE },
	{ P_ExtVideoName1, MSG_HELP_EXTVID }, { P_ExtVideoName2, MSG_HELP_EXTVID },
	{ P_ScreenX1, MSG_HELP_SIZE }, { P_ScreenY1, MSG_HELP_SIZE }, { P_ScreenX2, MSG_HELP_SIZE }, { P_ScreenY2, MSG_HELP_SIZE },
	{ P_RefreshRate, MSG_HELP_REFRATE }, { P_BlackBorder, MSG_HELP_BLACK }, { P_RefreshAlways, MSG_HELP_REFALWAYS },
	{ P_MMURefresh, MSG_HELP_MMUREF }, { P_UseAmigaMouse, MSG_HELP_AMIMOUSE },
	{ P_AFDFileName1, MSG_HELP_AFD }, { P_AFDFileName2, MSG_HELP_AFD }, { P_AFDFileName3, MSG_HELP_AFD }, { P_AFDFileName4, MSG_HELP_AFD },
	{ P_ADDName1, MSG_HELP_ADD }, { P_ADDName2, MSG_HELP_ADD }, { P_ADDUnit1, MSG_HELP_ADDUNIT }, { P_ADDUnit2, MSG_HELP_ADDUNIT },
	{ P_ADDStartSector1, MSG_HELP_ADDSECT }, { P_ADDStartSector2, MSG_HELP_ADDSECT },
	{ P_ADDSectors1, MSG_HELP_ADDSECT }, { P_ADDSectors2, MSG_HELP_ADDSECT },
	{ P_ADDMaxTransfer1, MSG_HELP_MAXTRANS }, { P_ADDMaxTransfer2, MSG_HELP_MAXTRANS },
	{ P_ADDRemovable1, MSG_HELP_REMOV }, { P_ADDRemovable2, MSG_HELP_REMOV }, { P_BootFrom, MSG_HELP_BOOT },
	{ P_Floppy1, MSG_HELP_FLOPPY }, { P_Floppy2, MSG_HELP_FLOPPY },
	{ P_InhibitFloppy1, MSG_HELP_INHIBIT }, { P_InhibitFloppy2, MSG_HELP_INHIBIT },
	{ P_SCSIMemType, MSG_HELP_SCSIMEM }, { P_AppleCD, MSG_HELP_APPLECD }, { P_AppleHD, MSG_HELP_APPLEHD },
	{ P_SCSIDirect, MSG_HELP_DIRECT }, { P_FastCrapMode, MSG_HELP_SUMMER },
	{ P_MemSize, MSG_HELP_MEMSIZE }, { P_LargestBlock, MSG_HELP_LARGEST }, { P_FastROM, MSG_HELP_FASTROM },
	{ P_ROMMemType, MSG_HELP_ROMMEM },
	{ P_SERDNameA, MSG_HELP_SERDRV }, { P_SERDNameB, MSG_HELP_SERDRV }, { P_SERDUnitA, MSG_HELP_SERUNIT },
	{ P_SERDUnitB, MSG_HELP_SERUNIT }, { P_SERDAIsPar, MSG_HELP_SERPAR }, { P_SERDBIsPar, MSG_HELP_SERPAR },
	{ P_UseSCCSerial, MSG_HELP_AMAX }, { P_Sana2Name, MSG_HELP_SANA }, { P_Sana2Unit, MSG_HELP_SANAUNIT },
	{ P_MouseDirect, MSG_HELP_MOUSE }, { P_ProtectROM, MSG_HELP_PROTROM }, { P_MacOS8Mode, MSG_HELP_MACOS8 },
	{ P_AudioOn, MSG_HELP_AUDIO }, { P_UseAHI, MSG_HELP_AHI },
};

static void help(Object *o, LONG msg)
{
	if (o && msg) SetAttrs(o, MUIA_ShortHelp, (IPTR)S(msg), TAG_DONE);
}

/* a field of the settings block bound to a gadget */
enum { K_CHECK, K_CYCLE, K_STRING, K_INT, K_INTKB, K_SCSIBIT, K_OPT };
struct Bind {
	Object *obj;
	UWORD kind, off;	/* off: byte offset; K_SCSIBIT: bit number; K_OPT: index */
};
#define MAXBIND 120
static struct Bind Binds[MAXBIND];
static int NBinds;

static Object *App, *Win, *Pages, *PagesGroup, *AdvCheck;
static Object *DispName[2], *MemMaxText;
/* gadgets the ghosting rules look at or change */
static Object *G_VType[2], *G_VMode2, *G_GetDID[2], *G_ExtName[2], *G_NumMon, *G_AmigaMouse,
	*G_MMURefresh, *G_Largest, *G_MemSize, *G_SCC, *G_SerA[4], *G_SerB[4],
	*G_AudioOn, *G_UseAHI, *G_ProtectROM, *G_AudioID, *AudioName;
static Object *CfgGroup, *CfgCycle;
static char DispBuf[2][48], MemMaxBuf[24], AudioBuf[84];

static Object *bind(Object *o, UWORD kind, UWORD off)
{
	unsigned i;
	if (o && NBinds < MAXBIND) {
		Binds[NBinds].obj = o;
		Binds[NBinds].kind = kind;
		Binds[NBinds].off = off;
		NBinds++;
	}
	if (kind == K_SCSIBIT)
		help(o, MSG_HELP_SCSION);
	else if (off >= P_SCSIName0 && off < P_SCSIName0 + 7 * 80)
		help(o, MSG_HELP_SCSIDRV);
	else if (off >= P_SCSIUnit0 && off < P_SCSIUnit0 + 7 * 4)
		help(o, MSG_HELP_SCSIUNIT);
	else
		for (i = 0; i < sizeof(HelpTab) / sizeof(HelpTab[0]); i++)
			if (HelpTab[i].off == off) { help(o, HelpTab[i].msg); break; }
	return o;
}

static IPTR xget(Object *o, ULONG attr)
{
	IPTR v = 0;
	get(o, attr, &v);
	return v;
}

/* label text: the catalog's, without '_' and the "..." of the old buttons */
static char *Strip(char *dst, const char *src, int max)
{
	int i = 0;
	while (*src && i < max - 1) {
		if (*src == '.' ) break;
		if (*src != '_') dst[i++] = *src;
		src++;
	}
	while (i > 0 && dst[i - 1] == ' ') i--;
	dst[i] = 0;
	return dst;
}

static Object *Lab(LONG id)
{
	return Label2(S(id));
}

static Object *Check(UWORD off)
{
	Object *o = MUI_MakeObject(MUIO_Checkmark, NULL);
	return bind(o, K_CHECK, off);
}

static Object *CheckRow(Object *check, LONG labelid)
{
	return HGroup, Child, check, Child, LLabel1(S(labelid)), Child, HSpace(0), End;
}

/* a cycle gadget over the catalog strings first..first+n-1 */
static STRPTR CycleText[12][8];
static int NCycleText;
static Object *Cycle(LONG first, int n, UWORD off)
{
	STRPTR *t = CycleText[NCycleText < 12 ? NCycleText++ : 11];
	int i;
	for (i = 0; i < n && i < 7; i++)
		t[i] = S(first + i);
	t[i] = NULL;
	return bind(CycleObject, MUIA_Cycle_Entries, (IPTR)t, MUIA_CycleChain, 1, End, K_CYCLE, off);
}

static Object *Str(UWORD off)
{
	return bind(StringObject, StringFrame, MUIA_String_MaxLen, 80, MUIA_CycleChain, 1, End, K_STRING, off);
}

static Object *Int(UWORD off, UWORD kind)
{
	return bind(StringObject, StringFrame, MUIA_String_Accept, (IPTR)"0123456789",
		    MUIA_String_MaxLen, 11, MUIA_CycleChain, 1, End, kind, off);
}

/* a string with a file (or drawer) requester button */
static Object *PopFile(UWORD off, const char *start, BOOL drawers)
{
	Object *s = Str(off);
	return PopaslObject,
		MUIA_Popstring_String, s,
		MUIA_Popstring_Button, PopButton(drawers ? MUII_PopDrawer : MUII_PopFile),
		ASLFR_DrawersOnly, drawers,
		start ? ASLFR_InitialDrawer : TAG_IGNORE, (IPTR)start,
	End;
}

/* ------------------------------------------------------------------ */
/* settings <-> gadgets                                                */

/* a number into a string gadget as text: MUI 3.8 leaves an empty gadget
   empty when MUIA_String_Integer is set to 0 (it already "is" 0) */
static void set_int(Object *o, LONG v)
{
	char t[12], r[12];
	ULONG u = v < 0 ? -(ULONG)v : (ULONG)v;
	int i = 0, k = 0;
	do { t[i++] = '0' + u % 10; u /= 10; } while (u);
	if (v < 0) r[k++] = '-';
	while (i) r[k++] = t[--i];
	r[k] = 0;
	nnset(o, MUIA_String_Contents, (IPTR)r);
}

static void prefs_to_gui(void)
{
	int i;
	for (i = 0; i < NBinds; i++) {
		Object *o = Binds[i].obj;
		UWORD off = Binds[i].off;
		switch (Binds[i].kind) {
		case K_CHECK: nnset(o, MUIA_Selected, PW(off) != 0); break;
		case K_CYCLE: nnset(o, MUIA_Cycle_Active, PW(off)); break;
		case K_STRING: nnset(o, MUIA_String_Contents, (IPTR)PS(off)); break;
		case K_INT: set_int(o, PL(off)); break;
		case K_INTKB: set_int(o, PL(off) / 1024); break;
		case K_SCSIBIT: nnset(o, MUIA_Selected, (PB(P_SCSIEnable) >> off) & 1); break;
		}
	}
}

static void gui_to_prefs(void)
{
	int i;
	for (i = 0; i < NBinds; i++) {
		Object *o = Binds[i].obj;
		UWORD off = Binds[i].off;
		IPTR v;
		switch (Binds[i].kind) {
		case K_CHECK: PW(off) = xget(o, MUIA_Selected) ? 0xffff : 0; break;
		case K_CYCLE: PW(off) = xget(o, MUIA_Cycle_Active); break;
		case K_STRING: {
			char *s = (char *)xget(o, MUIA_String_Contents), *d = PS(off);
			int n = 0;
			while (s && s[n] && n < 79) { d[n] = s[n]; n++; }
			d[n] = 0;
			break;
		}
		case K_INT: PL(off) = xget(o, MUIA_String_Integer); break;
		case K_INTKB:
			v = xget(o, MUIA_String_Integer);
			if (v > 0x1fffff) v = 0x1fffff;
			PL(off) = v * 1024;
			break;
		case K_SCSIBIT:
			if (xget(o, MUIA_Selected)) PB(P_SCSIEnable) |= 1 << off;
			else PB(P_SCSIEnable) &= ~(1 << off);
			break;
		}
	}
}

/* the CPU page: saved options and the start options that force them */
struct CPUOpt { LONG msg; UWORD off; LONG *forced; BOOL needmmu; LONG help; };
static const struct CPUOpt CPUOpts[] = {
	{ MSG_CPUOPT0_GAD, P_OptNoCopyBack, &NoCopyBack, FALSE, MSG_HELP_NOCB },
	{ MSG_CPUOPT1_GAD, P_OptRemap8K, &Remap8K, TRUE, MSG_HELP_REMAP },
	{ MSG_CPUOPT2_GAD, P_OptEnforcer, &EnforcerCompat, TRUE, MSG_HELP_ENFORCER },
	{ MSG_CPUOPT4_GAD, P_OptUSKeyMap, &USKeyMap, FALSE, MSG_HELP_USKEY },
	{ MSG_CPUOPT5_GAD, P_OptNoQDAccel, &NoQDAccel, FALSE, MSG_HELP_NOQD },
	{ MSG_CPUOPT6_GAD, P_Opt720K, &Kludge720K, FALSE, MSG_HELP_720K },
	{ MSG_CPUOPT7_GAD, P_OptDebug, &DebugMode, FALSE, MSG_HELP_DEBUG },
	{ MSG_CPUOPT8_GAD, P_OptDepthSwitch, &DepthSwitch, FALSE, MSG_HELP_DEPTHSW },
	{ MSG_CPUOPT9_GAD, P_OptRMBDouble, &RMBDouble, FALSE, MSG_HELP_RMBDBL },
	{ MSG_CPUOPT10_GAD, P_OptRMBControl, &RMBControl, FALSE, MSG_HELP_RMBCTL },
	{ MSG_CPUOPT12_GAD, P_OptRMBCommand, &RMBCommand, FALSE, MSG_HELP_RMBCMD },
	{ MSG_CPUOPT11_GAD, P_OptLiveDrawer, &LiveDrawer, FALSE, MSG_HELP_LIVE },
};
#define NCPUOPTS (sizeof(CPUOpts) / sizeof(CPUOpts[0]))
static Object *CPUCheck[NCPUOPTS];
/* CPUOpts[0..7] are on the CPU page, the mouse options on Miscellaneous and the
   live drawer on Volumes/Disks */
enum { OPT_CPUPAGE = 8, OPT_RMBDBL = 8, OPT_RMBCTL, OPT_RMBCMD, OPT_LIVE };

static void cpu_to_gui(void)
{
	unsigned i;
	for (i = 0; i < NCPUOPTS; i++) {
		if (!CPUCheck[i]) continue;
		nnset(CPUCheck[i], MUIA_Selected, PW(CPUOpts[i].off) != 0 || *CPUOpts[i].forced != 0);
		set(CPUCheck[i], MUIA_Disabled, *CPUOpts[i].forced != 0 || (CPUOpts[i].needmmu && !HasMMU));
	}
}

static void gui_to_cpu(void)
{
	unsigned i;
	for (i = 0; i < NCPUOPTS; i++)
		if (CPUCheck[i] && !*CPUOpts[i].forced)
			PW(CPUOpts[i].off) = xget(CPUCheck[i], MUIA_Selected) ? 0xffff : 0;
}

/* the name of a display mode, as the GadTools window shows it */
static void show_display(int m)
{
	ULONG id = PL(m ? P_DisplayID2 : P_DisplayID1);
	struct NameInfo ni;
	char *t = DispBuf[m];
	if (!DispName[m]) return;
	if (id != INVALID_ID && GetDisplayInfoData(NULL, (UBYTE *)&ni, sizeof(ni), DTAG_NAME, id) && ni.Name[0]) {
		int i;
		for (i = 0; i < 47 && ni.Name[i]; i++) t[i] = ni.Name[i];
		t[i] = 0;
	} else {
		static const char hex[] = "0123456789ABCDEF";
		int i;
		const char *p = "Mode $";
		for (i = 0; *p; i++) t[i] = *p++;
		for (int k = 7; k >= 0; k--) t[i++] = hex[(id >> (k * 4)) & 15];
		t[i] = 0;
	}
	set(DispName[m], MUIA_Text_Contents, (IPTR)t);
}

/* the name of the AHI mode, as SetAudioIDGad shows it */
static void show_audio(void)
{
	if (!AudioName) return;
	AudioBuf[0] = 0;
	if (AHIBase)
		AHI_GetAudioAttrs(PL(P_AudioID), NULL, AHIDB_Name, (IPTR)AudioBuf, AHIDB_BufferLen, 80, TAG_DONE);
	set(AudioName, MUIA_Text_Contents, (IPTR)AudioBuf);
}

static void show_memmax(void)
{
	ULONG max;
	int i = 0, k;
	char tmp[12];
	if (!MemMaxText) return;
	max = AvailMem(MEMF_LARGEST | MEMF_PUBLIC);
	if (PW(P_FastROM)) max = max > ROMSize ? max - ROMSize : 0;
	max = max > 16384 ? (max - 16384) / 1024 : 0;
	do { tmp[i++] = '0' + max % 10; max /= 10; } while (max && i < 11);
	for (k = 0; k < i; k++) MemMaxBuf[k] = tmp[i - 1 - k];
	MemMaxBuf[k] = 0;
	set(MemMaxText, MUIA_Text_Contents, (IPTR)MemMaxBuf);
}

/* gadgets that only make sense with others (the Ghost* routines) */
static void ghost(void)
{
	IPTR vt1 = G_VType[0] ? xget(G_VType[0], MUIA_Cycle_Active) : 0;
	IPTR two = G_NumMon ? xget(G_NumMon, MUIA_Cycle_Active) : 0;
	IPTR vt2 = G_VType[1] ? xget(G_VType[1], MUIA_Cycle_Active) : 0;
	if (G_GetDID[0]) set(G_GetDID[0], MUIA_Disabled, vt1 == 3);
	if (G_ExtName[0]) set(G_ExtName[0], MUIA_Disabled, vt1 != 4);
	if (G_VType[1]) set(G_VType[1], MUIA_Disabled, !two);
	if (G_VMode2) set(G_VMode2, MUIA_Disabled, !two || vt2 == 3);
	if (G_GetDID[1]) set(G_GetDID[1], MUIA_Disabled, !two || vt2 == 3);
	if (G_ExtName[1]) set(G_ExtName[1], MUIA_Disabled, !two || vt2 != 4);
	if (G_AmigaMouse) set(G_AmigaMouse, MUIA_Disabled, two);
	if (G_MMURefresh) set(G_MMURefresh, MUIA_Disabled, !HasMMU && !HasMMU30);
	if (G_MemSize) set(G_MemSize, MUIA_Disabled, G_Largest && xget(G_Largest, MUIA_Selected));
	if (G_SCC) {
		BOOL scc = xget(G_SCC, MUIA_Selected);
		int i;
		set(G_SCC, MUIA_Disabled, !HasRealSCC);
		for (i = 0; i < 4; i++) {
			if (G_SerA[i]) set(G_SerA[i], MUIA_Disabled, scc);
			if (G_SerB[i]) set(G_SerB[i], MUIA_Disabled, scc);
		}
	}
	if (G_ProtectROM) set(G_ProtectROM, MUIA_Disabled, !HasMMU || (SysBase->AttnFlags & 0x80));
	if (G_UseAHI) set(G_UseAHI, MUIA_Disabled, !AHIBase || !(G_AudioOn && xget(G_AudioOn, MUIA_Selected)));
	if (G_AudioID) set(G_AudioID, MUIA_Disabled, !AHIBase || !(G_AudioOn && xget(G_AudioOn, MUIA_Selected))
			   || !xget(G_UseAHI, MUIA_Selected));
	show_memmax();
}

/* a change that the ghosting depends on */
static void notify_ghost(Object *o, ULONG attr)
{
	if (o)
		DoMethod(o, MUIM_Notify, attr, MUIV_EveryTime, (IPTR)App, 2, MUIM_Application_ReturnID, ID_GHOST);
}

/* ------------------------------------------------------------------ */
/* the pages                                                           */

static Object *PageGraphics(void)
{
	Object *g, *c[2], *b;
	int m;
	for (m = 0; m < 2; m++) {
		UWORD vm = m ? P_VideoMode2 : P_VideoMode1, vt = m ? P_VideoType2 : P_VideoType1,
		      sx = m ? P_ScreenX2 : P_ScreenX1, sy = m ? P_ScreenY2 : P_ScreenY1,
		      en = m ? P_ExtVideoName2 : P_ExtVideoName1;
		Object *mode = Cycle(MSG_MODE1_LAB, 6, vm);
		if (m) G_VMode2 = mode;
		G_VType[m] = Cycle(MSG_TYPEAMIGA_LAB, 5, vt);
		DispName[m] = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End;
		G_GetDID[m] = b = SimpleButton(S(MSG_GETDISPLAYID_GAD));
		help(b, MSG_HELP_MODE);
		help(DispName[m], MSG_HELP_MODE);
		G_ExtName[m] = PopFile(en, "Video Drivers", FALSE);
		c[m] = VGroup,
			Child, mode,
			Child, G_VType[m],
			Child, HGroup, Child, DispName[m], Child, b, End,
			Child, HGroup, Child, Int(sx, K_INT), Child, Label1("x"), Child, Int(sy, K_INT), End,
			Child, G_ExtName[m],
		End;
		DoMethod(b, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)App, 2, MUIM_Application_ReturnID, m ? ID_MODE2 : ID_MODE1);
		notify_ghost(G_VType[m], MUIA_Cycle_Active);
	}
	G_NumMon = Cycle(MSG_ONEMONITOR_LAB, 2, P_NumMonitors);
	notify_ghost(G_NumMon, MUIA_Cycle_Active);
	G_AmigaMouse = Check(P_UseAmigaMouse);
	G_MMURefresh = Check(P_MMURefresh);
	g = VGroup,
		Child, HGroup, Child, HSpace(0), Child, G_NumMon, End,
		Child, ColGroup(3),
			Child, VGroup,
				Child, Lab(MSG_VIDEOMODE_GAD), Child, Lab(MSG_VIDEOTYPE_GAD),
				Child, Lab(MSG_DISPLAYID_GAD), Child, Lab(MSG_SCREENX_GAD),
				Child, Lab(MSG_EXTVIDEONAME_GAD),
			End,
			Child, c[0], Child, c[1],
		End,
		Child, HGroup,
			Child, Lab(MSG_REFRESHRATE_GAD), Child, Int(P_RefreshRate, K_INT), Child, HSpace(0),
		End,
		Child, ColGroup(2),
			Child, CheckRow(Check(P_BlackBorder), MSG_BLACKBORDER_GAD),
			Child, CheckRow(Check(P_RefreshAlways), MSG_REFRESHALWAYS_GAD),
			Child, CheckRow(G_AmigaMouse, MSG_USEAMIGAMOUSE_GAD),
			Child, CheckRow(G_MMURefresh, MSG_MMUREFRESH_GAD),
		End,
	End;
	return g;
}

/* RefreshRate is a word in the settings block, ScreenX/Y are longs */
static void fix_refresh_bind(void)
{
	int i;
	for (i = 0; i < NBinds; i++)
		if (Binds[i].kind == K_INT && Binds[i].off == P_RefreshRate)
			Binds[i].kind = 100;		/* word integer, see below */
}

/* a button that hands an ID to the main loop */
static Object *Button(LONG msg, ULONG id, LONG helpmsg)
{
	Object *b = SimpleButton(S(msg));
	if (b) {
		DoMethod(b, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)App, 2, MUIM_Application_ReturnID, id);
		help(b, helpmsg);
	}
	return b;
}

/* one of CPUOpts: its check mark and text */
static Object *OptRow(int i)
{
	CPUCheck[i] = MUI_MakeObject(MUIO_Checkmark, NULL);
	help(CPUCheck[i], CPUOpts[i].help);
	return CheckRow(CPUCheck[i], CPUOpts[i].msg);
}

static Object *DevDisk(int n)
{
	UWORD name = n ? P_ADDName2 : P_ADDName1;
	return ColGroup(2),
		Child, Lab(n ? MSG_ADDNAME2_GAD : MSG_ADDNAME1_GAD),
		Child, HGroup,
			Child, VGroup, MUIA_HorizWeight, 300, MUIA_Group_Spacing, 0, Child, Str(name),	/* (room for a driver name) */
				Child, RectangleObject, MUIA_FixWidthTxt, (IPTR)"dataflyerscsi.device", MUIA_FixHeight, 0, End, End,
			Child, Button(MSG_GETADD_GAD, n ? ID_CHOOSE2 : ID_CHOOSE1, MSG_HELP_GETADD), End,
		Child, Lab(MSG_ADDUNIT_GAD), Child, Int(n ? P_ADDUnit2 : P_ADDUnit1, K_INT),
		Child, Lab(MSG_ADDSTARTSECTOR_GAD), Child, Int(n ? P_ADDStartSector2 : P_ADDStartSector1, K_INT),
		Child, Lab(MSG_ADDSECTORS_GAD), Child, Int(n ? P_ADDSectors2 : P_ADDSectors1, K_INT),
		Child, Lab(MSG_ADDMAXTRANSFER_GAD), Child, Int(n ? P_ADDMaxTransfer2 : P_ADDMaxTransfer1, K_INT),
		Child, HSpace(0), Child, CheckRow(Check(n ? P_ADDRemovable2 : P_ADDRemovable1), MSG_ADDREMOVABLE_GAD),
		Child, HSpace(0), Child, HGroup, Child, HSpace(0),
			Child, Button(MSG_FORMATADD_GAD, n ? ID_FORMAT2 : ID_FORMAT1, MSG_HELP_FORMATADD), End,
	End;
}

/* a FileDisk: its name, the file requester and Create... */
static Object *FileDiskRow(int n)
{
	static const UWORD off[4] = { P_AFDFileName1, P_AFDFileName2, P_AFDFileName3, P_AFDFileName4 };
	return HGroup,
		Child, HGroup, MUIA_HorizWeight, 400, Child, PopFile(off[n], NULL, FALSE), End,
		Child, Button(MSG_MAKEAFD_GAD, ID_CREATE + n, MSG_HELP_MAKEAFD),
	End;
}

static Object *PageVolumes(void)
{
	static char l3[32], l4[32];
	int i;
	/* "FileDisk 1" with its last '1' made a 3 and a 4, as PrepVolumesX does */
	Strip(l3, S(MSG_AFDNAME1_GAD), 30);
	Strip(l4, S(MSG_AFDNAME1_GAD), 30);
	for (i = 29; i >= 0; i--)
		if (l3[i] == '1') { l3[i] = '3'; l4[i] = '4'; break; }
	return VGroup,
		Child, ColGroup(2),
			Child, Lab(MSG_AFDNAME1_GAD), Child, FileDiskRow(0),
			Child, Lab(MSG_AFDNAME2_GAD), Child, FileDiskRow(1),
			Child, Label2(l3), Child, FileDiskRow(2),
			Child, Label2(l4), Child, FileDiskRow(3),
			Child, Lab(MSG_SHARED_GAD), Child, PopFile(P_SharedDrawer, NULL, TRUE),
			Child, HSpace(0), Child, OptRow(OPT_LIVE),
			Child, Lab(MSG_BOOTFROM_GAD), Child, Cycle(MSG_BOOTLAST_LAB, 5, P_BootFrom),
		End,
		Child, HGroup, Child, DevDisk(0), Child, DevDisk(1), End,
	End;
}

static Object *PageFloppys(void)
{
	return ColGroup(2),
		Child, Lab(MSG_FLOPPY1_GAD), Child, Cycle(MSG_DFNONE_LAB, 7, P_Floppy1),
		Child, HSpace(0), Child, CheckRow(Check(P_InhibitFloppy1), MSG_INHIBITFLOPPY_GAD),
		Child, Lab(MSG_FLOPPY2_GAD), Child, Cycle(MSG_DFNONE_LAB, 7, P_Floppy2),
		Child, HSpace(0), Child, CheckRow(Check(P_InhibitFloppy2), MSG_INHIBITFLOPPY_GAD),
		Child, HSpace(0), Child, HGroup, Child, HSpace(0),
			Child, Button(MSG_SEARCHFLOPPYS_GAD, ID_SEARCH, MSG_HELP_SEARCH), End,
	End;
}

static Object *PageSCSI(void)
{
	static const char *ids[7] = { "0", "1", "2", "3", "4", "5", "6" };
	Object *rows = ColGroup(4),
		Child, HSpace(0), Child, HSpace(0), Child, Label1(S(MSG_SCSINAME_GAD)), Child, Label1(S(MSG_SCSIUNIT_GAD)),
	End;
	int i;
	for (i = 0; i < 7; i++) {
		Object *chk = bind(MUI_MakeObject(MUIO_Checkmark, NULL), K_SCSIBIT, i);
		DoMethod(rows, OM_ADDMEMBER, (IPTR)Label1(ids[i]));
		DoMethod(rows, OM_ADDMEMBER, (IPTR)chk);
		DoMethod(rows, OM_ADDMEMBER, (IPTR)Str(P_SCSIName0 + 80 * i));
		DoMethod(rows, OM_ADDMEMBER, (IPTR)Int(P_SCSIUnit0 + 4 * i, K_INT));
	}
	return VGroup,
		Child, rows,
		Child, ColGroup(2),
			Child, CheckRow(Check(P_AppleCD), MSG_APPLECD_GAD),
			Child, CheckRow(Check(P_AppleHD), MSG_APPLEHD_GAD),
			Child, CheckRow(Check(P_SCSIDirect), MSG_SCSIDIRECT_GAD),
			Child, CheckRow(Check(P_FastCrapMode), MSG_FASTCRAPMODE_GAD),
		End,
		Child, HGroup, Child, Lab(MSG_SCSIMEMTYPE_GAD), Child, Cycle(MSG_MEMCHIP_LAB, 3, P_SCSIMemType), End,
	End;
}

static Object *PageMemory(void)
{
	Object *fast = Check(P_FastROM);
	G_Largest = Check(P_LargestBlock);
	G_MemSize = Int(P_MemSize, K_INTKB);
	MemMaxText = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End;
	notify_ghost(G_Largest, MUIA_Selected);
	notify_ghost(fast, MUIA_Selected);
	return VGroup,
		Child, ColGroup(2),
			Child, Lab(MSG_MEMSIZE_GAD), Child, G_MemSize,
			Child, Lab(MSG_MEMMAX_GAD), Child, MemMaxText,
			Child, Lab(MSG_ROMMEMTYPE_GAD), Child, Cycle(MSG_MEMCHIP_LAB, 3, P_ROMMemType),
		End,
		Child, CheckRow(G_Largest, MSG_LARGESTBLOCK_GAD),
		Child, CheckRow(fast, MSG_FASTROM_GAD),
	End;
}

static Object *PageSerial(void)
{
	G_SerA[0] = PopFile(P_SERDNameA, "DEVS:", FALSE);
	G_SerA[1] = Int(P_SERDUnitA, K_INT);
	G_SerA[2] = Check(P_SERDAIsPar);
	G_SerB[0] = PopFile(P_SERDNameB, "DEVS:", FALSE);
	G_SerB[1] = Int(P_SERDUnitB, K_INT);
	G_SerB[2] = Check(P_SERDBIsPar);
	G_SCC = Check(P_UseSCCSerial);
	notify_ghost(G_SCC, MUIA_Selected);
	return VGroup,
		Child, ColGroup(2),
			Child, Lab(MSG_SERDNAMEA_GAD), Child, G_SerA[0],
			Child, Lab(MSG_SERDUNIT_GAD), Child, HGroup, Child, G_SerA[1], Child, CheckRow(G_SerA[2], MSG_SERDISPAR_GAD), End,
			Child, Lab(MSG_SERDNAMEB_GAD), Child, G_SerB[0],
			Child, Lab(MSG_SERDUNIT_GAD), Child, HGroup, Child, G_SerB[1], Child, CheckRow(G_SerB[2], MSG_SERDISPAR_GAD), End,
		End,
		Child, CheckRow(G_SCC, MSG_USESCCSERIAL_GAD),
	End;
}

static Object *PageNetwork(void)
{
	return ColGroup(2),
		Child, Lab(MSG_SANA2NAME_GAD), Child, PopFile(P_Sana2Name, "DEVS:Networks", FALSE),
		Child, Lab(MSG_SANA2UNIT_GAD), Child, Int(P_Sana2Unit, K_INT),
	End;
}

static Object *PageMisc(void)
{
	G_ProtectROM = Check(P_ProtectROM);
	G_AudioOn = Check(P_AudioOn);
	G_UseAHI = Check(P_UseAHI);
	notify_ghost(G_AudioOn, MUIA_Selected);
	notify_ghost(G_UseAHI, MUIA_Selected);
	AudioName = TextObject, TextFrame, MUIA_Background, MUII_TextBack, End;
	help(AudioName, MSG_HELP_AHIMODE);
	G_AudioID = Button(MSG_GETAUDIOID_GAD, ID_AHIMODE, MSG_HELP_AHIMODE);
	return VGroup,
		Child, CheckRow(Check(P_MouseDirect), MSG_MOUSEDIRECT_GAD),
		Child, OptRow(OPT_RMBDBL),
		Child, OptRow(OPT_RMBCTL),
		Child, OptRow(OPT_RMBCMD),
		Child, CheckRow(G_ProtectROM, MSG_PROTECTROM_GAD),
		Child, CheckRow(G_AudioOn, MSG_AUDIOON_GAD),
		Child, CheckRow(G_UseAHI, MSG_USEAHI_GAD),
		Child, HGroup, Child, Lab(MSG_AUDIOID_GAD), Child, AudioName, Child, G_AudioID, End,
		Child, CheckRow(Check(P_MacOS8Mode), MSG_MACOS8MODE_GAD),
	End;
}

static Object *PageCPU(void)
{
	Object *g = VGroup,
		Child, HGroup, Child, Lab(MSG_CPUINFO_GAD),
			Child, TextObject, TextFrame, MUIA_Background, MUII_TextBack,
				MUIA_Text_Contents, (IPTR)SS_CPUInfo(), End,
		End,
	End;
	unsigned i;
	for (i = 0; i < OPT_CPUPAGE; i++) DoMethod(g, OM_ADDMEMBER, (IPTR)OptRow(i));
	return g;
}

/* ------------------------------------------------------------------ */
/* the register: all nine pages with "Advanced", the four everyday ones without */

static char TabText[9][32];
static STRPTR TabList[10];

static Object *make_pages(BOOL advanced)
{
	static const LONG tabmsg[9] = { MSG_OPENGRAPHICS_GAD, MSG_OPENVOLUMES_GAD, MSG_OPENFLOPPY_GAD,
		MSG_OPENSCSI_GAD, MSG_OPENMEMORY_GAD, MSG_OPENSERIAL_GAD, MSG_OPENNETWORK_GAD,
		MSG_OPENMISC_GAD, MSG_CPU_TAB };
	/* shorter tab texts (the tabs share the window width); a catalog without
	   them keeps the button text it has */
	static const LONG shortmsg[9] = { 0, MSG_VOLUMES_TAB, MSG_FLOPPY_TAB, 0, 0, 0, 0, MSG_MISC_TAB, 0 };
	static const BOOL everyday[9] = { 1, 1, 0, 0, 1, 0, 1, 0, 0 };
	Object *page[9];
	Object *reg;
	int i, n = 0;

	NBinds = 0;
	NCycleText = 0;
	G_VType[0] = G_VType[1] = G_VMode2 = G_GetDID[0] = G_GetDID[1] = G_ExtName[0] = G_ExtName[1] = NULL;
	G_NumMon = G_AmigaMouse = G_MMURefresh = G_Largest = G_MemSize = G_SCC = NULL;
	G_AudioOn = G_UseAHI = G_ProtectROM = G_AudioID = AudioName = NULL;
	for (i = 0; i < 4; i++) G_SerA[i] = G_SerB[i] = NULL;
	for (i = 0; i < (int)NCPUOPTS; i++) CPUCheck[i] = NULL;
	DispName[0] = DispName[1] = MemMaxText = NULL;

	for (i = 0; i < 9; i++) {
		page[i] = NULL;
		if (!advanced && !everyday[i]) continue;
		switch (i) {
		case 0: page[i] = PageGraphics(); fix_refresh_bind(); break;
		case 1: page[i] = PageVolumes(); break;
		case 2: page[i] = PageFloppys(); break;
		case 3: page[i] = PageSCSI(); break;
		case 4: page[i] = PageMemory(); break;
		case 5: page[i] = PageSerial(); break;
		case 6: page[i] = PageNetwork(); break;
		case 7: page[i] = PageMisc(); break;
		case 8: page[i] = PageCPU(); break;
		}
		{
			const char *t = NULL;
			if (shortmsg[i]) {
				if (!TheLocale[1]) t = S(shortmsg[i]);
				else if (TheLocale[0]) t = (const char *)GetCatalogStr((struct Catalog *)TheLocale[1], shortmsg[i], NULL);
			}
			Strip(TabText[n], t ? t : S(tabmsg[i]), 32);
		}
		TabList[n] = TabText[n];
		n++;
	}
	TabList[n] = NULL;
	reg = RegisterGroup(TabList), MUIA_CycleChain, 1, End;
	if (!reg) return NULL;
	for (i = 0; i < 9; i++)
		if (page[i]) DoMethod(reg, OM_ADDMEMBER, (IPTR)page[i]);
	return reg;
}

/* settings into the gadgets, including the ones not bound one to one */
static void fill(void)
{
	int i;
	prefs_to_gui();
	for (i = 0; i < NBinds; i++)	/* RefreshRate: a word */
		if (Binds[i].kind == 100) set_int(Binds[i].obj, PW(Binds[i].off));
	cpu_to_gui();
	show_display(0);
	show_display(1);
	show_audio();
	ghost();
}

static void read_back(void)
{
	int i;
	gui_to_prefs();
	for (i = 0; i < NBinds; i++)
		if (Binds[i].kind == 100) PW(Binds[i].off) = xget(Binds[i].obj, MUIA_String_Integer);
	gui_to_cpu();
}

/* "Advanced" switched: the register is made again with the other set of pages.
   keep: what the gadgets say is read back first (not after a configuration
   was loaded) */
static void rebuild(BOOL advanced, BOOL keep)
{
	Object *old = Pages, *nw;
	if (keep) read_back();
	nw = make_pages(advanced);
	if (!nw) return;
	DoMethod(PagesGroup, MUIM_Group_InitChange);
	DoMethod(PagesGroup, OM_REMMEMBER, (IPTR)old);
	DoMethod(PagesGroup, OM_ADDMEMBER, (IPTR)nw);
	DoMethod(PagesGroup, MUIM_Group_ExitChange);
	MUI_DisposeObject(old);
	Pages = nw;
	fill();
}

/* ------------------------------------------------------------------ */
/* the actions                                                         */

static BOOL CurAdvanced;
static const UWORD AFDOff[4] = { P_AFDFileName1, P_AFDFileName2, P_AFDFileName3, P_AFDFileName4 };

static int slen(const char *s)
{
	int n = 0;
	while (s[n]) n++;
	return n;
}

static void sleep_app(BOOL on)
{
	set(App, MUIA_Application_Sleep, on);
}

static LONG Req(LONG gads, LONG text, IPTR arg1, IPTR arg2)
{
	return MUI_Request(App, Win, 0, S(MSG_REQTITLE), S(gads), S(text), arg1, arg2);
}

/* a path into a 80-character settings field; MSG_PATHLONG_TXT if it does not fit */
static BOOL set_path(UWORD off, const char *path)
{
	int i, n = slen(path);
	if (n > 79) {
		Req(MSG_REQGADSOK, MSG_PATHLONG_TXT, (IPTR)path, 79);
		return FALSE;
	}
	for (i = 0; i <= n; i++) PS(off)[i] = path[i];
	return TRUE;
}

/* after a settings file was loaded: the pages show it */
static void show_loaded(void)
{
	BOOL adv = PW(P_OptAdvanced) != 0;
	nnset(AdvCheck, MUIA_Selected, adv);
	if (adv != CurAdvanced) {
		CurAdvanced = adv;
		rebuild(adv, FALSE);
	} else
		fill();
}

/* the configuration cycle, made again when the list changed */
static Object *make_cfg_cycle(void)
{
	Object *c = CycleObject, MUIA_Cycle_Entries, (IPTR)CfgLabelPtr, MUIA_Cycle_Active, CfgActive,
		MUIA_CycleChain, 1, End;
	if (c)
		DoMethod(c, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime, (IPTR)App, 2, MUIM_Application_ReturnID, ID_CFG);
	return c;
}

static void new_cfg_cycle(void)
{
	Object *c = make_cfg_cycle();
	if (!c) return;
	DoMethod(CfgGroup, MUIM_Group_InitChange);
	DoMethod(CfgGroup, OM_REMMEMBER, (IPTR)CfgCycle);
	DoMethod(CfgGroup, OM_ADDMEMBER, (IPTR)c);
	DoMethod(CfgGroup, MUIM_Group_ExitChange);
	MUI_DisposeObject(CfgCycle);
	CfgCycle = c;
}

/* "Create...": size of the new disk in KB (EnterSizeWindow); 0: cancelled */
static ULONG ask_size(void)
{
	Object *sw, *str, *ok, *cancel;
	ULONG sigs = 0, kb = 0;
	BOOL wait = TRUE;
	/* wide enough for the title (screen font) and the title bar gadgets */
	const char *t = S(MSG_SIZETITLE);
	struct Screen *scr = (struct Screen *)xget(Win, MUIA_Window_Screen);
	LONG w = MUIV_Window_Width_Default;
	if (scr) w = TextLength(&scr->RastPort, (STRPTR)t, slen(t)) + 160;
	sw = WindowObject,
		MUIA_Window_Title, (IPTR)t,
		MUIA_Window_RefWindow, (IPTR)Win,
		MUIA_Window_LeftEdge, MUIV_Window_LeftEdge_Centered,
		MUIA_Window_TopEdge, MUIV_Window_TopEdge_Centered,
		MUIA_Window_Width, w,
		WindowContents, VGroup,
			Child, HGroup,
				Child, Lab(MSG_SIZEKB_GAD),
				Child, str = StringObject, StringFrame, MUIA_String_Accept, (IPTR)"0123456789",
					MUIA_FixWidthTxt, (IPTR)"0000000000000000",
					MUIA_String_MaxLen, 11, MUIA_String_Integer, 102400, MUIA_CycleChain, 1, End,
				Child, HSpace(0),	/* (so that the window can take the title's width) */
			End,
			Child, HGroup,
				Child, ok = SimpleButton(S(MSG_SIZEOK_GAD)), Child, HSpace(0),
				Child, cancel = SimpleButton(S(MSG_SIZECANCEL_GAD)),
			End,
		End,
	End;
	if (!sw) return 0;
	DoMethod(App, OM_ADDMEMBER, (IPTR)sw);
	DoMethod(ok, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)App, 2, MUIM_Application_ReturnID, ID_SIZEOK);
	DoMethod(str, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, (IPTR)App, 2, MUIM_Application_ReturnID, ID_SIZEOK);
	DoMethod(cancel, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)App, 2, MUIM_Application_ReturnID, ID_SIZECANCEL);
	DoMethod(sw, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (IPTR)App, 2, MUIM_Application_ReturnID, ID_SIZECANCEL);
	set(Win, MUIA_Window_Sleep, TRUE);
	set(sw, MUIA_Window_ActiveObject, (IPTR)str);
	set(sw, MUIA_Window_Open, TRUE);
	if (!xget(sw, MUIA_Window_Open)) wait = FALSE;
	while (wait) {
		LONG id = DoMethod(App, MUIM_Application_NewInput, (IPTR)&sigs);
		if (id == ID_SIZEOK) { kb = xget(str, MUIA_String_Integer); break; }
		if (id == ID_SIZECANCEL || id == MUIV_Application_ReturnID_Quit) break;
		if (sigs) sigs = Wait(sigs);
	}
	set(sw, MUIA_Window_Open, FALSE);
	DoMethod(App, OM_REMMEMBER, (IPTR)sw);
	MUI_DisposeObject(sw);
	set(Win, MUIA_Window_Sleep, FALSE);
	if (kb > 4194303) kb = 4194303;		/* (bytes in a ULONG) */
	return kb;
}

/* save requester for a new disk image, starting at the field's file; path: 256 */
static BOOL ask_file(const char *start, char *path)
{
	struct FileRequester *fr;
	char drawer[256], *file;
	BOOL ok = FALSE;
	int i, n;
	for (i = 0; i < 255 && start[i]; i++) drawer[i] = start[i];
	drawer[i] = 0;
	file = (char *)FilePart(drawer);
	n = slen(file);
	for (i = 0; i <= n; i++) path[i] = file[i];	/* (the file part, kept apart) */
	*(char *)PathPart(drawer) = 0;
	fr = MUI_AllocAslRequestTags(ASL_FileRequest, TAG_DONE);
	if (!fr) return FALSE;
	if (MUI_AslRequestTags(fr, ASLFR_Window, xget(Win, MUIA_Window_Window),
			       ASLFR_TitleText, (IPTR)S(MSG_FILEHAIL),
			       ASLFR_DoSaveMode, TRUE, ASLFR_RejectIcons, TRUE,
			       ASLFR_InitialDrawer, (IPTR)drawer, ASLFR_InitialFile, (IPTR)path, TAG_DONE)
	    && fr->fr_File && fr->fr_File[0]) {
		n = slen(fr->fr_Drawer);
		if (n < 255) {
			for (i = 0; i <= n; i++) path[i] = fr->fr_Drawer[i];
			ok = AddPart(path, fr->fr_File, 256);
		}
	}
	MUI_FreeAslRequest(fr);
	return ok;
}

/* "Create...": a new, empty Mac disk for FileDisk n (DoMakeAFD) */
static void create_disk(int n)
{
	char path[256];
	BPTR l;
	ULONG kb;
	LONG ok;
	read_back();
	kb = ask_size();
	if (!kb) return;
	sleep_app(TRUE);
	ok = ask_file(PS(AFDOff[n]), path);
	sleep_app(FALSE);
	if (!ok) return;
	if ((l = Lock(path, ACCESS_READ))) {	/* not over an existing file unasked */
		UnLock(l);
		if (!Req(MSG_REPLACE_GADS, MSG_REPLACE_TXT, (IPTR)path, 0)) return;
	}
	sleep_app(TRUE);
	ok = SS_CreateEmptyDisk(path, kb * 1024);
	sleep_app(FALSE);
	if (!ok) {
		Req(MSG_REQGADSOK, MSG_BADAFD, 0, 0);
		return;
	}
	if (set_path(AFDOff[n], path)) fill();
}

/* the AHI mode requester (GD_GetAudioID) */
static void ahi_mode(void)
{
	struct AHIAudioModeRequester *r;
	if (!AHIBase) return;
	r = AHI_AllocAudioRequest(AHIR_Window, xget(Win, MUIA_Window_Window), TAG_DONE);
	if (!r) return;
	sleep_app(TRUE);
	if (AHI_AudioRequest(r, AHIR_InitialAudioID, PL(P_AudioID), TAG_DONE))
		PL(P_AudioID) = r->ahiam_AudioID;
	sleep_app(FALSE);
	AHI_FreeAudioRequest(r);
	show_audio();
}

/* disk images dropped on the window: into the first empty FileDisks (HandleAppMsgs) */
static ULONG drop_func(struct Hook *h, Object *o, APTR *msg)
{
	struct AppMessage *am = (struct AppMessage *)msg[0];
	struct WBArg *wa = am->am_ArgList;
	char path[256];
	BOOL taken = FALSE, full = FALSE;
	LONG i;
	int k;
	(void)h; (void)o;
	read_back();
	for (i = 0; i < am->am_NumArgs; i++, wa++) {
		if (!wa->wa_Name || !wa->wa_Name[0])		/* a file, not a drawer or disk */
			continue;
		if (!NameFromLock(wa->wa_Lock, path, 256) || !AddPart(path, wa->wa_Name, 256))
			continue;
		for (k = 0; k < 4 && PS(AFDOff[k])[0]; k++)
			;
		if (k == 4) { full = TRUE; continue; }
		if (set_path(AFDOff[k], path)) taken = TRUE;
	}
	if (taken) {
		fill();
		set(Pages, MUIA_Group_ActivePage, 1);	/* Volumes */
	}
	if (full) Req(MSG_REQGADSOK, MSG_DISKSFULL_TXT, 0, 0);
	return 0;
}
static struct Hook DropHook;

/* the Project menu (SettingsNewMenu of MacEmulGUI.s) */
static Object *MenuItems[7];
static const ULONG MenuIDs[7] = { ID_OPEN, ID_SAVE, ID_SAVEAS, ID_ABOUT, ID_START, ID_EXIT, 0 };
static Object *Item(int n, LONG msg, const char *key)
{
	return MenuItems[n] = MenuitemObject, MUIA_Menuitem_Title, (IPTR)S(msg),
		key ? MUIA_Menuitem_Shortcut : TAG_IGNORE, (IPTR)key, End;
}
static Object *Bar(void)
{
	return MenuitemObject, MUIA_Menuitem_Title, (IPTR)NM_BARLABEL, End;
}

/* ------------------------------------------------------------------ */

LONG MUI_Settings(void)
{
	Object *bstart, *bsave, *bdef, *bexit, *bsaveas, *strip;
	ULONG sigs = 0;
	LONG result = -2;
	BOOL running = TRUE;
	int i;

	MUIMasterBase = OpenLibrary(MUIMASTER_NAME, 19);
	if (!MUIMasterBase) {
		return -2;
	}

	SS_ScanConfigs();
	CurAdvanced = PW(P_OptAdvanced) != 0;
	AdvCheck = MUI_MakeObject(MUIO_Checkmark, NULL);
	strip = MenustripObject,
		MUIA_Family_Child, MenuObject, MUIA_Menu_Title, (IPTR)S(MSG_PROJECT_MENU),
			MUIA_Family_Child, Item(0, MSG_OPEN_MENU, "O"),
			MUIA_Family_Child, Bar(),
			MUIA_Family_Child, Item(1, MSG_SAVE_MENU, "S"),
			MUIA_Family_Child, Item(2, MSG_SAVEAS_MENU, "A"),
			MUIA_Family_Child, Bar(),
			MUIA_Family_Child, Item(3, MSG_ABOUT_MENU, NULL),
			MUIA_Family_Child, Bar(),
			MUIA_Family_Child, Item(4, MSG_START_MENU, "R"),
			MUIA_Family_Child, Item(5, MSG_QUIT_MENU, "Q"),
		End,
	End;
	App = ApplicationObject,
		MUIA_Application_Title, (IPTR)"ShapeShifter",
		MUIA_Application_Base, (IPTR)"SHAPESHIFTER",
		MUIA_Application_Description, (IPTR)"Macintosh II emulator",
		SubWindow, Win = WindowObject,
			MUIA_Window_Title, (IPTR)S(MSG_SCREENTITLE),
			MUIA_Window_ID, MAKE_ID('S','S','E','T'),
			MUIA_Window_AppWindow, TRUE,
			strip ? MUIA_Window_Menustrip : TAG_IGNORE, (IPTR)strip,
			WindowContents, VGroup,
				Child, PagesGroup = VGroup, Child, Pages = HVSpace, End,
				Child, HGroup,
					Child, Lab(MSG_CONFIG_GAD),
					Child, CfgGroup = HGroup, MUIA_HorizWeight, 300, Child, CfgCycle = HSpace(0), End,
					Child, bsaveas = SimpleButton(S(MSG_CONFIGSAVE_GAD)),
				End,
				Child, HGroup,
					Child, AdvCheck, Child, LLabel1(S(MSG_ADVANCED_GAD)), Child, HSpace(0),
					Child, bdef = SimpleButton(S(MSG_DEFAULTS_GAD)),
				End,
				Child, HGroup, MUIA_Group_SameSize, TRUE,
					Child, bstart = SimpleButton(S(MSG_START_GAD)),
					Child, bsave = SimpleButton(S(MSG_SAVE_GAD)),
					Child, bexit = SimpleButton(S(MSG_QUIT_GAD)),
				End,
			End,
		End,
	End;
	if (!App) {
		CloseLibrary(MUIMasterBase);
		MUIMasterBase = NULL;
		return -2;
	}
	{	/* the pages and the configuration cycle, in place of the spaces */
		Object *p = make_pages(CurAdvanced);
		if (p) {
			DoMethod(PagesGroup, OM_REMMEMBER, (IPTR)Pages);
			MUI_DisposeObject(Pages);
			DoMethod(PagesGroup, OM_ADDMEMBER, (IPTR)p);
			Pages = p;
		}
		new_cfg_cycle();
	}
	help(bstart, MSG_HELP_START);
	help(bexit, MSG_HELP_EXIT);
	help(bsave, MSG_HELP_SAVE);
	DoMethod(Win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (IPTR)App, 2, MUIM_Application_ReturnID, ID_EXIT);
	DoMethod(bstart, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)App, 2, MUIM_Application_ReturnID, ID_START);
	DoMethod(bsave, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)App, 2, MUIM_Application_ReturnID, ID_SAVE);
	DoMethod(bdef, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)App, 2, MUIM_Application_ReturnID, ID_DEFAULTS);
	DoMethod(bexit, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)App, 2, MUIM_Application_ReturnID, ID_EXIT);
	DoMethod(bsaveas, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)App, 2, MUIM_Application_ReturnID, ID_SAVEAS);
	for (i = 0; i < 6; i++)
		if (MenuItems[i])
			DoMethod(MenuItems[i], MUIM_Notify, MUIA_Menuitem_Trigger, MUIV_EveryTime,
				 (IPTR)App, 2, MUIM_Application_ReturnID, MenuIDs[i]);
	DropHook.h_Entry = (void *)HookEntry;
	DropHook.h_SubEntry = (void *)drop_func;
	DoMethod(Win, MUIM_Notify, MUIA_AppMessage, MUIV_EveryTime, (IPTR)Win, 3, MUIM_CallHook, (IPTR)&DropHook, MUIV_TriggerValue);
	nnset(AdvCheck, MUIA_Selected, CurAdvanced);
	DoMethod(AdvCheck, MUIM_Notify, MUIA_Selected, MUIV_EveryTime, (IPTR)App, 2, MUIM_Application_ReturnID, ID_ADVANCED);
	fill();

	set(Win, MUIA_Window_Open, TRUE);
	if (!xget(Win, MUIA_Window_Open)) {
		MUI_DisposeObject(App);
		App = Win = Pages = NULL;
		CloseLibrary(MUIMasterBase);
		MUIMasterBase = NULL;
		return -2;
	}
	while (running) {
		LONG id = DoMethod(App, MUIM_Application_NewInput, (IPTR)&sigs);
		switch (id) {
		case MUIV_Application_ReturnID_Quit:
		case ID_EXIT:
			result = 0; running = FALSE; break;
		case ID_START:
			read_back(); result = 1; running = FALSE; break;
		case ID_SAVE:
			read_back();
			sleep_app(TRUE);
			SS_SaveThePrefs();
			sleep_app(FALSE);
			break;
		case ID_DEFAULTS:
			read_back();
			sleep_app(TRUE);
			SS_SuggestDefaults();
			sleep_app(FALSE);
			fill();
			break;
		case ID_ADVANCED:
			CurAdvanced = xget(AdvCheck, MUIA_Selected) != 0;
			PW(P_OptAdvanced) = CurAdvanced ? 0xffff : 0;
			rebuild(CurAdvanced, TRUE);
			break;
		case ID_MODE1:
		case ID_MODE2:
			read_back();
			sleep_app(TRUE);
			SS_RequestDID(id == ID_MODE1 ? 1 : 2);
			sleep_app(FALSE);
			fill();
			break;
		case ID_GHOST:
			ghost();
			break;
		case ID_CREATE: case ID_CREATE + 1: case ID_CREATE + 2: case ID_CREATE + 3:
			create_disk(id - ID_CREATE);
			break;
		case ID_FORMAT1:
		case ID_FORMAT2: {
			BOOL two = id == ID_FORMAT2;
			read_back();
			sleep_app(TRUE);
			SS_FormatDevDisk(PS(two ? P_ADDName2 : P_ADDName1), PL(two ? P_ADDUnit2 : P_ADDUnit1),
					 PL(two ? P_ADDStartSector2 : P_ADDStartSector1), PL(two ? P_ADDSectors2 : P_ADDSectors1));
			sleep_app(FALSE);
			break;
		}
		case ID_CHOOSE1:
		case ID_CHOOSE2:
			read_back();
			sleep_app(TRUE);
			SS_GetPartName(id == ID_CHOOSE1 ? 1 : 2);
			sleep_app(FALSE);
			fill();
			break;
		case ID_SEARCH:
			read_back();
			SS_SearchFloppys();
			fill();
			break;
		case ID_AHIMODE:
			ahi_mode();
			break;
		case ID_CFG: {
			LONG n = xget(CfgCycle, MUIA_Cycle_Active);
			if (n == CfgActive) break;
			sleep_app(TRUE);
			SS_LoadConfig(n);		/* (what was typed is dropped, as in the GadTools window) */
			sleep_app(FALSE);
			show_loaded();
			break;
		}
		case ID_SAVEAS:
			read_back();
			sleep_app(TRUE);
			SS_SaveConfigAs();
			sleep_app(FALSE);
			new_cfg_cycle();
			break;
		case ID_OPEN:
			read_back();
			sleep_app(TRUE);
			SS_OpenPrefsAs();
			SS_ScanConfigs();
			sleep_app(FALSE);
			new_cfg_cycle();
			show_loaded();
			break;
		case ID_ABOUT:
			sleep_app(TRUE);
			SS_About();
			sleep_app(FALSE);
			break;
		}
		if (running && sigs) {
			sigs = Wait(sigs | SIGBREAKF_CTRL_C);
			if (sigs & SIGBREAKF_CTRL_C) { result = 0; running = FALSE; }
		}
	}
	set(Win, MUIA_Window_Open, FALSE);
	MUI_DisposeObject(App);
	App = Win = Pages = CfgGroup = CfgCycle = NULL;
	for (i = 0; i < 6; i++) MenuItems[i] = NULL;
	CloseLibrary(MUIMasterBase);
	MUIMasterBase = NULL;
	return result;
}
