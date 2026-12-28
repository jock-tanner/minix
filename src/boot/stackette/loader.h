/* The loader of the Stackette: the first stage, in the flash window (the
 * second megabyte of the EPCS64). Freestanding: no libc, no headers. */

/* the peripherals (the data page 15) */
#define UART_DATA	(*(volatile unsigned *) 0xf000)
#define UART_STATUS	(*(volatile unsigned *) 0xf002)
#define RX_AVAIL	2
#define TIMER_COUNT	(*(volatile unsigned *) 0xf010)
#define TIMER_CONTROL	(*(volatile unsigned *) 0xf014)
#define TIMER_PRESCALE	(*(volatile unsigned *) 0xf018)
#define FL_DATA		(*(volatile unsigned *) 0xf048)
#define FL_DATA_B	(*(volatile unsigned char *) 0xf048)
#define FL_CS		(*(volatile unsigned *) 0xf04a)
#define SMMU		((volatile unsigned *) 0xf100)
#define DATA_MMU	48

/* the data windows onto the physical pages of the RAM: the pages 11 and 12 of
 * the data space (boot.c uses them in the same way) */
#define WIN		((unsigned char *) 0xb000)
#define WIN_MMU		(SMMU + DATA_MMU + 11)

/* the buffer for a transfer: RAM pages from 1 MiB (the loader's own pages are
 * the first 0x80, see boot.c), at most 1 MiB, that is what fits the window of
 * the flash and the configuration */
#define BUF_PAGE	0x100
#define BUF_PAGES	0x100
#define PAGE_BYTES	4096
#define UNIT		128	/* the unit of a transfer: an XMODEM block */
#define UNITS_PAGE	32

/* uart.c */
void putc(int c);
void puts(char *s);
void put_dec(unsigned n);
void put_hex(unsigned n, int digits);
int getc_wait(void);			/* a byte, any time */
int getc_ms(unsigned ms);		/* a byte or -1 after ms milliseconds */
void timer_init(void);
unsigned ms_now(void);
int ms_over(unsigned since, unsigned ms);

/* ram.c: the transfer buffer */
void ram_put(unsigned unit, unsigned char *src, unsigned n);
unsigned char *ram_map(unsigned page);	/* the window shows BUF_PAGE + page */

/* xmodem.c: the result is the number of units, or: */
#define XM_CANCEL	(-1)		/* the sender or the user stopped it */
#define XM_FAIL		(-2)		/* too many errors */
#define XM_BIG		(-3)		/* it does not fit the buffer */
int xmodem_recv(unsigned max_units);

/* flash.c: chip addresses are 24 bits: a sector (64 KiB) number and the
 * offset in it. The errors are non-zero. */
#define SECTOR_BYTES	65536u
#define WINDOW_SECTOR	16	/* the window of the system starts at 1 MiB */
int fl_check(void);			/* is it an EPCS64? */
void fl_unprotect(void);
int fl_write(unsigned sector, unsigned units);	/* from the buffer, verified */
void fl_read(unsigned sector, unsigned off, unsigned char *buf, unsigned n);
