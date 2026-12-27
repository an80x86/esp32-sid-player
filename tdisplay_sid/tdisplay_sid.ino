// LilyGO T-Display: SID (Commodore 64) müzik çalıcı
//
// Nasıl çalışıyor?
//  - .sid dosyası aslında C64 için yazılmış küçük bir programdır.
//  - c64.h içinde sahte bir C64 var: 64 KB bellek, 6502 işlemci, 1-2 SID çipi.
//  - İşlemci önce "init" kodunu, sonra saniyede 50 (veya daha fazla) kez "play" kodunu çalıştırır.
//  - SID taklidi ses üretir, ses 26 numaralı pinin DAC'ından hoparlöre gider.
//
// Bağlantı (transistörlü): GPIO26 -[1k]- BC546 baz | kolektör - 5V | emiter -[4x220 paralel]- hoparlör - G
//
// Düğmeler:
//   Sağ kısa  : sonraki dosya        Sağ basılı tut : 10 sn ileri sar (tuttukça devam)
//   Sol kısa  : önceki dosya         Sol basılı tut : 10 sn geri sar
//   İkisi birden: sonraki alt şarkı
//
// Yeni şarkı: .sid dosyalarını sid/ klasörüne koy ->
//   python3 tools/sid2h.py sid tdisplay_sid/tunes.h   ve yeniden yükle.

#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>
#include "driver/dac_continuous.h"
#include "c64.h"
// tunes.h: senin sid/ klasöründeki dosyalardan tools/sid2h.py ile üretilir (git'e eklenmez).
// Yoksa sadece test melodisini içeren tunes_test.h kullanılır.
#if __has_include("tunes.h")
#include "tunes.h"
#else
#include "tunes_test.h"
#endif

#define TFT_MOSI 19
#define TFT_SCLK 18
#define TFT_CS    5
#define TFT_DC   16
#define TFT_RST  23
#define TFT_BL    4
#define DUGME_SOL 0
#define DUGME_SAG 35

const uint32_t ORNEK_HIZI = 22050;
const int G = 240, Y = 135;
const int SARMA_SN = 10;

Adafruit_ST7789 tft = Adafruit_ST7789(&SPI, TFT_CS, TFT_DC, TFT_RST);
GFXcanvas16* tuval;

// ---------------- Ekran ile ses görevi arasındaki istekler ----------------
enum IstekTuru { YOK, YUKLE, ILERI, GERI };
volatile IstekTuru istek = YUKLE;
volatile int istekDosya = 0, istekAlt = 0;
volatile bool calisiyor = false;
volatile bool sariliyor = false;
int dosyaNo = 0, altSarki = 0;
unsigned long sarmaYazisiZaman = 0;
char sarmaYazisi[16] = "";

// ---------------- Ses görevi (çekirdek 0) ----------------
dac_continuous_handle_t dac;
volatile int yukTepe = 0;   // son ölçümdeki en yüksek işlemci yükü (%)
uint8_t sesTampon[2048];
int8_t osiloskop[G];
volatile int osiloskopYaz = 0;

void sessizlik() {
  memset(sesTampon, 153, 512);
  size_t y;
  dac_continuous_write(dac, sesTampon, 512, &y, -1);
}

void sesGorevi(void*) {
  for (;;) {
    IstekTuru i = istek;
    if (i != YOK) {
      istek = YOK;
      if (i == YUKLE) {
        calisiyor = false;
        c64::yukle(SID_DOSYALAR[istekDosya].veri, SID_DOSYALAR[istekDosya].boyut, istekAlt);
        Serial.printf("Yuklendi: %s / %s alt %d/%d %s cia=%d sid2=%04X %s\n", c64::bilgi.ad, c64::bilgi.yazar,
                      istekAlt + 1, c64::bilgi.sarkiSayisi, c64::bilgi.rsid ? "RSID" : "PSID",
                      c64::bilgi.cia, c64::sid2Adres, c64::bilgi.hata);
        calisiyor = true;
      } else {
        sariliyor = true;
        sessizlik();
        uint32_t saniyedeKare = ORNEK_HIZI / c64::karedekiOrnek;
        uint32_t adim = SARMA_SN * saniyedeKare;
        if (i == ILERI) {
          c64::ileriSar(adim);
        } else {   // geri: baştan yükle, hedefe kadar ileri sar
          uint32_t hedef = c64::kareNo > adim ? c64::kareNo - adim : 0;
          c64::yukle(SID_DOSYALAR[istekDosya].veri, SID_DOSYALAR[istekDosya].boyut, istekAlt);
          c64::ileriSar(hedef);
        }
        sariliyor = false;
      }
    }
    if (!calisiyor) { sessizlik(); continue; }

    uint32_t t0 = micros();
    c64::kare();
    uint32_t n = c64::karedekiOrnek;
    if (n > sizeof(sesTampon)) n = sizeof(sesTampon);
    for (uint32_t k = 0; k < n; k++) {
      int8_t o = c64::ornek();
      // Transistör ~0,65 V altında iletmez: sesi 52..254 aralığına yerleştir (orta 153)
      sesTampon[k] = (uint8_t)(153 + (o * 101) / 127);
      if ((k & 1) == 0) { osiloskop[osiloskopYaz] = o; osiloskopYaz = (osiloskopYaz + 1) % G; }
    }
    // Yük ölçümü: bu kareyi üretmek, çalma süresinin yüzde kaçı?
    uint32_t gecen = micros() - t0;
    uint32_t butce = (uint64_t)n * 1000000 / ORNEK_HIZI;
    { int y = (int)(gecen * 100 / butce); if (y > yukTepe) yukTepe = y; }
    size_t yazilan = 0;
    dac_continuous_write(dac, sesTampon, n, &yazilan, -1);
  }
}

// ---------------- Ekran ----------------
const char* notaAdi(uint16_t frek, int& oktav) {
  static const char* ADLAR[] = {"Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si"};
  float hz = frek * 985248.0f / 16777216.0f;
  if (hz < 20) { oktav = 0; return "-"; }
  int midi = (int)roundf(69 + 12 * log2f(hz / 440.0f));
  oktav = midi / 12 - 1;
  return ADLAR[((midi % 12) + 12) % 12];
}

void ekranCiz() {
  using namespace c64;
  uint16_t zemin = tft.color565(8, 8, 30);
  tuval->fillScreen(zemin);
  tuval->setTextWrap(false);

  tuval->setTextSize(2);
  tuval->setTextColor(ST77XX_YELLOW);
  tuval->setCursor(4, 3);
  tuval->print(bilgi.ad);
  tuval->setTextSize(1);
  tuval->setTextColor(tft.color565(160, 160, 220));
  tuval->setCursor(4, 22);
  tuval->print(bilgi.yazar);
  tuval->setCursor(4, 32);
  tuval->printf("%d/%d", dosyaNo + 1, SID_SAYISI);
  if (bilgi.sarkiSayisi > 1) tuval->printf("  alt %d/%d", altSarki + 1, bilgi.sarkiSayisi);
  if (sid2Adres) tuval->print("  2SID");
  if (bilgi.rsid) tuval->print("  RSID");
  if (bilgi.hata[0]) { tuval->setTextColor(ST77XX_RED); tuval->print("  "); tuval->print(bilgi.hata); }

  // Süre
  uint32_t sn = (uint32_t)saniye();
  tuval->setTextSize(2);
  tuval->setTextColor(ST77XX_WHITE);
  tuval->setCursor(178, 24);
  tuval->printf("%u:%02u", sn / 60, sn % 60);

  // 3 ses: seviye çubuğu + nota + dalga
  static const uint16_t RENK[3] = {0xF9E7, 0x07E0, 0x3D7F};
  tuval->setTextSize(1);
  for (int i = 0; i < 3; i++) {
    int x = 4 + i * 79;
    uint8_t kontrol = sid[0].reg[i * 7 + 4];
    uint16_t frek = sid[0].reg[i * 7] | (sid[0].reg[i * 7 + 1] << 8);
    int oktav;
    const char* nota = notaAdi(frek, oktav);
    const char* dalga = (kontrol & 0x80) ? "Gurultu" : (kontrol & 0x40) ? "Kare" : (kontrol & 0x20) ? "Testere" : (kontrol & 0x10) ? "Ucgen" : "-";
    int w = (int)(sid[0].seviye[i] * 74 / 255);
    tuval->drawRect(x, 44, 75, 8, tft.color565(60, 60, 100));
    tuval->fillRect(x + 1, 45, w, 6, RENK[i]);
    tuval->setTextColor(RENK[i]);
    tuval->setCursor(x, 55);
    if (nota[0] == '-') tuval->printf("%d: -", i + 1);
    else tuval->printf("%d: %s%d", i + 1, nota, oktav);
    tuval->setTextColor(tft.color565(150, 150, 150));
    tuval->setCursor(x, 65);
    tuval->print(dalga);
  }

  // Osiloskop
  int orta = 104;
  tuval->drawFastHLine(0, orta, G, tft.color565(30, 30, 70));
  int bas = osiloskopYaz;
  int oncekiY = orta;
  for (int x = 0; x < G; x++) {
    int yy = orta - osiloskop[(bas + x) % G] * 30 / 128;
    if (x) tuval->drawLine(x - 1, oncekiY, x, yy, ST77XX_CYAN);
    oncekiY = yy;
  }

  // Sarma göstergesi
  if (sariliyor || millis() - sarmaYazisiZaman < 700) {
    tuval->fillRoundRect(70, 80, 100, 30, 6, tft.color565(40, 50, 140));
    tuval->setTextSize(2);
    tuval->setTextColor(ST77XX_WHITE);
    tuval->setCursor(84, 88);
    tuval->print(sariliyor ? "Sariyor" : sarmaYazisi);
  }
  tft.drawRGBBitmap(0, 0, tuval->getBuffer(), G, Y);
}

// ---------------- Düğmeler: kısa basış / basılı tutma / ikisi birden ----------------
bool ikisiBirden = false;
void sar(bool ileri);

struct Dugme {
  int pin;
  bool basili = false;
  unsigned long basZaman = 0, sonTekrar = 0;
  bool tutuldu = false;

  // Döndürür: 1 = kısa basış bitti (bırakıldı)
  int guncelle(bool ileri) {
    bool simdi = digitalRead(pin) == LOW;
    unsigned long t = millis();
    int olay = 0;
    if (simdi && !basili) { basZaman = t; tutuldu = false; }
    if (simdi && !ikisiBirden && t - basZaman > 500 && t - sonTekrar > 400) {   // basılı tutuluyor
      tutuldu = true;
      sonTekrar = t;
      sar(ileri);
    }
    if (!simdi && basili && !tutuldu && t - basZaman > 30) olay = 1;
    basili = simdi;
    return olay;
  }
};
Dugme sol{DUGME_SOL}, sag{DUGME_SAG};

void dosyaYukle(int no, int alt) {
  dosyaNo = no;
  altSarki = alt;
  istekDosya = no;
  istekAlt = alt;
  istek = YUKLE;
}
int baslangicAlt(int no) { return c64::be16(SID_DOSYALAR[no].veri + 16) - 1; }

void sar(bool ileri) {
  if (istek != YOK || sariliyor) return;
  istek = ileri ? ILERI : GERI;
  snprintf(sarmaYazisi, sizeof(sarmaYazisi), ileri ? ">> +%ds" : "<< -%ds", SARMA_SN);
  sarmaYazisiZaman = millis();
}

void dugmeler() {
  bool solB = digitalRead(DUGME_SOL) == LOW, sagB = digitalRead(DUGME_SAG) == LOW;
  if (solB && sagB && !ikisiBirden) {
    ikisiBirden = true;
    int n = c64::bilgi.sarkiSayisi ? c64::bilgi.sarkiSayisi : 1;
    dosyaYukle(dosyaNo, (altSarki + 1) % n);
  }
  int solOlay = sol.guncelle(false);
  int sagOlay = sag.guncelle(true);
  if (ikisiBirden) {
    if (!solB && !sagB) ikisiBirden = false;
    return;   // ikisi birden basılırken kısa basışları yok say
  }
  if (sagOlay) { int n = (dosyaNo + 1) % SID_SAYISI; dosyaYukle(n, baslangicAlt(n)); }
  if (solOlay) { int n = (dosyaNo + SID_SAYISI - 1) % SID_SAYISI; dosyaYukle(n, baslangicAlt(n)); }
}

void setup() {
  Serial.begin(115200);
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
  pinMode(DUGME_SOL, INPUT_PULLUP);
  pinMode(DUGME_SAG, INPUT);

  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.init(135, 240);
  tft.setRotation(1);
  tft.setSPISpeed(40000000);
  tft.fillScreen(ST77XX_BLACK);

  c64::bellek = (uint8_t*)malloc(65536);
  tuval = new GFXcanvas16(G, Y);
  if (!c64::bellek || !tuval->getBuffer()) { Serial.println("Bellek yetersiz!"); while (1) delay(1000); }
  c64::baslat(ORNEK_HIZI);

  dac_continuous_config_t ayar = {
    .chan_mask = DAC_CHANNEL_MASK_CH1,   // GPIO 26
    .desc_num = 4,
    .buf_size = 1024,
    .freq_hz = ORNEK_HIZI,
    .offset = 0,
    .clk_src = DAC_DIGI_CLK_SRC_DEFAULT,
    .chan_mode = DAC_CHANNEL_MODE_SIMUL,
  };
  esp_err_t e = dac_continuous_new_channels(&ayar, &dac);
  if (e == ESP_OK) e = dac_continuous_enable(dac);
  Serial.printf("DAC: %s, %d SID dosyasi\n", esp_err_to_name(e), SID_SAYISI);

  dosyaYukle(0, baslangicAlt(0));
  xTaskCreatePinnedToCore(sesGorevi, "ses", 8192, nullptr, 5, nullptr, 0);
}

// Seri port komutları (test için): n=sonraki p=önceki f=ileri b=geri s=alt şarkı
void seriKomut() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'n') { int n = (dosyaNo + 1) % SID_SAYISI; dosyaYukle(n, baslangicAlt(n)); }
    if (c == 'p') { int n = (dosyaNo + SID_SAYISI - 1) % SID_SAYISI; dosyaYukle(n, baslangicAlt(n)); }
    if (c == 'f') sar(true);
    if (c == 'b') sar(false);
    if (c == 's') { int n = c64::bilgi.sarkiSayisi ? c64::bilgi.sarkiSayisi : 1; dosyaYukle(dosyaNo, (altSarki + 1) % n); }
  }
}

unsigned long sonRapor = 0;
void loop() {
  dugmeler();
  seriKomut();
  if (calisiyor) ekranCiz();
  if (millis() - sonRapor > 2000) {
    sonRapor = millis();
    Serial.printf("[%d] %s  t=%.0fs  yuk=%d%%\n", dosyaNo + 1, c64::bilgi.ad, c64::saniye(), yukTepe);
    yukTepe = 0;
  }
  delay(30);
}
