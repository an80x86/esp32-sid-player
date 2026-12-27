// Teşhis: hangi pinde hangi frekansta ses var?
void setup() {
  Serial.begin(115200);
  pinMode(25, OUTPUT);
  pinMode(26, OUTPUT);
}

void adim(const char* yazi) { Serial.println(yazi); }

void loop() {
  adim("1) GPIO26 - 440 Hz (kalin)");   tone(26, 440);  delay(1500); noTone(26); delay(1000);
  adim("2) GPIO26 - 1760 Hz (tiz)");    tone(26, 1760); delay(1500); noTone(26); delay(1000);
  adim("3) GPIO25 - aktif buzzer bip"); digitalWrite(25, HIGH); delay(1500); digitalWrite(25, LOW);
  adim("---");
  delay(3000);
}
