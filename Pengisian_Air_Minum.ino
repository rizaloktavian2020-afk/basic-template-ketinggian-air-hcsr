#include "SoftwareSerial.h"
#include "DFRobotDFPlayerMini.h"

// ==========================================
// KONFIGURASI PIN ARDUINO
// ==========================================
const int trigPin = 3; // Trigger HC-SR04 -> D3
const int echoPin = 4; // Echo HC-SR04    -> D4

// D11 (RX Arduino) -> pin TX DFPlayer
// D10 (TX Arduino) -> pin RX DFPlayer (disarankan lewat resistor 1k)
SoftwareSerial mySoftwareSerial(11, 10);
DFRobotDFPlayerMini myDFPlayer;

// ==========================================
// BATAS JARAK PENGUKURAN (cm) & TIMER ULANG
// ==========================================
const float JARAK_SETENGAH = 5;   // <= 4 cm -> /mp3/0002.mp3 (Air terisi setengah)
const float JARAK_PENUH = 2;      // <= 2 cm -> /mp3/0003.mp3 (Air penuh)
const float JARAK_RESET = 3.8;    // > 3.8 cm -> reset otomatis untuk gelas berikutnya

const unsigned long INTERVAL_ULANG_PENUH = 1500; // Ulang suara penuh tiap 1.5 detik (1500 ms)

bool sudahBunyiSetengah = false;
bool sudahBunyiPenuh = false;

int counterSetengah = 0;
int counterPenuh = 0;
unsigned long waktuTerakhirPenuh = 0;

// ==========================================
// SETUP SYSTEM
// ==========================================
void setup() {
  Serial.begin(9600);
  mySoftwareSerial.begin(9600);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  // Tunggu DFPlayer selesai membaca kartu SD saat baru dinyalakan
  delay(500);

  myDFPlayer.begin(mySoftwareSerial, false);
  delay(500);

  // Kunci volume maksimal di awal dengan jeda aman agar chip clone tidak kelewat
  myDFPlayer.volume(30);
  delay(250);
  myDFPlayer.volume(30);
  delay(350);

  // Putar /mp3/0001.mp3 -> "System siap"
  Serial.println(F("Putar /mp3/0001.mp3 (System siap)"));
  myDFPlayer.playMp3Folder(1);
  delay(500); // Tunggu suara "System siap" selesai sebelum mulai mengukur
}

// ==========================================
// LOOP UTAMA (PENGUKURAN JARAK)
// ==========================================
void loop() {
  float jarak = ambilJarakMedian(trigPin, echoPin);

  // Abaikan pembacaan error atau di luar jangkauan wajar
  if (jarak <= 0 || jarak > 80) {
    delay(60);
    return;
  }

  Serial.print(F("Jarak: "));
  Serial.print(jarak);
  Serial.println(F(" cm"));

  if (jarak > JARAK_RESET) {
    // Reset otomatis saat air dikosongkan / gelas diangkat (> 3.8 cm)
    sudahBunyiSetengah = false;
    sudahBunyiPenuh = false;
    counterSetengah = 0;
    counterPenuh = 0;
    waktuTerakhirPenuh = 0;
  } else if (jarak <= JARAK_PENUH) {
    // Kondisi AIR PENUH (<= 2 cm) -> /mp3/0003.mp3 berulang tiap 3 detik
    counterSetengah = 0;
    counterPenuh++;

    if (counterPenuh >= 3) {
      if (!sudahBunyiPenuh) {
        sudahBunyiPenuh = true;
        sudahBunyiSetengah = false; // Mencegah suara setengah menyusul setelah penuh
        myDFPlayer.playMp3Folder(3); // /mp3/0003.mp3
        waktuTerakhirPenuh = millis();
        Serial.println(F("Putar /mp3/0003.mp3 (Air penuh - pertama)"));
      } else if (millis() - waktuTerakhirPenuh >= INTERVAL_ULANG_PENUH) {
        myDFPlayer.playMp3Folder(3); // /mp3/0003.mp3
        waktuTerakhirPenuh = millis();
        Serial.println(F("Putar /mp3/0003.mp3 (Air penuh - ulang 3 detik)"));
      }
    }
  } else if (jarak <= JARAK_SETENGAH) {
    // Kondisi AIR TERISI SETENGAH (<= 3 cm) -> /mp3/0002.mp3 (1x saja)
    counterPenuh = 0;
    counterSetengah++;

    if (!sudahBunyiSetengah && counterSetengah >= 3) {
      sudahBunyiSetengah = true;
      counterSetengah = 0;
      myDFPlayer.playMp3Folder(2); // /mp3/0002.mp3
      Serial.println(F("Putar /mp3/0002.mp3 (Air terisi setengah)"));
    }
  } else {
    counterSetengah = 0;
    counterPenuh = 0;
  }

  delay(60);
}

// ==========================================
// DRIVER HC-SR04 (MEDIAN 3 SAMPEL)
// ==========================================
float ambilJarakMentah(int trig, int echo) {
  digitalWrite(trig, LOW);
  delayMicroseconds(2);
  digitalWrite(trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig, LOW);

  long durasi = pulseIn(echo, HIGH, 15000);
  if (durasi == 0) return 0;

  return (durasi * 0.0343) / 2;
}

float ambilJarakMedian(int trig, int echo) {
  float a = ambilJarakMentah(trig, echo);
  delay(8);
  float b = ambilJarakMentah(trig, echo);
  delay(8);
  float c = ambilJarakMentah(trig, echo);

  if (a > b) { float t = a; a = b; b = t; }
  if (b > c) { float t = b; b = c; c = t; }
  if (a > b) { float t = a; a = b; b = t; }

  return b;
}
