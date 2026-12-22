# Proje 6 – UART ile Bilgisayardan Saat ve Metin Gönderme (Saat Ödevi 3)

## Amaç

Bilgisayarda C# ile bir program yazmak.
Bu programdan Tiva'ya USB kablosu üzerinden saat ve yazı göndermek.
Tiva gelen saati LCD'nin 1. satırında çalıştırmak, gelen yazıyı 2. satırda ortalayarak göstermek.

## Neden yapıldı

| Sebep | Açıklama |
|---|---|
| Kart ile bilgisayarı konuşturmak | UART, mikrodenetleyicinin en yaygın haberleşme yolu |
| Veri protokolü kurmak | Gelen baytların saat mi yazı mı olduğunu anlamak için başlangıç ve bitiş işaretleri belirlendi |
| Kesmeyi kısa tutmak | LCD'ye yazmak yavaş (milisaniyeler). Kesmenin içinde yazılırsa o sırada gelen harfler kaçabilir. Bu yüzden kesme sadece bayrak kaldırır, LCD'ye ana döngü yazar |
| Bilgisayar tarafı | İlk kez hem kart hem PC tarafı birlikte yazıldı |

## Sistem

| Taraf | Program | Görevi |
|---|---|---|
| Bilgisayar | SharpDevelop C# (`SaatLCD`) | Port açar, saat ve yazı gönderir |
| Kablo | USB (kartın sanal COM portu) | UART0 verisini taşır |
| Tiva | CCS C (`main.c`) | Veriyi çözer, saati çalıştırır, LCD'ye yazar |

## Haberleşme protokolü

| Veri | Biçim | Örnek | Sonuç |
|---|---|---|---|
| Saat | `#` + 6 rakam (SSDDss) | `#143005` | Saat 14.30.05 olur |
| Metin | `*` + yazı + `$` | `*MERHABA$` | 2. satırda ortalı `MERHABA` |

UART ayarı: 9600 baud, 8 bit veri, parite yok, 1 stop biti (PA0 = RX, PA1 = TX).

## Tiva tarafı: gelen karakterin işlenmesi (durum makinesi)

| Durum | Bekleyen | Gelen karaktere göre |
|---|---|---|
| 0 | Başlangıç işareti | `#` → durum 1, `*` → durum 2, başka bir şey → yok sayılır |
| 1 | 6 rakam | Rakam değilse iptal. 6 rakam tamamlanınca saat geçerli mi bakılır (saat < 24, dk < 60, sn < 60), geçerliyse saat değişir |
| 2 | Yazı harfleri | `$` gelince yazı tamamlanır. 16 harften fazlası alınmaz |

Satır sonu karakterleri (`\r`, `\n`) her durumda yok sayılır.

## Kesme ve ana döngü iş bölümü

| Yer | Ne yapar |
|---|---|
| `timerkesmesi` (her 1 sn) | Saati 1 sn ilerletir, `saat_bayrak = true` |
| `uartkesmesi` (harf geldikçe) | Harfi `Karakter_Isle`'ye verir, gerekirse `saat_bayrak` veya `metin_bayrak` kaldırır |
| Ana döngü | Bayrak kalkmışsa LCD'ye yazar ve bayrağı indirir |

Ana döngü paylaşılan değişkenleri okurken kesmeleri çok kısa süre kapatır.
Böylece okuma sırasında kesme gelip değeri yarıda değiştiremez.

Yeni saat gelince Timer baştan başlatılır.
Böylece yeni saatin ilk saniyesi tam 1 saniye sürer.

## Bilgisayar tarafı (C# program)

| Eleman | Görevi |
|---|---|
| Port listesi + Yenile | Bilgisayardaki COM portlarını listeler |
| Baud kutusu | Varsayılan 9600 |
| Port Ac / Port Kapat | Seri portu açar, kapatır. Port kapalıyken gönder butonları kapalı |
| Metin kutusu | En fazla 16 harf (LCD satır genişliği) |
| Veri Gonder | `*` + yazı + `$` gönderir |
| Saat Gonder | Bilgisayarın o anki saatini `#SSDDss` olarak gönderir |
| Durum yazısı | Son yapılan işlemi gösterir |

LCD'de Türkçe harf olmadığı için program göndermeden önce `ç ğ ı ö ş ü` harflerini `c g i o s u` yapar.
Yazının içinde `$` varsa siler, çünkü `$` bitiş işareti.

## Ekran

| Satır | Görülen |
|---|---|
| 1 | `    14.30.05` (4. sütundan başlayan, çalışan saat) |
| 2 | Gelen yazı, ortalanmış. Eski yazıdan kalanlar boşlukla silinir |

## Dosyalar

| Dosya | Ne işe yarar |
|---|---|
| `tiva-ccs/main.c` | Tiva kodu |
| `tiva-ccs/` diğer dosyalar | CCS proje ve başlangıç dosyaları |
| `pc-arayuz-sharpdevelop/SaatLCD/SaatLCD.sln` | SharpDevelop çözüm dosyası (bunu açın) |
| `pc-arayuz-sharpdevelop/SaatLCD/SaatLCD/MainForm.cs` | Pencere ve butonların kodu |
| `pc-arayuz-sharpdevelop/SaatLCD/SaatLCD/Program.cs` | Programın başlangıç noktası |
