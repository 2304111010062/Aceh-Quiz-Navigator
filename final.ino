#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SPI.h>
#include <MFRC522.h>

// ================= LCD =================
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ================= RFID =================
#define SS_PIN 10
#define RST_PIN 9
MFRC522 rfid(SS_PIN, RST_PIN);

// ================= UID SOAL =================
byte uidSoal[5][4] = {
  {0x72, 0xBA, 0x3D, 0x5C}, // Museum Aceh
  {0x4C, 0x68, 0x10, 0x05}, // Kerkhof Peutjut
  {0x14, 0xA2, 0x28, 0x00}, // Masjid Raya
  {0x63, 0x1A, 0x51, 0x06}, // Museum Tsunami
  {0x01, 0x49, 0x40, 0x02}  // Arsitek Tsunami
};

// ================= PLAYER =================
#define P1 4
#define P2 3

// ================= JAWABAN =================
#define BTN_A 7
#define BTN_B 6
#define BTN_C 5

// pull-down eksternal
#define PRESSED HIGH

// ================= STATE =================
enum State {
  TAP_KARTU,
  TAMPIL_PERTANYAAN,
  TAMPIL_PILIHAN,
  TUNGGU_PLAYER,
  TUNGGU_JAWABAN,
  TAMPIL_SKOR
};

State state = TAP_KARTU;

// ================= VARIABEL =================
int soalAktif = -1;
int pemainAktif = 0;
int skorP1 = 0;
int skorP2 = 0;
int totalSoal = 0;

unsigned long waktuSoal = 0;
const unsigned long DURASI_SOAL = 5000; // 5 detik

// ================= SETUP =================
void setup() {
  lcd.init();
  lcd.backlight();

  pinMode(P1, INPUT);
  pinMode(P2, INPUT);
  pinMode(BTN_A, INPUT);
  pinMode(BTN_B, INPUT);
  pinMode(BTN_C, INPUT);

  SPI.begin();
  rfid.PCD_Init();

  tampilAwal();
}

// ================= LOOP =================
void loop() {
  switch (state) {

    case TAP_KARTU:
      bacaRFID();
      break;

    case TAMPIL_PERTANYAAN:
      if (millis() - waktuSoal >= DURASI_SOAL) {
        tampilPilihan();
        state = TAMPIL_PILIHAN;
      }
      break;

    case TAMPIL_PILIHAN:
      state = TUNGGU_PLAYER;
      break;

    case TUNGGU_PLAYER:
      pilihPlayer();
      break;

    case TUNGGU_JAWABAN:
      jawabSoal();
      break;

    case TAMPIL_SKOR:
      tampilSkor();
      while (1);
  }
}

// ================= TAMPIL AWAL =================
void tampilAwal() {
  lcd.clear();
  lcd.print("ACEH QUIZ");
  lcd.setCursor(0,1);
  lcd.print("NAVIGATOR");
  delay(2000);

  lcd.clear();
  lcd.print("Tap Kartu RFID");
}

// ================= BACA RFID =================
void bacaRFID() {
  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  for (int i = 0; i < 5; i++) {
    if (cekUID(rfid.uid.uidByte, uidSoal[i])) {
      soalAktif = i;
      tampilPertanyaan();
      waktuSoal = millis();
      state = TAMPIL_PERTANYAAN;
      break;
    }
  }

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}

// ================= PERTANYAAN =================
void tampilPertanyaan() {
  lcd.clear();
  switch (soalAktif) {
    case 0:
      lcd.print("Museum Aceh");
      lcd.setCursor(0,1);
      lcd.print("Dibangun thn?");
      break;
    case 1:
      lcd.print("Kerkhof Peutjut");
      lcd.setCursor(0,1);
      lcd.print("Merupakan apa?");
      break;
    case 2:
      lcd.print("Masjid Raya");
      lcd.setCursor(0,1);
      lcd.print("Berada di?");
      break;
    case 3:
      lcd.print("Museum Tsunami");
      lcd.setCursor(0,1);
      lcd.print("Asal daerah?");
      break;
    case 4:
      lcd.print("Arsitek Tsunami");
      lcd.setCursor(0,1);
      lcd.print("Siapakah dia?");
      break;
  }
}

// ================= PILIHAN =================
void tampilPilihan() {
  lcd.clear();
  switch (soalAktif) {
    case 0:
      lcd.print("A:1915 B:2004");
      lcd.setCursor(0,1);
      lcd.print("C:2009");
      break;
    case 1:
      lcd.print("A:Makam B:Istana");
      lcd.setCursor(0,1);
      lcd.print("C:Pelabuhan");
      break;
    case 2:
      lcd.print("A:Aceh B:Riau");
      lcd.setCursor(0,1);
      lcd.print("C:Medan");
      break;
    case 3:
      lcd.print("A:Belanda B:Aceh");
      lcd.setCursor(0,1);
      lcd.print("C:Jepang");
      break;
    case 4:
      lcd.print("A:Ridwan Kamil B:Soeharto");
      lcd.setCursor(0,1);
      lcd.print("C:Gus Dur");
      break;
  }
}

// ================= PILIH PLAYER =================
void pilihPlayer() {
  if (digitalRead(P1) == PRESSED) pemainAktif = 1;
  else if (digitalRead(P2) == PRESSED) pemainAktif = 2;
  else return;

  lcd.clear();
  lcd.print("Player ");
  lcd.print(pemainAktif);
  lcd.setCursor(0,1);
  lcd.print("Menjawab");

  delay(1000);
  tampilPilihan();
  state = TUNGGU_JAWABAN;
}

// ================= JAWAB =================
void jawabSoal() {
  char jawab = ' ';

  if (digitalRead(BTN_A) == PRESSED) jawab = 'A';
  else if (digitalRead(BTN_B) == PRESSED) jawab = 'B';
  else if (digitalRead(BTN_C) == PRESSED) jawab = 'C';
  else return;

  bool benar = false;
  if (soalAktif == 0 && jawab == 'C') benar = true;
  if (soalAktif == 1 && jawab == 'C') benar = true;
  if (soalAktif == 2 && jawab == 'A') benar = true;
  if (soalAktif == 3 && jawab == 'B') benar = true;
  if (soalAktif == 4 && jawab == 'A') benar = true;

  lcd.clear();
  lcd.print(benar ? "BENAR" : "SALAH");

  if (benar) {
    if (pemainAktif == 1) skorP1++;
    else skorP2++;
  }

  delay(1500);
  totalSoal++;
  pemainAktif = 0;

  if (totalSoal >= 5) state = TAMPIL_SKOR;
  else {
    state = TAP_KARTU;
    tampilAwal();
  }
}

// ================= SKOR =================
void tampilSkor() {
  lcd.clear();
  lcd.print("P1:");
  lcd.print(skorP1);
  lcd.print(" P2:");
  lcd.print(skorP2);
}

// ================= CEK UID =================
bool cekUID(byte *uidBaca, byte *uidTarget) {
  for (byte i = 0; i < 4; i++) {
    if (uidBaca[i] != uidTarget[i]) return false;
  }
  return true;
}
