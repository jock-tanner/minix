#include "loader.h"

/* The transfer buffer is RAM above the loader's own pages, reached through a
 * window of the data space. */

unsigned char *ram_map(page)
unsigned page;
{
  *WIN_MMU = BUF_PAGE + page;
  return WIN;
}

unsigned char *ram_abs(page)
unsigned page;
{
  *WIN_MMU = page;
  return WIN;
}

/* Put n bytes (a multiple of UNIT) at the unit `unit` of the buffer. */
void ram_put(unit, src, n)
unsigned unit;
unsigned char *src;
unsigned n;
{
  unsigned char *d;
  unsigned i;

  while (n > 0) {
	d = ram_map(unit / UNITS_PAGE) + (unit % UNITS_PAGE) * UNIT;
	for (i = 0; i < UNIT; i++) *d++ = *src++;
	unit++;
	n -= UNIT;
  }
}
