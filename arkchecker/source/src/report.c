#include "arkcheck.h"
#include "lang.h"

#define URL "https://ark-broke.xyz/"
#define SAVE "PSP/SAVEDATA/ARK_01234"

Line lines[MAX_LINES];
int line_count;
static int lang;

const char *text_for(int language, int id)
{
	const char *s = lang_text[language];
	while (id--) while (*s++);
	return s;
}

static const char *t(int id) { return text_for(lang, id); }

int add_line(int colour, const char *text)
{
	Line *l;
	int i;

	if (line_count == MAX_LINES) return line_count - 1;
	l = &lines[line_count];
	for (i = 0; i < COLS && text[i]; i++) l->text[i] = text[i];
	l->text[i] = 0;
	l->colour = colour;
	return line_count++;
}

static void header(int id)
{
	char s[COLS + 1];
	add_line(GREY, "");
	cat(cat(s, t(id)), ":");
	add_line(ORANGE, s);
}

static void item(int colour, const char *mark, const char *text)
{
	char s[160];
	cat(cat(cat(cat(s, "  "), mark), " "), text);
	add_line(colour, s);
}

static void check(int state, const char *text)
{
	item(state == YES ? GREEN : state == NO ? GREY : YELLOW,
	     state == YES ? "[ok]" : state == NO ? "[ ]" : "[?]", text);
}

static char *join(char *out, const char *dir, const char *file)
{
	return cat(cat(cat(out, dir), "/"), file);
}

static int exists(const char *path)
{
	long long size = file_size(path);
	return size >= 0 ? YES : size == FILE_NONE ? NO : UNKNOWN;
}

static int exists_in(const char *dir, const char *file)
{
	char path[256];
	join(path, dir, file);
	return exists(path);
}

/* Present on either drive. ef0 is the PSP Go's internal memory. */
static int exists_on(const char *path)
{
	char p[160];
	int ms, ef;
	cat(cat(p, "ms0:/"), path);
	if ((ms = exists(p)) == YES) return YES;
	cat(cat(p, "ef0:/"), path);
	ef = exists(p);
	return ef == YES ? YES : ms;
}

/* files is a list of names separated by spaces */
static void check_group(const char *dir, const char *name, const char *files, int missing_colour)
{
	char s[COLS + 32], file[32];
	char *end = cat(cat(cat(cat(s, "  [!] "), name), ": "), t(T_MISSING));
	int found = 1, first = 1, i;

	if (missing_colour == GREY) s[3] = ' ';
	while (*files) {
		for (i = 0; *files && *files != ' ';) file[i++] = *files++;
		file[i] = 0;
		if (*files) files++;
		if (exists_in(dir, file) != NO) continue;
		found = 0;
		if (end - s + i + 3 > COLS) {
			cat(end, ",");
			add_line(missing_colour, s);
			end = cat(s, "     ");
			first = 1;
		}
		end = cat(cat(end, first ? " " : ", "), file);
		first = 0;
	}
	if (found) item(GREEN, "[ok]", name);
	else add_line(missing_colour, s);
}

static void head(const Probe *p, const Result *r)
{
	char s[128], *e;
	u32_t v = p->devkit;

	add_line(GREY, "");
	add_line(ORANGE, "arkcheck " VERSION ", built on " __DATE__);
	e = cat_int(cat(cat_int(cat(s, "fw: "), v >> 24, 1), "."), v >> 16 & 255, 1);
	cat_int(e, v >> 8 & 255, 1);
	add_line(GREY, s);

	e = cat(s, "cfw: ");
	if (r->cfw == CFW_ARK || r->cfw == CFW_NONE) cat(e, r->name);
	else cat(cat(cat(cat(e, t(T_NOT_ARK)), " ("), r->name), ")");
	add_line(r->cfw == CFW_ARK ? GREEN : r->cfw == CFW_NONE ? GREY : RED, s);

	cat(cat(s, "device: "), r->device);
	add_line(GREY, s);

	if (r->cfw != CFW_NONE) {
		e = cat(s, "api: se ");
		e = p->se == NO_VALUE ? cat(e, "none") : cat_hex(cat(e, "0x"), p->se, 8);
		e = cat(e, ", hen ");
		e = p->hen == NO_VALUE ? cat(e, "none") : cat_hex(cat(e, "0x"), p->hen, 4);
		e = cat(e, ", minor ");
		if (p->minor == NO_VALUE) cat(e, "none"); else cat_int(e, p->minor, 1);
		add_line(GREY, s);
	}
	if (p->emulator) add_line(YELLOW, "[ppsspp]");
}

/* Folders the ARK-5 Time Machine app installs to (Installer/extractFw.c). */
static void time_machine(void)
{
	static const char dirs[] =
		"V661ARK 660TTARK 661PRO 661LME 620PRO 620LME 639PRO 639LME V661EPI V661TN "
		"401M33 401TTM33 420M33 421M33 500M33 502TTM33 550M33 555TTM33 570M33 ";
	const char *d = dirs;
	char s[COLS + 1], name[16], *end = cat(s, "tm:");
	int n = 0, i;

	while (*d) {
		for (i = 0; *d != ' ';) name[i++] = *d++;
		name[i] = 0;
		d++;
		if (exists_in("ms0:/TM", name) != YES) continue;
		if (end - s + i + 9 > COLS) { item(GREEN, "[ok]", s); end = cat(s, "tm:"); n = 0; }
		end = cat(cat(end, n++ ? ", " : " "), name);
	}
	if (n) item(GREEN, "[ok]", s);
}

static void ipl(void)
{
	/* The DC installer writes 32 sectors of msipl.bin, so 16 KB is the limit.
	   Memory sticks made on a PC with ARK-4 only carry msipl.raw. */
	static const char bin[] = "ms0:/TM/DCARK/msipl.bin";
	long long size = file_size(bin);
	char s[COLS + 1];

	header(T_DCIPL);
	if (size > 32 * 512) {
		cat(cat_int(cat(cat(s, t(T_IPL_BIG)), " ("), (int)size, 1), " > 16384)");
		item(RED, "[!]", s);
	} else if (size > 0 || exists("ms0:/TM/DCARK/msipl.raw") == YES) {
		item(GREEN, "[ok]", t(T_IPL_OK));
	} else {
		item(YELLOW, "[!]", t(T_IPL_NONE));
	}
	check_group("ms0:/TM/DCARK/kd", "kd plugins",
		"usbdevice.prx iop.prx ipl_update.prx pspdecrypt.prx idsregeneration.prx lflash_fdisk.prx", YELLOW);
	check_group("ms0:/TM/DCARK/vsh/module", "vsh plugins", "intrafont.prx vlf.prx", YELLOW);
}

static void ark_files(const char *dir, int major, int vita)
{
	header(T_SAVEDATA);
	/* No version to go by when ARK isn't running: only ARK-4 ships ARK4.BIN. */
	if (!major) major = exists_in(dir, "ARK4.BIN") == YES || exists_in(dir, "K.BIN") == YES ? 4 : 5;

	if (major >= 5) {
		/* ARK-5 moved its loader into the FasterARK app and its libraries out of the
		   save folder. The lite download has FLASH0.ARK and SETTINGS.TXT only. */
		check_group(dir, "core", "FLASH0.ARK", YELLOW);
		check_group(dir, "config", "SETTINGS.TXT", YELLOW);
		check_group(dir, "full install extras", "VBOOT.PBP VSHMENU.PRX THEME.ARK LANG.ARK", GREY);
		if (vita) check_group(dir, "vita", "XBOOT.PBP PS1SPU.PRX POPS.PRX POPSMAN.PRX MEDIASYN.PRX", YELLOW);
		return;
	}
	check_group(dir, "core", "ARK.BIN ARK4.BIN ARKX.BIN FLASH0.ARK", YELLOW);
	check_group(dir, "live", "H.BIN K.BIN", YELLOW);
	check_group(dir, "launchers", "VBOOT.PBP XBOOT.PBP", YELLOW);
	check_group(dir, "config", "SETTINGS.TXT THEME.ARK LANG.ARK", YELLOW);
	check_group(dir, "modules",
		"VSHMENU.PRX XMBCTRL.PRX USBDEV.PRX IDSREG.PRX RECOVERY.PRX POPS.PRX POPSMAN.PRX MEDIASYN.PRX", YELLOW);
	check_group(dir, "libs",
		"PSPFTP.PRX VLF.PRX LIBPNG.PRX PSPAV.PRX INTRAFON.PRX UNARCH.PRX PS1SPU.PRX BSOD.PRX", YELLOW);
}

static void storage(int prefer_ef0)
{
	int size = cluster_size(prefer_ef0 ? "ef0:" : "ms0:");
	char s[COLS + 1];

	if (size <= 0) return;
	header(T_STORAGE);
	if (size == 64 * 1024) { item(GREEN, "[ok]", t(T_CL64)); return; }
	cat(cat_int(cat(cat(s, t(size == 32 * 1024 ? T_CL32 : T_CLBAD)), " ("), size, 1), ")");
	if (size == 32 * 1024) item(ORANGE, "[!]", s);
	else item(RED, "[x]", s);
}

static void summary(const Result *r, int files, const char *loader)
{
	char s[160], *e;

	header(T_SUMMARY);
	if (r->cfw == CFW_ARK && files) {
		e = cat(cat(cat(s, r->name), ", "), r->device);
		cat(cat(cat(e, " ("), loader), ")");
		item(GREEN, "[ok]", s);
	} else if (r->cfw == CFW_ARK) {
		item(YELLOW, "[??]", t(T_NOFILES));
	} else if (files) {
		cat(cat(cat(cat(s, t(T_NOTRUN)), " ("), loader), ")");
		item(YELLOW, "[?]", s);
	} else {
		item(RED, "[x]", t(T_NOTFOUND));
	}
}

void report(const Probe *p, const Result *r, int language)
{
	char running[sizeof p->ark.arkpath + 1], s[COLS + 1];
	const char *dir = 0, *loader = r->loader;
	int ms, ef, dc, flash0, i;
	int vita = r->device[0] == 'v';

	lang = language >= 0 && language < 12 ? language : 1;
	line_count = 0;
	head(p, r);

	ms = exists("ms0:/" SAVE);
	ef = exists("ef0:/" SAVE);
	dc = exists("ms0:/TM/DCARK");
	flash0 = exists("flash0:/kd/ark_systemctrl.prx");

	header(T_INSTALL);
	check(ms, "savedata ms0");
	check(ef, "savedata ef0");
	check(flash0, "flash0");
	check(dc, "tm/dcark");
	time_machine();

	header(T_PERMANENT);
	check(r->cipl, "cipl");
	check(r->infinity ? YES : NO, "infinity");
	item(r->none == NO ? GREY : YELLOW,
	     r->none == YES ? "[ok]" : r->none == NO ? "[ ]" : "[?]",
	     r->none == UNKNOWN ? "unknown" : "none");

	/* ARK says which folder it was started from. Trust that before guessing. */
	if (r->cfw == CFW_ARK) {
		for (i = 0; i < (int)sizeof p->ark.arkpath && p->ark.arkpath[i]; i++) running[i] = p->ark.arkpath[i];
		while (i && running[i - 1] == '/') i--;
		running[i] = 0;
		if (i && exists(running) == YES) dir = running;
	}
	if (!dir && ms == YES) dir = "ms0:/" SAVE;
	if (!dir && ef == YES) dir = "ef0:/" SAVE;
	if (!dir && exists("ms0:/TM/DCARK/ARK_01234") == YES) dir = "ms0:/TM/DCARK/ARK_01234";
	if (dir) ark_files(dir, r->major, vita);

	header(T_PLUGINS);
	check(exists_on("SEPLUGINS"), "seplugins");
	check(exists_on("SEPLUGINS/PLUGINS.TXT"), "plugins.txt");
	if (r->cfw != CFW_ARK && r->cfw != CFW_NONE) {
		/* PRO, ME, M33 and TN read one list per mode instead. */
		check(exists_on("SEPLUGINS/VSH.TXT"), "vsh.txt");
		check(exists_on("SEPLUGINS/GAME.TXT"), "game.txt");
		check(exists_on("SEPLUGINS/POPS.TXT"), "pops.txt");
	}
	check(exists_on("PSP/KOMMANDER/SHELL"), "kommander shell folder");

	header(T_FIRMWARE);
	i = p->devkit >> 16 == 0x606 && (p->devkit >> 8 & 255) <= 1;
	item(i ? GREEN : RED, i ? "[ok]" : "[x]", "6.6x");

	/* dcman.prx only comes with Despertar del Cementerio. Time Machine alone
	   uses the same folder without an IPL. */
	if (exists("ms0:/TM/DCARK/kd/dcman.prx") == YES || file_size("ms0:/TM/DCARK/msipl.bin") > 0) ipl();
	storage(dir && dir[0] == 'e');

	if (r->cfw != CFW_ARK) loader = dir ? dir : dc == YES ? "tm/dcark" : "flash0";
	else if (!loader[0]) loader = "unknown";
	summary(r, dir || dc == YES || flash0 == YES, loader);
	add_line(GREY, "");
	if (r->cfw == CFW_ARK) {
		add_line(GREY, URL);
	} else {
		cat(cat(cat(s, t(T_SEE)), " "), URL);
		add_line(GREY, s);
	}
}
