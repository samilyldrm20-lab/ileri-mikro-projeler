#include <stdint.h>
#include "inc/tm4c123gh6pm.h"

#define LCD_RS   0x01  // PB0 pini (0 = Komut, 1 = Veri)
#define LCD_E    0x02  // PB1 pini (Etkinlestirme darbesi)
#define LCD_DATA 0xF0  // PB4, PB5, PB6, PB7 pinleri (4-bit veri hatti)

// 0. Bekleme Fonksiyonu
void bekle_ms(uint32_t x)
{
    uint32_t i;
    volatile uint32_t j; // Derleyicinin bos donguyu silmemesi icin volatile

    for (i = 0; i < x; i++) // 0'dan baslar, x'e esit olunca biter (x kez doner)
    {
        for (j = 0; j < 4000; j++) // Yaklasik 1 ms gecikme (garanti deger)
        {
            // Bos dongu: islemci burada sadece sayarak vakit gecirir
        }
    }
}

// 1. Kurye Fonksiyon
void LCD_Yarim(uint8_t veri)
{
    // 1. Adim: Porttaki eski verileri sil, sadece en sagdaki RS (0x01) bitini koru (0000 0001b)
    GPIO_PORTB_DATA_R = GPIO_PORTB_DATA_R & 0x01;

    // 2. Adim: Gelen verinin ust 4 bitini al (0xF0 = 1111 0000b) ve porttaki RS'in uzerine ekle (|)
    GPIO_PORTB_DATA_R = GPIO_PORTB_DATA_R | (veri & 0xF0);

    // 3. Adim: E (PB1) bacagini 1 yap (0x02 = 0000 0010b) ve 1 ms bekle
    GPIO_PORTB_DATA_R = GPIO_PORTB_DATA_R | 0x02;
    bekle_ms(1);

    // 4. Adim: Maskeyle (0xF1 = 1111 0001b) E bacagini 0 yap, veriyi ve RS'i koru
    GPIO_PORTB_DATA_R = GPIO_PORTB_DATA_R & 0xF1;
    bekle_ms(1);
}

// 2. Komut Fonksiyonu
void LCD_Komut(uint8_t komut)
{
    // Komut gonderilecegi icin en sagdaki RS bitini 0 yap (0xFE = 1111 1110b)
    GPIO_PORTB_DATA_R = GPIO_PORTB_DATA_R & 0xFE;

    LCD_Yarim(komut);        // Once ust 4 biti yolla
    LCD_Yarim(komut << 4);   // Sonra alt 4 biti sola kaydirip yolla
    bekle_ms(2);             // Komutun islenmesi icin 2 ms bekle
}

// 3. Karakter Fonksiyonu: RS=1 yapar, harfin 8 bitlik ASCII kodunu iki parca halinde gonderir
void LCD_Karakter(char karakter)
{
    // Harf (veri) gonderilecegi icin en sagdaki RS (PB0) bitini 1 yap (0x01 = 0000 0001b)
    GPIO_PORTB_DATA_R = GPIO_PORTB_DATA_R | 0x01;

    LCD_Yarim(karakter);        // Once harfin ust 4 bitini yolla
    LCD_Yarim(karakter << 4);   // Sonra harfin alt 4 bitini sola kaydirip yolla
    bekle_ms(2);                // Harfin ekrana basilmasi icin 2 ms bekle
}

// 4. Temizleme Fonksiyonu: 0x01 komutu ile ekrani siler ve imleci basa alir
void LCD_Temizle(void)
{
    LCD_Komut(0x01); // Ekrani temizleme komutunu gonder (0x01 = 0000 0001b)
    bekle_ms(2);     // Silme isleminin tamamlanmasi icin 2 ms bekle
}

// 5. Baslatma Fonksiyonu: LCD'yi uyandirir ve 4-bit, 2 satir moduna ayarlar
void LCD_Baslat(void)
{
    bekle_ms(20); // Enerji verildikten sonra en az 15 ms bekle (garanti olsun diye 20 ms)

    // Ilk gonderilecek 0x30 ve 0x20 birer komut oldugu icin RS (PB0) pinini 0 yap (0xFE = 1111 1110b)
    GPIO_PORTB_DATA_R = GPIO_PORTB_DATA_R & 0xFE;

    // Adim 2: 3 kez 0x30 gonder (Yalnizca ust 4 bit gonderilir, aralarda 5 ms beklenir)
    LCD_Yarim(0x30);
    bekle_ms(5);
    LCD_Yarim(0x30);
    bekle_ms(5);
    LCD_Yarim(0x30);
    bekle_ms(5);

    // Adim 3: 0x20 gondererek LCD'yi 4-bit calisma moduna gecir
    LCD_Yarim(0x20);
    bekle_ms(3);

    // Artik 4-bit modundayiz! Komutlar iki parca halinde (LCD_Komut ile) gonderilir:
    LCD_Komut(0x28); // 4-bit mod, 2 satir, 5x8 nokta karakter boyutu
    LCD_Komut(0x0C); // Ekran acik, imlec kapali
    LCD_Komut(0x06); // Her harf yazildiktan sonra imlec saga kaysin
    LCD_Temizle();   // 0x01 gondererek ekrani temizle ve 2 ms bekle
}

// 6. Konum Fonksiyonu: Imleci istenen satir (1 veya 2) ve sutuna (0-15) tasir
void LCD_Git(uint8_t satir, uint8_t sutun)
{
    if (satir == 1)
    {
        LCD_Komut(0x80 + sutun); // 1. satirin baslangic adresi (0x80) + sutun sayisi
    }
    else if (satir == 2)
    {
        LCD_Komut(0xC0 + sutun); // 2. satirin baslangic adresi (0xC0) + sutun sayisi
    }
    else
    {
        return; // 1 veya 2 disinda hatali bir satir girilirse islem yapmadan geri don
    }
}

// 7. Yazi Fonksiyonu: Metnin sonundaki 0'i gorene kadar harfleri tek tek ekrana basar
void LCD_Yazi(const char *s)
{
    uint32_t i;

    // i=0'dan basla; s[i] kutusunun icindeki deger 0 olmadigi surece devam et; i'yi 1 artir
    for (i = 0; s[i] != 0; i++)
    {
        LCD_Karakter(s[i]); // Siradaki harfi gonder (LCD imleci otomatik 1 saga kaydirir)
    }
}

// 8. Port Kurulum Fonksiyonu: B portuna enerji verir ve PB0, PB1, PB4-PB7 pinlerini acar
void PortB_Baslat(void)
{
    // 1. Adim: B portunun saat sinyalini (enerjisini) ac (Sagdan 2. bit: 0000 0010b = 0x02)
    SYSCTL_RCGCGPIO_R = SYSCTL_RCGCGPIO_R | 0x02;
    bekle_ms(1); // Port elektriginin oturmasi icin 1 ms bekle

    // 2. Adim: PB7-PB4 ve PB1-PB0 pinlerini cikis (1) yap (1111 0011b = 0xF3)
    GPIO_PORTB_DIR_R = GPIO_PORTB_DIR_R | 0xF3;

    // 3. Adim: Ayni pinlerin dijital (1) calismasini aktif et (1111 0011b = 0xF3)
    GPIO_PORTB_DEN_R = GPIO_PORTB_DEN_R | 0xF3;
}

int main(void)
{
    uint32_t i;

    // 1. Donanimi ve LCD'yi baslat
    PortB_Baslat();
    LCD_Baslat();

    // 2. Imleci ac (Gorev 3 sarti: 0x0E komutu)
    LCD_Komut(0x0E);

    // 3. Ilk satir: 16 harflik ismi 0. sutundan baslatarak tam ortala
    LCD_Git(1, 0);
    LCD_Yazi("M.SAMIL YILDIRIM");

    // 4. Ikinci satir: 10 haneli numarayi 3. sutundan baslatarak tam ortala
    LCD_Git(2, 3);
    LCD_Yazi("B240100374");

    // 5. Ekranda 3 saniye (3000 ms) beklet
    bekle_ms(3000);

    // 6. Imleci kapat (Gorev 3 sarti: 0x0C komutu) ve ekrani temizle
    LCD_Komut(0x0C);
    LCD_Temizle();

    // 7. "bir kelime" metnini ekranin hemen sag disindaki 16. sutuna (hiclik noktasina) yaz
    LCD_Git(2, 16);
    LCD_Yazi("bir kelime");

    // 8. Giris Efekti: 'b' harfi 16. sutundan 0. sutuna (2,0) gelene kadar 16 adim SOLA kaydir
    for (i = 0; i < 16; i++)
    {
        LCD_Komut(0x18); // 1 kutu sola cek
        bekle_ms(200);   // Kayma hizi (0.2 saniye)
    }

    // 9. Sonsuz Dongu: 'b' harfi (2,0)'a ulasti. Simdi ekran icinde saga-sola gidip gelsin
    while (1)
    {
        // Sagda kalan 6 bos kutu kadar SAGA kaydir (Yazi sag kenara yaslanir)
        for (i = 0; i < 6; i++)
        {
            LCD_Komut(0x1C); // 1 kutu saga it (0x1C komutu)
            bekle_ms(250);
        }

        // Tekrar (2,0) noktasina donmesi icin 6 kutu SOLA kaydir (Yazi sol kenara yaslanir)
        for (i = 0; i < 6; i++)
        {
            LCD_Komut(0x18); // 1 kutu sola it (0x18 komutu)
            bekle_ms(250);
        }
    }
}
