#include <stdio.h>
#include "system85.h"

extern void halt(void);
extern void led_on(void);

char c;

int main(void)
{
	//printf("Started System85\n");
	//led_on();
	
	//sio_uart_putc('U');
	//sio_uart_putc('U');
	//sio_uart_putc('U');

	while(1) {
		/*if(uart_rxlen()) {
			uart_rxget(&c, 1);
			sio_uart_putc(c);
		}*/
	}
	return 0;
}
