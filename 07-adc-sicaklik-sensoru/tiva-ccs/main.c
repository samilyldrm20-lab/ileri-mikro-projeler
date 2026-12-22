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
#include "driverlib/adc.h"              // [YENI] ADC fonksiyonlari


#define GPIO_PORTB_DATA_R       (*((volatile uint32_t *)0x400053FC))
#define GPIO_PORTB_DIR_R        (*((volatile uint32_t *)0x40005400))
#define GPIO_PORTB_DEN_R        (*((volatile uint32_t *)0x4000551C))
#define SYSCTL_RCGCGPIO_R       (*((volatile uint32_t *)0x400FE608))


// Bilgisayardan Tiva'ya:
//   Saat verisi : #SSDDss      ornek: #143005  -> 14.30.05 (6 rakam, sabit)
//   Metin verisi: *metin$      ornek: *MERHABA$
// Tiva'dan bilgisayara: [YENI]
//   ADC degeri  : 4 rakam ve satir sonu, saniyede bir
#define SAAT_BASLA   '#'
#define METIN_BASLA  '*'
#define METIN_BITIS  '$'


// sutun 0-10  : metin (11 karakter)
// sutun 11    : bos (metin ile sayi birbirine yapismasin)
// sutun 12-15 : ADC degeri (4 basamak)
#define METIN_MAX    11         // daha uzun metin gelirse fazlasi alinmaz
#define ADC_SUTUN    12         // sag alt kose


volatile int sn = 0, dk = 0, sa = 0;


volatile int  durum = 0;              // 0: isaret bekle, 1: saat aliniyor, 2: metin aliniyor
int  saat_tampon[6];                  // gelen 6 rakam
int  saat_sayac = 0;
char metin_tampon[METIN_MAX + 1];     // gelmekte olan metin
int  metin_sayac = 0;
volatile char metin_hazir[METIN_MAX + 1]; // tamamlanmis metin (ana donguye gider)


volatile bool saat_bayrak  = false;   // "saati ekrana yeniden bas"
volatile bool metin_bayrak = false;   // "yeni metin geldi, ekrana bas"
volatile bool adc_bayrak   = true;    // [YENI] "ADC'yi oku ve goster" (acilista hemen bir kez)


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


void PortB_Baslat(void)
{
    SYSCTL_RCGCGPIO_R = SYSCTL_RCGCGPIO_R | 0x02;
    bekle_ms(5);
    GPIO_PORTB_DIR_R = GPIO_PORTB_DIR_R | 0xF3;
    GPIO_PORTB_DEN_R = GPIO_PORTB_DEN_R | 0xF3;
}


// Hocanin ders ornegi: ADC0, SS1, 4 adim, yazilimla tetikleme
void ADC_Baslat(void)
{
    SysCtlPeripheralEnable(SYSCTL_PERIPH_ADC0);            // ADC0'a enerji ver
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_ADC0))     // Hazir olana kadar bekle
    {
    }

    // Her sonuc 64 olcumun ortalamasi olsun (sayi ziplamasin)
    ADCHardwareOversampleConfigure(ADC0_BASE, 64);

    ADCSequenceDisable(ADC0_BASE, 1);                      // Ayar yaparken SS1 kapali dursun
    ADCSequenceConfigure(ADC0_BASE, 1, ADC_TRIGGER_PROCESSOR, 0);  // Olcumu yazilim baslatacak

    // SS1'in 4 adimi da dahili sicaklik sensorunu (TS) okur
    ADCSequenceStepConfigure(ADC0_BASE, 1, 0, ADC_CTL_TS);
    ADCSequenceStepConfigure(ADC0_BASE, 1, 1, ADC_CTL_TS);
    ADCSequenceStepConfigure(ADC0_BASE, 1, 2, ADC_CTL_TS);
    // Son adim: IE = bitince haber ver, END = dizi burada bitiyor
    ADCSequenceStepConfigure(ADC0_BASE, 1, 3, ADC_CTL_TS | ADC_CTL_IE | ADC_CTL_END);

    ADCSequenceEnable(ADC0_BASE, 1);                       // SS1'i ac
}

// Bir olcum yapar, 0 ile 4095 arasi bir sayi verir
uint32_t ADC_Oku(void)
{
    uint32_t sonuc[4];

    ADCIntClear(ADC0_BASE, 1);                     // "Bitti" bayragini indir
    ADCProcessorTrigger(ADC0_BASE, 1);             // Olcumu baslat
    while (!ADCIntStatus(ADC0_BASE, 1, false))     // Bitene kadar bekle
    {
    }
    ADCSequenceDataGet(ADC0_BASE, 1, sonuc);       // 4 sonucu al

    // 4 sonucun ortalamasi (+2: yuvarlama icin)
    return (sonuc[0] + sonuc[1] + sonuc[2] + sonuc[3] + 2) / 4;
}


void UART_Yazi(const char *s)
{
    uint32_t i;

    for (i = 0; s[i] != 0; i++)
    {
        UARTCharPut(UART0_BASE, s[i]);
    }
}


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

// Alt satir SOL: gelen metin sola yapisik yazilir [YENI: artik ortalamiyor]
void Metin_Yazdir(const char *s)
{
    int i = 0;

    LCD_Git(2, 0);                          // 2. satirin en solu

    // 1. Metni yaz
    while (s[i] != 0 && i < METIN_MAX)
    {
        LCD_Karakter(s[i]);
        i++;
    }

    // 2. Kalan yerlere bosluk yaz (eski metinden kalanlari siler)
    while (i < METIN_MAX)
    {
        LCD_Karakter(' ');
        i++;
    }
}

// Alt satir SAG: ADC'yi oku, LCD'ye yaz, bilgisayara gonder [YENI]
void ADC_Goster(void)
{
    uint32_t deger;
    char yazi[5];

    // 1. Oku
    deger = ADC_Oku();

    // 2. Sayiyi 4 rakama ayir. Ornek: 987 -> "0987"
    yazi[0] = (deger / 1000) % 10 + '0';    // binler
    yazi[1] = (deger / 100) % 10 + '0';     // yuzler
    yazi[2] = (deger / 10) % 10 + '0';      // onlar
    yazi[3] = deger % 10 + '0';             // birler
    yazi[4] = 0;                            // yazi burada bitti

    // 3. LCD'nin sag alt kosesine yaz
    LCD_Git(2, ADC_SUTUN);
    LCD_Yazi(yazi);

    // 4. Bilgisayara gonder (satir sonu = "sayi bitti")
    UART_Yazi(yazi);
    UART_Yazi("\n");
}


void Karakter_Isle(char c)
{
    int i;

    // C# WriteLine satir sonu ekler, onlari yok say
    if (c == '\r' || c == '\n')
    {
        return;
    }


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


                TimerDisable(TIMER0_BASE, TIMER_A);
                TimerLoadSet(TIMER0_BASE, TIMER_A, SysCtlClockGet() - 1);
                TimerEnable(TIMER0_BASE, TIMER_A);

                saat_bayrak = true;
            }
            durum = 0;
        }
    }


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

    }
}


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
    adc_bayrak = true;
}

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

    // ---- ADC ---- [YENI]
    ADC_Baslat();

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

        // Yeni metin geldiyse alt satirin solunu guncelle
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

        // Saniye dolduysa ADC'yi oku ve goster [YENI]
        if (adc_bayrak)
        {
            adc_bayrak = false;
            ADC_Goster();
        }
    }
}
