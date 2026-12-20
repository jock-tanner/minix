/* decl99: C99 style declarations (mixed with statements, in for) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <inttypes.h>

typedef int T;

#define SUM3(...) sum3(__VA_ARGS__)
#define CHK(what, ...) chk(what, __VA_ARGS__)
#define NAME(...) #__VA_ARGS__

struct fa { int n; int v[]; };
struct fb { char c; int v[]; };
struct fc { char c; char s[]; };
struct fd { int n; long l; char s[]; };

static int bad, nt;

static void chk(char *what, long a, long b)
{
	nt++;
	if (a != b) {
		bad++;
		printf("BAD %s: %ld != %ld\n", what, a, b);
	}
}

struct P { int x; char c; long l; int y; };
struct Q { int a[3]; struct P p; int z; };
union U { int i; char c[2]; };

static int a1[6] = { [2] = 5, 6, [5] = 9 };
static int a2[] = { 1, [4] = 7 };
static struct P p1 = { .c = 'a', .y = 4 };
static struct P p2 = { 1, .l = 70000L };
static struct Q q1 = { .a = {1, 2, 3}, .z = 9 };
static struct Q q2 = { .a[1] = 4, .a[2] = 5, .p.c = 'x', .p.l = 5L, .z = 1 };
static struct Q q3 = { .p = { .y = 3 }, 8 };
static union U u1 = { .c = {1, 2} };
static struct P pa[3] = { [1] = { .x = 2 }, [2].y = 6 };
static char *names[4] = { [1] = "one", [3] = "three" };

static long sump(struct P p)
{
	return p.x + p.c + p.l + p.y;
}

static int gv = 7;

static int sum3(int a, int b, int c)
{
	return a + b + c;
}

static void copyn(char *restrict d, const char *__restrict s, int n)
{
	while (n-- > 0)
		*d++ = *s++;
}

static const char *fname(void)
{
	return __func__;
}

int main(void)
{
	int s = 0;
	s = 1;
	int t = s + 1;
	T u = t * 2;
	chk("mixed", s * 100 + t * 10 + u, 100 + 20 + 4);

	for (int i = 0, j = 10; i < 3; i++) {
		int t = i;
		s += t + j;
	}
	chk("for decl", s, 1 + 10 + 11 + 12);

	s = 0;
	for (int i = 0; i < 2; i++)
		for (int i = 5; i < 7; i++)
			s += i;
	chk("nested same name", s, 22);

	{
		static T us = 4;
		T *p = &us;
		T x = 3;
		s = *p * x;
	}
	chk("typedef decl", s, 12);
	chk("u", u, 4);

	{
		int gv = gv + 1;	/* the new gv is in scope in its own initializer */
		(void) gv;
	}
	{
		int a = gv;
		int gv = 100;
		chk("shadow after use", a * 1000 + gv, 7100);
	}

	s = 0;
	for (int i = 0; i < 4; i++) {
		int sq = i * i;
		int cube = sq * i;
		s += cube;
	}
	chk("loop body decls", s, 36);

	{
		int i = 77;
		for (int i = 0; i < 2; i++)
			;
		chk("for scope ends", i, 77);
	}

	{
		int k = 0;
		goto L;
		k = 1000;
		int skipped = 5;
		(void) skipped;
	L:
		chk("goto over decl", k, 0);
	}

	s = 0;
	switch (3) {
	case 1:
		s = 1;
		break;
	case 3: {
		int z = 9;
		s = z;
		break;
	}
	}
	chk("switch decl", s, 9);

	{
		register int r = 5;
		long l = 70000L;
		double d = 2.5;
		char c = 'x';
		chk("types", r + (int) (l / 1000) + (int) (d * 2) + (c - 'x'), 5 + 70 + 5);
	}

	if (printf("") == 0) {
		int inner = 4;
		chk("if body", inner, 4);
	}

	for (int n = 0; n < 3; n++) {
		static int sc;
		sc += n;
		if (n == 2)
			chk("static in body", sc, 3);
	}

	{
		static char src[4] = "abc", dst[4];
		char *restrict rp = dst;

		copyn(rp, src, 4);
		chk("restrict", dst[0] + dst[1] + dst[2], 'a' + 'b' + 'c');
	}

	/* designated initializers */
	chk("a1", a1[0] * 1L + a1[2] * 10L + a1[3] * 100L + a1[4] * 1000L + a1[5] * 10000L, 90650L);
	chk("a2", sizeof a2 / sizeof a2[0] * 100 + a2[0] * 10 + a2[4], 500 + 10 + 7);
	chk("p1", p1.x + p1.c + p1.l + p1.y, 'a' + 4);
	chk("p2", p2.x + p2.c + p2.l + p2.y, 1 + 70000L);
	chk("q1", q1.a[0] + q1.a[1] + q1.a[2] + q1.p.x + q1.z, 1 + 2 + 3 + 9);
	chk("q2", q2.a[0] * 1000 + q2.a[1] * 100 + q2.a[2] * 10 + q2.p.c + q2.p.l + q2.z + q2.p.y, 450 + 'x' + 5 + 1);
	chk("q3", q3.a[0] * 100 + q3.p.y * 10 + q3.p.x + q3.z, 38);
	chk("u1", u1.c[0] + u1.c[1], 3);
	chk("pa", pa[0].x + pa[1].x * 10 + pa[2].y * 100 + pa[1].y, 620);
	chk("names", (names[0] == 0) + (names[1][0] == 'o') * 10 + (names[2] == 0) * 100 + (names[3][0] == 't') * 1000, 1111);
	{
		struct P lp = { .c = 'z', .l = 3L };
		int la[4] = { [3] = 1 };
		struct Q lq = { .a[1] = 7, .z = 2 };

		chk("auto P", lp.x + lp.c + lp.l + lp.y, 'z' + 3);
		chk("auto arr", la[0] + la[1] + la[2] + la[3] * 10, 10);
		chk("auto Q", lq.a[0] + lq.a[1] * 10 + lq.z * 100 + lq.p.y, 270);
	}

	/* compound literals */
	{
		int n = 4, i;
		long acc = 0;

		chk("cl struct", sump((struct P){n, 'a', 5L, n + 1}), 4 + 'a' + 5 + 5);
		chk("cl partial", sump((struct P){.y = n, .c = 'b'}), 'b' + 4);
		chk("cl index", (int[]){10, 20, n * 10}[2] + (int[]){10, 20, n}[1], 40 + 20);
		chk("cl scalar", (int){n + 1}, 5);
		chk("cl string", (char[]){"hi"}[1], 'i');
		chk("cl nested", (struct Q){.a = {1, 2, n}, .p = {.x = 9}, .z = 4}.a[2]
		    + (struct Q){.a = {1, 2, n}, .p = {.x = 9}, .z = 4}.p.x, 13);
		for (i = 0; i < 3; i++)
			acc += (struct P){.x = i, .l = 10L}.l + (struct P){.x = i}.x;
		chk("cl loop", acc, 33);
		chk("cl lvalue", ((struct P){.x = 3}).x = 7, 7);
		(int[]){1}[0] = 5;
	}

	/* variadic macros */
	CHK("va sum", SUM3(1, 2, 3), 6);
	CHK("va name", NAME(a, b)[0] + NAME(a, b)[1] + NAME(a, b)[2], 'a' + ',' + ' ');
	CHK("va nested", SUM3(gv, 1, 2) + SUM3(0, 0, gv), 10 + 7);

	/* flexible array members */
	chk("fa size", sizeof(struct fa), 2);
	chk("fa off", offsetof(struct fa, v), 2);
	chk("fb size", sizeof(struct fb), 2);
	chk("fb off", offsetof(struct fb, v), 2);
	chk("fc size", sizeof(struct fc), 1);
	chk("fc off", offsetof(struct fc, s), 1);
	chk("fd size", sizeof(struct fd), 6);
	chk("fd off", offsetof(struct fd, s), 6);
	{
		struct fa *p = malloc(sizeof *p + 5 * sizeof(int));
		struct fc *q = malloc(sizeof *q + 6);
		int k;

		p->n = 5;
		for (k = 0; k < p->n; k++)
			p->v[k] = k * k;
		for (k = 0, s = 0; k < p->n; k++)
			s += p->v[k];
		chk("fam ints", s, 30);
		q->c = 'a';
		q->s[0] = 'h'; q->s[1] = 'i'; q->s[2] = 0;
		chk("fam chars", q->c + q->s[0] + q->s[1] + q->s[2], 'a' + 'h' + 'i');
		chk("fam ptr", (char *) (p->v + 2) - (char *) p, 2 + 4);
		free(p);
		free(q);
	}

	{
		bool b1 = 5, b2 = 256, b3 = 0, b4 = (bool) 0.5, b5, b6;
		char *np = 0, *pp = "x";
		static bool sb = 9;
		struct { bool f; char c; } bs;

		b5 = np;
		b6 = pp;
		bs.f = 7;
		bs.c = 3;
		chk("bool 5", b1, 1);
		chk("bool 256", b2, 1);
		chk("bool 0", b3, 0);
		chk("bool 0.5", b4, 1);
		chk("bool nullp", b5, 0);
		chk("bool ptr", b6, 1);
		chk("bool static", sb, 1);
		chk("bool member", bs.f * 10 + bs.c, 13);
		chk("bool size", sizeof(bool), 1);
		chk("bool true", true + false, 1);
		chk("bool expr", (bool) (b1 + 4) + (bool) 0L, 1);
#ifdef __STDC_NO_COMPLEX__
		chk("no complex", 1, 1);
#else
		chk("no complex", 0, 1);
#endif
	}

	{
		double h1 = 0x1.8p3, h2 = 0xA.8P-1, h3 = 0x.8p1, h4 = 0x1p-2, h5 = 0xep0;
		float hf = 0x1.8p1f;
		long double hl = 0x1p10L;
		int hx = 0x1e + 1;

		chk("hexfp 1.8p3", (long) (h1 * 8), 96);
		chk("hexfp A.8p-1", (long) (h2 * 8), 42);
		chk("hexfp .8p1", (long) (h3 * 8), 8);
		chk("hexfp 1p-2", (long) (h4 * 8), 2);
		chk("hexfp ep0", (long) (h5 * 8), 112);
		chk("hexfp f", (long) (hf * 8), 24);
		chk("hexfp l", (long) hl, 1024);
		chk("hex int e", hx, 31);
		chk("func main", strcmp(__func__, "main"), 0);
		chk("func other", strcmp(fname(), "fname"), 0);
		chk("func len", sizeof(__func__) >= 4, 1);
	}

	{
		int8_t i8 = INT8_MIN;
		uint8_t u8 = UINT8_MAX;
		int16_t i16 = INT16_MIN;
		uint16_t u16 = UINT16_MAX;
		int32_t i32 = INT32_MIN;
		uint32_t u32 = UINT32_MAX;
		static int32_t gi;
		intptr_t ip = (intptr_t) &gi;
		char buf[40];

		chk("stdint sizes", sizeof(int8_t) * 1000 + sizeof(int16_t) * 100 + sizeof(int32_t) * 10 + sizeof(intptr_t), 1000 + 200 + 40 + 2);
		chk("stdint int8", i8, -128);
		chk("stdint uint8", u8, 255);
		chk("stdint int16", i16, -32768L);
		chk("stdint uint16", u16, 65535L);
		chk("stdint int32", i32 == -2147483647L - 1, 1);
		chk("stdint uint32", u32 == 4294967295UL, 1);
		chk("stdint uint32 +1", (uint32_t) (u32 + 1), 0);
		chk("stdint intptr", (int32_t *) ip == &gi, 1);
		chk("stdint size_max", SIZE_MAX == 65535U, 1);
		chk("stdint intmax", sizeof(intmax_t), 4);
		chk("stdint const", INT32_C(100000) + UINT16_C(7) * 0, 100000L);
		chk("stdint least", sizeof(int_least16_t) + sizeof(uint_fast32_t), 6);
		sprintf(buf, "%" PRId32 " %" PRIu16 " %" PRIx32, (int32_t) 123456L, (uint16_t) 513, (uint32_t) 0xbeefL);
		chk("inttypes", strcmp(buf, "123456 513 beef"), 0);
	}

	if (bad)
		printf("decl99: %d of %d FAILED\n", bad, nt);
	else
		printf("decl99: %d tests ok\n", nt);
	return bad != 0;
}
