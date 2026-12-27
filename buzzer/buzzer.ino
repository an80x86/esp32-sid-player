// ESP32 ile iki buzzer denemesi
//
// AKTIF buzzer:  İçinde kendi osilatörü var. Elektrik verince kendisi "biiip" der.
//                Sadece AÇ / KAPA yapabiliriz, sesin tonunu değiştiremeyiz.
// PASIF buzzer:  Küçük bir hoparlör gibidir. Kendisi ses üretmez; ona saniyede
//                yüzlerce kez aç-kapa yapan bir sinyal (frekans) vermemiz gerekir.
//                Karşılığında istediğimiz notayı çalabiliriz.
//
// Bağlantı:
//   Aktif buzzer  (+) -> GPIO 25     (-) -> GND
//   Pasif buzzer  (+) -> GPIO 26     (-) -> GND

const int AKTIF_PIN = 25;
const int PASIF_PIN = 26;

void setup() {
  Serial.begin(115200);
  pinMode(AKTIF_PIN, OUTPUT);
  pinMode(PASIF_PIN, OUTPUT);
}

void loop() {
  // 1) Aktif buzzer: 3 kez bip
  Serial.println("Aktif buzzer: bip bip bip");
  for (int i = 0; i < 3; i++) {
    digitalWrite(AKTIF_PIN, HIGH);  // elektrik ver -> ses
    delay(200);
    digitalWrite(AKTIF_PIN, LOW);   // elektriği kes -> sessiz
    delay(200);
  }

  delay(1000);

  // 2) Pasif buzzer: Do-Re-Mi-Fa-Sol-La-Si-Do
  Serial.println("Pasif buzzer: do re mi fa sol la si do");
  int notalar[] = {262, 294, 330, 349, 392, 440, 494, 523};  // Hz cinsinden
  for (int i = 0; i < 8; i++) {
    tone(PASIF_PIN, notalar[i]);  // bu frekansta sinyal üret
    delay(300);
    noTone(PASIF_PIN);
    delay(50);
  }

  delay(3000);  // biraz bekle, sonra baştan
}
