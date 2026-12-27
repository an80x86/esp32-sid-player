// Şarkılar: her şarkı satırlardan, her satır notalardan oluşur.
// Notalar tüm kıtalarda aynı, sözler kıtaya göre değişir.
#pragma once

// Nota listesi (Hz). OKTAV ile çarpılıp çalınır.
enum NotaNo { MI3, SOLd3, LA3, SI3, DO4, RE4, MI4, FA4, SOL4, LA4, SI4, DO5, SUS };
static const int   NOTA_HZ[]   = {165, 208, 220, 247, 262, 294, 330, 349, 392, 440, 494, 523, 0};
static const char* NOTA_ISIM[] = {"Mi", "Sol#", "La", "Si", "Do", "Re", "Mi", "Fa", "Sol", "La", "Si", "Do", "-"};

struct Nota { uint8_t ses; uint8_t sure; };   // sure: sekizlik nota sayısı
struct Satir { const Nota* notalar; uint8_t adet; };
struct Sarki {
  const char* isim;
  const Satir* satirlar;
  uint8_t satirSayisi;
  uint8_t kitaSayisi;
  const char* const* sozler;   // [kita * satirSayisi + satir]
  int sekizlikMs;              // hız
};

#define SATIR(n) {n, sizeof(n) / sizeof(n[0])}

// ---------------- Üsküdar'a Gider İken (geleneksel) ----------------
// Notalar kulaktan çıkarılmış basit bir versiyondur.
static const Nota u1[]  = {{MI3,1},{LA3,1},{LA3,1},{SI3,1},{DO4,1},{SI3,1},{LA3,1},{LA3,1}};
static const Nota u2[]  = {{SOLd3,1},{LA3,1},{SI3,1},{LA3,1},{SOLd3,2},{MI3,4}};
static const Nota u3[]  = {{MI3,1},{LA3,1},{LA3,1},{SI3,1},{DO4,1},{SI3,1},{LA3,1},{LA3,1}};
static const Nota u4[]  = {{SOLd3,1},{LA3,1},{SI3,1},{DO4,1},{SI3,1},{LA3,2},{LA3,4}};
static const Nota u5[]  = {{DO4,1},{DO4,1},{RE4,1},{MI4,1},{MI4,1},{RE4,1},{DO4,1},{SI3,1}};
static const Nota u6[]  = {{DO4,1},{RE4,1},{DO4,1},{SI3,2},{MI3,4}};
static const Nota u7[]  = {{MI4,1},{MI4,1},{FA4,1},{MI4,1},{RE4,1},{DO4,1},{SI3,1},{DO4,1}};
static const Nota u8[]  = {{RE4,1},{DO4,1},{SI3,1},{LA3,1},{SOLd3,4}};
static const Nota u9[]  = {{MI3,1},{LA3,1},{LA3,1},{SI3,1},{DO4,1},{SI3,1},{LA3,1},{LA3,1}};
static const Nota u10[] = {{SOLd3,1},{LA3,1},{SI3,1},{DO4,1},{SI3,1},{LA3,1},{SOLd3,1},{LA3,4}};
static const Satir USKUDAR_SATIR[] = {SATIR(u1),SATIR(u2),SATIR(u3),SATIR(u4),SATIR(u5),
                                      SATIR(u6),SATIR(u7),SATIR(u8),SATIR(u9),SATIR(u10)};
static const char* const USKUDAR_SOZ[] = {
  // 1. kıta
  "Üsküdar'a gider iken", "aldı da bir yağmur", "Kâtibimin setresi", "uzun eteği çamur",
  "Kâtip uykudan uyanmış", "gözleri mahmur", "Kâtip benim ben kâtibin", "el ne karışır",
  "Kâtibime kolalı da", "gömlek ne güzel yaraşır",
  // 2. kıta
  "Üsküdar'a gider iken", "bir mendil buldum", "Mendilimin içine", "lokum doldurdum",
  "Kâtibimi arar iken", "yanımda buldum", "Kâtip benim ben kâtibin", "el ne karışır",
  "Kâtibime kolalı da", "gömlek ne güzel yaraşır",
};

// ---------------- Twinkle Twinkle Little Star (halk ezgisi) ----------------
static const Nota t1[] = {{DO4,2},{DO4,2},{SOL4,2},{SOL4,2},{LA4,2},{LA4,2},{SOL4,4}};
static const Nota t2[] = {{FA4,2},{FA4,2},{MI4,2},{MI4,2},{RE4,2},{RE4,2},{DO4,4}};
static const Nota t3[] = {{SOL4,2},{SOL4,2},{FA4,2},{FA4,2},{MI4,2},{MI4,2},{RE4,4}};
static const Satir TWINKLE_SATIR[] = {SATIR(t1),SATIR(t2),SATIR(t3),SATIR(t3),SATIR(t1),SATIR(t2)};
static const char* const TWINKLE_SOZ[] = {
  "Twinkle, twinkle, little star", "How I wonder what you are",
  "Up above the world so high", "Like a diamond in the sky",
  "Twinkle, twinkle, little star", "How I wonder what you are",
};

// ---------------- Do-Re-Mi gamı ----------------
static const Nota g1[] = {{DO4,2},{RE4,2},{MI4,2},{FA4,2},{SOL4,2},{LA4,2},{SI4,2},{DO5,4}};
static const Nota g2[] = {{DO5,2},{SI4,2},{LA4,2},{SOL4,2},{FA4,2},{MI4,2},{RE4,2},{DO4,4}};
static const Satir GAM_SATIR[] = {SATIR(g1), SATIR(g2)};
static const char* const GAM_SOZ[] = {"Çıkış: Do Re Mi Fa Sol La Si Do", "İniş: Do Si La Sol Fa Mi Re Do"};

static const Sarki SARKILAR[] = {
  {"Üsküdar'a Gider İken", USKUDAR_SATIR, 10, 2, USKUDAR_SOZ, 220},
  {"Twinkle Twinkle",      TWINKLE_SATIR, 6,  1, TWINKLE_SOZ, 175},
  {"Do-Re-Mi gamı",        GAM_SATIR,     2,  1, GAM_SOZ,     150},
};
static const int SARKI_SAYISI = sizeof(SARKILAR) / sizeof(SARKILAR[0]);
