// LilyGO T-Display: "Üsküdar'a Gider İken" - buzzer ile çal, ekranda göster
//
// Bağlantı: Pasif buzzer (+) -> 26, (-) -> G
//
// Ekran:
//   Üstte  : o satırın sözü
//   Ortada : çalan nota (büyük harf) ve frekansı
//   Altta  : satırdaki notalar çubuk olarak (yüksek nota = uzun çubuk), çalan nota parlıyor
//
// Sol düğme (GPIO 0): duraklat / devam   |   Sağ düğme (GPIO 35): sonraki satıra atla
//
// Not: Ekranın hazır yazı tipinde Türkçe harfler (ü, ş, ı...) yok, o yüzden düz harf kullanıldı.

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

const int BUZZER_PIN = 26;
const int OKTAV = 4;
const int SEKIZLIK = 220;     // bir sekizlik notanın süresi (ms)
const int KITA_SAYISI = 3;

const int G = 240, Y = 135;
Adafruit_ST7789 tft = Adafruit_ST7789(&SPI, TFT_CS, TFT_DC, TFT_RST);
GFXcanvas16 tuval(G, Y);

// --- Notalar ---
enum { MI_, SOLd_, LA, SI, DO, RE, MI, FA, SUS };
const int   FREKANS[] = {165, 208, 220, 247, 262, 294, 330, 349, 0};
const char* ISIM[]    = {"Mi", "Sol#", "La", "Si", "Do", "Re", "Mi", "Fa", "-"};
const uint16_t RENKLER[] = {0xF800, 0xFC00, 0xFFE0, 0x07E0, 0x07FF, 0x001F, 0xF81F, 0xFB56, 0x0000};

struct Nota { uint8_t ses; uint8_t sure; };   // sure: sekizlik sayısı

struct Satir {
  const char* soz;
  const Nota* notalar;
  uint8_t adet;
};

// Her satır: söz + notaları
const Nota s1[] = {{MI_,1},{LA,1},{LA,1},{SI,1},{DO,1},{SI,1},{LA,1},{LA,1}};
const Nota s2[] = {{SOLd_,1},{LA,1},{SI,1},{LA,1},{SOLd_,2},{MI_,4}};
const Nota s3[] = {{MI_,1},{LA,1},{LA,1},{SI,1},{DO,1},{SI,1},{LA,1},{LA,1}};
const Nota s4[] = {{SOLd_,1},{LA,1},{SI,1},{DO,1},{SI,1},{LA,2},{LA,4}};
const Nota s5[] = {{DO,1},{DO,1},{RE,1},{MI,1},{MI,1},{RE,1},{DO,1},{SI,1}};
const Nota s6[] = {{DO,1},{RE,1},{DO,1},{SI,2},{MI_,4}};
const Nota s7[] = {{MI,1},{MI,1},{FA,1},{MI,1},{RE,1},{DO,1},{SI,1},{DO,1}};
const Nota s8[] = {{RE,1},{DO,1},{SI,1},{LA,1},{SOLd_,4}};
const Nota s9[] = {{MI_,1},{LA,1},{LA,1},{SI,1},{DO,1},{SI,1},{LA,1},{LA,1}};
const Nota s10[] = {{SOLd_,1},{LA,1},{SI,1},{DO,1},{SI,1},{LA,1},{SOLd_,1},{LA,4}};

#define SATIR(soz, n) {soz, n, sizeof(n) / sizeof(n[0])}
const Satir SARKI[] = {
  SATIR("Uskudar'a gider iken", s1),
  SATIR("aldi da bir yagmur", s2),
  SATIR("Katibimin setresi", s3),
  SATIR("uzun etegi camur", s4),
  SATIR("Katip uykudan uyanmis", s5),
  SATIR("gozleri mahmur", s6),
  SATIR("Katip benim ben katibin", s7),
  SATIR("el ne karisir", s8),
  SATIR("Katibime kolali da", s9),
  SATIR("gomlek ne guzel yarasir", s10),
};
const int SATIR_SAYISI = sizeof(SARKI) / sizeof(SARKI[0]);

// --- Ekrana bir kare çiz ---
void ciz(int kita, int satir, int notaNo) {
  const Satir &s = SARKI[satir];
  const Nota &n = s.notalar[notaNo];

  tuval.fillScreen(tft.color565(10, 10, 35));

  // Üst bilgi
  tuval.setTextSize(1);
  tuval.setTextColor(tft.color565(150, 150, 200));
  tuval.setCursor(4, 3);
  tuval.printf("Kita %d/%d   Satir %d/%d", kita + 1, KITA_SAYISI, satir + 1, SATIR_SAYISI);

  // Söz
  tuval.setTextSize(2);
  tuval.setTextColor(ST77XX_WHITE);
  tuval.setCursor(4, 16);
  tuval.print(s.soz);

  // Çalan nota (büyük) + frekans
  tuval.setTextSize(4);
  tuval.setTextColor(RENKLER[n.ses]);
  tuval.setCursor(8, 52);
  tuval.print(ISIM[n.ses]);
  tuval.setTextSize(1);
  tuval.setTextColor(tft.color565(180, 180, 180));
  tuval.setCursor(8, 96);
  tuval.printf("%d Hz", FREKANS[n.ses] * OKTAV);

  // Çubuklar: satırdaki notalar, yükseklik = notanın perdesi
  int x0 = 110, genislikToplam = G - x0 - 4;
  int toplamSure = 0;
  for (int i = 0; i < s.adet; i++) toplamSure += s.notalar[i].sure;
  int x = x0;
  for (int i = 0; i < s.adet; i++) {
    int w = genislikToplam * s.notalar[i].sure / toplamSure;
    int h = 12 + s.notalar[i].ses * 9;               // yüksek nota = uzun çubuk
    int y = 128 - h;
    uint16_t renk = (i == notaNo) ? RENKLER[s.notalar[i].ses]
                                  : tft.color565(60, 60, 90);
    tuval.fillRoundRect(x + 1, y, w - 2, h, 3, renk);
    x += w;
  }

  tft.drawRGBBitmap(0, 0, tuval.getBuffer(), G, Y);
}

// --- Düğmeler ---
bool duraklat = false;
bool atla = false;
unsigned long sonDugme = 0;

void dugmeleriOku() {
  if (millis() - sonDugme < 300) return;
  if (digitalRead(DUGME_SOL) == LOW) { duraklat = !duraklat; sonDugme = millis(); }
  if (digitalRead(DUGME_SAG) == LOW) { atla = true; sonDugme = millis(); }
}

// Düğmelere bakarak bekle (delay yerine)
void bekle(int ms) {
  unsigned long bas = millis();
  while (millis() - bas < (unsigned long)ms) {
    dugmeleriOku();
    if (atla) return;
    delay(5);
  }
}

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

  // Açılış ekranı
  tft.fillScreen(tft.color565(10, 10, 35));
  tft.setTextColor(ST77XX_YELLOW);
  tft.setTextSize(3);
  tft.setCursor(20, 35);
  tft.print("Uskudar'a");
  tft.setCursor(20, 70);
  tft.print("Gider Iken");
  delay(2000);
}

void loop() {
  for (int k = 0; k < KITA_SAYISI; k++) {
    for (int sat = 0; sat < SATIR_SAYISI; sat++) {
      Serial.printf("Kita %d, satir %d: %s\n", k + 1, sat + 1, SARKI[sat].soz);
      atla = false;
      for (int i = 0; i < SARKI[sat].adet && !atla; i++) {
        while (duraklat) { noTone(BUZZER_PIN); dugmeleriOku(); delay(20); }
        const Nota &n = SARKI[sat].notalar[i];
        int ms = n.sure * SEKIZLIK;
        ciz(k, sat, i);
        tone(BUZZER_PIN, FREKANS[n.ses] * OKTAV);
        bekle(ms * 9 / 10);
        noTone(BUZZER_PIN);
        bekle(ms / 10);
      }
      noTone(BUZZER_PIN);
    }
    bekle(SEKIZLIK * 4);   // kıtalar arası kısa ara
  }
  delay(4000);
}
