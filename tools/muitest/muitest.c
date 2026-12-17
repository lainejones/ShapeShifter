/*
 * muitest - first look at a MUI settings window for ShapeShifter (not part of the program).
 *
 * Built against Zune68's SDK headers, it runs on any muimaster.library: Zune68, OpenMUI or MUI.
 * Without one it says so and returns 5: ShapeShifter would then open its GadTools window.
 * A few gadgets of the real settings on register pages, help bubbles, Save / Use / Cancel.
 * Argument SECS=n closes the window by itself after n seconds (for scripted screenshots);
 * LOG=file writes what was chosen and the library version there.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <libraries/mui.h>
#include <libraries/asl.h>
#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <stdio.h>
#include <string.h>

struct Library *MUIMasterBase;
#if defined(__GNUC__) && defined(__mc68000__)
ULONG __stack = 65536;
#endif

static const char *Pages[] = { "Graphics", "Volumes/Disks", "Memory", "CPU", NULL };
static const char *Depths[] = { "1 bit (2 colours)", "4 bit (16 colours)", "8 bit (256 colours)",
				"15 bit (thousands)", "24 bit (millions)", NULL };
static const char *ScreenTypes[] = { "Amiga bitplanes", "Graphics card", "Amiga window", "External driver", NULL };

enum { ID_SAVE = 1, ID_USE, ID_CANCEL };

/* Label2() of mui.h: a label lined up with a framed gadget */

static IPTR xget(Object *o, ULONG attr)
{
	IPTR v = 0;
	get(o, attr, &v);
	return v;
}

static Object *Check(const char *help, BOOL on)
{
	Object *o = MUI_MakeObject(MUIO_Checkmark, NULL);
	if (o) {
		set(o, MUIA_Selected, on);
		set(o, MUIA_ShortHelp, (IPTR)help);
	}
	return o;
}

int main(void)
{
	static LONG args[2];
	struct RDArgs *rd = ReadArgs("SECS/N,LOG/K", args, NULL);
	LONG secs = args[0] ? *(LONG *)args[0] : 0;
	char *logname = (char *)args[1];
	Object *app, *win, *depth, *stype, *refresh, *mmu, *drawer, *live, *mem, *save, *use, *cancel;
	ULONG sigs = 0, waited = 0;
	LONG id, result = 0;
	FILE *log = NULL;

	if (logname)
		log = fopen(logname, "w");
	MUIMasterBase = OpenLibrary(MUIMASTER_NAME, MUIMASTER_VMIN);
	if (!MUIMasterBase) {
		printf("muitest: no %s - ShapeShifter would use its GadTools window\n", MUIMASTER_NAME);
		if (log) { fprintf(log, "no muimaster.library\n"); fclose(log); }
		if (rd) FreeArgs(rd);
		return 5;
	}
	if (log)
		fprintf(log, "muimaster.library %d.%d (%s)\n", MUIMasterBase->lib_Version, MUIMasterBase->lib_Revision,
			MUIMasterBase->lib_IdString ? (char *)MUIMasterBase->lib_IdString : "?");

	app = ApplicationObject,
		MUIA_Application_Title, (IPTR)"ShapeShifter",
		MUIA_Application_Version, (IPTR)"$VER: muitest 0.1 (02.12.26)",
		MUIA_Application_Description, (IPTR)"MUI settings window test",
		MUIA_Application_Base, (IPTR)"SSMUITEST",
		SubWindow, win = WindowObject,
			MUIA_Window_Title, (IPTR)"ShapeShifter Settings",
			MUIA_Window_ID, MAKE_ID('S','S','M','T'),
			WindowContents, VGroup,
				Child, RegisterGroup(Pages),
					MUIA_CycleChain, 1,
					/* Graphics */
					Child, ColGroup(2),
						Child, Label2("Colour depth"),
						Child, depth = CycleObject, MUIA_Cycle_Entries, (IPTR)Depths, MUIA_Cycle_Active, 2,
							MUIA_ShortHelp, (IPTR)"How many colours the Mac screen has", End,
						Child, Label2("Screen type"),
						Child, stype = CycleObject, MUIA_Cycle_Entries, (IPTR)ScreenTypes,
							MUIA_ShortHelp, (IPTR)"Where the Mac screen is shown", End,
						Child, Label2("Refresh rate"),
						Child, refresh = SliderObject, MUIA_Numeric_Min, 1, MUIA_Numeric_Max, 10,
							MUIA_Numeric_Value, 3,
							MUIA_ShortHelp, (IPTR)"Redraw every n-th frame (Amiga bitplanes)", End,
						Child, Label2("MMU refresh"),
						Child, HGroup, Child, mmu = Check("Only redraw what the Mac changed (MMU)", FALSE),
							Child, HSpace(0), End,
					End,
					/* Volumes/Disks */
					Child, ColGroup(2),
						Child, Label2("Synced drawer"),
						Child, PopaslObject,
							MUIA_Popstring_String, drawer = StringObject, StringFrame,
								MUIA_String_MaxLen, 80, MUIA_String_Contents, (IPTR)"Work:Shared",
								MUIA_ShortHelp, (IPTR)"An AmigaDOS drawer the Mac gets as a disk", End,
							MUIA_Popstring_Button, PopButton(MUII_PopDrawer),
							ASLFR_DrawersOnly, TRUE,
						End,
						Child, Label2("Live disk"),
						Child, HGroup, Child, live = Check("The Mac works in the drawer itself (System 7.5+)", TRUE),
							Child, HSpace(0), End,
					End,
					/* Memory */
					Child, ColGroup(2),
						Child, Label2("Mac memory (KB)"),
						Child, mem = StringObject, StringFrame, MUIA_String_Accept, (IPTR)"0123456789",
							MUIA_String_Integer, 32768, MUIA_ShortHelp, (IPTR)"Memory for the Mac", End,
					End,
					/* CPU */
					Child, ColGroup(2),
						Child, Check("Disable the copyback cache", FALSE), Child, LLabel("Disable copyback cache (NOCOPYBACK)"),
						Child, Check("Swap two key codes for the US keyboard", FALSE), Child, LLabel("US keyboard layout (USKEYMAP)"),
						Child, Check("The Mac chooses the colour depth", FALSE), Child, LLabel("Mac chooses the colour depth (DEPTHSWITCH)"),
					End,
				End,
				Child, HGroup, MUIA_Group_SameSize, TRUE,
					Child, save = SimpleButton("_Save"),
					Child, use = SimpleButton("_Use"),
					Child, cancel = SimpleButton("_Cancel"),
				End,
			End,
		End,
	End;

	if (!app) {
		printf("muitest: the window could not be made\n");
		if (log) { fprintf(log, "ApplicationObject failed\n"); fclose(log); }
		CloseLibrary(MUIMasterBase);
		if (rd) FreeArgs(rd);
		return 10;
	}
	DoMethod(win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (IPTR)app, 2, MUIM_Application_ReturnID, ID_CANCEL);
	DoMethod(save, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)app, 2, MUIM_Application_ReturnID, ID_SAVE);
	DoMethod(use, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)app, 2, MUIM_Application_ReturnID, ID_USE);
	DoMethod(cancel, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)app, 2, MUIM_Application_ReturnID, ID_CANCEL);
	/* the live-disk switch only makes sense with a drawer */
	DoMethod(live, MUIM_Notify, MUIA_Selected, MUIV_EveryTime, (IPTR)refresh, 3, MUIM_NoNotifySet, MUIA_Disabled, FALSE);

	set(win, MUIA_Window_Open, TRUE);
	if (!xget(win, MUIA_Window_Open)) {
		if (log) fprintf(log, "window did not open\n");
		result = 10;
	} else {
		if (log) { fprintf(log, "window open\n"); fflush(log); }
		while ((id = DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs)) != MUIV_Application_ReturnID_Quit) {
			if (id == ID_SAVE || id == ID_USE || id == ID_CANCEL) { result = id; break; }
			if (sigs) {
				if (secs) {
					/* a timed run: poll once a second */
					sigs = SetSignal(0, 0) & (sigs | SIGBREAKF_CTRL_C);
					if (!sigs) { Delay(50); if (++waited >= (ULONG)secs) break; continue; }
				} else
					sigs = Wait(sigs | SIGBREAKF_CTRL_C);
				if (sigs & SIGBREAKF_CTRL_C) break;
			}
		}
	}
	if (log) {
		IPTR v;
		get(depth, MUIA_Cycle_Active, &v); fprintf(log, "depth %lu\n", (unsigned long)v);
		get(stype, MUIA_Cycle_Active, &v); fprintf(log, "screen type %lu\n", (unsigned long)v);
		get(refresh, MUIA_Numeric_Value, &v); fprintf(log, "refresh %lu\n", (unsigned long)v);
		get(mmu, MUIA_Selected, &v); fprintf(log, "mmu %lu\n", (unsigned long)v);
		get(live, MUIA_Selected, &v); fprintf(log, "live %lu\n", (unsigned long)v);
		get(drawer, MUIA_String_Contents, &v); fprintf(log, "drawer '%s'\n", (char *)v);
		get(mem, MUIA_String_Integer, &v); fprintf(log, "memory %lu\n", (unsigned long)v);
		fprintf(log, "ended with %ld\n", (long)result);
		fclose(log);
	}
	set(win, MUIA_Window_Open, FALSE);
	MUI_DisposeObject(app);
	CloseLibrary(MUIMasterBase);
	if (rd) FreeArgs(rd);
	return 0;
}
