# EEM 431 İleri Mikroişlemciler – Proje Arşivi

**Hazırlayan:** Mehmet Şamil Yıldırım
**Ders:** EEM 431 İleri Mikroişlemciler – Sakarya Üniversitesi Elektrik-Elektronik Mühendisliği

Bu depoda dönem boyunca Tiva C LaunchPad kartıyla yaptığım projeler var.
Projeler basitten zora doğru sıralı.
Her proje bir öncekinin üstüne yeni bir konu ekliyor.

---

## Kullanılan donanım ve yazılım

| Ne | Ayrıntı |
|---|---|
| Kart | Texas Instruments Tiva C LaunchPad (TM4C123GH6PM, ARM Cortex-M4F) |
| Ekran | 2x16 karakter LCD (HD44780 uyumlu), 4-bit modda |
| Mikrodenetleyici yazılımı | Code Composer Studio (CCS), C dili |
| Kütüphane | TivaWare C Series 2.2.0.295 (driverlib) |
| Bilgisayar arayüzü | SharpDevelop, C# Windows Forms |
| Bağlantı | USB kablosu (programlama + sanal COM port üzerinden UART) |

---

## Projeler

| No | Klasör | Ne yapıyor | Öğrenilen konu |
|---|---|---|---|
| 1 | [01-led-yakma](01-led-yakma) | Karttaki yeşil LED'i yakar | Yazmaç (register) seviyesinde GPIO çıkışı |
| 2 | [02-uc-renkli-led](02-uc-renkli-led) | Kırmızı, mavi, yeşil LED'i sırayla yakıp söndürür | TivaWare kütüphanesi, saat (clock) ayarı, gecikme |
| 3 | [03-lcd-isim-ve-kayan-yazi](03-lcd-isim-ve-kayan-yazi) | LCD'ye ad ve numara yazar, sonra kayan yazı yapar | LCD sürme, 4-bit haberleşme, LCD komutları |
| 4 | [04-butonla-yanip-sonme-hizi](04-butonla-yanip-sonme-hizi) | Butonlarla LED'in yanıp sönme hızını değiştirir | GPIO giriş, pull-up, buton arkı (debounce), PF0 kilidi |
| 5 | [05-timer-kesmeli-dijital-saat](05-timer-kesmeli-dijital-saat) | LCD'de çalışan dijital saat, butonla ayar | Timer kesmesi, GPIO kesmesi |
| 6 | [06-uart-ile-saat-ve-metin](06-uart-ile-saat-ve-metin) | Bilgisayardaki C# programından saat ve yazı gönderilir | UART haberleşmesi, veri protokolü, C# seri port |
| 7 | [07-adc-sicaklik-sensoru](07-adc-sicaklik-sensoru) | Dahili sıcaklık sensörünü okur, LCD'de ve bilgisayarda gösterir | ADC, iki yönlü UART |

Her klasörün içinde ayrı bir `README.md` var.
Orada projenin amacı, ne yapıldığı ve neden öyle yapıldığı anlatılıyor.

---

## Klasör yapısı

| Klasör | İçindekiler |
|---|---|
| `0X-proje-adi/README.md` | Projenin açıklaması |
| `0X-proje-adi/tiva-ccs/` | Tiva kartına yüklenen CCS projesi (`main.c` asıl kod) |
| `0X-proje-adi/pc-arayuz-sharpdevelop/` | Bilgisayar programı (sadece 6. ve 7. projede) |

Derleme çıktıları (`Debug`, `bin`, `obj`) yüklenmedi.
Bunlar derleme sırasında yeniden oluşuyor.

---

## Ortak bağlantılar

### LaunchPad üzerindeki LED ve butonlar

| Pin | Bağlı olan | Not |
|---|---|---|
| PF1 | Kırmızı LED | 1 = yanar |
| PF2 | Mavi LED | 1 = yanar |
| PF3 | Yeşil LED | 1 = yanar |
| PF4 | SW1 butonu | Basınca 0 okunur (pull-up gerekli) |
| PF0 | SW2 butonu | Basınca 0 okunur, pin kilitli gelir (önce kilit açılmalı) |

### LCD bağlantısı (3, 5, 6, 7. projeler)

| LCD pini | Tiva pini | Görevi |
|---|---|---|
| RS | PB0 | 0 = komut, 1 = karakter |
| E | PB1 | Veriyi okuması için darbe |
| D4 | PB4 | Veri biti |
| D5 | PB5 | Veri biti |
| D6 | PB6 | Veri biti |
| D7 | PB7 | Veri biti |
| RW | GND | Kod LCD'den hiç okuma yapmıyor, sadece yazıyor |

---

## Projeleri açmak için

| Program | Adımlar |
|---|---|
| CCS | File → Import → CCS Projects → `tiva-ccs` klasörünü seç |
| SharpDevelop | `pc-arayuz-sharpdevelop` içindeki `.sln` dosyasını aç |

CCS projeleri TivaWare'in `C:\ti\TivaWare_C_Series-2.2.0.295` klasöründe kurulu olduğunu varsayar.

---

## Not

Projeler çalışırken çekilmiş fotoğraf eklenemedi.
LCD modülü sonradan arızalandığı için yeniden çalıştırıp görüntü alınamadı.
Bunun yerine her projede bağlantılar ve ekranda ne göründüğü tablolarla anlatıldı.
