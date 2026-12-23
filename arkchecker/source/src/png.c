#include "arkcheck.h"

/* Draws the report as a 16 colour PNG, straight from the text. The deflate part
   only looks for two kinds of repeat: the previous byte and the row above. For
   text on black that gets within a few KB of zlib and needs no library. */

#define WIDTH 480
#define STRIDE (WIDTH / 2 + 1)      /* filter byte + 4 bits per pixel */

const u32_t palette[COLOURS] = {   /* 0xBBGGRR */
	0x888888, 0xFFFFFF, 0x00A5FF, 0x00FF00, 0x00FFFF, 0x0000FF, 0x000000,
};

static PutBytes out;
static u32_t crc, bits;
static int nbits, fill;
static u8_t buf[1024];

static u32_t crc_update(u32_t c, const u8_t *p, int n)
{
	int k;
	while (n--) {
		c ^= *p++;
		for (k = 0; k < 8; k++) c = c >> 1 ^ (0xEDB88320 & -(c & 1));
	}
	return c;
}

static void be32(u8_t *p, u32_t v)
{
	p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v;
}

static void chunk(const char *type, const void *data, int size)
{
	u8_t head[8], tail[4];
	int i;

	be32(head, size);
	for (i = 0; i < 4; i++) head[4 + i] = type[i];
	crc = crc_update(crc_update(~0u, head + 4, 4), data, size);
	be32(tail, ~crc);
	out(head, 8);
	out(data, size);
	out(tail, 4);
}

static void byte(int v)
{
	buf[fill++] = v;
	if (fill == sizeof buf) { chunk("IDAT", buf, fill); fill = 0; }
}

static void put_bits(u32_t v, int n)
{
	bits |= v << nbits;
	for (nbits += n; nbits >= 8; nbits -= 8, bits >>= 8) byte(bits & 255);
}

static void put_code(u32_t code, int n)     /* Huffman codes go in reversed */
{
	u32_t r = 0;
	int i;
	for (i = 0; i < n; i++) r |= (code >> i & 1) << (n - 1 - i);
	put_bits(r, n);
}

static void symbol(int s)                   /* fixed code table, RFC 1951 3.2.6 */
{
	if (s < 144) put_code(0x30 + s, 8);
	else if (s < 256) put_code(0x190 + s - 144, 9);
	else if (s < 280) put_code(s - 256, 7);
	else put_code(0xC0 + s - 280, 8);
}

static void match(int len, int above)
{
	int code = 0, extra = 0, base = 3;

	if (len == 258) code = 28;
	else {
		while (len >= base + (1 << extra)) {
			base += 1 << extra;
			if (++code >= 8 && !(code & 3)) extra++;
		}
	}
	symbol(257 + code);
	if (len != 258 && extra) put_bits(len - base, extra);
	/* distance 1 is code 0; STRIDE = 241 is code 15 (193 to 256, 6 extra bits) */
	if (above) { put_code(15, 5); put_bits(STRIDE - 193, 6); }
	else put_code(0, 5);
}

static u8_t image[2 * 8 * STRIDE];          /* one row of text above, one current */

static void draw_row(u8_t *dst, const Line *l)
{
	int x, y, i;

	for (i = 0; i < 8 * STRIDE; i++) dst[i] = i % STRIDE ? BLACK * 17 : 0;
	if (!l) return;
	for (i = 0; i < COLS && l->text[i]; i++) {
		const u8_t *glyph = msx + (u8_t)l->text[i] * 8;
		for (y = 0; y < 8; y++)
			for (x = 0; x < 7; x++)
				if (glyph[y] & 128 >> x) {
					int px = i * 7 + x;
					u8_t *b = dst + y * STRIDE + 1 + px / 2;
					*b = px & 1 ? (*b & 0xF0) | l->colour : (*b & 0x0F) | l->colour << 4;
				}
	}
}

void write_png(PutBytes put)
{
	static const u8_t signature[8] = { 137, 'P', 'N', 'G', 13, 10, 26, 10 };
	u8_t head[13], plte[COLOURS * 3], tail[4];
	u8_t *cur = image + 8 * STRIDE;
	u32_t s1 = 1, s2 = 0;
	int rows = line_count > ROWS ? line_count : ROWS;
	int r, i;

	out = put;
	fill = nbits = 0;
	bits = 0;
	out(signature, 8);
	be32(head, WIDTH);
	be32(head + 4, rows * 8);
	head[8] = 4; head[9] = 3; head[10] = head[11] = head[12] = 0;
	chunk("IHDR", head, 13);
	for (i = 0; i < COLOURS * 3; i++) plte[i] = palette[i / 3] >> (i % 3 * 8);
	chunk("PLTE", plte, sizeof plte);

	byte(0x78); byte(0x01);
	put_bits(3, 3);                         /* last block, fixed codes */
	for (r = 0; r < rows; r++) {
		draw_row(cur, r < line_count ? &lines[r] : 0);
		for (i = 0; i < 8 * STRIDE; i++) { s1 = (s1 + cur[i]) % 65521; s2 = (s2 + s1) % 65521; }
		for (i = 0; i < 8 * STRIDE;) {
			int left = 8 * STRIDE - i, a = 0, b = 0;
			if (left > 258) left = 258;
			if (r | i) while (a < left && cur[i + a] == cur[i + a - 1]) a++;
			if (r || i >= STRIDE) while (b < left && cur[i + b] == cur[i + b - STRIDE]) b++;
			if (a >= 3 && a >= b) { match(a, 0); i += a; }
			else if (b >= 3) { match(b, 1); i += b; }
			else symbol(cur[i++]);
		}
		for (i = 0; i < 8 * STRIDE; i++) image[i] = cur[i];
	}
	symbol(256);
	if (nbits) put_bits(0, 8 - nbits);
	be32(tail, s2 << 16 | s1);
	for (i = 0; i < 4; i++) byte(tail[i]);
	if (fill) chunk("IDAT", buf, fill);
	chunk("IEND", 0, 0);
}
