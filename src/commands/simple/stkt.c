/* stkt - test of the static objects in the stack space (.stk, .stkbss) */
#include <stdio.h>
#include <string.h>

static __stack char msg[] = "hello from .stk";
static __stack int tab[4] = {1, 2, 3, 4};
static __stack char buf[100];
__stack long big[3] = {100000L, 200000L, 300000L};
__stack int counter;

static int sum(void)
{
  int i, s = 0;

  for (i = 0; i < 4; i++) s += tab[i];
  return s;
}

int main(void)
{
  strcpy(buf, msg);
  counter += 5;
  printf("%S sum=%d counter=%d big=%ld\n", buf, sum(), counter, big[1]);
  return 0;
}
