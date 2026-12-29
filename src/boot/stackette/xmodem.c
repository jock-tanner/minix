#include "loader.h"

/* XMODEM-CRC with blocks of 128 and 1024 bytes into the transfer buffer.
 * Stop and wait: the sender waits for the ACK of every block, so the loader
 * has time to store it, and needs no flow control. The last block is padded by
 * the sender (usually with 0x1a). */

#define SOH	0x01
#define STX	0x02
#define EOT	0x04
#define ACK	0x06
#define NAK	0x15
#define CAN	0x18
#define ESC	0x1b

#define START_MS	3000		/* between two C */
#define BLOCK_MS	1000		/* in a block */
#define WAIT_MS		10000		/* for the next block */
#define MAX_ERRORS	10
#define DONE_MS		500		/* after the last ACK */

unsigned xm_why, xm_at, xm_rcrc, xm_frm, xm_no, xm_retries, xm_first, xm_early, xm_early_no, xm_t0, xm_ack1, xm_ackmax;		/* why the last block was bad, and where */
unsigned char xm_blk[1024];
#define blk xm_blk
static unsigned crctab[256];

static void crc_init()
{
  unsigned i, c;
  int k;

  for (i = 0; i < 256; i++) {
	c = i << 8;
	for (k = 0; k < 8; k++) c = (c & 0x8000) ? (c << 1) ^ 0x1021 : c << 1;
	crctab[i] = c;
  }
}

static unsigned crc16(p, n)
unsigned char *p;
unsigned n;
{
  unsigned crc = 0;

  while (n-- > 0) crc = (crc << 8) ^ crctab[(crc >> 8) ^ *p++];
  return crc;
}

static void drain()
{
  while (getc_ms(50) >= 0) {}
}

static void cancel()
{
  putc(CAN);
  putc(CAN);
  putc(CAN);
}

/* A block after its first byte (SOH or STX): 0 good (in blk, number in *no),
 * -1 bad or late. */
static int block(c, no, size)
int c;
unsigned *no, *size;
{
  int n, a, b, hi, lo, i;
  unsigned sz = c == SOH ? 128 : 1024;

  xm_why = 1;
  xm_at = 0;
  xm_no = 0;
  if ((a = getc_ms(BLOCK_MS)) < 0 || (b = getc_ms(BLOCK_MS)) < 0) return -1;
  xm_why = 2;
  for (i = 0; i < sz; i++) {
	xm_at = i;
	if ((n = getc_ms(BLOCK_MS)) < 0) return -1;
	blk[i] = n;
  }
  xm_why = 3;
  if ((hi = getc_ms(BLOCK_MS)) < 0 || (lo = getc_ms(BLOCK_MS)) < 0) return -1;
  xm_t0 = ms_now();
  xm_why = 4;
  xm_no = a;
  if ((a ^ b) != 0xff) return -1;
  xm_why = 5;
  xm_at = crc16(blk, sz);
  xm_rcrc = hi << 8 | lo;
  if (xm_at != xm_rcrc) return -1;
  *no = a;
  *size = sz;
  return 0;
}

int xmodem_recv(max_units)
unsigned max_units;
{
  unsigned units = 0, no, size, expect = 1, errors = 0, t, frm0;
  int c = -1;

  crc_init();
  xm_retries = 0;
  xm_first = 0;
  xm_early = 0;
  xm_ack1 = xm_ackmax = 0;
  xm_why = xm_at = xm_no = 0;
  rx_overruns = rx_framing = 0;
  /* ask for the CRC variant until a block comes */
  for (;;) {
	putc('C');
	t = ms_now();
	while (!ms_over(t, START_MS)) {
		if ((c = getc_ms(100)) >= 0) break;
	}
	if (c == SOH || c == STX || c == EOT) break;
	if (c == ESC) return XM_CANCEL;
	if (c == CAN) {
		if (getc_ms(1000) == CAN) return XM_CANCEL;
	}
	c = -1;
  }

  for (;;) {
	if (c == EOT) {
		putc(ACK);
		/* the sender and the terminal program need a moment to let go of
		 * the line: what is sent now would be lost */
		t = ms_now();
		while (!ms_over(t, DONE_MS)) {}
		drain();
		return units;
	}
	if (c == CAN) {
		if (getc_ms(BLOCK_MS) == CAN) return XM_CANCEL;
	} else if (c == SOH || c == STX) {
		frm0 = rx_framing;
		if (block(c, &no, &size) == 0) {
			if (no == ((expect - 1) & 0xff)) {
				putc(ACK);		/* again: the ACK was lost */
				errors = 0;
			} else if (no == (expect & 0xff)) {
				if (units + size / UNIT > max_units) {
					cancel();
					return XM_BIG;
				}
				ram_put(units, blk, size);
				units += size / UNIT;
				expect++;
				errors = 0;
				/* the sender should be waiting for this ACK: has it sent more? */
				if (UART_STATUS & (RX_AVAIL | 8)) {
					if (xm_early++ == 0) xm_early_no = no;
				}
				t = ms_now() - xm_t0;
				if (no == 1) xm_ack1 = t;
				if (t > xm_ackmax) xm_ackmax = t;
				putc(ACK);
			} else {
				cancel();		/* out of sequence */
				return XM_FAIL;
			}
		} else {
			xm_frm = rx_framing - frm0;
			xm_retries++;
			if (xm_first == 0) xm_first = expect;
			drain();
			if (++errors >= MAX_ERRORS) {
				cancel();
				return XM_FAIL;
			}
			putc(NAK);
		}
	} else if (c < 0) {
		if (++errors >= MAX_ERRORS) {
			cancel();
			return XM_FAIL;
		}
		putc(NAK);
	}
	/* anything else is noise: the next byte */
	c = getc_ms(WAIT_MS);
  }
}
