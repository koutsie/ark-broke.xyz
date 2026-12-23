#ifndef ARKCHECK_H
#define ARKCHECK_H

#define VERSION "2.0"

#define COLS 68         /* 480 px / 7 px per glyph */
#define ROWS 34         /* 272 px / 8 px */
#define MAX_LINES 96

typedef unsigned char u8_t;
typedef unsigned int u32_t;

/* Layout shared by ARK-4 (common/include/ark.h) and ARK-5 (systemctrl_ark.h). */
#define ARK_MAGIC 0xB00B1E55
typedef struct {
	u32_t magic;
	char arkpath[108];
	char exploit_id[12];
	char launcher[20];
	u8_t exec_mode;
	u8_t recovery;
} ArkConfig;

#define NO_VALUE (-1)   /* the running firmware has no such function */

/* Raw answers from the machine. detect() turns them into something readable. */
typedef struct {
	int emulator;
	u32_t devkit;
	int se;             /* sctrlSEGetVersion */
	int hen;            /* sctrlHENGetVersion */
	int minor;          /* sctrlHENGetMinorVersion */
	int model;          /* kuKernelGetModel */
	int infinity;       /* infGetVersion */
	ArkConfig ark;
} Probe;

enum { CFW_NONE, CFW_ARK, CFW_PRO, CFW_LME, CFW_M33, CFW_TN, CFW_EPINEPHRINE, CFW_UNKNOWN };
enum { NO, YES, UNKNOWN };

typedef struct {
	int cfw;
	int major;          /* ARK only, 0 if unknown */
	char name[40];      /* "ark-5 5.3.1" */
	const char *device;
	char loader[13];    /* how ARK was started: cIPL, Live, DC, TM... */
	int cipl, infinity, none;
} Result;

void detect(const Probe *p, Result *r);

/* Lines of finished text, drawn on screen and saved to disk from the same data. */
enum { GREY, WHITE, ORANGE, GREEN, YELLOW, RED, BLACK, COLOURS };
typedef struct { char text[COLS + 1]; u8_t colour; } Line;
extern Line lines[MAX_LINES];
extern int line_count;
extern const u32_t palette[COLOURS];

/* File lookup: size in bytes, or one of these. */
#define FILE_NONE (-1)
#define FILE_ERROR (-2)
long long file_size(const char *path);
int cluster_size(const char *device);

void report(const Probe *p, const Result *r, int language);
const char *text_for(int language, int id);
int add_line(int colour, const char *text);

/* One output byte at a time keeps the encoder free of big buffers. */
typedef void (*PutBytes)(const void *data, int size);
void write_png(PutBytes put);

extern u8_t msx[];      /* 8x8 font from libpspdebug */

char *cat(char *dst, const char *src);
char *cat_int(char *dst, int value, int min_digits);
char *cat_hex(char *dst, u32_t value, int digits);
int same(const char *a, const char *b);

#endif
