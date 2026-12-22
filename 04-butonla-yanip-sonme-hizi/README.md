# Proje 4 – Butonla LED Yanıp Sönme Hızı Ayarı (Ödev 2)

## Amaç

Kırmızı LED'i yanıp söndürmek.
Karttaki iki butonla yanıp sönme süresini artırıp azaltmak.

## Neden yapıldı

| Sebep | Açıklama |
|---|---|
| Giriş okumak | Önceki projelerde pinler sadece çıkıştı. İlk kez pinden bilgi okundu |
| Pull-up direnci | Buton basılı değilken pin boşta kalmasın diye içerideki pull-up açıldı. Bu yüzden basınca 0, bırakınca 1 okunur |
| PF0 kilidi | SW2'nin bağlı olduğu PF0 özel bir pin, kilitli gelir. Kullanmak için önce kilit açıldı |
| Buton arkı (debounce) | Mekanik buton basılınca birkaç ms titreşir, tek basış birden fazla sayılabilir. 20 ms beklenerek bu önlendi |
| Beklerken dinlemek | Uzun bir gecikmenin içinde butona basılırsa kaçmasın diye bekleme küçük parçalara bölündü |

## Bağlantı (kartın kendi parçaları)

| Pin | Parça | Ayar |
|---|---|---|
| PF1 | Kırmızı LED | Çıkış |
| PF4 | SW1 | Giriş, pull-up |
| PF0 | SW2 | Giriş, pull-up, kilit açıldı |

## Ne yapıldı

| Parça | Açıklama |
|---|---|
| `PortF_Baslat` | Port F'ye saat verir, PF0 kilidini açar (`LOCK = 0x4C4F434B`), PF1 çıkış, PF0 ve PF4 pull-up giriş |
| `sure_ms` değişkeni | LED'in yanık ve sönük kalma süresi. Başlangıçta 500 ms |
| `Sure_Artir` | Süreyi 100 ms artırır, en fazla 2000 ms |
| `Sure_Azalt` | Süreyi 100 ms azaltır, en az 100 ms |
| `Butonlari_Kontrol_Et` | Butona basıldı mı bakar, 20 ms bekler, süreyi değiştirir, parmak çekilene kadar bekler |
| `Bekle_ve_Dinle` | `sure_ms` kadar bekler ama bunu 10 ms'lik parçalarla yapar ve her parçada butonlara bakar |

## Çalışma

| Durum | Sonuç |
|---|---|
| Hiçbir şeye basılmazsa | LED 500 ms yanık, 500 ms sönük |
| SW1'e her basış | Süre +100 ms → LED yavaşlar (en fazla 2000 ms) |
| SW2'ye her basış | Süre −100 ms → LED hızlanır (en az 100 ms) |
| Butonu basılı tutmak | Sadece 1 kez sayılır, bırakılana kadar yeni değişiklik olmaz |

## Neden bekleme 10 ms'lik parçalara bölündü?

Tek parça `bekle_ms(2000)` kullanılsaydı işlemci 2 saniye boyunca butona bakamazdı.
Bu sırada yapılan basış kaçardı.
Parçalara bölünce işlemci her 10 ms'de bir butonlara bakıyor, basış kaçmıyor.

## Dosyalar

| Dosya | Ne işe yarar |
|---|---|
| `tiva-ccs/main.c` | Asıl kod |
| `tiva-ccs/tm4c123gh6pm_startup_ccs.c` | Başlangıç ve kesme tablosu (CCS'nin hazır dosyası) |
| `tiva-ccs/tm4c123gh6pm.cmd` | Bellek yerleşimi (CCS'nin hazır dosyası) |
| `tiva-ccs/.project`, `.cproject`, `.ccsproject` | CCS proje ayarları |
| `tiva-ccs/targetConfigs/` | Kartla bağlantı ayarı |
