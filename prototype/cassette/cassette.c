#include <stdio.h>
#include "system85.h"

extern char pr_buf[3];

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

void main(void)
{
	// Debug prints 1200 baud on unused tx pin to cassette
	uart_puts("Started System85\n");

	enum state_t state = DISABLED;
	while(1) {
		char b = poll_send_to_queue(state);

		// TODO state machine
	}
}
