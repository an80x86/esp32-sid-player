// Pasif buzzer ile melodi: "Twinkle Twinkle Little Star" (halk ezgisi)
//
// Bağlantı: Pasif buzzer (+) -> GPIO 26, (-) -> GND
//
// SES NEDEN KISIKTI?
// Buzzer'ın içindeki parça en çok 2000-4000 Hz civarında titreşir (rezonans).
// Kalın notalarda (200-500 Hz) ses zayıf çıkar. Bu yüzden notaları
// OKTAV ile çarpıp daha tize taşıyoruz: her oktav frekansı 2 katına çıkarır.

const int PASIF_PIN = 26;
const int OKTAV = 4;   // 1 = normal, 2 = bir oktav tiz, 4 = iki oktav tiz (daha yüksek ses)

// Nota frekansları (Hz) - orta oktav
#define DO  262
#define RE  294
#define MI  330
#define FA  349
#define SOL 392
#define LA  440

// Melodi: nota ve süresi (1 = çeyrek, 2 = yarım nota)
int melodi[] = {
  DO, DO, SOL, SOL, LA, LA, SOL,
  FA, FA, MI, MI, RE, RE, DO,
  SOL, SOL, FA, FA, MI, MI, RE,
  SOL, SOL, FA, FA, MI, MI, RE,
  DO, DO, SOL, SOL, LA, LA, SOL,
  FA, FA, MI, MI, RE, RE, DO
};
int sure[] = {
  1, 1, 1, 1, 1, 1, 2,
  1, 1, 1, 1, 1, 1, 2,
  1, 1, 1, 1, 1, 1, 2,
  1, 1, 1, 1, 1, 1, 2,
  1, 1, 1, 1, 1, 1, 2,
  1, 1, 1, 1, 1, 1, 2
};

const int TEMPO = 350;  // çeyrek notanın süresi (ms). Küçültürsen hızlanır.

void setup() {
  pinMode(PASIF_PIN, OUTPUT);
}

void loop() {
  int notaSayisi = sizeof(melodi) / sizeof(melodi[0]);

  for (int i = 0; i < notaSayisi; i++) {
    int ms = sure[i] * TEMPO;
    tone(PASIF_PIN, melodi[i] * OKTAV);  // notayı çal
    delay(ms * 0.9);                      // notanın %90'ı ses
    noTone(PASIF_PIN);
    delay(ms * 0.1);                      // %10'u kısa boşluk (notalar ayrı duyulsun)
  }

  delay(3000);  // 3 saniye bekle, tekrar çal
}
