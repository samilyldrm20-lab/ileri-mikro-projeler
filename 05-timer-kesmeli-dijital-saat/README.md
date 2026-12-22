# Proje 5 – Timer Kesmeli Dijital Saat (Saat Ödevi)

## Amaç

LCD üzerinde saniye saniye ilerleyen bir dijital saat yapmak.
Butonlarla saati ileri almak ve saati hızlı akıtmak.

## Neden yapıldı

| Sebep | Açıklama |
|---|---|
| Doğru zaman tutmak | Boş döngüyle gecikme tam doğru süre vermez. Donanım zamanlayıcısı (Timer) işlemci saatiyle tam 1 saniye sayar |
| Kesme (interrupt) | İşlemci sürekli "1 saniye oldu mu?" diye bakmak zorunda kalmaz. Süre dolunca donanım işlemciyi kendisi çağırır |
| Buton kesmesi | Butonlar da sürekli okunmaz. Basılınca kesme gelir |
| Önceki projeleri birleştirmek | 3. projedeki LCD fonksiyonları ve 4. projedeki buton ayarları burada birlikte kullanıldı |

## Bağlantı

| Parça | Pin | Ayar |
|---|---|---|
| LCD | PB0 (RS), PB1 (E), PB4–PB7 (D4–D7) | 3. projedeki gibi |
| SW2 | PF0 | Pull-up giriş, kilit açıldı, düşen kenarda kesme |
| SW1 | PF4 | Pull-up giriş, iki kenarda da kesme (basma ve bırakma) |

## Ayarlar

| Birim | Ayar | Neden |
|---|---|---|
| İşlemci saati | 40 MHz (PLL) | Timer hesabı bu hıza göre yapılır |
| Timer0A | Periyodik, yükleme değeri `SysCtlClockGet() − 1` | 40.000.000 sayınca = tam 1 saniyede bir kesme |
| Kesme fonksiyonları | `TimerIntRegister`, `GPIOIntRegister` ile kayıt | Başlangıç dosyasını değiştirmeden kesme fonksiyonu bağlanır |

## Kesme fonksiyonları

| Fonksiyon | Ne zaman çalışır | Ne yapar |
|---|---|---|
| `timerkesmesi` | Her 1 saniyede | Saniyeyi 1 artırır. 60 sn → 1 dk, 60 dk → 1 saat, 24 saat → 0. Saati LCD'ye yazar |
| `portkesmefonk` | Butona basılınca | Hangi butonun kesme verdiğine bakar |

| Buton | Etkisi |
|---|---|
| SW2 (PF0) | Her basışta dakika +10 (60'ı geçerse saat +1) |
| SW1 (PF4) basılı | Timer 60 kat hızlı sayar → her gerçek saniyede 1 dakika geçer |
| SW1 (PF4) bırakılınca | Timer normal hıza (1 sn) döner |

## Ekran

| Satır | Görülen |
|---|---|
| 1 | `M.SAMIL YILDIRIM` |
| 2 | `    SS.DD.ss` (4. sütundan başlayan saat, örnek `00.00.07`) |

Saat yazılırken her sayı onlar ve birler basamağına ayrılır (`sa / 10`, `sa % 10`).
Sonra `'0'` eklenerek LCD'nin anlayacağı ASCII karaktere çevrilir.

## Dosyalar

| Dosya | Ne işe yarar |
|---|---|
| `tiva-ccs/main.c` | Asıl kod |
| `tiva-ccs/tm4c123gh6pm_startup_ccs.c` | Başlangıç ve kesme tablosu (CCS'nin hazır dosyası) |
| `tiva-ccs/tm4c123gh6pm.cmd` | Bellek yerleşimi (CCS'nin hazır dosyası) |
| `tiva-ccs/.project`, `.cproject`, `.ccsproject` | CCS proje ayarları |
| `tiva-ccs/targetConfigs/` | Kartla bağlantı ayarı |
