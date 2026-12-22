#include <stdio.h>
#include <stdlib.h>
#include "system85.h"

#define BUFSIZE 1024*30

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

void uart_print_hex(uint8_t val) {
	static const char hex_chars[] = "0123456789ABCDEF";
	        
	uart_putc(hex_chars[(val >> 4) & 0x0F]); // High nibble
	uart_putc(hex_chars[val & 0x0F]);        // Low nibble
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

void sio_uart_puts(char *s)
{
	// Static makes far more efficient ASM for 8085
	static char c;
	while( c = *(s++) )
		sio_uart_putc(c);
}

// TODO funciton to abort print and return to normal mode called on fault

int main(void)
{
	// Static makes far more efficient ASM for 8085
	static unsigned char b;
	static unsigned char blank_line;
	static enum proto_state state;
	static enum mode mode;

	// Individual chars also makes more efficient code gen with unoptimized compiler
	static unsigned char ok_buf_o;
	static unsigned char ok_buf_k;
	static unsigned char ok_buf_n;

	// zcc doesnt seem to initialize these the standard way
	ok_buf_o = 0;
	ok_buf_k = 0;
	ok_buf_n = 0;
	cas_putidx = 0;
	cas_getidx = 0;
	state = DISABLED;
	mode = DISABLED;
	blank_line = TRUE;

	// Clear out bad bits and get to empty command prompt
	sio_uart_putc('\n');
	sio_uart_putc('\n');
	sio_uart_putc('\n');

	// Silence the printer to avoid UART corruption issues
	sio_uart_puts("M155 S0\n"); // Disable temperature auto-report
	for(int i=0;i<1600;i++);
	sio_uart_puts("M154 S0\n"); // Disable position auto-report
	for(int i=0;i<1600;i++);
	sio_uart_puts("M27 S0\n"); // Disable SD status auto-report
	for(int i=0;i<1600;i++);
	sio_uart_puts("M123 S0\n"); // Disable fan speed auto-report
	for(int i=0;i<1600;i++);
	sio_uart_puts("M113 S0\n"); // Disable host keepalive ("echo:busy: processing")
	for(int i=0;i<1600;i++);
	sio_uart_puts("M111 S0\n"); // Disable all debug/echo flags
	for(int i=0;i<1600;i++);

        // Clear printer state
        sio_uart_putc(0xff);
        sio_uart_putc(0xff);
        sio_uart_putc(0xf9);

	// TODO M900K1.8 error is consistent. Firmware needs linear advance enabled
	// echo:Unknown command: "9594.472E35.89629" is this consistent?
	// Glitches right after :::echo:Unknown command: "7Y99.077E9.22575" should have sent "G1 X77.407 Y99.077 E9.22575"
	// Error:G2/3 bad parameters appears intermittently
	// Error:Serial status mismatch appears intermittently
	//
	// what is the deal with :::kK\xf8ok seems like very consistent garbage
	// Error:G2/G3 bad parameters
	// Error:S\xe4\xa5\x85\xb1\x81\x9d\xd1\x85\xd1\xd5\xcd\x81\xb5\xa5\xcd\xb5\x85\xd1\x8d\xa1)\xffError:G2/G3 bad parameters
	//

	// TODO cassette packetization and pausing
	// TODO gcode buffer and retry on error
	// TODO hard code a retract and pause to the side when buffer is empty or make the tape better.

	while(1) {
		// Read of 1 byte and update state if ready
		if(get_cassette_byte(&b)) {
			// Send it to Printer
			sio_uart_putc(b);
			//uart_putc('\\');
			//uart_putc('x');
			//uart_print_hex(b);
			//uart_putc(b);

			switch(state) {
				case DISABLED:
					// 1st FF of command sequence
					if (b == 0xff)
						state = CMD_SEQ;
					break;
				case CMD_SEQ:
					// 2nd FF of command sequence
					if (b == 0xff)
						state = PROC_CMD;
					// FF can indicate character escape when enabled
					else if (mode != DISABLED)
						state = ENABLED;
					break;
				case PROC_CMD:
					switch (b) {
						case 0xf6:
						case 0xfa:
							uart_puts("################### Disabling Packing ##################\n");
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
					else if ((b & 0xf0) == 0xf0 || (b & 0x0f) == 0x0f)
						state = ESCAPED;

					// Did we send a newline?
					if ((b & 0xf0) == 0xc0 || (b & 0x0f) == 0x0c) {
						// Echo plain text newline after encoded newline
						//uart_putc('\n');
						//uart_putc('\r');
						//uart_putc(':');
						//uart_putc(':');
						//uart_putc(':');

						if (!blank_line) {
							// Blocking wait for ok\n
							// We are not sending to printer so only jitter is from cassette interrupt
							//ok_buf_o = 0;
							ok_buf_k = 0;
							ok_buf_n = 0;
							do {
								// Shift the buffer
								ok_buf_o = ok_buf_k;
								ok_buf_k = ok_buf_n;
								// Blocking receive char to end of buffer
								// this is the sio uart TODO update up libc names and make it so you can set active console
								do {} while(!uart_rxget(&ok_buf_n, 1));
								// print what we get to unused 82c52 serial out to monitor printer output
								uart_putc(ok_buf_n);
								if (ok_buf_n == '\n')
									uart_putc('\r');
							} while ( ! (ok_buf_o == 'o' && ok_buf_k == 'k' && ok_buf_n == '\n') );
						}
						//uart_putc('\n');
						//uart_putc('\r');

						blank_line = TRUE;
					}
					else
						blank_line = FALSE;
					break;
			}
		}
	}
	return 0;
}
