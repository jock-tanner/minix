/* decl99: C99 style declarations (mixed with statements, in for) */
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>

typedef int T;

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

static int gv = 7;

static void copyn(char *restrict d, const char *__restrict s, int n)
{
	while (n-- > 0)
		*d++ = *s++;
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

	if (bad)
		printf("decl99: %d of %d FAILED\n", bad, nt);
	else
		printf("decl99: %d tests ok\n", nt);
	return bad != 0;
}
