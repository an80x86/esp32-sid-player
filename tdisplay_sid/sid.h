// SID (MOS 6581) ses çipi taklidi
//
// SID'in 3 sesi (voice) var. Her ses:
//   - Bir osilatör: 24 bitlik sayaç, her saat darbesinde "frekans" kadar artar.
//     Sayacın değerinden dalga şekli üretilir: üçgen, testere, kare (darbe), gürültü.
//   - Bir zarf (ADSR): sesin yüksekliğini zamanla değiştirir
//     Attack (yükselme) -> Decay (azalma) -> Sustain (tutma) -> Release (sönme)
// Sonra sesler toplanır, isteğe bağlı bir filtreden geçer ve ana ses seviyesiyle çarpılır.
#pragma once
#include <stdint.h>
#include <math.h>

class Sid {
public:
  static constexpr float SAAT = 985248.0f;   // PAL C64 saat hızı (Hz)

  uint8_t reg[32] = {0};   // $D400-$D41F

  struct Ses {
    uint32_t acc = 0;          // osilatör sayacı (24 bit, << 8 ile 32 bite yayılmış)
    uint32_t gurultu = 0x7FFFF8;
    float zarf = 0;            // 0..255
    uint8_t durum = 3;         // 0 attack, 1 decay, 2 sustain, 3 release
    bool gate = false;
    bool msbYukseldi = false;  // senkron için
    uint16_t cikis = 0;        // son dalga değeri (12 bit)
  } ses[3];

  // Ekran için: her sesin son seviyesi
  float seviye[3] = {0, 0, 0};

  // 6581'de ses seviyesi yazmacı değişince çıkışta DC sıçraması olur ("digi" sesleri bununla çalınır)
  float dc = 0;

  void baslat(uint32_t ornekHizi) {
    fs = ornekHizi;
    k = (uint32_t)(SAAT * 256.0f / fs + 0.5f);
    for (int i = 0; i < 16; i++) {
      atakAdim[i] = 255.0f / (ATAK_MS[i] * fs / 1000.0f);
      azalmaAdim[i] = 255.0f / (AZALMA_MS[i] * fs / 1000.0f);
    }
    sifirla();
  }

  void sifirla() {
    for (auto& r : reg) r = 0;
    for (auto& s : ses) s = Ses();
    low = band = 0;
  }

  void yaz(uint8_t adres, uint8_t deger) {
    adres &= 0x1F;
    reg[adres] = deger;
    // Kontrol yazmacı: gate biti değişti mi?
    if (adres == 0x04 || adres == 0x0B || adres == 0x12) {
      Ses& s = ses[adres / 7];
      bool yeniGate = deger & 1;
      if (yeniGate && !s.gate) s.durum = 0;          // attack başla
      else if (!yeniGate && s.gate) s.durum = 3;     // release başla
      s.gate = yeniGate;
      if (deger & 0x08) { s.acc = 0; s.gurultu = 0x7FFFF8; }   // test biti
    }
  }

  uint8_t oku(uint8_t adres) {
    adres &= 0x1F;
    if (adres == 0x1B) return ses[2].cikis >> 4;      // OSC3
    if (adres == 0x1C) return (uint8_t)ses[2].zarf;   // ENV3
    if (adres == 0x19 || adres == 0x1A) return 0xFF;  // paddle
    return 0;
  }

  // Bir ses örneği üret (ham değer, yaklaşık -6000..6000; sınırlama karıştırıcıda yapılır)
  inline float ornek() {
    // 1) Osilatörler
    for (int i = 0; i < 3; i++) {
      Ses& s = ses[i];
      const uint8_t* r = &reg[i * 7];
      uint8_t kontrol = r[4];
      if (kontrol & 0x08) { s.msbYukseldi = false; continue; }   // test biti: dur
      uint32_t frek = r[0] | (r[1] << 8);
      uint32_t eski = s.acc;
      s.acc += frek * k;
      s.msbYukseldi = !(eski & 0x80000000) && (s.acc & 0x80000000);
      // gürültü kaydırma yazmacı: sayacın 19. biti 0->1 olunca bir adım
      if (!(eski & (1u << 27)) && (s.acc & (1u << 27))) {
        uint32_t b = ((s.gurultu >> 22) ^ (s.gurultu >> 17)) & 1;
        s.gurultu = ((s.gurultu << 1) | b) & 0x7FFFFF;
      }
    }
    // Senkron: ses 1 <- ses 3, ses 2 <- ses 1, ses 3 <- ses 2
    for (int i = 0; i < 3; i++) {
      int kaynak = (i + 2) % 3;
      if ((reg[i * 7 + 4] & 0x02) && ses[kaynak].msbYukseldi) ses[i].acc = 0;
    }

    float filtreli = 0, filtresiz = 0;
    uint8_t filtreSec = reg[0x17] & 0x07;
    bool ses3Kapali = reg[0x18] & 0x80;

    for (int i = 0; i < 3; i++) {
      Ses& s = ses[i];
      const uint8_t* r = &reg[i * 7];
      uint8_t kontrol = r[4];
      uint32_t a24 = s.acc >> 8;

      // 2) Dalga şekli (12 bit)
      uint16_t dalga = 0xFFF;
      bool var = false;
      if (kontrol & 0x10) {   // üçgen (halka modülasyonu: kaynak sesin MSB'si ile XOR)
        uint32_t msb = a24 & 0x800000;
        if (kontrol & 0x04) msb ^= ses[(i + 2) % 3].acc >> 8 & 0x800000;
        uint16_t t = ((msb ? ~a24 : a24) >> 11) & 0xFFF;
        dalga &= t; var = true;
      }
      if (kontrol & 0x20) { dalga &= (a24 >> 12) & 0xFFF; var = true; }   // testere
      if (kontrol & 0x40) {                                                // kare (darbe)
        uint16_t pw = r[2] | ((r[3] & 0x0F) << 8);
        dalga &= ((a24 >> 12) >= pw) ? 0xFFF : 0x000; var = true;
      }
      if (kontrol & 0x80) {                                                // gürültü
        uint32_t g = s.gurultu;
        uint16_t n = ((g >> 9) & 0x800) | ((g >> 8) & 0x400) | ((g >> 5) & 0x200) | ((g >> 3) & 0x100) |
                     ((g >> 2) & 0x080) | ((g << 1) & 0x040) | ((g << 3) & 0x020) | ((g << 4) & 0x010);
        dalga &= n; var = true;
      }
      if (!var) dalga = 0x800;   // dalga seçilmemiş: sessiz (orta değer)
      s.cikis = dalga;

      // 3) Zarf (ADSR)
      uint8_t ad = r[5], sr = r[6];
      float sustain = (sr >> 4) * 17.0f;
      switch (s.durum) {
        case 0: s.zarf += atakAdim[ad >> 4];
                if (s.zarf >= 255) { s.zarf = 255; s.durum = 1; } break;
        case 1: if (s.zarf > sustain) { s.zarf -= azalmaAdim[ad & 0x0F]; if (s.zarf <= sustain) { s.zarf = sustain; s.durum = 2; } }
                else s.durum = 2; break;
        case 2: if (s.zarf > sustain) s.zarf = sustain; break;
        case 3: s.zarf -= azalmaAdim[sr & 0x0F]; if (s.zarf < 0) s.zarf = 0; break;
      }

      float v = ((int)dalga - 0x800) * (s.zarf / 255.0f);   // -2048..2047
      seviye[i] = s.zarf;
      if (filtreSec & (1 << i)) filtreli += v;
      else if (!(i == 2 && ses3Kapali)) filtresiz += v;
    }

    // 4) Filtre (durum değişkenli filtre)
    uint8_t mod = reg[0x18];
    if (mod & 0x70) {
      uint16_t fc = (reg[0x15] & 0x07) | (reg[0x16] << 3);
      float f = 30.0f + fc * 5.8f;                                // 6581 için yaklaşık kesim frekansı
      float w = 2.0f * sinf(3.14159265f * f / fs);
      if (w > 1.0f) w = 1.0f;
      float d = 1.4f - (reg[0x17] >> 4) * 0.075f;                 // rezonans arttıkça sönüm azalır
      if (d < 0.3f) d = 0.3f;
      low += w * band;
      float high = filtreli - low - d * band;
      band += w * high;
      if (low > 30000) low = 30000; if (low < -30000) low = -30000;
      if (band > 30000) band = 30000; if (band < -30000) band = -30000;
      float out = 0;
      if (mod & 0x10) out += low;
      if (mod & 0x20) out += band;
      if (mod & 0x40) out += high;
      filtreli = out;
    }

    // 5) Karıştır ve ana ses seviyesiyle çarp
    return (filtreli + filtresiz + dc) * (mod & 0x0F) / 15.0f;
  }

private:
  uint32_t fs = 22050;
  uint32_t k = 0;
  float low = 0, band = 0;
  float atakAdim[16], azalmaAdim[16];
  static constexpr float ATAK_MS[16]   = {2, 8, 16, 24, 38, 56, 68, 80, 100, 250, 500, 800, 1000, 3000, 5000, 8000};
  static constexpr float AZALMA_MS[16] = {6, 24, 48, 72, 114, 168, 204, 240, 300, 750, 1500, 2400, 3000, 9000, 15000, 24000};
};
