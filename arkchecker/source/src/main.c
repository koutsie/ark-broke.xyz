#include <pspkernel.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <psputility.h>
#include "arkcheck.h"
#include "lang.h"

PSP_MODULE_INFO("arkcheck", 0, 2, 0);

int sctrlHENGetVersion(void);
int sctrlHENGetMinorVersion(void);
int sctrlSEGetVersion(void);
void *ark4GetConfig(ArkConfig *);
void *ark5GetConfig(ArkConfig *);
int kuKernelGetModel(void);
int infGetVersion(void);
int infGetRedirectionStatus(void);

#define STRIDE 512
#define VRAM ((u32 *)0x44000000)    /* uncached */
#define BUTTONS 0xF3F9              /* leaves out HOME, HOLD and the switches */

/* GCC may emit calls to these and there is no libc to provide them. */
void *memcpy(void *d, const void *s, size_t n)
{
	u8 *a = d; const u8 *b = s;
	while (n--) *a++ = *b++;
	return d;
}

void *memset(void *d, int c, size_t n)
{
	u8 *a = d;
	while (n--) *a++ = c;
	return d;
}

/* A resolved kernel import is "jr ra; syscall n". Unresolved ones are
   "syscall 0x15; nop" on a PSP and "jr ra; syscall 0xfffff" in PPSSPP. */
static int linked(void *function)
{
	const u32 *stub = function;
	return stub[0] == 0x03E00008 && (stub[1] & 0xFC00003F) == 0x0C && stub[1] != 0x03FFFFCC;
}

static void ask(Probe *p)
{
	int one = 0;

	memset(p, 0, sizeof *p);
	p->se = p->hen = p->minor = p->model = p->infinity = NO_VALUE;
	p->devkit = sceKernelDevkitVersion();
	p->emulator = sceIoDevctl("kemulator:", 3, NULL, 0, &one, 4) >= 0 && one == 1;
	if (linked(sctrlSEGetVersion)) p->se = sctrlSEGetVersion();
	if (linked(sctrlHENGetVersion)) p->hen = sctrlHENGetVersion();
	if (linked(sctrlHENGetMinorVersion)) p->minor = sctrlHENGetMinorVersion();
	if (linked(kuKernelGetModel)) p->model = kuKernelGetModel();
	if (linked(infGetVersion)) p->infinity = infGetVersion();
	else if (linked(infGetRedirectionStatus)) p->infinity = 0;
	if (linked(ark5GetConfig)) ark5GetConfig(&p->ark);
	else if (linked(ark4GetConfig)) ark4GetConfig(&p->ark);
}

long long file_size(const char *path)
{
	SceIoStat st;
	int e = sceIoGetstat(path, &st);

	if (e >= 0) return st.st_size;
	switch ((u32)e) {
	case 0x80010002:    /* no such file */
	case 0x80010013:    /* no such device */
	case 0x80010014:    /* a parent is not a folder */
	case 0x80020321:    /* no such drive, for example ef0 outside the Go */
		return FILE_NONE;
	}
	return FILE_ERROR;
}

int cluster_size(const char *device)
{
	struct { u32 clusters, free, usable, sector_size, sectors; } info;
	void *arg = &info;

	memset(&info, 0, sizeof info);
	if (sceIoDevctl(device, 0x02425818, &arg, 4, NULL, 0) < 0) return 0;
	return info.sector_size * info.sectors;
}

static int page;

static void draw_text(int col, int row, const char *s, int colour)
{
	u32 *at = VRAM + page * STRIDE * 272 + row * 8 * STRIDE + col * 7;
	int x, y;

	for (; *s && col < COLS; s++, col++, at += 7) {
		const u8 *glyph = msx + (u8)*s * 8;
		for (y = 0; y < 8; y++)
			for (x = 0; x < 7; x++)
				if (glyph[y] & 128 >> x) at[y * STRIDE + x] = palette[colour];
	}
}

static void clear(void)
{
	u32 *p = VRAM + page * STRIDE * 272, *end = p + STRIDE * 272;
	while (p < end) *p++ = 0;
}

static void show(void)
{
	sceDisplaySetFrameBuf((void *)(0x04000000 + page * STRIDE * 272 * 4), STRIDE,
		PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
	sceDisplayWaitVblankStart();
	page ^= 1;
}

static void draw(int top, int view, const char *hint)
{
	int i;

	clear();
	for (i = 0; i < view && top + i < line_count; i++)
		draw_text(0, i, lines[top + i].text, lines[top + i].colour);
	if (hint) draw_text(0, ROWS - 1, hint, ORANGE);
	show();
}

static SceUID file;
static int file_error;

static void put_file(const void *data, int size)
{
	if (size && sceIoWrite(file, data, size) != size) file_error = 1;
}

static void put_text(PutBytes put)
{
	int i, n;
	for (i = 0; i < line_count; i++) {
		for (n = 0; lines[i].text[n]; n++);
		put(lines[i].text, n);
		put("\n", 1);
	}
}

static void save(char *path, char *name_at, const char *name, void (*write)(PutBytes))
{
	cat(name_at, name);
	file = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0666);
	if (file < 0) { file_error = 1; return; }
	write(put_file);
	sceIoClose(file);
}

/* Holds the splash for a second unless a button is pressed. */
static void splash(void)
{
	SceCtrlData pad;
	u32 before = ~0u;
	int i;

	clear();
	draw_text(30, 15, "arkcheck", ORANGE);
	draw_text(23, 17, "https://ark-broke.xyz/", GREY);
	show();
	for (i = 0; i < 60; i++) {
		sceCtrlReadBufferPositive(&pad, 1);
		if (pad.Buttons & ~before & BUTTONS) break;
		before = pad.Buttons;
	}
}

static int on_exit(int a, int b, void *c)
{
	(void)a; (void)b; (void)c;
	sceKernelExitGame();
	return 0;
}

static int exit_thread(SceSize args, void *argp)
{
	(void)args; (void)argp;
	sceKernelRegisterExitCallback(sceKernelCreateCallback("exit", on_exit, NULL));
	return sceKernelSleepThreadCB();
}

static int main_thread(SceSize args, void *argp)
{
	Probe probe;
	Result result;
	SceCtrlData pad;
	char path[32], s[COLS + 1], *name, *e;
	int language = 1, top = 0, view = ROWS, last, held = 0, redraw = 1;
	u32 before = ~0u;

	sceDisplaySetMode(PSP_DISPLAY_MODE_LCD, 480, 272);
	sceCtrlSetSamplingCycle(0);
	sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);
	splash();

	sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_LANGUAGE, &language);
	ask(&probe);
	detect(&probe, &result);
	report(&probe, &result, language);
	if (language < 0 || language > 11) language = 1;

	/* Same two files as version 1, on the drive the app was started from. */
	name = cat(path, args > 4 && !((char *)argp)[args - 1] && *(char *)argp == 'e' ? "ef0:/" : "ms0:/");
	save(path, name, "arkcheck_report.txt", put_text);
	save(path, name, "screenshot.png", write_png);

	add_line(GREY, "");
	e = cat(cat(s, text_for(language, T_SAVING)), " ");
	cat(e, file_error ? "[x]" : text_for(language, T_DONE));
	add_line(file_error ? RED : GREY, s);

	/* Too long for one screen: the last row turns into a fixed help line. */
	last = line_count + 1 - ROWS;
	if (last > 0) {
		view = ROWS - 2;
		last = line_count - view;
		cat(cat(cat(s, text_for(language, T_SCROLL)), "   "), text_for(language, T_PRESS));
	} else {
		add_line(GREY, text_for(language, T_PRESS));
	}
	for (;;) {
		u32 pressed;
		int step = 0;

		if (redraw) draw(top, view, last > 0 ? s : NULL);
		sceCtrlReadBufferPositive(&pad, 1);     /* sleeps until the next vblank */
		pressed = pad.Buttons & ~before & BUTTONS;
		if (last > 0) {
			if (pad.Buttons & PSP_CTRL_DOWN) step = 1;
			if (pad.Buttons & PSP_CTRL_UP) step = -1;
			held = step && !(pressed & (PSP_CTRL_UP | PSP_CTRL_DOWN)) ? held + 1 : 0;
			if (held && held < 15) step = 0;
			pressed &= ~(PSP_CTRL_UP | PSP_CTRL_DOWN);
		}
		if (pressed) break;
		before = pad.Buttons;
		redraw = step && top + step >= 0 && top + step <= last;
		if (redraw) top += step;
	}
	sceKernelExitGame();
	return 0;
}

int module_start(SceSize args, void *argp)
{
	SceUID th = sceKernelCreateThread("exit", exit_thread, 0x11, 0x800, PSP_THREAD_ATTR_USER, NULL);
	if (th >= 0) sceKernelStartThread(th, 0, NULL);
	th = sceKernelCreateThread("arkcheck", main_thread, 0x20, 0x4000, PSP_THREAD_ATTR_USER, NULL);
	return th < 0 ? th : sceKernelStartThread(th, args, argp);
}
