#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>
#include <inc/hw_types.h>
#include <inc/hw_gpio.h>
#include <inc/hw_memmap.h>
#include <driverlib/gpio.h>
#include <driverlib/pin_map.h>
#include <driverlib/sysctl.h>

int main(void)
{
    SysCtlClockSet(SYSCTL_SYSDIV_5|SYSCTL_USE_PLL|SYSCTL_XTAL_16MHZ|SYSCTL_DSLP_OSC_MAIN);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
    //GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, GPIO_PIN_1);
    GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3);


   while(1){

        //GPIOPinWrite(ui32Port, GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3, GPIO_PIN_1)
        GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_1, GPIO_PIN_1);
        SysCtlDelay(10000000);
        GPIOPinWrite(GPIO_PORTF_BASE, 2, 0);
        SysCtlDelay(10000000);

        GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_2, GPIO_PIN_2);
        SysCtlDelay(10000000);
        GPIOPinWrite(GPIO_PORTF_BASE, 4, 0);
        SysCtlDelay(10000000);

        GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_3, GPIO_PIN_3);
        SysCtlDelay(10000000);
        GPIOPinWrite(GPIO_PORTF_BASE, 8, 0);
        SysCtlDelay(10000000);


    }
}

