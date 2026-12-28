#include "loader.h"

void putc(c)
int c;
{
  if (c == '\n') UART_DATA = '\r';
  UART_DATA = c & 0xff;		/* stalls while the transmitter is busy */
}

void puts(s)
char *s;
{
  while (*s) putc(*s++);
}

void put_dec(n)
unsigned n;
{
  char buf[6];
  int i = 0;

  do {
	buf[i++] = '0' + n % 10;
	n /= 10;
  } while (n != 0);
  while (i > 0) putc(buf[--i]);
}

void put_hex(n, digits)
unsigned n;
int digits;
{
  while (digits-- > 0) putc("0123456789abcdef"[(n >> (4 * digits)) & 15]);
}

/* the timer counts milliseconds (the clock is 50 MHz) */
void timer_init()
{
  TIMER_PRESCALE = 49999;
  TIMER_CONTROL = 1;
}

unsigned ms_now()
{
  return TIMER_COUNT;
}

int ms_over(since, ms)
unsigned since, ms;
{
  return (unsigned) (TIMER_COUNT - since) >= ms;
}

int getc_wait()
{
  while (!(UART_STATUS & RX_AVAIL)) {}
  return UART_DATA & 0xff;
}

int getc_ms(ms)
unsigned ms;
{
  unsigned t = TIMER_COUNT;

  while (!(UART_STATUS & RX_AVAIL)) {
	if (ms_over(t, ms)) return -1;
  }
  return UART_DATA & 0xff;
}
