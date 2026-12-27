// LilyGO T-Display: zıplayan renkli toplar animasyonu
//
// Nasıl çalışıyor?
// 1) Her kareyi önce bellekteki görünmez bir "tuval"e (canvas) çiziyoruz.
// 2) Bitmiş kareyi tek seferde ekrana gönderiyoruz -> titreme olmuyor.
// 3) Bunu saniyede onlarca kez tekrarlayınca hareket görüyoruz (film şeridi gibi).
//
// Sol düğme (GPIO 0): top ekle   |   Sağ düğme (GPIO 35): renkleri karıştır

#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>

#define TFT_MOSI 19
#define TFT_SCLK 18
#define TFT_CS    5
#define TFT_DC   16
#define TFT_RST  23
#define TFT_BL    4
#define DUGME_SOL 0
#define DUGME_SAG 35

const int G = 240, Y = 135;   // ekran genişlik / yükseklik (yatay)

Adafruit_ST7789 tft = Adafruit_ST7789(&SPI, TFT_CS, TFT_DC, TFT_RST);
GFXcanvas16 tuval(G, Y);      // bellekte 240x135 piksellik çizim alanı

struct Top {
  float x, y;     // konum
  float vx, vy;   // hız
  int r;          // yarıçap
  uint16_t renk;
};

const int MAKS_TOP = 12;
Top toplar[MAKS_TOP];
int topSayisi = 5;

uint16_t rastgeleRenk() {
  // parlak renkler: kırmızı, yeşil, mavi bileşenlerinden en az biri yüksek
  return tft.color565(random(80, 256), random(80, 256), random(80, 256));
}

void topOlustur(Top &t) {
  t.r = random(6, 16);
  t.x = random(t.r, G - t.r);
  t.y = random(t.r, Y - t.r);
  t.vx = random(-30, 31) / 10.0;
  t.vy = random(-30, 31) / 10.0;
  if (abs(t.vx) < 1) t.vx = 1.5;
  t.renk = rastgeleRenk();
}

void setup() {
  Serial.begin(115200);
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
  pinMode(DUGME_SOL, INPUT_PULLUP);
  pinMode(DUGME_SAG, INPUT);

  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);  // donanım SPI = hızlı
  tft.init(135, 240);
  tft.setRotation(1);
  tft.setSPISpeed(40000000);                  // 40 MHz

  randomSeed(esp_random());
  for (int i = 0; i < MAKS_TOP; i++) topOlustur(toplar[i]);
  Serial.println("Animasyon basladi");
}

unsigned long sonDugme = 0;
unsigned long fpsZaman = 0;
int kare = 0, fps = 0;

void loop() {
  // --- Düğmeler (basılınca 0 okunur) ---
  if (millis() - sonDugme > 250) {
    if (digitalRead(DUGME_SOL) == LOW) {
      topSayisi = (topSayisi < MAKS_TOP) ? topSayisi + 1 : 1;
      sonDugme = millis();
    }
    if (digitalRead(DUGME_SAG) == LOW) {
      for (int i = 0; i < MAKS_TOP; i++) toplar[i].renk = rastgeleRenk();
      sonDugme = millis();
    }
  }

  // --- Fizik: topları hareket ettir, kenara çarpınca sektir ---
  for (int i = 0; i < topSayisi; i++) {
    Top &t = toplar[i];
    t.vy += 0.15;              // yerçekimi
    t.x += t.vx;
    t.y += t.vy;
    if (t.x < t.r)      { t.x = t.r;      t.vx = -t.vx; }
    if (t.x > G - t.r)  { t.x = G - t.r;  t.vx = -t.vx; }
    if (t.y < t.r)      { t.y = t.r;      t.vy = -t.vy; }
    if (t.y > Y - t.r)  { t.y = Y - t.r;  t.vy = -t.vy * 0.98; // zemine çarpma
                          if (abs(t.vy) < 2) t.vy = -random(40, 70) / 10.0; } // durursa yeniden zıplat
  }

  // --- Çizim: önce tuvale ---
  tuval.fillScreen(tft.color565(10, 10, 40));          // koyu lacivert zemin
  for (int i = 0; i < topSayisi; i++) {
    Top &t = toplar[i];
    tuval.fillCircle(t.x + 2, t.y + 3, t.r, tft.color565(0, 0, 15));  // gölge
    tuval.fillCircle(t.x, t.y, t.r, t.renk);
    tuval.fillCircle(t.x - t.r / 3, t.y - t.r / 3, max(2, t.r / 4), ST77XX_WHITE); // parlama
  }
  tuval.setTextColor(ST77XX_WHITE);
  tuval.setTextSize(1);
  tuval.setCursor(4, 4);
  tuval.printf("Top: %d   FPS: %d", topSayisi, fps);

  // --- Bitmiş kareyi ekrana tek seferde gönder ---
  tft.drawRGBBitmap(0, 0, tuval.getBuffer(), G, Y);

  // --- Saniyede kaç kare çizdiğimizi say ---
  kare++;
  if (millis() - fpsZaman >= 1000) {
    fps = kare;
    kare = 0;
    fpsZaman = millis();
    Serial.printf("FPS: %d\n", fps);
  }
}
