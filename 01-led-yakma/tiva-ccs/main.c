

/**
 * main.c
 */
#include <stdint.h>
#include "inc/tm4c123gh6pm.h"
int main(void)
{
    SYSCTL_RCGCGPIO_R = 0x20;
    volatile unsigned long delay; delay = SYSCTL_RCGCGPIO_R;
    GPIO_PORTF_DIR_R = 0x0E;
    GPIO_PORTF_DEN_R = 0x0E;
    GPIO_PORTF_DATA_R = 0x08;
    while(1) {}
	return 0;
}
