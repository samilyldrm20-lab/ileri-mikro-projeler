#include <stdint.h>
#include <stdbool.h>
#include "inc/hw_types.h"
#include "inc/hw_memmap.h"
#include "inc/hw_ints.h"
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "driverlib/sysctl.h"
#include "driverlib/timer.h"
#include "driverlib/interrupt.h"
#include "driverlib/uart.h"

// ================== PORT B YAZMACLARI (LCD) ==================
#define GPIO_PORTB_DATA_R       (*((volatile uint32_t *)0x400053FC))
#define GPIO_PORTB_DIR_R        (*((volatile uint32_t *)0x40005400))
#define GPIO_PORTB_DEN_R        (*((volatile uint32_t *)0x4000551C))
#define SYSCTL_RCGCGPIO_R       (*((volatile uint32_t *)0x400FE608))

// ================== PROTOKOL ISARETLERI ==================
// Saat verisi : #SSDDss        ornek: #143005  -> 14.30.05 (6 rakam, sabit)
// Metin verisi: *metin$        ornek: *MERHABA$
#define SAAT_BASLA   '#'
#define METIN_BASLA  '*'
#define METIN_BITIS  '$'
#define METIN_MAX    16         // LCD satiri 16 karakter

// ================== SAAT DEGISKENLERI ==================
volatile int sn = 0, dk = 0, sa = 0;

// ================== UART ALIM DEGISKENLERI ==================
volatile int  durum = 0;              // 0: isaret bekle, 1: saat aliniyor, 2: metin aliniyor
int  saat_tampon[6];                  // gelen 6 rakam
int  saat_sayac = 0;
char metin_tampon[METIN_MAX + 1];     // gelmekte olan metin
int  metin_sayac = 0;
volatile char metin_hazir[METIN_MAX + 1]; // tamamlanmis metin (ana donguye gider)

// ================== BAYRAKLAR (kesme -> ana dongu) ==================
volatile bool saat_bayrak  = false;   // "saati ekrana yeniden bas"
volatile bool metin_bayrak = false;   // "yeni metin geldi, ekrana bas"

// ================== GECIKME ==================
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

// ================== LCD FONKSIYONLARI ==================
void LCD_Yarim(uint8_t veri)
{
    GPIO_PORTB_DATA_R = GPIO_PORTB_DATA_R & 0x01;          // RS bitini koru
    GPIO_PORTB_DATA_R = GPIO_PORTB_DATA_R | (veri & 0xF0); // Ust 4 biti yaz
    GPIO_PORTB_DATA_R = GPIO_PORTB_DATA_R | 0x02;          // E = 1
    bekle_ms(1);
    GPIO_PORTB_DATA_R = GPIO_PORTB_DATA_R & 0xF1;          // E = 0
    bekle_ms(1);
}

void LCD_Komut(uint8_t komut)
{
    GPIO_PORTB_DATA_R = GPIO_PORTB_DATA_R & 0xFE;          // RS = 0
    LCD_Yarim(komut);
    LCD_Yarim(komut << 4);
    bekle_ms(2);
}

void LCD_Karakter(char karakter)
{
    GPIO_PORTB_DATA_R = GPIO_PORTB_DATA_R | 0x01;          // RS = 1
    LCD_Yarim(karakter);
    LCD_Yarim(karakter << 4);
    bekle_ms(2);
}

void LCD_Temizle(void)
{
    LCD_Komut(0x01);
    bekle_ms(10);
}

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

    LCD_Yarim(0x20);    // 4-bit moduna gec
    bekle_ms(10);

    LCD_Komut(0x28);    // 2 satir, 5x8 font
    LCD_Komut(0x0C);    // Ekran acik, imlec kapali
    LCD_Komut(0x06);    // Imleci saga kaydir
    LCD_Temizle();
}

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

void LCD_Yazi(const char *s)
{
    uint32_t i;

    for (i = 0; s[i] != 0; i++)
    {
        LCD_Karakter(s[i]);
    }
}

// ================== PORT B KURULUMU ==================
void PortB_Baslat(void)
{
    SYSCTL_RCGCGPIO_R = SYSCTL_RCGCGPIO_R | 0x02;
    bekle_ms(5);
    GPIO_PORTB_DIR_R = GPIO_PORTB_DIR_R | 0xF3;
    GPIO_PORTB_DEN_R = GPIO_PORTB_DEN_R | 0xF3;
}

// ================== EKRANA YAZMA (sadece ana donguden cagrilir) ==================
// Ust satir: saat
void Saat_Yazdir(void)
{
    int s_sa, s_dk, s_sn;

    // Okurken kesme gelip degeri degistirmesin diye kisa sure kesmeleri kapat
    IntMasterDisable();
    s_sa = sa;
    s_dk = dk;
    s_sn = sn;
    IntMasterEnable();

    LCD_Git(1, 4);
    LCD_Karakter(s_sa / 10 + '0');
    LCD_Karakter(s_sa % 10 + '0');
    LCD_Karakter('.');
    LCD_Karakter(s_dk / 10 + '0');
    LCD_Karakter(s_dk % 10 + '0');
    LCD_Karakter('.');
    LCD_Karakter(s_sn / 10 + '0');
    LCD_Karakter(s_sn % 10 + '0');
}

// Alt satir: gelen metin ORTALANMIS olarak yazilir
void Metin_Yazdir(const char *s)
{
    int uzunluk = 0;
    int sol_bosluk;
    int i;
    int yazilan = 0;

    // 1. Metnin uzunlugunu bul
    while (s[uzunluk] != 0 && uzunluk < METIN_MAX)
    {
        uzunluk++;
    }

    // 2. Soldaki bosluk sayisi = (16 - uzunluk) / 2
    sol_bosluk = (METIN_MAX - uzunluk) / 2;

    LCD_Git(2, 0);

    // 3. Sol bosluklar
    for (i = 0; i < sol_bosluk; i++)
    {
        LCD_Karakter(' ');
        yazilan++;
    }

    // 4. Metin
    for (i = 0; i < uzunluk; i++)
    {
        LCD_Karakter(s[i]);
        yazilan++;
    }

    // 5. Sag bosluklar (eski metinden kalanlari da siler)
    while (yazilan < METIN_MAX)
    {
        LCD_Karakter(' ');
        yazilan++;
    }
}

// ================== GELEN TEK KARAKTERI ISLE ==================
// UART kesmesinden cagrilir. LCD'ye YAZMAZ, sadece bayrak kaldirir.
void Karakter_Isle(char c)
{
    int i;

    // C# WriteLine satir sonu ekler, onlari yok say
    if (c == '\r' || c == '\n')
    {
        return;
    }

    // ---- DURUM 0: Baslangic isareti bekleniyor ----
    if (durum == 0)
    {
        if (c == SAAT_BASLA)
        {
            durum = 1;
            saat_sayac = 0;
        }
        else if (c == METIN_BASLA)
        {
            durum = 2;
            metin_sayac = 0;
        }
        // Baska karakter gelirse yok sayilir
    }

    // ---- DURUM 1: Saat rakamlari aliniyor (6 adet) ----
    else if (durum == 1)
    {
        if (c < '0' || c > '9')
        {
            durum = 0;              // Rakam degil -> bozuk veri, iptal
            return;
        }

        saat_tampon[saat_sayac] = c - '0';
        saat_sayac++;

        if (saat_sayac == 6)        // 6 rakam tamam
        {
            int yeni_sa = saat_tampon[0] * 10 + saat_tampon[1];
            int yeni_dk = saat_tampon[2] * 10 + saat_tampon[3];
            int yeni_sn = saat_tampon[4] * 10 + saat_tampon[5];

            if (yeni_sa < 24 && yeni_dk < 60 && yeni_sn < 60)  // gecerli mi?
            {
                sa = yeni_sa;
                dk = yeni_dk;
                sn = yeni_sn;

                // Saniyeyi bastan say (yeni saat tam o anda baslasin)
                TimerDisable(TIMER0_BASE, TIMER_A);
                TimerLoadSet(TIMER0_BASE, TIMER_A, SysCtlClockGet() - 1);
                TimerEnable(TIMER0_BASE, TIMER_A);

                saat_bayrak = true;
            }
            durum = 0;
        }
    }

    // ---- DURUM 2: Metin aliniyor, bitis isareti bekleniyor ----
    else if (durum == 2)
    {
        if (c == METIN_BITIS)
        {
            // Tamamlanan metni ana dongu icin kopyala
            for (i = 0; i < metin_sayac; i++)
            {
                metin_hazir[i] = metin_tampon[i];
            }
            metin_hazir[i] = 0;

            metin_bayrak = true;
            durum = 0;
        }
        else if (metin_sayac < METIN_MAX)
        {
            metin_tampon[metin_sayac] = c;
            metin_sayac++;
        }
        // 16'dan fazla karakter gelirse fazlasi atilir
    }
}

// ================== KESMELER ==================
// Timer0A: her 1 saniyede saati ilerletir
void timerkesmesi(void)
{
    TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT);

    sn++;
    if (sn >= 60)
    {
        sn = 0;
        dk++;
        if (dk >= 60)
        {
            dk = 0;
            sa++;
            if (sa >= 24)
            {
                sa = 0;
            }
        }
    }

    saat_bayrak = true;
}

// UART0: bilgisayardan karakter geldikce calisir
void uartkesmesi(void)
{
    uint32_t kesme = UARTIntStatus(UART0_BASE, true);
    UARTIntClear(UART0_BASE, kesme);

    while (UARTCharsAvail(UART0_BASE))
    {
        char c = (char)UARTCharGetNonBlocking(UART0_BASE);
        Karakter_Isle(c);
    }
}

// ================== ANA PROGRAM ==================
int main(void)
{
    int i;
    char yerel_metin[METIN_MAX + 1];

    // Islemci saati 40 MHz
    SysCtlClockSet(SYSCTL_SYSDIV_5 | SYSCTL_USE_PLL | SYSCTL_XTAL_16MHZ | SYSCTL_OSC_MAIN);

    // ---- LCD ----
    PortB_Baslat();
    LCD_Baslat();
    LCD_Git(1, 4);
    LCD_Yazi("00.00.00");

    // ---- Cevre birimlerine enerji ----
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER0);
    bekle_ms(1);

    // ---- UART0: PA0 = RX, PA1 = TX, 9600 8N1 ----
    GPIOPinConfigure(GPIO_PA0_U0RX);
    GPIOPinConfigure(GPIO_PA1_U0TX);
    GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);
    UARTConfigSetExpClk(UART0_BASE, SysCtlClockGet(), 9600,
                        UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE);
    UARTFIFODisable(UART0_BASE);    // Her karakterde ayri kesme gelsin
    UARTIntRegister(UART0_BASE, uartkesmesi);
    UARTIntEnable(UART0_BASE, UART_INT_RX | UART_INT_RT);

    // ---- Timer0A: 1 saniye periyodik ----
    TimerConfigure(TIMER0_BASE, TIMER_CFG_PERIODIC);
    TimerLoadSet(TIMER0_BASE, TIMER_A, SysCtlClockGet() - 1);
    TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    TimerIntRegister(TIMER0_BASE, TIMER_A, timerkesmesi);

    // ---- Kesmeleri baslat ----
    IntEnable(INT_TIMER0A);
    IntEnable(INT_UART0);
    IntMasterEnable();
    TimerEnable(TIMER0_BASE, TIMER_A);

    while (1)
    {
        // Saat degistiyse ust satiri guncelle
        if (saat_bayrak)
        {
            saat_bayrak = false;
            Saat_Yazdir();
        }

        // Yeni metin geldiyse alt satiri guncelle
        if (metin_bayrak)
        {
            IntMasterDisable();             // Kopyalarken yeni veri karismasin
            for (i = 0; i <= METIN_MAX; i++)
            {
                yerel_metin[i] = metin_hazir[i];
            }
            metin_bayrak = false;
            IntMasterEnable();

            Metin_Yazdir(yerel_metin);
        }
    }
}
