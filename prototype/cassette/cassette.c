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
	static unsigned char b;
	static unsigned char blank_line;
	static enum proto_state state;
	static enum mode mode;

	// zcc doesnt seem to initialize these the standard way
	cas_putidx = 0;
	cas_getidx = 0;

        // Clear printer state
        sio_uart_putc(0xff);
        sio_uart_putc(0xff);
        sio_uart_putc(0xf9);

	blank_line = FALSE;

	while(1) {
		// Blocking read of 1 byte
		do {} while(!get_cassette_byte(&b));

		// Send it to Printer
		sio_uart_putc(b);

		switch(state) {
			case DISABLED:
				// 1st FF of command sequence
				if (b == 0xff)
					state = CMD_SEQ;
				break;
			case CMD_SEQ:
				// 2nd FF of command sequence
				if (b == 0xff)
					state = CMD_SEQ;
				// FF can indicate character escape when enabled
				else if (mode != DISABLED)
					state = ENABLED;
				break;
			case PROC_CMD:
				switch (b) {
					case 0xf6:
					case 0xfa:
						state = DISABLED;
						mode = DISABLED;
						break;
					case 0xfb:
						uart_puts("################### Enabling Standard Packing ##################\n");
						mode = STANDARD;
						state = ENABLED;
						break;
					case 0xf7:
						uart_puts("################### Enabling No Space Packing ##################\n");
						mode = NO_SPACE;
						state = ENABLED;
						break;
					default:
						// TODO print b
						uart_puts("################### UNKNOWN COMMAND \\xff\\xff\\xXX ##################\n");
				}
				break;
			case ESCAPED:
				state = ENABLED;
				break;
			case ENABLED:
		                if (b == 0xff)
					state = CMD_SEQ;
				else if (b & 0xf0 == 0xf0 || b & 0x0f == 0x0f)
					state = ESCAPED;

				// Did we send a newline?
				if (b & 0xf0 == 0xc0 || b & 0x0f == 0x0c) {
					if (!blank_line) {
						// Static makes far more efficient ASM for 8085
						// Individual chars also makes more efficient code gen with unoptimized compiler
						static unsigned char ok_buf_o;
						static unsigned char ok_buf_k;
						static unsigned char ok_buf_n;
						ok_buf_o = 0;
						ok_buf_k = 0;
						ok_buf_n = 0;

						// Wait for ok\n
						do {
							// Shift the buffer
							ok_buf_k = ok_buf_n;
							ok_buf_o = ok_buf_k;
							// Receive char to end of buffer
							// this is the sio uart TODO update up libc names and make it so you can set active console
							uart_rxget(&ok_buf_n, 1);
							// print what we get to unused 82c52 serial out to monitor printer output
							uart_putc(ok_buf_n);
							if (ok_buf_n == '\n')
								uart_putc('\r');
						} while ( ! (ok_buf_o == 'o' && ok_buf_k == 'k' && ok_buf_n == '\n') );
					}

					blank_line = TRUE;
				}
				else
					blank_line = FALSE;
				break;
		}
	}
	return 0;
}
