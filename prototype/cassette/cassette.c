#include <stdio.h>
#include <stdlib.h>
#include "system85.h"

#define BUFSIZE 2048

extern void halt(void);
extern void led_on(void);

unsigned char cas_buf[BUFSIZE];
volatile unsigned int cas_putidx;
volatile unsigned int cas_getidx;

// Called by ISR non-critical section
void add_cassette_byte(unsigned char b)
{
	// Buffer full check (account for rollover)
	unsigned int next = cas_putidx + 1;
	if(next >= BUFSIZE)
	        next = 0;
	
	if(next == cas_getidx) {
		// Buffer full
		return;
	}
	
	cas_buf[cas_putidx] = b;
	cas_putidx = next;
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

	led_on();
	for(int i=0; i<32000; i++);
	led_off();
	for(int i=0; i<32000; i++);
	led_on();

	while(1) {
		// Bitbang sio buffer
		// TODO could remove a line in this
		/*if(uart_rxlen()) {
		 	// This actually gets from the bitbang uart and not uart controller.
			// Really confusing but I'm lazy.
			uart_rxget(&c, 1);
			sio_uart_putc(c);
		}*/
		if(get_cassette_byte(&c)) {
			uart_putc(c);
		}
	}
	return 0;
}
