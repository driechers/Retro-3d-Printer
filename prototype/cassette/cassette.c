#include <stdio.h>
#include "system85.h"

char resp_buf[3];

// Protocol States
enum state_t
{
	DISABLED = 0,
        CMD_SEQ,
        PROC_CMD,
        ESCAPED,
        ENABLED
};

// Meatpack Modes
enum meat_mode_t
{
	DISABLED = 0,
        STANDARD,
        NO_SPACE

};

// TODO circular buffer data structure and functions

// TODO Test each:
// extern char poll_82c52_uart(char *c);
// extern char poll_sio_uart(char *c)
// extern void sio_uart_putc(char c)

void main(void)
{
	// Debug prints 1200 baud on unused tx pin to cassette
	uart_puts("Started System85\n");

	enum state_t state = DISABLED;
	while(1) {
		// TODO poll
		// TODO enqueue

		// TODO state machine
		// TODO send if ready
		// TODO poll sio in wait ok state
	}
}
