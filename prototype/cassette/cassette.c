#include <stdio.h>
#include "system85.h"

extern void halt(void);
extern void led_on(void);

unsigned char c;

int main(void)
{
	while(1) {
		if(uart_rxlen()) {
			uart_rxget(&c, 1);
			sio_uart_putc(c);
		}
	}
	return 0;
}
