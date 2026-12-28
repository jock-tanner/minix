#include "loader.h"

/* The EPCS64 through the SPI master at 0xf048 (spi_master.py, wired to the
 * chip by de0nano_epcs.py). Runs from the RAM (boot.c), as the master stops the
 * reads of the flash while it has the chip. After an erase or a program the
 * chip is busy: nothing reads the window until WIP is clear (fl_wait). */

#define CMD_WRSR	0x01
#define CMD_PP		0x02
#define CMD_READ	0x03
#define CMD_RDSR	0x05
#define CMD_WREN	0x06
#define CMD_SE		0xd8
#define CMD_RDID	0x9f
#define CMD_RES		0xab
#define SR_WIP		0x01
#define SR_BP		0x1c

#define WAIT_POLLS	60000u		/* a sector erase takes up to 3 s */

static unsigned xw(w)
unsigned w;
{
  FL_DATA = w;			/* two bytes, the first in the low byte */
  return FL_DATA;
}

static unsigned xb(b)
unsigned b;
{
  FL_DATA_B = b;
  return FL_DATA & 0xff;
}

static unsigned status()
{
  unsigned s;

  FL_CS = 1;
  xb(CMD_RDSR);
  s = xb(0);
  FL_CS = 0;
  return s;
}

static int fl_wait()
{
  unsigned i;

  for (i = 0; i < WAIT_POLLS; i++) if (!(status() & SR_WIP)) return 0;
  return -1;
}

static void wren()
{
  FL_CS = 1;
  xb(CMD_WREN);
  FL_CS = 0;
}

/* the command and the address */
static void cmd_addr(cmd, sector, off)
unsigned cmd, sector, off;
{
  xw(cmd | sector << 8);
  xw(off >> 8 | (off & 0xff) << 8);
}

/* 0: the chip answers like an EPCS64 (M25P64 or S25FL064 inside) */
int fl_check()
{
  unsigned a, b, c;

  FL_CS = 1;
  xb(CMD_RDID);
  a = xb(0);
  b = xb(0);
  c = xb(0);
  FL_CS = 0;
  if (a == 0x20 && b == 0x20 && c == 0x17) return 0;
  if (a == 0x01 && b == 0x02 && c == 0x16) return 0;
  /* a chip that does not know RDID: the signature of the EPCS64 */
  FL_CS = 1;
  xb(CMD_RES);
  xw(0);
  c = xb(0);
  FL_CS = 0;
  return c == 0x16 ? 0 : -1;
}

void fl_unprotect()
{
  if (status() & SR_BP) {
	wren();
	FL_CS = 1;
	xb(CMD_WRSR);
	xb(0);
	FL_CS = 0;
	fl_wait();
  }
}

/* the sector number is bits 23..16 of the address */
static int erase(sector)
unsigned sector;
{
  wren();
  FL_CS = 1;
  cmd_addr(CMD_SE, sector, 0);
  FL_CS = 0;
  return fl_wait();
}

/* a page (256 bytes) from the data space */
static int program(sector, off, p)
unsigned sector, off;
unsigned *p;
{
  int i;

  wren();
  FL_CS = 1;
  cmd_addr(CMD_PP, sector, off);
  for (i = 0; i < 128; i++) xw(*p++);
  FL_CS = 0;
  return fl_wait();
}

void fl_read(sector, off, buf, n)
unsigned sector, off;
unsigned char *buf;
unsigned n;			/* even */
{
  unsigned w;

  FL_CS = 1;
  cmd_addr(CMD_READ, sector, off);
  while (n >= 2) {
	w = xw(0);
	*buf++ = w & 0xff;
	*buf++ = w >> 8;
	n -= 2;
  }
  FL_CS = 0;
}

/* Write the first `units` units of the buffer from `sector` of the chip, a
 * sector at a time: erase, program (the pages of 256 bytes that hold the data,
 * and nothing after them), and read it back. 0 or non-zero. */
int fl_write(sector, units)
unsigned sector, units;
{
  unsigned pages = (units + 1) / 2;		/* of 256 bytes */
  unsigned k, n, last;
  unsigned char *w;
  unsigned char back[256];
  unsigned i;

  for (k = 0; k < pages; sector++) {
	puts(".");
	if (erase(sector)) return -1;
	last = pages - k > 256 ? k + 256 : pages;	/* a sector: 256 pages */
	for (n = k; n < last; n++) {
		w = ram_map(n / 16) + (n % 16) * 256;
		if (program(sector, (n - k) * 256, (unsigned *) w)) return -2;
	}
	for (n = k; n < last; n++) {
		w = ram_map(n / 16) + (n % 16) * 256;
		fl_read(sector, (n - k) * 256, back, 256);
		for (i = 0; i < 256; i++) if (back[i] != w[i]) return -3;
	}
	k = last;
  }
  return 0;
}
