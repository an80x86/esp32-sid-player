# SID Çalıcı: ESP32'de Commodore 64 Müzikleri

LilyGO T-Display üzerinde `.sid` dosyalarını çalan bir program. Ekranda şarkı bilgisi, üç ses kanalının durumu ve canlı bir osiloskop görünür.

## SID nedir?

SID (MOS 6581/8580), Commodore 64'ün ses çipi. Üç ses kanalı var. Her kanal dört dalga şeklinden birini üretebiliyor: üçgen, testere, kare ve gürültü. Her kanalın bir ses zarfı (ADSR) var, çıkışta da bir filtre bulunuyor.

Bir `.sid` dosyası **ses kaydı değildir**. C64'ün işlemcisi (6502) için yazılmış küçük bir programdır. Bu yüzden müziği çalmak için hem işlemciyi hem de ses çipini taklit etmek gerekiyor.

## Nasıl çalışıyor?

```
.sid dosyası ──► 64 KB sahte C64 belleği
                      │
                 6502 işlemci ── "init" bir kez, "play" saniyede 50+ kez
                      │
                 SID yazmaçları ($D400-$D41F)
                      │
                 SID taklidi ── saniyede 22.050 ses örneği
                      │
                 DAC (GPIO 26) ──► transistör ──► hoparlör
```

| Dosya | İçerik |
|---|---|
| [`cpu6502.h`](cpu6502.h) | 6502 işlemci: tüm resmi komutlar ve SID müziklerinde sık kullanılan belgelenmemiş komutlar (LAX, SAX, DCP, ISC, SLO…). Ondalık (BCD) mod dahil |
| [`sid.h`](sid.h) | SID çipi: 24 bit osilatörler; üçgen, testere, kare ve gürültü dalgaları; birleşik dalgalar; halka modülasyonu; senkron; ADSR; durum değişkenli filtre; 6581'in DC sızıntısı |
| [`c64.h`](c64.h) | C64 ortamı: bellek, G/Ç alanı, PSID/RSID yükleyici, IRQ ve NMI kesmeleri, iki SID çipi desteği, sarma |
| [`tdisplay_sid.ino`](tdisplay_sid.ino) | Ses görevi (çekirdek 0, DMA ile DAC), ekran, düğmeler |

`c64.h` dosyası Arduino'ya bağımlı değil. Aynı kod bilgisayarda da derlenip WAV dosyası üretilebiliyor. Böylece taklit önce bilgisayarda test edildi: frekans analiziyle notaların doğru çıktığı kontrol edildi.

### Desteklenenler

- **PSID** dosyaları, birden fazla alt şarkı dahil
- **Çok hızlı müzikler:** CIA zamanlayıcısıyla saniyede 50'den fazla çağrılanlar
- **2SID:** iki SID çipi kullanan müzikler (başlık sürüm 3)
- **RSID:** basit düzeyde. Raster ve CIA kesmeleri, CIA2 NMI'ları
- **Digi:** ses seviyesi yazmacıyla çalınan örneklenmiş sesler (6581 DC sızıntısı taklidi)

### Sınırlar

- Filtre gerçek çipin kaba bir yaklaşımı. Filtreli sesler gerçek C64'ten farklı duyulabilir.
- SID yazmaçları karede bir kez, yani 20 ms'de bir okunuyor. Çok hızlı efektler gerçek C64'teki gibi olmayabilir.
- Gerçek C64 ortamı bekleyen karmaşık RSID dosyaları çalışmayabilir.
- Ses çıkışı 8 bit, 22.050 Hz.

## Ses çıkışı

ESP32'nin DAC pini çok az akım verebilir, hoparlöre **doğrudan bağlanmamalı**. Bir 8 Ω hoparlör, pinin dayanabileceğinden 10 kat fazla akım çekmeye çalışır.

**En basit bağlantı (kısık ses):** GPIO 26 → 220 Ω → hoparlör → G

**Transistörlü bağlantı (bu projede kullanılan, yaklaşık 2 kat daha yüksek ses):**

```
GPIO 26 ──[1 kΩ]── B ┐
5V ─────────────── C ├ BC546B (düz yüz sana bakarken soldan: C B E)
                   E ┘
                   │
              [4 × 220 Ω paralel ≈ 55 Ω]   ← akımı sınırlar, çıkarma!
                   │
              hoparlör (8 Ω)
                   │
                   G
```

Transistör ~0,65 V'un altında iletim yapmadığı için yazılım sesi DAC'ın 52–254 aralığına yerleştirir. Orta noktası 153'tür. Böylece ses dalgasının alt kısmı kesilmez.

Daha yüksek ses için bir **PAM8403** ya da **MAX98357A** amfi modülü önerilir.

## Kullanım

| Düğme | Kısa basış | Basılı tutma |
|---|---|---|
| Sağ | Sonraki dosya | 10 sn ileri sar |
| Sol | Önceki dosya | 10 sn geri sar |
| İkisi birden | Sonraki alt şarkı | |

Seri port komutları (115200 baud): `n` sonraki, `p` önceki, `f` ileri, `b` geri, `s` alt şarkı. Program her 2 saniyede bir işlemci yükünü de yazar.

## Kendi müziklerini eklemek

1. `.sid` dosyalarını [HVSC](https://www.hvsc.c64.org/) ya da [DeepSID](https://deepsid.chordian.net/) gibi arşivlerden indir.
2. Dosyaları `sid/` klasörüne koy.
3. Programa göm ve yükle:
   ```bash
   python3 tools/sid2h.py sid tdisplay_sid/tunes.h
   arduino-cli compile --fqbn esp32:esp32:esp32 tdisplay_sid
   arduino-cli upload  --fqbn esp32:esp32:esp32 -p /dev/cu.wchusbserial110 tdisplay_sid
   ```

`tunes.h` dosyası git'e eklenmez, çünkü içinde müzik dosyalarının kendisi var. `tunes.h` yoksa program [`tunes_test.h`](tunes_test.h) ile, yani sadece test melodisiyle derlenir.
