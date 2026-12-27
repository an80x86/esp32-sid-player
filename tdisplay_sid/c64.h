// Sahte Commodore 64: bellek + 6502 işlemci + 1 veya 2 SID çipi + .sid dosyası yükleyici
// Bu dosya hem ESP32'de hem de bilgisayardaki test programında aynen kullanılır.
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "cpu6502.h"
#include "sid.h"

namespace c64 {

static constexpr float SAAT = 985248.0f;   // PAL
uint32_t ornekHizi = 22050;

uint8_t* bellek = nullptr;   // 64 KB
Cpu6502 cpu;
Sid sid[2];
uint16_t sid2Adres = 0;      // ikinci SID'in adresi (0 = yok)
bool rasterIrq = false;
uint8_t nmiMaske = 0;        // CIA2 kesme maskesi ($DD0D)
float nmiSayac = 0;          // bir sonraki NMI'ya kalan saat darbesi
float dcGiris = 0, dcCikis = 0;   // DC engelleyici filtre

struct Bilgi {
  char ad[33], yazar[33], yayin[33];
  uint16_t yukleme, init, play;
  uint8_t sarkiSayisi, baslangic;
  uint32_t hiz;
  bool rsid;
  bool cia;
  char hata[32];
} bilgi;

uint32_t karedekiOrnek = 441;
uint32_t kareNo = 0;          // kaçıncı karedeyiz (zaman göstergesi ve sarma için)

// G/Ç alanı ($D000-$DFFF) görünür mü? (6510'un $01 portu)
inline bool gcAcik() { return (bellek[1] & 0x04) && (bellek[1] & 0x03); }

inline int sidSec(uint16_t a) {
  if (sid2Adres && a >= sid2Adres && a < sid2Adres + 0x20) return 1;
  if (a >= 0xD400 && a <= 0xD7FF && !(sid2Adres && (a & 0xFFE0) == sid2Adres)) return 0;
  return -1;
}

}  // namespace c64

uint8_t busRead(uint16_t a) {
  using namespace c64;
  if (a >= 0xD000 && a < 0xE000 && gcAcik()) {
    int s = sidSec(a);
    if (s >= 0) return sid[s].oku(a);
    if (a == 0xD012) return (cpu.cycles / 63) % 312 & 0xFF;          // tarama satırı
    if (a == 0xD011) return ((cpu.cycles / 63) % 312 > 255) ? 0x80 : 0x00;
    if (a == 0xD019) return 0xFF;                                    // kesme var
    if (a == 0xDC0D || a == 0xDD0D) return 0x81;                     // CIA kesmesi
  }
  return bellek[a];
}

void busWrite(uint16_t a, uint8_t v) {
  using namespace c64;
  if (a >= 0xD000 && a < 0xE000 && gcAcik()) {
    int s = sidSec(a);
    if (s >= 0) { sid[s].yaz(a, v); return; }
    if (a == 0xD01A) rasterIrq = v & 1;
    if (a == 0xDD0D) { if (v & 0x80) nmiMaske |= v & 0x1F; else nmiMaske &= ~v; }
  }
  bellek[a] = v;
}

namespace c64 {

// Bir alt programı çalıştır, $0000'a dönünce bitir
bool altProgram(uint16_t adres, uint8_t a, uint32_t maksDongu, bool kesme) {
  cpu.A = a; cpu.X = 0; cpu.Y = 0;
  cpu.jam = false;
  bellek[0x01FF] = 0x00; bellek[0x01FE] = 0x00;
  if (kesme) {
    bellek[0x01FD] = cpu.P;
    cpu.S = 0xFC;
    if ((bellek[1] & 0x03) >= 2) {   // KERNAL açık: $0314 üzerinden, A X Y yığına konur
      bellek[0x01FC] = cpu.A; bellek[0x01FB] = cpu.X; bellek[0x01FA] = cpu.Y;
      cpu.S = 0xF9;
    }
  } else {
    bellek[0x01FF] = 0xFF; bellek[0x01FE] = 0xFF;   // RTS -> $0000
    cpu.S = 0xFD;
  }
  cpu.PC = adres;
  uint32_t bas = cpu.cycles;
  while (cpu.PC != 0x0000 && !cpu.jam) {
    cpu.step();
    if (cpu.cycles - bas > maksDongu) return false;
  }
  return !cpu.jam;
}

inline uint16_t be16(const uint8_t* p) { return (p[0] << 8) | p[1]; }

static void kopyala(char* hedef, const uint8_t* kaynak) {
  memcpy(hedef, kaynak, 32);
  hedef[32] = 0;
  for (int i = 0; i < 32; i++) if ((uint8_t)hedef[i] >= 0x80) hedef[i] = '?';   // ekran yazı tipinde yok
}

void baslat(uint32_t hiz) {
  ornekHizi = hiz;
  sid[0].baslat(hiz);
  sid[1].baslat(hiz);
}

bool yukle(const uint8_t* d, uint32_t n, int alt) {
  bilgi.rsid = d[0] == 'R';
  uint16_t surum = be16(d + 4);
  uint16_t veriBas = be16(d + 6);
  bilgi.yukleme = be16(d + 8);
  bilgi.init = be16(d + 10);
  bilgi.play = be16(d + 12);
  bilgi.sarkiSayisi = be16(d + 14);
  bilgi.baslangic = be16(d + 16);
  bilgi.hiz = ((uint32_t)d[18] << 24) | (d[19] << 16) | (d[20] << 8) | d[21];
  kopyala(bilgi.ad, d + 0x16);
  kopyala(bilgi.yazar, d + 0x36);
  kopyala(bilgi.yayin, d + 0x56);
  sid2Adres = 0;
  if (surum >= 3 && veriBas >= 0x7C) {
    uint8_t s2 = d[0x7A];
    if ((s2 >= 0x42 && s2 <= 0x7F) || (s2 >= 0xE0 && s2 <= 0xFE)) sid2Adres = 0xD000 | (s2 << 4);
  }

  const uint8_t* veri = d + veriBas;
  uint32_t uzunluk = n - veriBas;
  if (bilgi.yukleme == 0) {
    bilgi.yukleme = veri[0] | (veri[1] << 8);
    veri += 2; uzunluk -= 2;
  }
  if (bilgi.init == 0) bilgi.init = bilgi.yukleme;

  memset(bellek, 0, 65536);
  bellek[0] = 0x2F;
  bellek[1] = 0x37;
  // KERNAL kesme çıkışı taklidi: $EA31/$EA7E -> $EA81: PLA TAY PLA TAX PLA RTI
  const uint8_t ea81[] = {0x68, 0xA8, 0x68, 0xAA, 0x68, 0x40};
  memcpy(bellek + 0xEA81, ea81, sizeof(ea81));
  bellek[0xEA31] = 0x4C; bellek[0xEA32] = 0x81; bellek[0xEA33] = 0xEA;
  bellek[0xEA7E] = 0x4C; bellek[0xEA7F] = 0x81; bellek[0xEA80] = 0xEA;
  for (int a = 0xFF81; a < 0xFFF6; a += 3) bellek[a] = 0x60;
  bellek[0x0314] = 0x31; bellek[0x0315] = 0xEA;
  const uint8_t febc[] = {0x68, 0xA8, 0x68, 0xAA, 0x68, 0x40};   // KERNAL NMI çıkışı
  memcpy(bellek + 0xFEBC, febc, sizeof(febc));
  bellek[0x0318] = 0xBC; bellek[0x0319] = 0xFE;
  bellek[0xDC04] = 0x25; bellek[0xDC05] = 0x40;   // varsayılan CIA zamanlayıcı
  rasterIrq = false;
  nmiMaske = 0;
  nmiSayac = 0;
  dcGiris = dcCikis = 0;

  if (bilgi.yukleme + uzunluk > 65536) uzunluk = 65536 - bilgi.yukleme;
  memcpy(bellek + bilgi.yukleme, veri, uzunluk);

  sid[0].sifirla();
  sid[1].sifirla();
  // SID modeli: başlıktaki bayraklar (1 = 6581, 2 = 8580). 6581'de DC sızıntısı belirgin
  uint8_t model = (surum >= 2 && veriBas >= 0x78) ? (d[0x77] >> 4) & 3 : 1;
  float dc = (model == 2) ? 600.0f : 3000.0f;
  sid[0].dc = sid[1].dc = dc;
  if (alt < 0 || alt >= bilgi.sarkiSayisi) alt = 0;
  cpu.cycles = 0;
  cpu.P = 0x24;
  bool ok = altProgram(bilgi.init, alt, 3000000, false);
  bilgi.hata[0] = 0;
  if (!ok && !bilgi.rsid) snprintf(bilgi.hata, sizeof(bilgi.hata), "init hatasi");

  int bitNo = alt < 31 ? alt : 31;
  bilgi.cia = bilgi.rsid ? !rasterIrq : ((bilgi.hiz >> bitNo) & 1);
  if (bilgi.cia) {
    uint16_t t = bellek[0xDC04] | (bellek[0xDC05] << 8);
    if (t < 0x100) t = 0x4025;
    karedekiOrnek = (uint32_t)((uint64_t)ornekHizi * t / 985248);
  } else {
    karedekiOrnek = ornekHizi / 50;
  }
  kareNo = 0;
  return ok;
}

// Bir kare: müziğin "play" kodunu bir kez çalıştır
void kare() {
  if (bilgi.play != 0) {
    altProgram(bilgi.play, 0, 100000, false);
  } else {
    uint16_t v = ((bellek[1] & 0x03) >= 2) ? (bellek[0x0314] | (bellek[0x0315] << 8))
                                            : (bellek[0xFFFE] | (bellek[0xFFFF] << 8));
    if (v) altProgram(v, cpu.A, 100000, true);
  }
  kareNo++;
}

// Hızlı sar: ses üretmeden n kare ilerle
void ileriSar(uint32_t n) {
  for (uint32_t i = 0; i < n; i++) kare();
}

// NMI kesmesi (CIA2 zamanlayıcısı): örneklenmiş ses (digi) çalan müzikler kullanır
void nmi() {
  uint16_t v = ((bellek[1] & 0x03) >= 2) ? (bellek[0x0318] | (bellek[0x0319] << 8))
                                          : (bellek[0xFFFA] | (bellek[0xFFFB] << 8));
  if (v) altProgram(v, cpu.A, 20000, true);
}

// Bir ses örneği: -128..127
inline int8_t ornek() {
  // Bu örneğe kadar geçen sürede çalışması gereken NMI'ları çalıştır
  if ((nmiMaske & 0x01) && (bellek[0xDD0E] & 0x01)) {
    float periyot = (bellek[0xDD04] | (bellek[0xDD05] << 8)) + 1;
    if (periyot < 40) periyot = 40;
    nmiSayac += SAAT / ornekHizi;
    int guvenlik = 8;
    while (nmiSayac >= periyot && guvenlik--) { nmiSayac -= periyot; nmi(); }
  }
  float s = sid[0].ornek();
  float bolen = 28.0f;
  if (sid2Adres) { s += sid[1].ornek(); bolen = 40.0f; }
  // DC engelleyici: sabit kaymayı sil, sesi bırak
  dcCikis = s - dcGiris + 0.995f * dcCikis;
  dcGiris = s;
  return (int8_t)(127.0f * tanhf(dcCikis / bolen / 127.0f));   // yumuşak sınırlayıcı
}

float saniye() { return (float)kareNo * karedekiOrnek / ornekHizi; }

}  // namespace c64
