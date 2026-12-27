// Pasif buzzer ile "Üsküdar'a Gider İken" (Kâtibim) - geleneksel türkü
//
// Bağlantı: Pasif buzzer (+) -> GPIO 26, (-) -> GND
//
// NOT: Notalar kulaktan çıkarılmış basit bir versiyondur (La minör, Sol diyez).
// Bir yer yanlış geliyorsa satırın yanındaki söze bakıp o notaları değiştirebilirsin.
// "Uzun hali": türkünün her kıtası aynı melodiyle söylenir, burada 3 kıta çalınıyor.

const int PASIF_PIN = 26;
const int OKTAV = 4;      // notaları 2 oktav tize taşı (buzzer daha yüksek ses verir)
const int SEKIZLIK = 220; // bir sekizlik notanın süresi (ms). Küçültürsen hızlanır.
const int KITA_SAYISI = 3;

// Nota frekansları (Hz)
#define SUS   0     // sessizlik
#define MI_   165   // alt Mi
#define SOLd_ 208   // alt Sol diyez
#define LA    220
#define SI    247
#define DO    262
#define RE    294
#define MI    330
#define FA    349
#define SOLd  415   // Sol diyez
#define LA2   440

// Her nota: {frekans, süre (sekizlik sayısı)}
struct Nota { int frekans; int sure; };

Nota kita[] = {
  // Üs-kü-dar'-a gi-der i-ken
  {MI_,1},{LA,1},{LA,1},{SI,1},{DO,1},{SI,1},{LA,1},{LA,1},
  // al-dı da bir yağ-mur
  {SOLd_,1},{LA,1},{SI,1},{LA,1},{SOLd_,2},{MI_,4},
  // Kâ-ti-bi-min set-re-si
  {MI_,1},{LA,1},{LA,1},{SI,1},{DO,1},{SI,1},{LA,1},{LA,1},
  // u-zun e-te-ği ça-mur
  {SOLd_,1},{LA,1},{SI,1},{DO,1},{SI,1},{LA,2},{LA,4},
  // Kâ-tip uy-ku-dan u-yan-mış
  {DO,1},{DO,1},{RE,1},{MI,1},{MI,1},{RE,1},{DO,1},{SI,1},
  // göz-le-ri mah-mur
  {DO,1},{RE,1},{DO,1},{SI,2},{MI_,4},
  // Kâ-tip be-nim ben kâ-ti-bin
  {MI,1},{MI,1},{FA,1},{MI,1},{RE,1},{DO,1},{SI,1},{DO,1},
  // el ne ka-rı-şır
  {RE,1},{DO,1},{SI,1},{LA,1},{SOLd_,4},
  // Kâ-ti-bi-me ko-la-lı da
  {MI_,1},{LA,1},{LA,1},{SI,1},{DO,1},{SI,1},{LA,1},{LA,1},
  // göm-lek ne gü-zel ya-ra-şır
  {SOLd_,1},{LA,1},{SI,1},{DO,1},{SI,1},{LA,1},{SOLd_,1},{LA,4},
  {SUS,4}
};

void notaCal(Nota n) {
  int ms = n.sure * SEKIZLIK;
  if (n.frekans == SUS) {
    delay(ms);
    return;
  }
  tone(PASIF_PIN, n.frekans * OKTAV);
  delay(ms * 0.9);
  noTone(PASIF_PIN);
  delay(ms * 0.1);
}

void setup() {
  Serial.begin(115200);
  pinMode(PASIF_PIN, OUTPUT);
  pinMode(25, OUTPUT);
  digitalWrite(25, LOW);  // aktif buzzer sussun
}

void loop() {
  int notaSayisi = sizeof(kita) / sizeof(kita[0]);
  for (int k = 0; k < KITA_SAYISI; k++) {
    Serial.printf("Kita %d caliyor\n", k + 1);
    for (int i = 0; i < notaSayisi; i++) {
      notaCal(kita[i]);
    }
  }
  delay(5000);  // 5 saniye bekle, baştan çal
}
