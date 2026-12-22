#include <stdint.h>
#include "inc/tm4c123gh6pm.h"

volatile uint32_t sure_ms = 500; // Baslangicta 500 ms yanik, 500 ms sonuk

void bekle_ms(uint32_t ms)
{
    uint32_t i;
    volatile uint32_t j;

    for (i = 0; i < ms; i++)
    {
        for (j = 0; j < 4000; j++)
        {
            // Yaklasik 1 ms gecikme
        }
    }
}

void PortF_Baslat(void)
{
    // 1. Port F'ye enerji (saat sinyali) ver (Port F = 5. bit = 0x20)
    SYSCTL_RCGCGPIO_R = SYSCTL_RCGCGPIO_R | 0x20;
    bekle_ms(1); // Portun uyanmasi icin bekle

    // 2. PF0 (SW2) pininin kilidini ac
    GPIO_PORTF_LOCK_R = 0x4C4F434B;
    GPIO_PORTF_CR_R = GPIO_PORTF_CR_R | 0x01;

    // 3. PF1 (Kirmizi LED = 0x02) cikis yap (PF0 ve PF4 zaten 0 yani giris baslar)
    GPIO_PORTF_DIR_R = GPIO_PORTF_DIR_R | 0x02;

    // 4. PF4 (SW1) ve PF0 (SW2) icin ic pull-up direnclerini ac (0x11)
    GPIO_PORTF_PUR_R = GPIO_PORTF_PUR_R | 0x11;

    // 5. PF4, PF1 ve PF0 pinlerinin dijital calismasini aktif et (0x13)
    GPIO_PORTF_DEN_R = GPIO_PORTF_DEN_R | 0x13;
}

void Sure_Artir(void)
{
    if (sure_ms < 2000) // 2000'den kucukse artir (en fazla 2000 olur)
    {
        sure_ms = sure_ms + 100;
    }
}

void Sure_Azalt(void)
{
    if (sure_ms > 100) // 100'den buyukse azalt (en az 100 olur)
    {
        sure_ms = sure_ms - 100;
    }
}


void Butonlari_Kontrol_Et(void)
{
    // SW1 (PF4 = 0x10) basili mi kontrol et (basilinca 0 okunur)
    if ((GPIO_PORTF_DATA_R & 0x10) == 0)
    {
        bekle_ms(20); // Ilk basistaki arki (bounce) onlemek icin 20 ms bekle
        Sure_Artir(); // Sureyi 100 ms artir (sinir kontrolu fonksiyonun icinde)

        // Parmak SW1 butonundan cekilene kadar (PF4 tekrar 1 olana kadar) bekle
        while ((GPIO_PORTF_DATA_R & 0x10) == 0)
        {
            bekle_ms(20); // Birakirken olusacak arki da onler
        }
    }

    // SW2 (PF0 = 0x01) basili mi kontrol et (basilinca 0 okunur)
    if ((GPIO_PORTF_DATA_R & 0x01) == 0)
    {
        bekle_ms(20); // Ilk basistaki arki (bounce) onlemek icin 20 ms bekle
        Sure_Azalt(); // Sureyi 100 ms azalt (sinir kontrolu fonksiyonun icinde)

        // Parmak SW2 butonundan cekilene kadar (PF0 tekrar 1 olana kadar) bekle
        while ((GPIO_PORTF_DATA_R & 0x01) == 0)
        {
            bekle_ms(20); // Birakirken olusacak arki da onler
        }
    }
}

void Bekle_ve_Dinle(void)
{
    uint32_t i;

    // Toplam sureyi 10 ms'lik parcalara bol (sure_ms degisirse sinir otomatik guncellenir)
    for (i = 0; i < (sure_ms / 10); i++)
    {
        bekle_ms(10);           // 10 ms bekle
        Butonlari_Kontrol_Et(); // Bu 10 ms icinde butona basildi mi kontrol et
    }
}

int main(void)
{
    PortF_Baslat(); // Port F donanim ayarlarini yap

    while (1)
    {
        // PF1 (Kirmizi LED = 0x02) yak
        GPIO_PORTF_DATA_R = GPIO_PORTF_DATA_R | 0x02;
        Bekle_ve_Dinle();

        // PF1 (Kirmizi LED) sondur (Sadece 1. biti 0 yap: 1111 1101 = 0xFD)
        GPIO_PORTF_DATA_R = GPIO_PORTF_DATA_R & 0xFD;
        Bekle_ve_Dinle();
    }
}
