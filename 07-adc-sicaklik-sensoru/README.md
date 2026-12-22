# Proje 7 – ADC ile Dahili Sıcaklık Sensörü Okuma (Saat Ödevi 4)

## Amaç

6. projedeki saat ve metin sistemine ADC eklemek.
Tiva'nın içindeki sıcaklık sensörünü her saniye okumak.
Okunan değeri hem LCD'nin sağ alt köşesinde göstermek, hem de UART ile bilgisayara gönderip C# programında göstermek.

## Neden yapıldı

| Sebep | Açıklama |
|---|---|
| Analog değer okumak | Önceki projelerde sadece 0 ve 1 vardı. ADC ile gerilim bir sayıya çevrildi |
| İki yönlü UART | 6. projede veri sadece PC → Tiva gidiyordu. Burada Tiva → PC yönü de eklendi |
| Gürültüyü azaltmak | Tek ölçüm sayısı zıplar. Donanımda 64 ölçüm ortalaması + 4 sonucun ortalaması alındı |
| Sensör için ek parça gerekmemesi | Dahili sensör kullanıldığı için devreye bir şey eklenmedi |

## 6. projeye göre değişenler

| Ne | 6. proje | 7. proje |
|---|---|---|
| ADC | Yok | Her saniye dahili sıcaklık sensörü okunuyor |
| UART yönü | Sadece PC → Tiva | İki yönlü |
| 2. satırdaki yazı | 16 harf, ortalı | En fazla 11 harf, sola yaslı |
| 2. satırın sağı | – | 4 basamaklı ADC değeri (sütun 12–15) |
| C# pencere | Saat ve metin | + büyük yazıyla ADC değeri |

## ADC ayarı (`ADC_Baslat`)

| Ayar | Değer | Neden |
|---|---|---|
| Birim | ADC0 | – |
| Örnekleme dizisi | SS1 (4 adım) | 4 ölçüm alıp ortalamak için |
| Tetikleme | Yazılımla (`ADC_TRIGGER_PROCESSOR`) | Ölçüm sadece istenince yapılır (her saniye) |
| Kanal | Dahili sıcaklık sensörü (`ADC_CTL_TS`) | 4 adımın hepsi bu sensörü okur |
| Son adım | `ADC_CTL_IE \| ADC_CTL_END` | Dizi burada biter, bitince haber verir |
| Donanım ortalaması | 64 | Değer daha kararlı olur |

## Ölçüm akışı (her saniye)

| Adım | Nerede | Ne olur |
|---|---|---|
| 1 | `timerkesmesi` | `adc_bayrak = true` |
| 2 | Ana döngü | Bayrağı görür, `ADC_Goster` çağrılır |
| 3 | `ADC_Oku` | Ölçüm başlatılır, bitmesi beklenir, 4 sonucun ortalaması alınır (0–4095) |
| 4 | `ADC_Goster` | Sayı 4 rakama ayrılır (örnek 987 → `0987`) |
| 5 | LCD | 2. satır, 12. sütuna yazılır |
| 6 | UART | `0987` + satır sonu bilgisayara gönderilir |

## Haberleşme

| Yön | Biçim | Örnek |
|---|---|---|
| PC → Tiva (saat) | `#SSDDss` | `#143005` |
| PC → Tiva (metin) | `*yazı$` | `*MERHABA$` |
| Tiva → PC (ADC) | 4 rakam + satır sonu, saniyede bir | `1834` |

## Bilgisayar tarafı (C# program)

6. projedeki programa şunlar eklendi:

| Eklenen | Görevi |
|---|---|
| `lblAdc` etiketi | Sağ altta büyük yazıyla ADC değeri. Port kapalıyken `----` |
| `DataReceived` olayı | Tiva'dan veri gelince kendiliğinden çalışır, bir satır okur |
| `BeginInvoke` | Seri port verisi ayrı bir iş parçacığında gelir. Pencereyi sadece ana iş parçacığı değiştirebildiği için değer ona gönderilir |
| Uzunluk kontrolü | Sadece tam 4 rakam geldiyse gösterilir, yarım veri atlanır |

## Ekran

| Yer | Görülen |
|---|---|
| 1. satır | `    14.30.05` (çalışan saat) |
| 2. satır sol (0–10) | Gelen yazı, en fazla 11 harf |
| 2. satır sütun 11 | Boş (yazı ile sayı yapışmasın) |
| 2. satır sağ (12–15) | ADC değeri, örnek `1834` |

## Not: değer neden derece değil?

LCD'de ve programda görülen sayı sensörün ham ADC değeri (0–4095).
Derece Celsius'a çevrilmedi.
Çevirmek için ders notundaki formül:

Sıcaklık (°C) = 147,5 − (75 × 3,3 × ADC) / 4096

Sıcaklık arttıkça ADC değeri azalır.

## Dosyalar

| Dosya | Ne işe yarar |
|---|---|
| `tiva-ccs/main.c` | Tiva kodu (yeni kısımlar `[YENI]` ile işaretli) |
| `tiva-ccs/` diğer dosyalar | CCS proje ve başlangıç dosyaları |
| `pc-arayuz-sharpdevelop/odev4sharp/odev4sharp.sln` | SharpDevelop çözüm dosyası (bunu açın) |
| `pc-arayuz-sharpdevelop/odev4sharp/odev4sharp/MainForm.cs` | Pencere, butonlar ve ADC gösterimi |
| `pc-arayuz-sharpdevelop/odev4sharp/odev4sharp/Program.cs` | Programın başlangıç noktası |
