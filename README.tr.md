# Universal RTC NTP Sync

[English](README.md) · [Test planı](TESTING.md) · [MIT lisansı](LICENSE)

ESP32 ve Deneyap Kart v2 ile beş farklı gerçek zamanlı saat modülünü kullanmak için Arduino kütüphanesi. İnternetten alınan saati modüle yazar, internet yokken ESP32 saatini modülden geri yükler ve saatlerin ne kadar ileri veya geri gittiğini ölçer.

**0.1.0 deneysel ön sürümdür.** Beş sürücünün yazılım simülasyonu var. Önceki DS1302 projesi fiziksel kartta denenmişti. Bu sürümde beş modülün de fiziksel doğrulaması bekleniyor.

## Kurulum

1. Arduino IDE'de ESP32 kart paketinin 3.x sürümünü kur. Otomatik testlerde 3.3.6 kullanılıyor.
2. [Sürümler](https://github.com/omerfatihozdemir3866-cyber/Universal-RTC-NTP-Sync/releases) sayfasından kütüphane ZIP dosyasını indir. Arduino IDE'de **Taslak → Kütüphane Ekle → .ZIP Kütüphanesi Ekle** yoluyla kur.
3. **Dosya → Örnekler → Universal RTC NTP Sync → BasicSync** örneğini aç ve bir kopyasını kaydet.
4. Örnekteki `rtcntp::Ds3231 rtc;` satırını aşağıdaki tablodan modülüne uygun satırla değiştir. DS1302 kullanıyorsan `Wire.begin();` satırını kaldır.
5. Wi-Fi bilgilerini kendi kopyana gir veya aynı klasörde `secrets.h` dosyasında WIFI_SSID ve WIFI_PASSWORD tanımla. Şifrelerini paylaşma. Seri monitörü 115200 baud ile aç.

| Modül | Seçim | Bağlantı |
| --- | --- | --- |
| DS1302 | `rtcntp::Ds1302 rtc(10, 9, 8);` | Sırasıyla CLK, DAT, RST |
| DS3231 | `rtcntp::Ds3231 rtc;` | I²C 0x68 |
| DS1307 | `rtcntp::Ds1307 rtc;` | I²C 0x68 |
| PCF8563 | `rtcntp::Pcf8563 rtc;` | I²C 0x51 |
| PCF8523 | `rtcntp::Pcf8523 rtc;` | I²C 0x68 |

**Modülü üzerindeki çip adına göre seç.** Adres taraması 0x68 adresli üç modeli ayıramaz. Yanlış seçim ayarları bozabilir. Aynı adresteki modüller için ayrı I²C hatları veya çoklayıcı gerekir. İkinci bir hattı başlattıktan sonra sürücüye örneğin `rtcntp::Ds1307 rtc(Wire1);` şeklinde verebilirsin. Çoklayıcı kullanıyorsan her işlemden önce uygun kanalı seç.

Kartın SDA ve SCL pinlerini kontrol et ve ortak GND kullan. DS1307 için 100 kHz I²C ve 5 V besleme gerekir. ESP32 sinyal uçlarını 5 V'a çeken modülleri doğrudan bağlama. Gerekiyorsa seviye dönüştürücü kullan. Besleme ve pil bağlantısını [üretici belgelerinden](README.md#pick-your-hardware) doğrula. PCF8523'te uygun yedek besleme varsa `rtc.enableStandardBackup()` standart pil geçişini açar. Normal saat yazma işlemi bu ayarı korur.

## DS1302 kullananlar için

Deneyap Kart v2 üzerinde önceki projede kullanılan GPIO numaraları 10, 9 ve 8. Yeni proje bütün tarihleri **UTC** olarak saklar. Eski modülde Türkiye saati kayıtlıysa ilk kullanımda BasicSync ile bir kez eşitle. Türkiye saati için üç saatlik farkı yalnızca gösterim sırasında uygula. Aynı modüle yerel saat yazan eski uygulamayla dönüşümlü kullanma.

## Örnekler

| Örnek | İşlev |
| --- | --- |
| [BasicSync](examples/BasicSync/BasicSync.ino) | Açılışta ve her 24 saatte bir NTP'den saat alıp modüle yazar. Başarısız olursa 30 saniye sonra tekrar dener. |
| [OfflineClock](examples/OfflineClock/OfflineClock.ino) | Önceden ayarlanmış modülden internet olmadan ESP32 saatini başlatır. |
| [DriftMeasurement](examples/DriftMeasurement/DriftMeasurement.ino) | Tek saati başlangıçta ayarlar, ardından tekrar yazmadan sapmayı CSV biçiminde verir. |
| [CompareModules](examples/CompareModules/CompareModules.ino) | Önceden ayarlanmış DS1302, DS3231 ve PCF8563'ü sırayla ölçer. En az iki modül 24 saati doldurunca mutlak sapması en küçük olanı gösterir. |

## Ölçümü yorumlama

- `rtc.begin()` bağlantıyı, `rtc.read(t)` geçerli tarihi kontrol eder. `rtc.write(t)` zamanı 24 saat biçiminde yazar ve geri okur. Tarih aralığı 2000–2099. DS1302 okumaları 24 saat biçimi gerektirir.
- Her modüle ayrı bir `rtcntp::Sync` nesnesi oluştur. `rtcntp::syncNetwork()` Wi-Fi bağlantısından sonra ortak ESP32 saatini UTC'ye ayarlar. Varsayılan bekleme süresi 30 saniyedir.
- `sync()` sonraki saniye başını hedefler. `restoreSystemTime()` ilerleyen bir RTC'den sistem saatini geri yükler. `measure(s)` bir saniye geçişi için yaklaşık 1,5 saniyeye kadar bekler. Bu işlemler çağıran görevi bekletir. Dönüş değerini kontrol et.
- Pozitif `offsetMs` modülün ileri olduğunu gösterir. İlk 15 dakika `hasDrift` yanlıştır. Sonrasında `ppm` ve `secondsPerDay` hız farkını verir. En az 24 saat ölçüm önerilir.
- `projectedSeconds(30)` ve `projectedSeconds(365)` aynı hız korunursa beklenen ek sapmayı hesaplar. `resyncHours(1)` sıfır farktan bir saniye hataya kadar tahmini süreyi verir. Ölçülen hız farkı sıfırsa bu süre tanımsızdır.
- Ölçüm ESP32 saatine göredir. Ağ kesintisi, NTP düzeltmeleri, sıcaklık ve haberleşme gecikmeleri sonucu etkileyebilir. Referans saati elle değiştirince tüm ölçüm nesnelerinde `reset()` çağır. Yeniden başlatmada önceki ölçümler kaybolur. Milisaniye cinsinden çıktı, aynı düzeyde doğruluk garantisi vermez.

Bu proje için Arduino Library Manager başvurusu yapılmadı. Donanım denemelerinde kart ve modül bilgisini, pinleri, çekirdek sürümünü ve özel bilgilerden arındırılmış seri çıktıyı paylaşabilirsin.
