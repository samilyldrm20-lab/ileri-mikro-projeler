# Proje 2 – Üç Renkli LED (TivaWare Kütüphanesi ile)

## Amaç

Karttaki kırmızı, mavi ve yeşil LED'i sırayla yakıp söndürmek.
Bu sefer yazmaçlara elle değer yazmak yerine TI'ın TivaWare kütüphanesini kullanmak.

## Neden yapıldı

| Sebep | Açıklama |
|---|---|
| Kütüphaneyi öğrenmek | 1. projede yazmaç numaraları ezberlenmek zorundaydı. Kütüphane fonksiyonları ne yaptığını adıyla söylüyor |
| İşlemci saatini ayarlamak | İlk kez işlemci 40 MHz'e çıkarıldı |
| Zamanlama | LED'lerin görünür hızda yanıp sönmesi için gecikme kullanıldı |

## Ne yapıldı (adım adım)

| Adım | Fonksiyon | Açıklama |
|---|---|---|
| 1 | `SysCtlClockSet(...)` | 16 MHz kristal + PLL (400 MHz) → 2'ye ve 5'e bölünerek 40 MHz işlemci saati |
| 2 | `SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF)` | Port F'ye saat verildi |
| 3 | `GPIOPinTypeGPIOOutput(..., PIN_1 \| PIN_2 \| PIN_3)` | Üç LED pini çıkış yapıldı |
| 4 | `GPIOPinWrite(..., PIN_1, PIN_1)` | Kırmızı LED yandı |
| 5 | `SysCtlDelay(10000000)` | Bekleme |
| 6 | `GPIOPinWrite(..., 2, 0)` | Kırmızı LED söndü |
| 7 | Aynısı PF2 ve PF3 için | Mavi, sonra yeşil |
| 8 | `while(1)` | Döngü baştan başlar |

## Gecikme hesabı

| Değer | Hesap |
|---|---|
| `SysCtlDelay` 1 turu | 3 saat çevrimi |
| 10.000.000 tur | 30.000.000 çevrim |
| 40 MHz'de süre | 30.000.000 / 40.000.000 = 0,75 saniye |

## Sonuç

| Sıra | Kartta görülen | Süre |
|---|---|---|
| 1 | Kırmızı yanar | 0,75 sn |
| 2 | Hepsi sönük | 0,75 sn |
| 3 | Mavi yanar | 0,75 sn |
| 4 | Hepsi sönük | 0,75 sn |
| 5 | Yeşil yanar | 0,75 sn |
| 6 | Hepsi sönük, başa dön | 0,75 sn |

## Dosyalar

| Dosya | Ne işe yarar |
|---|---|
| `tiva-ccs/main.c` | Asıl kod |
| `tiva-ccs/tm4c123gh6pm_startup_ccs.c` | Başlangıç ve kesme tablosu (CCS'nin hazır dosyası) |
| `tiva-ccs/tm4c123gh6pm.cmd` | Bellek yerleşimi (CCS'nin hazır dosyası) |
| `tiva-ccs/.project`, `.cproject`, `.ccsproject` | CCS proje ayarları (TivaWare yolu burada) |
| `tiva-ccs/targetConfigs/` | Kartla bağlantı ayarı |
