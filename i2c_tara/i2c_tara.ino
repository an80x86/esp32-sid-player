// I2C teşhis: iki pin sırasını da dene, hat seviyelerini ölç
#include <Wire.h>
void tara(int sda, int scl) {
  Wire.begin(sda, scl);
  int n = 0;
  for (byte a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { Serial.printf("SDA=%d SCL=%d -> BULUNDU: 0x%02X\n", sda, scl, a); n++; }
  }
  if (!n) Serial.printf("SDA=%d SCL=%d -> yok\n", sda, scl);
  Wire.end();
}
void setup() { Serial.begin(115200); delay(500); }
void loop() {
  pinMode(21, INPUT); pinMode(22, INPUT); delay(5);
  Serial.printf("Seviye (pullup yok): GPIO21=%d GPIO22=%d\n", digitalRead(21), digitalRead(22));
  tara(21, 22);
  tara(22, 21);
  Serial.println("---");
  delay(2000);
}
