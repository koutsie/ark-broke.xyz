#include "arkcheck.h"

char *cat(char *dst, const char *src)
{
	while (*src) *dst++ = *src++;
	*dst = 0;
	return dst;
}

char *cat_int(char *dst, int value, int min_digits)
{
	char tmp[12];
	int n = 0;
	unsigned v = value;

	if (value < 0) { *dst++ = '-'; v = -v; }
	do { tmp[n++] = '0' + v % 10; v /= 10; } while (v);
	while (n < min_digits) tmp[n++] = '0';
	while (n) *dst++ = tmp[--n];
	*dst = 0;
	return dst;
}

char *cat_hex(char *dst, u32_t value, int digits)
{
	while (digits--) *dst++ = "0123456789abcdef"[(value >> (digits * 4)) & 15];
	*dst = 0;
	return dst;
}

int same(const char *a, const char *b)
{
	while (*a && *a == *b) a++, b++;
	return *a == *b;
}
