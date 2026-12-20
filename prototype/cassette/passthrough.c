#include <stdio.h>
#include <stdlib.h>
#include "system85.h"

#define BUFSIZE 2048

#define TRUE 1
#define FALSE 0

extern void halt(void);
extern void led_on(void);

enum proto_state {
        DISABLED = 0,
        CMD_SEQ,
        PROC_CMD,
        ESCAPED,
        ENABLED
};

enum mode {
        DISABLED = 0,
        STANDARD,
        NO_SPACE
};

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
		// Buffer full indicate fault
		led_on();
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
	// Static makes far more efficient ASM for 8085
	static unsigned char rx_from_pr;
	static unsigned char tx_to_pr;

	// zcc doesnt seem to initialize these the standard way
	cas_putidx = 0;
	cas_getidx = 0;

	uart_putc('U');
	uart_putc('U');
	uart_putc('U');
	sio_uart_putc('U');
	sio_uart_putc('U');
	sio_uart_putc('U');

	while(1) {
		if (uart_rxlen()) {
			uart_rxget(&rx_from_pr, 1);
			sio_uart_putc(tx_to_pr);
			uart_putc(rx_from_pr);
		}
		if (get_cassette_byte(&tx_to_pr) )
			sio_uart_putc(tx_to_pr);

	}
	return 0;
}
