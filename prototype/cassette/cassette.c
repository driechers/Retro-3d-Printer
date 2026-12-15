#include <stdio.h>
#include "system85.h"

#define BUFSIZE 2048

extern void halt(void);
extern void led_on(void);

unsigned char cas_buf[BUFSIZE];
unsigned int cas_putidx;
unsigned int cas_getidx;

// Called by ISR non-critical section
void add_cassette_byte(unsigned char b)
{
	// TODO something's fucky with my stack
	if(b == 'U')
		led_on(); // TODO wtf how come if my debug outs are disabled this does fire sometimes???
	// Buffer full
	if(cas_putidx + 1 == cas_getidx) {
		// TODO Fault LED
	}

	cas_buf[cas_putidx++] = b;

	// Rollover
	if(cas_putidx >= BUFSIZE)
		cas_putidx = 0;
}

// 1 == got a byte
// 0 == buffer empty
int get_cassette_byte(unsigned char *b)
{
	// Empty
	if(cas_putidx == cas_getidx)
		return 0;

	*b = cas_buf[cas_getidx++];

	// Rollover
	if(cas_getidx >= BUFSIZE)
		cas_getidx = 0;

	return 1;
}

int main(void)
{
	static unsigned char c;

	// zcc doesnt seem to initialize these the standard way
	cas_putidx = 0;
	cas_getidx = 0;

	uart_putc('U');
	uart_putc('U');
	uart_putc('X');

	while(1) {
		// Bitbang sio buffer
		// TODO could remove a line in this
		/*if(uart_rxlen()) {
		 	// This actually gets from the bitbang uart and not uart controller.
			// Really confusing but I'm lazy.
			uart_rxget(&c, 1);
			sio_uart_putc(c);
		}*/
		if(get_cassette_byte(&c))
			uart_putc(c);
	}
	return 0;
}
