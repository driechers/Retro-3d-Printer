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

char c='.';
void main(void)
{
	c = '.';
	// Debug prints 1200 baud on unused tx pin to cassette
	uart_puts("Started System85\r\n");

	sio_uart_putc('U');
	sio_uart_putc('U');
	sio_uart_putc('U');
	sio_uart_putc('U');
	sio_uart_putc('U');
	enum state_t state = DISABLED;
	while(1) {
		for(int i=0; i < 32; i++);
		if(poll_sio_uart(&c))
			sio_uart_putc(c);
		//else
		//	sio_uart_putc('.');
	}
/*
		//c = io_inp(0x81);
		//printf("0x%x\r\n", c);
			//uart_putc(c);
//		if(poll_82c52_uart(&c))
//			uart_putc(c);
		led_on();
	
		for(int i=0; i < 32000; i++);
		led_off();
		for(int i=0; i < 32000; i++);
		//uart_putc(c);
		//sio_uart_putc(".");
		// TODO poll
		// TODO enqueue

		// TODO state machine
		// TODO send if ready
		// TODO poll sio in wait ok state
	}
	*/
}
