#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include "inc/hw_types.h"
#include "inc/hw_gpio.h"
#include "inc/hw_memmap.h"
#include "inc/hw_ints.h"
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "driverlib/sysctl.h"
#include "driverlib/timer.h"
#include "driverlib/interrupt.h"

// Port B dogrudan yazmac adresleri
#define GPIO_PORTB_DATA_R       (*((volatile uint32_t *)0x400053FC))
#define GPIO_PORTB_DIR_R        (*((volatile uint32_t *)0x40005400))
#define GPIO_PORTB_DEN_R        (*((volatile uint32_t *)0x4000551C))
#define SYSCTL_RCGCGPIO_R       (*((volatile uint32_t *)0x400FE608))

#define LCD_RS   0x01  // PB0: Komut(0) / Veri(1)
#define LCD_E    0x02  // PB1: Enable darbesi
#define LCD_DATA 0xF0  // PB4-PB7: 4-bit veri hatti

volatile int sn = 0, dk = 0, sa = 0;

// Gecikme fonksiyonu
void bekle_ms(uint32_t x)
{
    uint32_t i;
    volatile uint32_t j;

    for (i = 0; i < x; i++)
    {
        for (j = 0; j < 1000; j++)
        {
        }
    }
}

// 4-bit veri gonderme
void LCD_Yarim(uint8_t veri)
{
    GPIO_PORTB_DATA_R = GPIO_PORTB_DATA_R & 0x01;          // RS bitini koru
    GPIO_PORTB_DATA_R = GPIO_PORTB_DATA_R | (veri & 0xF0); // Ust 4 biti yaz
    GPIO_PORTB_DATA_R = GPIO_PORTB_DATA_R | 0x02;          // E = 1
    bekle_ms(1);
    GPIO_PORTB_DATA_R = GPIO_PORTB_DATA_R & 0xF1;          // E = 0
    bekle_ms(1);
}

// Komut gonderme (RS = 0)
void LCD_Komut(uint8_t komut)
{
    GPIO_PORTB_DATA_R = GPIO_PORTB_DATA_R & 0xFE;
    LCD_Yarim(komut);
    LCD_Yarim(komut << 4);
    bekle_ms(2);
}

// Karakter gonderme (RS = 1)
void LCD_Karakter(char karakter)
{
    GPIO_PORTB_DATA_R = GPIO_PORTB_DATA_R | 0x01;
    LCD_Yarim(karakter);
    LCD_Yarim(karakter << 4);
    bekle_ms(2);
}

// Ekrani temizleme
void LCD_Temizle(void)
{
    LCD_Komut(0x01);
    bekle_ms(10);
}

// LCD 4-bit baslangic ayarlari
void LCD_Baslat(void)
{
    bekle_ms(50);
    GPIO_PORTB_DATA_R = GPIO_PORTB_DATA_R & 0xFE;

    LCD_Yarim(0x30);
    bekle_ms(15);
    LCD_Yarim(0x30);
    bekle_ms(15);
    LCD_Yarim(0x30);
    bekle_ms(15);

    LCD_Yarim(0x20); // 4-bit moduna gec
    bekle_ms(10);

    LCD_Komut(0x28); // 2 satir, 5x8 font
    LCD_Komut(0x0C); // Ekran acik, imlec kapali
    LCD_Komut(0x06); // Imleci saga kaydir
    LCD_Temizle();
}

// Imlec konumlandirma
void LCD_Git(uint8_t satir, uint8_t sutun)
{
    if (satir == 1)
    {
        LCD_Komut(0x80 + sutun);
    }
    else if (satir == 2)
    {
        LCD_Komut(0xC0 + sutun);
    }
}

// Dizi yazdirma
void LCD_Yazi(const char *s)
{
    uint32_t i;

    for (i = 0; s[i] != 0; i++)
    {
        LCD_Karakter(s[i]);
    }
}

// Port B kurulumu
void PortB_Baslat(void)
{
    SYSCTL_RCGCGPIO_R = SYSCTL_RCGCGPIO_R | 0x02;
    bekle_ms(5);
    GPIO_PORTB_DIR_R = GPIO_PORTB_DIR_R | 0xF3;
    GPIO_PORTB_DEN_R = GPIO_PORTB_DEN_R | 0xF3;
}

// Saati basamaklara ayirip LCD'ye basma
void Saat_Yazdir(void)
{
    int saatonlar  = sa / 10;
    int saatbirler = sa % 10;
    int dkonlar    = dk / 10;
    int dkbirler   = dk % 10;
    int snonlar    = sn / 10;
    int snbirler   = sn % 10;

    LCD_Git(2, 4);
    LCD_Karakter(saatonlar + '0');
    LCD_Karakter(saatbirler + '0');
    LCD_Karakter('.');
    LCD_Karakter(dkonlar + '0');
    LCD_Karakter(dkbirler + '0');
    LCD_Karakter('.');
    LCD_Karakter(snonlar + '0');
    LCD_Karakter(snbirler + '0');
}

// Timer0A Kesmesi: Saniyeyi artirir ve ekrani gunceller
void timerkesmesi(void)
{
    TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT);

    sn++;
    if (sn == 60)
    {
        sn = 0;
        dk++;
        if (dk >= 60)
        {
            dk -= 60;
            sa++;
            if (sa >= 24)
            {
                sa = 0;
            }
        }
    }

    Saat_Yazdir();
}

// Port F Kesmesi: SW2 (+10 dk) ve SW1 (60x hiz) kontrolu
void portkesmefonk(void)
{
    uint32_t kesme = GPIOIntStatus(GPIO_PORTF_BASE, true);

    // 1. SW2 (PF0) basildiysa: Dakikayi 10'ar 10'ar artir
    if (kesme & GPIO_PIN_0)
    {
        bekle_ms(20); // Buton titresimini engelle
        GPIOIntClear(GPIO_PORTF_BASE, GPIO_PIN_0);

        if (GPIOPinRead(GPIO_PORTF_BASE, GPIO_PIN_0) == 0)
        {
            dk += 10;
            if (dk >= 60)
            {
                dk -= 60;
                sa++;
                if (sa >= 24)
                {
                    sa = 0;
                }
            }
            Saat_Yazdir();
        }
    }

    // 2. SW1 (PF4) basildi veya birakildiysa: Akis hizini degistir
    if (kesme & GPIO_PIN_4)
    {
        GPIOIntClear(GPIO_PORTF_BASE, GPIO_PIN_4);

        if (GPIOPinRead(GPIO_PORTF_BASE, GPIO_PIN_4) == 0)
        {
            // Basiliyken 60 kat hizlandir
            TimerDisable(TIMER0_BASE, TIMER_A);
            TimerLoadSet(TIMER0_BASE, TIMER_A, (SysCtlClockGet() / 60) - 1);
            TimerEnable(TIMER0_BASE, TIMER_A);
        }
        else
        {
            // Birakilinca normal hiza (1 sn) don
            TimerDisable(TIMER0_BASE, TIMER_A);
            TimerLoadSet(TIMER0_BASE, TIMER_A, SysCtlClockGet() - 1);
            TimerEnable(TIMER0_BASE, TIMER_A);
        }
    }
}

int main(void)
{
    // Islemci saatini 40 MHz yap
    SysCtlClockSet(SYSCTL_SYSDIV_5 | SYSCTL_USE_PLL | SYSCTL_XTAL_16MHZ | SYSCTL_OSC_MAIN);

    // LCD'yi baslat ve baslangic ekranini yaz
    PortB_Baslat();
    LCD_Baslat();
    LCD_Git(1, 0);
    LCD_Yazi("M.SAMIL YILDIRIM");
    LCD_Git(2, 4);
    LCD_Yazi("00.00.00");

    // Port F ve Timer0 enerjisini ac
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER0);
    bekle_ms(1);

    // SW2 (PF0) pin kilidini ac
    HWREG(GPIO_PORTF_BASE + GPIO_O_LOCK) = GPIO_LOCK_KEY;
    HWREG(GPIO_PORTF_BASE + GPIO_O_CR) |= GPIO_PIN_0;
    HWREG(GPIO_PORTF_BASE + GPIO_O_LOCK) = 0;

    // PF0 (SW2) ve PF4 (SW1) pinlerini pull-up giris yap
    GPIOPinTypeGPIOInput(GPIO_PORTF_BASE, GPIO_PIN_0 | GPIO_PIN_4);
    GPIOPadConfigSet(GPIO_PORTF_BASE, GPIO_PIN_0 | GPIO_PIN_4, GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPU);

    // Buton kesme turlerini ayarla ve aktif et
    GPIOIntTypeSet(GPIO_PORTF_BASE, GPIO_PIN_0, GPIO_FALLING_EDGE);
    GPIOIntTypeSet(GPIO_PORTF_BASE, GPIO_PIN_4, GPIO_BOTH_EDGES);
    GPIOIntRegister(GPIO_PORTF_BASE, portkesmefonk);
    GPIOIntEnable(GPIO_PORTF_BASE, GPIO_PIN_0 | GPIO_PIN_4);

    // Timer0A'yi 1 saniyelik periyodik kesmeye ayarla
    TimerConfigure(TIMER0_BASE, TIMER_CFG_PERIODIC);
    TimerLoadSet(TIMER0_BASE, TIMER_A, SysCtlClockGet() - 1);
    TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    TimerIntRegister(TIMER0_BASE, TIMER_A, timerkesmesi);

    // Kesmeleri ve Timer'i baslat
    IntEnable(INT_TIMER0A);
    IntEnable(INT_GPIOF);
    IntMasterEnable();
    TimerEnable(TIMER0_BASE, TIMER_A);

    while (1)
    {
    }
}
