# Proje 1 – LED Yakma (Yazmaç Seviyesinde)

## Amaç

Tiva kartında ilk program.
Karttaki yeşil LED'i, hiç kütüphane kullanmadan, doğrudan yazmaçlara değer yazarak yakmak.

## Neden yapıldı

Bir pini çıkış yapıp LED yakmak, mikrodenetleyicide her şeyin temeli.
Kütüphane kullanmadan yapınca, arka planda hangi yazmacın ne işe yaradığı görülüyor:

| Yazmaç | Görevi |
|---|---|
| `SYSCTL_RCGCGPIO_R` | Porta saat sinyali (enerji) verir. Verilmezse port hiç çalışmaz |
| `GPIO_PORTF_DIR_R` | Pinin giriş mi çıkış mı olduğunu seçer (1 = çıkış) |
| `GPIO_PORTF_DEN_R` | Pinin dijital olarak kullanılmasını açar |
| `GPIO_PORTF_DATA_R` | Pine 1 ya da 0 yazar |

## Ne yapıldı (adım adım)

| Adım | Kod | Açıklama |
|---|---|---|
| 1 | `SYSCTL_RCGCGPIO_R = 0x20` | Port F'ye saat verildi (5. bit = Port F) |
| 2 | `delay = SYSCTL_RCGCGPIO_R` | Portun açılması için kısa bekleme (yazmacı geri okuyarak) |
| 3 | `GPIO_PORTF_DIR_R = 0x0E` | PF1, PF2, PF3 çıkış yapıldı (0x0E = 0000 1110) |
| 4 | `GPIO_PORTF_DEN_R = 0x0E` | Aynı pinler dijital olarak açıldı |
| 5 | `GPIO_PORTF_DATA_R = 0x08` | Sadece PF3'e 1 yazıldı → yeşil LED yandı |
| 6 | `while(1) {}` | Program burada bekler, LED yanık kalır |

## Sonuç

| Durum | Ekranda / kartta görülen |
|---|---|
| Kart çalışınca | Yeşil LED sürekli yanar |

## Dosyalar

| Dosya | Ne işe yarar |
|---|---|
| `tiva-ccs/main.c` | Asıl kod |
| `tiva-ccs/tm4c123gh6pm_startup_ccs.c` | Başlangıç ve kesme tablosu (CCS'nin hazır dosyası) |
| `tiva-ccs/tm4c123gh6pm.cmd` | Bellek yerleşimi (CCS'nin hazır dosyası) |
| `tiva-ccs/.project`, `.cproject`, `.ccsproject` | CCS proje ayarları |
| `tiva-ccs/targetConfigs/` | Kartla bağlantı ayarı |
