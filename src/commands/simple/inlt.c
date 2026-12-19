/* inlt - test of inline function expansion: every case is also computed by a
   plain function of the same body, the results must be equal. */
#include <stdio.h>

struct P { int x; char c; struct P *next; };

#define BODY_SQ(x) return (x) * (x);
#define BODY_SEL(c, a, b) return (c) ? (a) : (b);

static inline int sq(int x) { return x * x; }
static inline long lsq(long x) { return x * x; }
static long lsq_n(long x) { return x * x; }
static inline int first(int a, int b) { return a; }
static int first_n(int a, int b) { return a; }
static int bumped;
static int bump(void) { return ++bumped; }
static int sq_n(int x) { return x * x; }
static inline int sel(int c, int a, int b) { return c ? a : b; }
static int sel_n(int c, int a, int b) { return c ? a : b; }
static inline int andor(int a, int b) { return (a && b) || (!a && !b); }
static int andor_n(int a, int b) { return (a && b) || (!a && !b); }
static inline int getx(struct P *p) { return p->x; }
static int getx_n(struct P *p) { return p->x; }
static inline char getc_(struct P *p) { return p->c; }
static char getc_n(struct P *p) { return p->c; }
static inline struct P *nxt(struct P *p) { return p->next; }
static struct P *nxt_n(struct P *p) { return p->next; }
static inline int at(int *a, int i) { return a[i]; }
static int at_n(int *a, int i) { return a[i]; }
static inline long widen(int x) { return (long)x * 1000; }
static long widen_n(int x) { return (long)x * 1000; }
static inline unsigned char low(int x) { return x & 0xff; }
static unsigned char low_n(int x) { return x & 0xff; }
static inline int zero(void) { return 0; }
static int zero_n(void) { return 0; }
static int g = 7;
static inline int rdg(void) { return g; }
static int rdg_n(void) { return g; }
static inline void setg(int v) { g = v; }
static void setg_n(int v) { g = v; }
static inline void store(int *p, int v) { *p = v; }
static void store_n(int *p, int v) { *p = v; }
static inline int incg(int d) { return g += d; }
static int incg_n(int d) { return g += d; }
static inline int unused(int x, int y) { return x; }
static int unused_n(int x, int y) { return x; }
static inline int twice(int x) { return x + x + x; }
static int twice_n(int x) { return x + x + x; }
static inline int *addr(int *p) { return p; }
static int *addr_n(int *p) { return p; }
static inline int sum3(int a, int b, int c) { return a + b + c; }
static int sum3_n(int a, int b, int c) { return a + b + c; }
static inline int use_sq(int x) { return sq(x) + sq(x + 1); }
static int use_sq_n(int x) { return sq_n(x) + sq_n(x + 1); }
static inline const char *name(int i) { return i ? "yes" : "no"; }
static const char *name_n(int i) { return i ? "yes" : "no"; }

static int bad;
static int nt;

static void chk(char *what, long a, long b)
{
	nt++;
	if (a != b)
	{
		bad++;
		printf("BAD %s: %ld != %ld\n", what, a, b);
	}
}

int main(void)
{
	static int v[4], a, b, c;
	static struct P p1, p2;
	int i, ctr, r1, r2;

	v[0] = 10; v[1] = 20; v[2] = 30; v[3] = 40;
	p1.x = 11; p1.c = -5; p1.next = &p2;
	p2.x = 22; p2.c = 7; p2.next = 0;
	for (i = -2; i < 4; i++)
	{
		a = i; b = i * 3 + 1; c = i & 1;
		chk("sq", sq(a), sq_n(a));
		chk("sq expr", sq(a + b), sq_n(a + b));
		chk("sq const", sq(12), sq_n(12));
		chk("sel", sel(c, a, b), sel_n(c, a, b));
		chk("sel expr", sel(a - b, a * 2, b + 1), sel_n(a - b, a * 2, b + 1));
		chk("andor", andor(a, b), andor_n(a, b));
		chk("getx", getx(&p1) + a, getx_n(&p1) + a);
		chk("getc", getc_(&p1), getc_n(&p1));
		chk("nxt", nxt(&p1) == &p2, nxt_n(&p1) == &p2);
		chk("nxt x", getx(nxt(&p1)), getx_n(nxt_n(&p1)));
		chk("at", at(v, i & 3), at_n(v, i & 3));
		chk("at expr", at(v + 1, (i & 1) + 1), at_n(v + 1, (i & 1) + 1));
		chk("widen", widen(a), widen_n(a));
		chk("low", low(a * 77), low_n(a * 77));
		chk("zero", zero() + a, zero_n() + a);
		chk("unused", unused(a, b), unused_n(a, b));
		chk("twice", twice(a), twice_n(a));
		chk("twice expr", twice(a + 1), twice_n(a + 1));
		chk("addr", *addr(&v[i & 3]), *addr_n(&v[i & 3]));
		chk("sum3", sum3(a, b, c), sum3_n(a, b, c));
		chk("use_sq", use_sq(a), use_sq_n(a));
		chk("name", name(a)[0], name_n(a)[0]);
		/* a call used as an operand, a statement and an argument */
		chk("nested", sq(sq(a)) + sel(sq(a), 1, 2), sq_n(sq_n(a)) + sel_n(sq_n(a), 1, 2));
		chk("sum3 nested", sum3(sq(a), sel(c, a, b), twice(b)),
		    sum3_n(sq_n(a), sel_n(c, a, b), twice_n(b)));
	}
	/* arguments with side effects keep their order and count */
	ctr = 0; r1 = sq(ctr++);
	chk("sq ctr", r1 * 100 + ctr, 0 * 100 + 1);
	ctr = 3; r1 = sel(ctr++, ctr++, 9);
	ctr = 3; r2 = sel_n(ctr++, ctr++, 9);
	chk("sel ctr", r1 + ctr, r2 + ctr);
	/* functions with side effects */
	g = 7; setg(9); chk("setg", g, 9);
	g = 7; setg_n(9); chk("setg_n", g, 9);
	g = 1; setg(g + 4); chk("setg(g+4)", g, 5);
	g = 2; r1 = incg(g); g = 2; r2 = incg_n(g); chk("incg(g)", r1, r2);
	g = 2; r1 = incg(3) + rdg(); g = 2; r2 = incg_n(3) + rdg_n(); chk("incg(3)", r1, r2);
	g = 4; store(&a, g); chk("store", a, 4);
	store(&v[2], 77); chk("store v", v[2], 77);
	g = 3; chk("rdg", rdg(), rdg_n());
	/* temporaries for arguments with side effects */
	ctr = 2; r1 = sq(sq(ctr++)); chk("sq sq ctr", r1 * 100 + ctr, 16 * 100 + 3);
	{
		long lc = 5, lr;

		lr = lsq(lc++); chk("lsq lc", lr * 100 + lc, 2500 + 6);
		lr = lsq(lc++ + 1000L); chk("lsq big", lr / 1000 + lc, 1012L + 7);
	}
	ctr = 0; r1 = first(1, ctr++); chk("first unused", r1 * 100 + ctr, 101);
	ctr = 0; r1 = first(ctr++, ctr + 5); chk("first order", r1 * 100 + ctr, 1);
	bumped = 0; r1 = sq(bump()); chk("sq bump", r1 * 100 + bumped, 101);
	bumped = 0; r1 = sq(bump()) + sq(bump()); chk("sq bump 2", r1 * 100 + bumped, 502);
	ctr = 0; r1 = 0;
	for (i = 0; i < 5; i++)
		r1 += sq(ctr++);
	chk("loop ctr", r1 * 100 + ctr, 3005);
	ctr = 0; r1 = 0;
	if (twice(ctr++) > 3 && twice(ctr++) > 5)
		r1 = 1;
	chk("and ctr", r1 * 100 + ctr, 1);
	ctr = 5; r1 = 0;
	if (twice(ctr++) > 3 && twice(ctr++) > 5)
		r1 = 1;
	chk("and ctr 2", r1 * 100 + ctr, 107);
	ctr = 0; r1 = (ctr > 100 && sq(ctr++) > 0); chk("cond skip", r1 * 100 + ctr, 0);
	ctr = 1; v[3] = 5; r1 = twice(v[ctr++ + 2]); chk("twice v", r1 * 100 + ctr, 1502);
	ctr = 1; setg(ctr++); chk("setg ctr", g * 100 + ctr, 102);
	ctr = 3; store(&v[1], ctr++); chk("store ctr", v[1] * 100 + ctr, 304);
	/* the address of an inline function */
	{
		int (*f)(int) = sq;
		chk("fnptr", f(6), 36);
	}
	if (bad)
		printf("inlt: %d of %d FAILED\n", bad, nt);
	else
		printf("inlt: %d tests ok\n", nt);
	return bad != 0;
}
