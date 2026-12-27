// LilyGO T-Display MÜZİK KUTUSU
//
// - Menüden şarkı seç (Üsküdar, Twinkle, Do-Re-Mi) -> buzzer çalar, ekranda söz + nota
// - Dokunmatik piyano: kablolara dokununca nota çalar
// - Telefondan kontrol: Wi-Fi "ESP32-Muzik" (şifre muzik1234) -> http://192.168.4.1
// - Türkçe harfler ekranda doğru görünür
//
// Bağlantılar:
//   Pasif buzzer (+) -> 26, (-) -> G
//   Piyano tuşları (birer kablo, ucuna dokunulacak):
//     Do -> 32   Re -> 33   Mi -> 27   Fa -> 2   Sol -> 15   La -> 13
//
// Düğmeler:
//   Menüde : Sol = aşağı in, Sağ = başlat
//   Şarkıda: Sol = duraklat/devam, Sağ = menüye dön
//   Piyanoda: Sağ = menüye dön

#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>
#include "turkce_yazi.h"
#include "sarkilar.h"
#include "web.h"

#define TFT_MOSI 19
#define TFT_SCLK 18
#define TFT_CS    5
#define TFT_DC   16
#define TFT_RST  23
#define TFT_BL    4
#define DUGME_SOL 0
#define DUGME_SAG 35

const int BUZZER_PIN = 26;
const int OKTAV = 4;

const int G = 240, Y = 135;
Adafruit_ST7789 tft = Adafruit_ST7789(&SPI, TFT_CS, TFT_DC, TFT_RST);
GFXcanvas16 tuval(G, Y);

uint16_t ZEMIN;
uint16_t notaRengi(int n) {
  static const uint16_t R[] = {0xF800, 0xFC00, 0xFFE0, 0x87E0, 0x07E0, 0x07FF, 0x041F, 0x781F, 0xF81F, 0xFB56, 0xFDA0, 0xF800};
  return R[n % 12];
}
void ekranaGonder() { tft.drawRGBBitmap(0, 0, tuval.getBuffer(), G, Y); }

// ---------------- Düğmeler (bir basış = bir olay) ----------------
bool oncekiSol = false, oncekiSag = false;
unsigned long sonDegisim = 0;
bool solBasildi() {
  bool simdi = digitalRead(DUGME_SOL) == LOW;
  bool olay = simdi && !oncekiSol && millis() - sonDegisim > 150;
  if (simdi != oncekiSol) sonDegisim = millis();
  oncekiSol = simdi;
  return olay;
}
bool sagBasildi() {
  bool simdi = digitalRead(DUGME_SAG) == LOW;
  bool olay = simdi && !oncekiSag && millis() - sonDegisim > 150;
  if (simdi != oncekiSag) sonDegisim = millis();
  oncekiSag = simdi;
  return olay;
}

// ---------------- Menü ----------------
const int PIYANO_NO = SARKI_SAYISI;      // menüde şarkılardan sonra
const int MENU_ADET = SARKI_SAYISI + 1;
const char* menuIsim(int i) { return i < SARKI_SAYISI ? SARKILAR[i].isim : "Dokunmatik piyano"; }
int seciliMenu = 0;

void menuCiz() {
  tuval.fillScreen(ZEMIN);
  trYaz(tuval, 6, 6, "Müzik Kutusu", ST77XX_YELLOW, 2);
  for (int i = 0; i < MENU_ADET; i++) {
    int y = 30 + i * 21;
    if (i == seciliMenu) tuval.fillRoundRect(2, y - 3, G - 4, 19, 4, tft.color565(45, 60, 150));
    trYaz(tuval, 10, y + 2, menuIsim(i), i == seciliMenu ? ST77XX_WHITE : tft.color565(170, 170, 200), 1);
    if (i == seciliMenu) trYaz(tuval, G - 20, y + 2, ">", ST77XX_YELLOW, 1);
  }
  trYaz(tuval, 4, 116, "Sol: aşağı  Sağ: başlat", tft.color565(120, 120, 160), 1);
  trYaz(tuval, 4, 126, "WiFi ESP32-Muzik  192.168.4.1", tft.color565(90, 200, 120), 1);
  ekranaGonder();
}

// Menüde bekle; seçim (düğme veya telefon) gelince numarasını döndür
int menuCalistir() {
  durumYazisi = "Menü";
  menuCiz();
  while (true) {
    sunucu.handleClient();
    if (webIstek >= 0) {
      int s = webIstek;
      webIstek = -1;
      if (s != ISTEK_DUR) { seciliMenu = s; return s; }
    }
    if (solBasildi()) { seciliMenu = (seciliMenu + 1) % MENU_ADET; menuCiz(); }
    if (sagBasildi()) return seciliMenu;
    delay(10);
  }
}

// ---------------- Şarkı çalma ----------------
bool durdur = false;
bool duraklat = false;

// Bekle ama bu sırada düğmelere ve telefona bak
void bekle(int ms) {
  unsigned long bas = millis();
  while (millis() - bas < (unsigned long)ms || duraklat) {
    sunucu.handleClient();
    if (webIstek >= 0) { durdur = true; duraklat = false; }   // telefondan yeni istek -> bu şarkıyı bitir
    if (sagBasildi())  { durdur = true; duraklat = false; }
    if (solBasildi())  { duraklat = !duraklat; if (duraklat) noTone(BUZZER_PIN); }
    if (durdur) return;
    delay(5);
  }
}

void sarkiCiz(const Sarki& s, int kita, int satir, int notaNo) {
  const Satir& st = s.satirlar[satir];
  const Nota& n = st.notalar[notaNo];
  tuval.fillScreen(ZEMIN);

  char ust[48];
  snprintf(ust, sizeof(ust), "Kıta %d/%d  Satır %d/%d", kita + 1, s.kitaSayisi, satir + 1, s.satirSayisi);
  trYaz(tuval, 4, 4, ust, tft.color565(150, 150, 200), 1);

  trYaz(tuval, 4, 20, s.sozler[kita * s.satirSayisi + satir], ST77XX_WHITE, 2, G - 8);

  tuval.setTextSize(4);
  tuval.setTextColor(notaRengi(n.ses));
  tuval.setCursor(6, 66);
  tuval.print(NOTA_ISIM[n.ses]);
  char hz[16];
  snprintf(hz, sizeof(hz), "%d Hz", NOTA_HZ[n.ses] * OKTAV);
  trYaz(tuval, 6, 104, hz, tft.color565(180, 180, 180), 1);

  // Çubuklar: genişlik = süre, yükseklik = perde
  int x0 = 106, alan = G - x0 - 4, toplam = 0;
  for (int i = 0; i < st.adet; i++) toplam += st.notalar[i].sure;
  int x = x0;
  for (int i = 0; i < st.adet; i++) {
    int w = alan * st.notalar[i].sure / toplam;
    int h = 10 + st.notalar[i].ses * 5;
    uint16_t renk = (i == notaNo) ? notaRengi(st.notalar[i].ses) : tft.color565(60, 60, 95);
    tuval.fillRoundRect(x + 1, 131 - h, w - 2, h, 3, renk);
    x += w;
  }
  if (duraklat) trYaz(tuval, G - 70, 4, "DURAKLADI", ST77XX_ORANGE, 1);
  ekranaGonder();
}

void sarkiCal(const Sarki& s) {
  durdur = false;
  duraklat = false;
  durumYazisi = String("Çalıyor: ") + s.isim;
  Serial.printf("Caliyor: %s\n", s.isim);
  for (int k = 0; k < s.kitaSayisi && !durdur; k++) {
    for (int sat = 0; sat < s.satirSayisi && !durdur; sat++) {
      const Satir& st = s.satirlar[sat];
      for (int i = 0; i < st.adet && !durdur; i++) {
        const Nota& n = st.notalar[i];
        int ms = n.sure * s.sekizlikMs;
        sarkiCiz(s, k, sat, i);
        if (n.ses != SUS) tone(BUZZER_PIN, NOTA_HZ[n.ses] * OKTAV);
        bekle(ms * 9 / 10);
        noTone(BUZZER_PIN);
        bekle(ms / 10);
      }
    }
    bekle(s.sekizlikMs * 4);
  }
  noTone(BUZZER_PIN);
}

// ---------------- Dokunmatik piyano ----------------
const int TUS_PIN[]  = {32, 33, 27, 2, 15, 13};
const int TUS_NOTA[] = {DO4, RE4, MI4, FA4, SOL4, LA4};
const int TUS_ADET = 6;
uint32_t tusEsik[TUS_ADET];

void piyanoCiz(int basili) {
  tuval.fillScreen(ZEMIN);
  trYaz(tuval, 6, 6, "Dokunmatik Piyano", ST77XX_YELLOW, 2);
  if (basili >= 0) {
    tuval.setTextSize(3);
    tuval.setTextColor(notaRengi(TUS_NOTA[basili]));
    tuval.setCursor(170, 30);
    tuval.print(NOTA_ISIM[TUS_NOTA[basili]]);
  }
  trYaz(tuval, 6, 32, "Kablolara dokun!", tft.color565(170, 170, 200), 1);
  trYaz(tuval, 6, 44, "Sağ düğme: menü", tft.color565(120, 120, 160), 1);
  int w = G / TUS_ADET;
  for (int i = 0; i < TUS_ADET; i++) {
    uint16_t renk = (i == basili) ? notaRengi(TUS_NOTA[i]) : ST77XX_WHITE;
    tuval.fillRoundRect(i * w + 2, 60, w - 4, 72, 5, renk);
    tuval.setTextSize(1);
    tuval.setTextColor(ST77XX_BLACK);
    tuval.setCursor(i * w + 8, 110);
    tuval.print(NOTA_ISIM[TUS_NOTA[i]]);
    tuval.setCursor(i * w + 8, 120);
    tuval.print(TUS_PIN[i]);
  }
  ekranaGonder();
}

void piyanoCalistir() {
  durumYazisi = "Dokunmatik piyano";
  // Kalibrasyon: dokunulmamışken her pinin normal değerini ölç
  for (int i = 0; i < TUS_ADET; i++) {
    uint32_t top = 0;
    for (int k = 0; k < 8; k++) { top += touchRead(TUS_PIN[i]); delay(5); }
    tusEsik[i] = (top / 8) * 6 / 10;   // normalin %60'ının altı = dokunuldu
    Serial.printf("Tus %d (pin %d) normal=%lu esik=%lu\n", i, TUS_PIN[i], top / 8, tusEsik[i]);
  }
  int onceki = -2;
  while (true) {
    sunucu.handleClient();
    if (webIstek >= 0 || sagBasildi()) break;
    int basili = -1;
    uint32_t enDusuk = UINT32_MAX;
    for (int i = 0; i < TUS_ADET; i++) {
      uint32_t v = touchRead(TUS_PIN[i]);
      if (v < tusEsik[i] && v < enDusuk) { enDusuk = v; basili = i; }
    }
    if (basili != onceki) {
      if (basili >= 0) tone(BUZZER_PIN, NOTA_HZ[TUS_NOTA[basili]] * OKTAV);
      else noTone(BUZZER_PIN);
      piyanoCiz(basili);
      onceki = basili;
    }
    delay(15);
  }
  noTone(BUZZER_PIN);
}

// ---------------- Ana program ----------------
const char* isimler[SARKI_SAYISI];

void setup() {
  Serial.begin(115200);
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
  pinMode(DUGME_SOL, INPUT_PULLUP);
  pinMode(DUGME_SAG, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.init(135, 240);
  tft.setRotation(1);
  tft.setSPISpeed(40000000);
  ZEMIN = tft.color565(10, 10, 35);

  for (int i = 0; i < SARKI_SAYISI; i++) isimler[i] = SARKILAR[i].isim;
  webKur(isimler, SARKI_SAYISI, PIYANO_NO);
  Serial.printf("Hazir. WiFi: %s  IP: %s\n", AG_ADI, WiFi.softAPIP().toString().c_str());
}

void loop() {
  int secim = menuCalistir();
  if (secim < SARKI_SAYISI) sarkiCal(SARKILAR[secim]);
  else if (secim == PIYANO_NO) piyanoCalistir();
}
