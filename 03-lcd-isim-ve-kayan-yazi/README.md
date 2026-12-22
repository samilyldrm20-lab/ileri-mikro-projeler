# Proje 3 – LCD'ye İsim, Numara ve Kayan Yazı (Ödev 1)

## Amaç

2x16 karakter LCD ekranı hiç hazır kütüphane kullanmadan, kendi yazdığım fonksiyonlarla sürmek.
Ekrana adımı ve numaramı ortalanmış olarak yazmak, sonra bir kelimeyi kaydırarak hareket ettirmek.

## Neden yapıldı

| Sebep | Açıklama |
|---|---|
| Harici bir modül sürmek | İlk kez kart dışındaki bir parçayla haberleşildi |
| 4-bit haberleşme | LCD 8 bit bekler ama sadece 4 veri kablosu kullanıldı. Her bayt iki parçada gönderilir. Böylece 4 pin tasarruf edilir |
| Komut / veri farkı | RS pini ile LCD'ye "bu bir komut" ya da "bu bir harf" denir |
| Bit maskeleme | Portun sadece istenen bitlerini değiştirip diğerlerini bozmamak (`&` ve `\|` ile) |

## Bağlantı

| LCD | Tiva | Görevi |
|---|---|---|
| RS | PB0 | 0 = komut, 1 = harf |
| E | PB1 | 1 → 0 darbesiyle LCD veriyi okur |
| D4–D7 | PB4–PB7 | 4 bitlik veri yolu |
| RW | GND | Sadece yazma yapılıyor |

## Yazılan fonksiyonlar

| Fonksiyon | Görevi |
|---|---|
| `PortB_Baslat` | Port B'ye saat verir, PB0, PB1, PB4–PB7'yi çıkış yapar (0xF3) |
| `LCD_Yarim` | 4 biti veri yoluna koyar, E pinine darbe verir |
| `LCD_Komut` | RS = 0 yapar, komutu iki yarım halinde gönderir |
| `LCD_Karakter` | RS = 1 yapar, harfi iki yarım halinde gönderir |
| `LCD_Baslat` | LCD'yi uyandırır, 4-bit 2 satır moduna alır |
| `LCD_Git` | İmleci istenen satır ve sütuna taşır |
| `LCD_Yazi` | Bir metni harf harf ekrana basar |
| `LCD_Temizle` | Ekranı siler |
| `bekle_ms` | Boş döngüyle yaklaşık milisaniye gecikme |

## Kullanılan LCD komutları

| Komut (HEX) | Anlamı |
|---|---|
| 0x30 (3 kez) | LCD'yi her durumda bilinen bir başlangıca getirir |
| 0x20 | 4-bit moda geç |
| 0x28 | 4-bit, 2 satır, 5x8 nokta harf |
| 0x0C | Ekran açık, imleç kapalı |
| 0x0E | Ekran açık, imleç açık |
| 0x06 | Her harften sonra imleç sağa geçsin |
| 0x01 | Ekranı temizle |
| 0x80 + sütun | 1. satıra git |
| 0xC0 + sütun | 2. satıra git |
| 0x18 | Tüm ekranı 1 kutu sola kaydır |
| 0x1C | Tüm ekranı 1 kutu sağa kaydır |

## Ekranda olanlar (sırayla)

| Adım | Ekran | Süre |
|---|---|---|
| 1 | 1. satır: `M.SAMIL YILDIRIM` (16 harf, tam dolu)<br>2. satır: `B240100374` 3. sütundan başlar (16 − 10 = 6 boşluk, 3 sol 3 sağ → ortalı) | 3 saniye, imleç yanıp söner |
| 2 | Ekran silinir, imleç kapanır | – |
| 3 | `bir kelime` 2. satırın 16. sütununa yazılır (ekranın hemen sağ dışı, görünmez) | – |
| 4 | Ekran 16 kez sola kaydırılır → yazı sağdan girer, sol kenara yerleşir | 16 × 0,2 sn |
| 5 | Yazı 6 kez sağa, 6 kez sola kayar (10 harf + 6 boş kutu = 16) | Sonsuz döngü, adım başı 0,25 sn |

## Neden yazı ekran dışına yazıldı?

LCD'nin her satırının hafızasında 40 kutu var ama ekranda 16'sı görünüyor.
Yazı 16. kutuya yazılınca hafızada var ama ekranda görünmüyor.
Ekran sola kaydırılınca yazı sağdan içeri "giriyormuş" gibi görünüyor.

## Dosyalar

| Dosya | Ne işe yarar |
|---|---|
| `tiva-ccs/main.c` | Asıl kod (tüm LCD fonksiyonları burada) |
| `tiva-ccs/tm4c123gh6pm_startup_ccs.c` | Başlangıç ve kesme tablosu (CCS'nin hazır dosyası) |
| `tiva-ccs/tm4c123gh6pm.cmd` | Bellek yerleşimi (CCS'nin hazır dosyası) |
| `tiva-ccs/.project`, `.cproject`, `.ccsproject` | CCS proje ayarları |
| `tiva-ccs/targetConfigs/` | Kartla bağlantı ayarı |
