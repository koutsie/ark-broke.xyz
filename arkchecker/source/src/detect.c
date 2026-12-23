#include "arkcheck.h"

/* Version numbers each firmware returns, all read from its source:
   ARK-4 r206    core/systemctrl: SE 4, HEN 20, minor 69
   ARK-5 5.3.1   SystemControl:   SE 5, HEN 3,  minor 1
   PRO-C, PRO-D  SystemControl:   HEN 0x1003 / 0x1004, no SE for user mode
   LME-3         systemctrl:      HEN 0x1000, SE 0x00010030
   M33-8         systemctrl:      HEN 0x1000, SE 0x00020007
   Adrenaline 7  cef:             HEN 0x1000, SE major<<16 | minor
   Adrenaline 8  cef (Epinephrine): HEN 0x1000, SE major<<24 | minor<<16 | micro<<8 */

static const char *const models[] = {
	"psp-1000 (01g)", "psp-2000 (02g)", "psp-3000 (03g)", "psp-3000 (04g)",
	"psp go (05g)", "psp (06g)", "psp-3000 (07g)", 0,
	"psp-3000 (09g)", 0, "psp street (11g)",
};

/* ARK's exec_mode */
#define DEVICE_MASK 0x0C
#define MODE_PSP 0x04
#define MODE_TOOL 0x05
#define MODE_VITA 0x08
#define MODE_ADRENALINE 0x09
#define MODE_POPS 0x0A

static void version(char *out, const char *name, int a, int b, int c, int pad)
{
	out = cat_int(cat(cat(out, name), " "), a, 1);
	out = cat_int(cat(out, "."), b, 1);
	if (c >= 0) cat_int(cat(out, "."), c, pad);
}

static void detect_other(const Probe *p, Result *r)
{
	int se = p->se, hen = p->hen, family = se >> 16;

	if (se == NO_VALUE && hen == NO_VALUE) {
		r->cfw = CFW_NONE;
		cat(r->name, "none");
	} else if (se != NO_VALUE && (se >> 24) >= 8) {
		r->cfw = CFW_EPINEPHRINE;
		version(r->name, "adrenaline", se >> 24, (se >> 16) & 0xFF, (se >> 8) & 0xFF, 1);
	} else if (se != NO_VALUE && family == 7) {
		r->cfw = CFW_TN;
		version(r->name, "adrenaline", family, se & 0xFFFF, NO_VALUE, 1);
	} else if (se != NO_VALUE && family == 2) {
		r->cfw = CFW_M33;
		cat(r->name, "m33");
	} else if (se != NO_VALUE && family == 1) {
		r->cfw = CFW_LME;
		cat(r->name, "me/lme");
	} else if (se == NO_VALUE && hen == 0x1003) {
		r->cfw = CFW_PRO;
		cat(r->name, "pro-c");
	} else if (se == NO_VALUE && hen == 0x1004) {
		r->cfw = CFW_PRO;
		cat(r->name, "pro-d");
	} else {
		r->cfw = CFW_UNKNOWN;
		cat(r->name, "unknown cfw");
	}
}

static const char *ark_device(int mode)
{
	switch (mode) {
	case MODE_ADRENALINE: return "vita (adrenaline)";
	case MODE_POPS: return "vita (ps1 emulator)";
	case MODE_TOOL: return "psp (testing or development tool)";
	}
	return (mode & DEVICE_MASK) == MODE_VITA ? "vita (epsp)" : 0;
}

void detect(const Probe *p, Result *r)
{
	int i, permanent_known;

	r->major = 0;
	r->name[0] = r->loader[0] = 0;
	r->device = 0;

	if (p->emulator && p->se == 4 && !p->hen && !p->minor) {
		/* PPSSPP 2 answers the ARK calls itself and says 4.0.0 when no ARK is
		   installed in it (Core/HLE/SystemCtrl.cpp). */
		r->cfw = CFW_NONE;
		cat(r->name, "none");
	} else if (p->ark.magic == ARK_MAGIC) {
		char *end;
		r->cfw = CFW_ARK;
		if (p->se > 0 && p->se < 100) {
			r->major = p->se;
			end = cat_int(cat(r->name, "ark-"), p->se, 1);
			/* ARK-4 writes 4.20.69 with two digits at the end, ARK-5 writes 5.3.1. */
			if (p->hen >= 0 && p->minor >= 0)
				version(end, "", p->se, p->hen, p->minor, p->se < 5 ? 2 : 1);
		} else {
			cat(r->name, "ark (version unknown)");
		}
		for (i = 0; i < 12 && p->ark.exploit_id[i] > ' ' && p->ark.exploit_id[i] < 127; i++)
			r->loader[i] = p->ark.exploit_id[i];
		r->loader[i] = 0;
		r->device = ark_device(p->ark.exec_mode);
	} else {
		detect_other(p, r);
		/* Epinephrine and TN always claim to be a PSP-2000, so don't ask them. */
		if (r->cfw == CFW_TN || r->cfw == CFW_EPINEPHRINE)
			r->device = "vita (adrenaline)";
	}

	if (!r->device && p->emulator) r->device = "ppsspp";
	if (!r->device && p->model >= 0 && p->model < (int)(sizeof models / sizeof *models))
		r->device = models[p->model];
	if (!r->device) r->device = "unknown";

	/* ARK names its loader. PRO, ME and M33 don't, so a missing Infinity proves
	   nothing about a permanent patch there. */
	r->cipl = same(r->loader, "cIPL");
	r->infinity = p->infinity != NO_VALUE || same(r->loader, "Infinity");
	permanent_known = r->cfw == CFW_NONE || r->loader[0];
	r->none = r->cipl || r->infinity ? NO : permanent_known ? YES : UNKNOWN;
	if (!r->cipl && !permanent_known) r->cipl = UNKNOWN;
}
