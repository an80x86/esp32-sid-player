// LilyGO T-Display: ekrana ilk yazı
// Ekran: 1.14" ST7789, 135x240 piksel, kart içinde bağlı (kablo gerekmez)
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>

// T-Display'in ekran pinleri (kartın içinde sabit)
#define TFT_MOSI 19
#define TFT_SCLK 18
#define TFT_CS    5
#define TFT_DC   16
#define TFT_RST  23
#define TFT_BL    4   // arka ışık

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCLK, TFT_RST);

int sayac = 0;

void setup() {
  Serial.begin(115200);
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);   // arka ışığı aç

  tft.init(135, 240);
  tft.setRotation(1);           // yatay: 240 x 135
  tft.fillScreen(ST77XX_BLACK);

  // Not: hazır yazı tipinde Türkçe harfler (ş, ğ, ı) yok, o yüzden düz harf kullanıyoruz
  tft.setTextColor(ST77XX_YELLOW);
  tft.setTextSize(3);
  tft.setCursor(20, 15);
  tft.println("Merhaba!");

  tft.setTextColor(ST77XX_CYAN);
  tft.setTextSize(2);
  tft.setCursor(20, 60);
  tft.println("ESP32 ekran");

  Serial.println("Ekran hazir");
}

void loop() {
  // Alt satırda her saniye artan bir sayı göster
  tft.fillRect(20, 95, 220, 30, ST77XX_BLACK);  // eski sayıyı sil
  tft.setTextColor(ST77XX_GREEN);
  tft.setTextSize(3);
  tft.setCursor(20, 95);
  tft.print("Sayac: ");
  tft.print(sayac);
  sayac++;
  delay(1000);
}
