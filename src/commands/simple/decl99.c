/* decl99: C99 style declarations (mixed with statements, in for) */
#include <stdio.h>

typedef int T;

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

	if (bad)
		printf("decl99: %d of %d FAILED\n", bad, nt);
	else
		printf("decl99: %d tests ok\n", nt);
	return bad != 0;
}
