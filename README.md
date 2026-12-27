# ESP32 ile Müzik: Buzzer'dan Commodore 64 SID Çalıcıya

Sıfırdan ESP32 öğrenirken yapılan projeler. Bir buzzer'dan "bip" sesi çıkarmakla başlayıp ekranlı bir müzik kutusuna, oradan da Commodore 64 müziklerini (SID) çalan bir çalıcıya kadar gidiyor.

Projeler kolaydan zora doğru sıralandı. Her klasör ayrı bir Arduino programı.

## Donanım

| Parça | Not |
|---|---|
| ESP32 DevKit (30 pin) | İlk projeler için. USB çipi Mac'te sürücüsüz çalışır |
| LilyGO T-Display (ESP32) | 1,14" renkli ekran (ST7789, 135x240) ve 2 düğme. USB çipi **CH340**, Mac için [WCH sürücüsü](https://www.wch-ic.com/downloads/CH34XSER_MAC_ZIP.html) gerekir |
| Aktif buzzer | Elektrik verince kendisi öter, tonu değişmez |
| Pasif buzzer | Küçük bir hoparlör gibi çalışır, istenen notayı çalar |
| 8 Ω hoparlör, BC546B transistör, dirençler | SID çalıcının ses çıkışı için |

## Kurulum

```bash
brew install arduino-cli
arduino-cli core install esp32:esp32 \
  --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli lib install "Adafruit ST7735 and ST7789 Library" "Adafruit GFX Library"
```

Derleyip yüklemek için (port adını `arduino-cli board list` ile bulabilirsin):

```bash
arduino-cli compile --fqbn esp32:esp32:esp32 tdisplay_muzik
arduino-cli upload  --fqbn esp32:esp32:esp32 -p /dev/cu.wchusbserial110 tdisplay_muzik
```

## Projeler

### 1. Buzzer'lar (ESP32 DevKit)

| Klasör | Ne yapıyor |
|---|---|
| [`buzzer/`](buzzer/) | Aktif buzzer 3 kez öter, pasif buzzer Do-Re-Mi çalar. İki buzzer'ın farkını gösterir |
| [`melodi/`](melodi/) | Pasif buzzer ile "Twinkle Twinkle Little Star" |
| [`uskudar/`](uskudar/) | "Üsküdar'a Gider İken" (3 kıta) |
| [`test/`](test/) | Teşhis: kalın ses, tiz ses ve aktif buzzer'ı sırayla dener |

**Bağlantı:** Aktif buzzer (+) → GPIO 25, pasif buzzer (+) → GPIO 26, iki buzzer'ın (−) bacağı → GND.

**Öğrenilen:** Pasif buzzer 2000–4000 Hz civarında en yüksek sesi verir. Kalın notalarda ses kısık çıkar. Bu yüzden kodlardaki `OKTAV` ayarı notaları tize taşır.

### 2. I2C tarayıcı

| Klasör | Ne yapıyor |
|---|---|
| [`i2c_tara/`](i2c_tara/) | I2C hattındaki cihazları arar. İki pin sırasını da dener ve hattın voltaj seviyesini ölçer |

> ⚠️ **Ders:** 0,96" OLED ekranlarda pin sırası modelden modele değişir: bazılarında `GND VDD SCK SDA`, bazılarında `VCC GND SCL SDA`. Bu projede bir ekran ters bağlandığı için ısındı ve bozuldu. **Elektrik vermeden önce uçlardaki yazıları tek tek kontrol et.** Ekran ısınırsa hemen USB'yi çıkar. GND için hep siyah, VCC için hep kırmızı kablo kullanmak işini kolaylaştırır.

### 3. LilyGO T-Display projeleri

| Klasör | Ne yapıyor |
|---|---|
| [`tdisplay_merhaba/`](tdisplay_merhaba/) | Ekrana ilk yazı ve bir sayaç |
| [`tdisplay_animasyon/`](tdisplay_animasyon/) | Yerçekimiyle zıplayan renkli toplar, 48 FPS. Düğmelerle top eklenir ve renk değiştirilir |
| [`tdisplay_uskudar/`](tdisplay_uskudar/) | Üsküdar'ı çalarken ekranda o satırın sözünü, çalan notayı ve nota çubuklarını gösterir |
| [`tdisplay_muzik/`](tdisplay_muzik/) | **Müzik kutusu**: menü, Türkçe harfler, dokunmatik piyano ve telefondan kontrol |
| [`tdisplay_sid/`](tdisplay_sid/) | **Commodore 64 SID müzik çalıcı**. Ayrıntılar [kendi README'sinde](tdisplay_sid/README.md) |

T-Display'in ekran pinleri kartın içinde bağlı: MOSI 19, SCLK 18, CS 5, DC 16, RST 23, arka ışık 4. Düğmeler GPIO 0 (sol) ve GPIO 35 (sağ).

#### Animasyonun püf noktası

Her kare önce bellekteki görünmez bir tuvale (`GFXcanvas16`) çizilir, sonra bitmiş kare ekrana tek seferde gönderilir. Böylece ekran titremez. Ekran donanım SPI ile 40 MHz'de sürülür.

#### Müzik kutusu (`tdisplay_muzik/`)

- **Menü:** Üsküdar'a Gider İken (2 kıta), Twinkle Twinkle, Do-Re-Mi gamı ve dokunmatik piyano. Sol düğme aşağı iner, sağ düğme başlatır.
- **Türkçe harfler:** Adafruit GFX'in hazır yazı tipinde `ç ğ ı ö ş ü â` ve büyük hâlleri yok. Bu harfler [`turkce_yazi.h`](tdisplay_muzik/turkce_yazi.h) dosyasında piksel piksel tanımlandı. Dosya UTF-8 metni okuyup kelimeleri satır sonunda alta kaydırır.
- **Dokunmatik piyano:** ESP32'nin dokunma algılayan pinlerine birer kablo takılır, kablonun ucuna dokununca nota çalar:

  | Nota | Do | Re | Mi | Fa | Sol | La |
  |---|---|---|---|---|---|---|
  | Pin | 32 | 33 | 27 | 2 | 15 | 13 |

- **Telefondan kontrol:** Kart kendi Wi-Fi ağını kurar (`ESP32-Muzik`, şifre `muzik1234`). Telefonla bu ağa bağlanıp tarayıcıda `http://192.168.4.1` adresini açınca şarkı seçilebilir.
- **Bağlantı:** Pasif buzzer (+) → 26, (−) → G.

## Araçlar

| Dosya | Ne yapıyor |
|---|---|
| [`tools/sid2h.py`](tools/sid2h.py) | `sid/` klasöründeki `.sid` dosyalarını programa gömülecek bir C dizisine çevirir |
| [`tools/test_melodi.py`](tools/test_melodi.py) | Bu projeye özel test melodisini üretir: 6502 assembly yazar, [ACME](https://sourceforge.net/projects/acme-crossass/) ile derler, PSID dosyası yapar |

## Notlar

- "Üsküdar'a Gider İken" geleneksel bir türkü. Buradaki notalar kulaktan çıkarılmış basit bir versiyon ve orijinalinden farklı yerleri olabilir.
- Kodlardaki değişken adları ve açıklamalar öğrenmeyi kolaylaştırmak için Türkçe.

## Lisans

[MIT](LICENSE): Kodu dilediğin gibi kullanabilir, değiştirebilir ve paylaşabilirsin. Tek şart, lisans metnini kodla birlikte tutman. SID müzik dosyaları bu lisansın kapsamında değil, hakları bestecilerine aittir.
