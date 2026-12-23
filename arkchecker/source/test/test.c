/* Runs the detection on the PC with made-up API answers and file lists.
   Usage: test font.bin output_folder. Also writes one PNG per case. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "arkcheck.h"
#include "lang.h"

u8_t msx[2048];

static const char **fake_files;
static int fake_cluster;
static long long fake_ipl;

long long file_size(const char *path)
{
	int i;
	size_t n = strlen(path);

	if (strlen(path) > 250) { puts("path too long"); exit(1); }
	if (!strncmp(path, "flash0:", 7) && fake_files[0] && !strcmp(fake_files[0], "locked")) return FILE_ERROR;
	for (i = 0; fake_files[i]; i++) {
		const char *f = fake_files[i];
		if (!strncmp(f, path, n) && (!f[n] || f[n] == '/'))
			return strstr(path, "msipl.bin") ? fake_ipl : 1;
		/* "folder/ *" means every file in that folder is there */
		if (f[strlen(f) - 1] == '*' && !strncmp(path, f, strlen(f) - 1)) return 1;
	}
	return FILE_NONE;
}

int cluster_size(const char *device) { (void)device; return fake_cluster; }

typedef struct {
	const char *id;
	int devkit, se, hen, minor, model, infinity;
	const char *arkpath, *loader;
	int mode, emulator, cluster;
	long long ipl;
	const char *files[8];
	int cfw;
	const char *name, *device;
	int cipl, inf, none;
	const char *contains[6], *lacks[4];
} Case;

#define N NO_VALUE
#define SAVE_MS "ms0:/PSP/SAVEDATA/ARK_01234/"
#define SAVE_EF "ef0:/PSP/SAVEDATA/ARK_01234/"
#define K64 65536

static const Case cases[] = {
	{ "none", 0x06060110, N, N, N, N, N, 0, 0, 0, 0, K64, 0, { 0 },
	  CFW_NONE, "none", "unknown", NO, 0, YES,
	  { "cfw: none", "[x] ark not detected", "fw: 6.61", "[ok] 6.6x" }, { "api:" } },
	{ "ark4_cipl", 0x06060110, 4, 20, 69, 2, N, SAVE_MS, "cIPL", 4, 0, K64, 0,
	  { SAVE_MS "*", "ms0:/SEPLUGINS/PLUGINS.TXT", "flash0:/kd/ark_systemctrl.prx" },
	  CFW_ARK, "ark-4 4.20.69", "psp-3000 (03g)", YES, 0, NO,
	  { "[ok] ark-4 4.20.69, psp-3000 (03g) (cIPL)", "[ok] core", "[ok] libs", "[ok] plugins.txt" },
	  { "missing", "extras" } },
	{ "ark4_live_broken", 0x06060110, 4, 20, 69, 0, N, SAVE_MS, "Live", 4, 0, 32768, 0,
	  { SAVE_MS "ARK.BIN", SAVE_MS "FLASH0.ARK", SAVE_MS "SETTINGS.TXT" },
	  CFW_ARK, "ark-4 4.20.69", "psp-1000 (01g)", NO, 0, YES,
	  { "[!] core: missing ARK4.BIN, ARKX.BIN", "[!] live: missing H.BIN, K.BIN",
	    "[!] 32k cluster: not recommended (32768)" }, { "[ok] core" } },
	{ "ark4_infinity", 0x06060110, 4, 20, 69, 1, 0x02000000, SAVE_MS, "Infinity", 4, 0, K64, 0,
	  { SAVE_MS "*" }, CFW_ARK, "ark-4 4.20.69", "psp-2000 (02g)", NO, 1, NO, { "[ok] infinity" }, { 0 } },
	{ "ark5_cipl_full", 0x06060110, 5, 3, 1, 10, N, SAVE_MS, "cIPL", 4, 0, K64, 0,
	  { SAVE_MS "*", "ms0:/SEPLUGINS/PLUGINS.TXT", "flash0:/kd/ark_systemctrl.prx" },
	  CFW_ARK, "ark-5 5.3.1", "psp street (11g)", YES, 0, NO,
	  { "[ok] ark-5 5.3.1, psp street (11g) (cIPL)", "[ok] full install extras", "[ok] cipl" },
	  { "ARK4.BIN", "missing" } },
	{ "ark5_lite_go", 0x06060110, 5, 3, 1, 4, N, SAVE_EF, "Live", 4, 0, K64, 0,
	  { SAVE_EF "FLASH0.ARK", SAVE_EF "SETTINGS.TXT", "ef0:/SEPLUGINS/PLUGINS.TXT" },
	  CFW_ARK, "ark-5 5.3.1", "psp go (05g)", NO, 0, YES,
	  { "[ok] savedata ef0", "[ ] full install extras: missing", "[ok] core", "[ok] plugins.txt" },
	  { "[!]", "[ok] savedata ms0" } },
	{ "ark5_dc_ipl_too_big", 0x06060110, 5, 3, 0, 1, N, "ms0:/TM/DCARK/ARK_01234/", "DC", 4, 0, K64, 20000,
	  { "ms0:/TM/DCARK/ARK_01234/*", "ms0:/TM/DCARK/msipl.bin", "ms0:/TM/DCARK/kd/dcman.prx",
	    "ms0:/TM/DCARK/kd/iop.prx", "ms0:/TM/661PRO", "ms0:/TM/620LME" },
	  CFW_ARK, "ark-5 5.3.0", "psp-2000 (02g)", NO, 0, YES,
	  { "[!] ipl too big (20000 > 16384)", "[ok] tm: 661PRO, 620LME", "[ok] tm/dcark", "kd plugins: missing usbdevice.prx" },
	  { "[!] core" } },
	{ "ark5_dc_ok", 0x06060110, 5, 3, 1, 1, N, "ms0:/TM/DCARK/ARK_01234/", "TM", 4, 0, K64, 16384,
	  { "ms0:/TM/DCARK/*", "ms0:/TM/DCARK" }, CFW_ARK, "ark-5 5.3.1", "psp-2000 (02g)", NO, 0, YES,
	  { "[ok] ipl size normal", "[ok] kd plugins", "[ok] vsh plugins", "(TM)" }, { "[!]" } },
	{ "ark5_files_gone", 0x06060110, 5, 3, 1, 2, N, SAVE_MS, "cIPL", 4, 0, K64, 0, { 0 },
	  CFW_ARK, "ark-5 5.3.1", "psp-3000 (03g)", YES, 0, NO, { "[??] ark running: files not found" }, { "savedata files" } },
	{ "ark5_testing_tool", 0x06060010, 5, 3, 1, 1, N, SAVE_MS, "Live", 5, 0, K64, 0, { SAVE_MS "*" },
	  CFW_ARK, "ark-5 5.3.1", "psp (testing or development tool)", NO, 0, YES, { "fw: 6.60" }, { 0 } },
	{ "ark5_vita_epsp", 0x06060110, 5, 3, 1, 1, N, SAVE_MS, "ePSP", 8, 0, K64, 0,
	  { SAVE_MS "FLASH0.ARK", SAVE_MS "SETTINGS.TXT", SAVE_MS "XBOOT.PBP" },
	  CFW_ARK, "ark-5 5.3.1", "vita (epsp)", NO, 0, YES,
	  { "[!] vita: missing PS1SPU.PRX, POPS.PRX" }, { "psp-2000" } },
	{ "ark5_vita_adrenaline", 0x06060110, 5, 3, 1, 1, N, SAVE_MS, "Adrenaline", 9, 0, K64, 0, { SAVE_MS "*" },
	  CFW_ARK, "ark-5 5.3.1", "vita (adrenaline)", NO, 0, YES, { "(Adrenaline)" }, { 0 } },
	{ "ark_no_version", 0x06060110, N, N, N, N, N, SAVE_MS, "abcdefghijkl", 4, 0, K64, 0, { SAVE_MS "ARK4.BIN" },
	  CFW_ARK, "ark (version unknown)", "unknown", NO, 0, YES, { "[!] core: missing ARK.BIN, ARKX.BIN", "api: se none, hen none" }, { 0 } },
	{ "ark_installed_not_running", 0x06060110, N, N, N, N, N, 0, 0, 0, 0, K64, 0,
	  { SAVE_MS "FLASH0.ARK", SAVE_MS "SETTINGS.TXT" },
	  CFW_NONE, "none", "unknown", NO, 0, YES, { "[?] ark: not running (ms0:/PSP/SAVEDATA/ARK_01234)" }, { "ARK4.BIN" } },
	{ "pro_c", 0x06060110, N, 0x1003, 0, 1, N, 0, 0, 0, 0, K64, 0,
	  { "ms0:/SEPLUGINS/GAME.TXT", "ms0:/SEPLUGINS/VSH.TXT" },
	  CFW_PRO, "pro-c", "psp-2000 (02g)", UNKNOWN, 0, UNKNOWN,
	  { "cfw: not ark (pro-c)", "[?] cipl", "[?] unknown", "[ok] game.txt", "[ ] pops.txt" }, { 0 } },
	{ "pro_d_infinity", 0x06060110, N, 0x1004, 0, 4, 0x02000000, 0, 0, 0, 0, K64, 0, { 0 },
	  CFW_PRO, "pro-d", "psp go (05g)", UNKNOWN, 1, NO, { "[ok] infinity" }, { 0 } },
	{ "me_lme", 0x06060010, 0x00010030, 0x1000, N, 3, N, 0, 0, 0, 0, K64, 0, { 0 },
	  CFW_LME, "me/lme", "psp-3000 (04g)", UNKNOWN, 0, UNKNOWN, { "api: se 0x00010030, hen 0x1000, minor none" }, { 0 } },
	{ "m33", 0x05000010, 0x00020007, 0x1000, N, N, N, 0, 0, 0, 0, K64, 0, { 0 },
	  CFW_M33, "m33", "unknown", UNKNOWN, 0, UNKNOWN, { "fw: 5.00", "[x] 6.6x" }, { 0 } },
	{ "adrenaline_7", 0x06060110, 0x00070000, 0x1000, N, 1, N, 0, 0, 0, 0, K64, 0, { 0 },
	  CFW_TN, "adrenaline 7.0", "vita (adrenaline)", UNKNOWN, 0, UNKNOWN, { "not ark (adrenaline 7.0)" }, { "psp-2000" } },
	{ "adrenaline_8", 0x06060110, 0x08000200, 0x1000, 0x08000200, 1, N, 0, 0, 0, 0, K64, 0, { 0 },
	  CFW_EPINEPHRINE, "adrenaline 8.0.2", "vita (adrenaline)", UNKNOWN, 0, UNKNOWN, { 0 }, { "psp-2000" } },
	{ "unknown_cfw", 0x06060110, N, 0x4242, 7, 99, N, 0, 0, 0, 0, 4096, 0, { "ms0:/PSP/KOMMANDER/SHELL/FX" },
	  CFW_UNKNOWN, "unknown cfw", "unknown", UNKNOWN, 0, UNKNOWN,
	  { "[x] bad cluster size (4096)", "[ok] kommander shell folder" }, { 0 } },
	{ "flash0_locked", 0x06060110, N, N, N, N, N, 0, 0, 0, 0, K64, 0, { "locked" },
	  CFW_NONE, "none", "unknown", NO, 0, YES, { "[?] flash0" }, { "[ ] flash0" } },
	{ "ppsspp", 0x06060010, N, N, N, N, N, 0, 0, 0, 1, 0, 0, { 0 },
	  CFW_NONE, "none", "ppsspp", NO, 0, YES, { "[ppsspp]" }, { "storage" } },
	{ "ppsspp_fake_ark", 0x06060010, 4, 0, 0, N, N, SAVE_MS, "", 4, 1, 0, 0, { 0 },
	  CFW_NONE, "none", "ppsspp", NO, 0, YES, { "[x] ark not detected" }, { "api:", "ark-4" } },
};

static FILE *png;
static void put(const void *data, int size) { if (size) fwrite(data, 1, size, png); }

static int find(const char *s)
{
	int i;
	for (i = 0; i < line_count; i++) if (strstr(lines[i].text, s)) return 1;
	return 0;
}

#define EXPECT(x) do { if (!(x)) { printf("FAIL %s: %s\n", c->id, #x); failed++; } } while (0)

int main(int argc, char **argv)
{
	int i, j, l, failed = 0, checks = 0, longest = 0;
	FILE *f;

	if (argc < 3 || !(f = fopen(argv[1], "rb"))) return 2;
	if (fread(msx, 1, sizeof msx, f) != sizeof msx) return 2;
	fclose(f);

	for (i = 0; i < (int)(sizeof cases / sizeof *cases); i++) {
		const Case *c = &cases[i];
		Probe p = { c->emulator, c->devkit, c->se, c->hen, c->minor, c->model, c->infinity, { 0 } };
		Result r;
		char path[256];

		if (c->loader) {
			p.ark.magic = ARK_MAGIC;
			strcpy(p.ark.arkpath, c->arkpath);
			memcpy(p.ark.exploit_id, c->loader, strlen(c->loader));     /* 12 bytes may have no NUL */
			p.ark.exec_mode = c->mode;
		}
		fake_files = (const char **)c->files;
		fake_cluster = c->cluster;
		fake_ipl = c->ipl;
		detect(&p, &r);
		EXPECT(r.cfw == c->cfw);
		EXPECT(!strcmp(r.name, c->name));
		EXPECT(!strcmp(r.device, c->device));
		EXPECT(r.cipl == c->cipl);
		EXPECT(r.infinity == c->inf);
		EXPECT(r.none == c->none);
		checks += 6;
		for (l = 11; l >= 0; l--) {
			report(&p, &r, l == 0 ? 1 : l == 1 ? 0 : l);    /* every language, English last */
			if (line_count > longest) longest = line_count;
			EXPECT(line_count + 4 < MAX_LINES);
			for (j = 0; j < line_count; j++) {
				const char *t = lines[j].text;
				EXPECT(strlen(t) <= COLS);
				if (strlen(t) == COLS && t[COLS - 1] != ',') printf("note %s: line may be cut: %s\n", c->id, t);
				for (; *t; t++) EXPECT(*t >= 32 && *t < 127);
			}
			checks += 2;
		}
		for (j = 0; j < 6 && c->contains[j]; j++, checks++)
			if (!find(c->contains[j])) { printf("FAIL %s: no \"%s\"\n", c->id, c->contains[j]); failed++; }
		for (j = 0; j < 4 && c->lacks[j]; j++, checks++)
			if (find(c->lacks[j])) { printf("FAIL %s: has \"%s\"\n", c->id, c->lacks[j]); failed++; }

		snprintf(path, sizeof path, "%s/case_%s.png", argv[2], c->id);
		if (!(png = fopen(path, "wb"))) return 2;
		write_png(put);
		fclose(png);
	}
	for (l = 0; l < 12; l++) {
		if (strlen(text_for(l, T_SCROLL)) + 3 + strlen(text_for(l, T_PRESS)) > COLS) {
			printf("FAIL language %d help line too long\n", l);
			failed++;
		}
		const char *s = text_for(l, T_COUNT - 1);
		if (s < lang_text[l] || !*s) { printf("FAIL language %d is short\n", l); failed++; }
	}
	printf("%d cases, %d checks, %d failed, longest report %d lines\n",
		(int)(sizeof cases / sizeof *cases), checks, failed, longest);
	return failed != 0;
}
