#include "loader.h"

/* The IDE host (ide_pio.py, the kernel's ide_wini.c): PIO mode 0, which the
 * host has after the reset. */

#define R_COUNT		2
#define R_SECTOR	3
#define R_CYL_LO	4
#define R_CYL_HI	5
#define R_LDH		6
#define R_STATUS	7
#define R_COMMAND	7
#define R_CONTROL	14	/* alternate status when read */
#define BSY		0x80
#define RDY		0x40
#define DF		0x20
#define DRQ		0x08
#define ERR		0x01
#define SRST		0x04
#define NIEN		0x02
#define LDH_LBA		0xe0
#define CMD_READ	0x20
#define TIMEOUT_MS	5000

static int wait(mask, value)
int mask, value;
{
  int st;
  unsigned t;

  t = ms_now();
  for (;;) {
	st = IDE(R_CONTROL) & 0xff;
	if ((st & mask) == value) return st;
	if (ms_over(t, TIMEOUT_MS)) return -1;
  }
}

static void delay(ms)
unsigned ms;
{
  unsigned t;

  t = ms_now();
  while (!ms_over(t, ms)) {}
}

int ide_init()
{
  IDE(R_CONTROL) = SRST | NIEN;
  delay(3);
  IDE(R_CONTROL) = NIEN;
  delay(3);
  IDE(R_LDH) = LDH_LBA;
  return wait(BSY | RDY, RDY) < 0 ? -1 : 0;
}

int ide_read(lba, buf)
unsigned long lba;
unsigned *buf;
{
  int st, i;

  if (wait(BSY, 0) < 0) return -1;
  IDE(R_LDH) = LDH_LBA | (unsigned) ((lba >> 24) & 0x0f);
  if (wait(BSY | RDY, RDY) < 0) return -1;
  IDE(R_COUNT) = 1;
  IDE(R_SECTOR) = (unsigned) (lba & 0xff);
  IDE(R_CYL_LO) = (unsigned) ((lba >> 8) & 0xff);
  IDE(R_CYL_HI) = (unsigned) ((lba >> 16) & 0xff);
  IDE(R_COMMAND) = CMD_READ;
  if ((st = wait(BSY, 0)) < 0) return -1;
  if ((st & (ERR | DF)) || !(st & DRQ)) return -1;
  for (i = 0; i < 256; i++) *buf++ = IDE(0);
  if (wait(BSY, 0) < 0) return -1;
  return 0;
}
