// Türkçe harf desteği: Adafruit GFX'in hazır 5x7 yazı tipinde olmayan
// ç ğ ı ö ş ü â (ve büyükleri) harflerini piksel piksel tanımlıyoruz.
// Kullanım: trYaz(ekran, x, y, "Üsküdar'a gider iken", renk, boyut, maksGenislik);
#pragma once
#include <Adafruit_GFX.h>

struct TRHarf {
  uint16_t kod;      // Unicode numarası
  int8_t ilkSatir;   // çizime hangi satırdan başlanacak (negatif = harf kutusunun üstü)
  uint8_t adet;      // kaç satır
  uint8_t satir[10]; // her satır 5 piksel: 1 = dolu (en soldaki piksel = en yüksek bit)
};

static const TRHarf TR_HARFLER[] = {
  {0x00E7, 2, 6, {0b01110,0b10000,0b10000,0b10000,0b01110,0b00100}},                          // ç
  {0x00C7, 0, 8, {0b01110,0b10001,0b10000,0b10000,0b10000,0b10001,0b01110,0b00100}},          // Ç
  {0x011F, 0, 8, {0b10001,0b01110,0b01111,0b10001,0b10001,0b01111,0b00001,0b01110}},          // ğ
  {0x011E,-2, 9, {0b10001,0b01110,0b01110,0b10001,0b10000,0b10111,0b10001,0b10001,0b01111}},  // Ğ
  {0x0131, 2, 5, {0b01100,0b00100,0b00100,0b00100,0b01110}},                                  // ı
  {0x0130,-1, 8, {0b00100,0b01110,0b00100,0b00100,0b00100,0b00100,0b00100,0b01110}},          // İ
  {0x00F6, 0, 7, {0b01010,0b00000,0b01110,0b10001,0b10001,0b10001,0b01110}},                  // ö
  {0x00D6,-1, 8, {0b01010,0b01110,0b10001,0b10001,0b10001,0b10001,0b10001,0b01110}},          // Ö
  {0x015F, 2, 6, {0b01111,0b10000,0b01110,0b00001,0b11110,0b00100}},                          // ş
  {0x015E, 0, 8, {0b01111,0b10000,0b10000,0b01110,0b00001,0b00001,0b11110,0b00100}},          // Ş
  {0x00FC, 0, 7, {0b01010,0b00000,0b10001,0b10001,0b10001,0b10011,0b01101}},                  // ü
  {0x00DC,-1, 8, {0b01010,0b10001,0b10001,0b10001,0b10001,0b10001,0b10001,0b01110}},          // Ü
  {0x00E2, 0, 7, {0b00100,0b01010,0b01110,0b00001,0b01111,0b10001,0b01111}},                  // â
};

// Metindeki bir sonraki harfi (UTF-8) oku, Unicode numarasını döndür
static uint16_t utf8Oku(const char*& p) {
  uint8_t c = *p++;
  if (c < 0x80) return c;
  if ((c & 0xE0) == 0xC0 && *p) {
    uint8_t c2 = *p++;
    return ((c & 0x1F) << 6) | (c2 & 0x3F);
  }
  if ((c & 0xF0) == 0xE0) {
    uint8_t c2 = *p ? *p++ : 0;
    uint8_t c3 = *p ? *p++ : 0;
    return ((c & 0x0F) << 12) | ((c2 & 0x3F) << 6) | (c3 & 0x3F);
  }
  return '?';
}

static void trHarfCiz(Adafruit_GFX& g, int x, int y, uint16_t kod, uint16_t renk, uint8_t boyut) {
  for (const TRHarf& h : TR_HARFLER) {
    if (h.kod != kod) continue;
    for (int r = 0; r < h.adet; r++)
      for (int s = 0; s < 5; s++)
        if (h.satir[r] & (0x10 >> s))
          g.fillRect(x + s * boyut, y + (h.ilkSatir + r) * boyut, boyut, boyut, renk);
    return;
  }
  char c = (kod < 128) ? (char)kod : '?';
  g.drawChar(x, y, c, renk, renk, boyut);   // arka plan = renk -> şeffaf
}

// Metin genişliği (piksel)
static int trGenislik(const char* s, uint8_t boyut) {
  int n = 0;
  while (*s) { utf8Oku(s); n++; }
  return n * 6 * boyut;
}

// Türkçe metin yaz. maksGen > 0 ise kelime kelime alt satıra kaydırır.
// Geriye bir sonraki satırın y değerini döndürür.
static int trYaz(Adafruit_GFX& g, int x0, int y0, const char* s, uint16_t renk,
                 uint8_t boyut, int maksGen = 0) {
  int x = x0, y = y0, adim = 6 * boyut;
  const char* p = s;
  while (*p) {
    if (maksGen > 0 && *p != ' ') {
      const char* q = p;
      int n = 0;
      while (*q && *q != ' ') { utf8Oku(q); n++; }
      if (x > x0 && (x - x0) + n * adim - boyut > maksGen) { x = x0; y += 10 * boyut; }
    }
    uint16_t kod = utf8Oku(p);
    if (kod == ' ' && x == x0 && y != y0) continue;   // yeni satırın başındaki boşluğu atla
    trHarfCiz(g, x, y, kod, renk, boyut);
    x += adim;
  }
  return y + 10 * boyut;
}
