/*
  =============================================================================
  EduPulse - Arduino UNO + MFRC522 RFID + 16x2 LCD (External LiquidCrystal_I2C)
  =============================================================================
  Use this sketch ONLY if you have installed "LiquidCrystal I2C" by Frank de Brabander
  in the Arduino IDE Library Manager (Tools -> Manage Libraries...).

  If you get "fatal error: LiquidCrystal_I2C.h: No such file or directory", use:
  arduino/rfid_attendance_uno_i2c.ino instead (which requires NO external LCD library).
  =============================================================================
*/

#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define RST_PIN    9
#define SS_PIN     10
#define BUZZER_PIN 8

MFRC522 mfrc522(SS_PIN, RST_PIN);
LiquidCrystal_I2C lcd(0x27, 16, 2); // Change to 0x3F if 0x27 shows blank screen

unsigned long lastScanTime = 0;
const unsigned long DEBOUNCE_DELAY = 1200;

void setup() {
  Serial.begin(9600);
  while (!Serial && millis() < 3000) {}

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  SPI.begin();
  mfrc522.PCD_Init();
  delay(10);
  mfrc522.PCD_SetAntennaGain(mfrc522.RxGain_max);

  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("EduPulse Portal");
  lcd.setCursor(0, 1);
  lcd.print("RFID Initialized");

  digitalWrite(BUZZER_PIN, HIGH);
  delay(100);
  digitalWrite(BUZZER_PIN, LOW);

  delay(1200);
  showReadyScreen();
  Serial.println("EduPulse_RFID_Ready");
}

void loop() {
  if (!mfrc522.PICC_IsNewCardPresent() || !mfrc522.PICC_ReadCardSerial()) return;

  if (millis() - lastScanTime < DEBOUNCE_DELAY) {
    mfrc522.PICC_HaltA();
    mfrc522.PCD_StopCrypto1();
    return;
  }
  lastScanTime = millis();

  String uidString = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (mfrc522.uid.uidByte[i] < 0x10) uidString += "0";
    uidString += String(mfrc522.uid.uidByte[i], HEX);
    if (i < mfrc522.uid.size - 1) uidString += " ";
  }
  uidString.toUpperCase();

  Serial.println(uidString);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Card Scanned!");
  lcd.setCursor(0, 1);
  if (uidString.length() > 16) {
    lcd.print(uidString.substring(0, 16));
  } else {
    lcd.print(uidString);
  }

  digitalWrite(BUZZER_PIN, HIGH);
  delay(80);
  digitalWrite(BUZZER_PIN, LOW);
  delay(50);
  digitalWrite(BUZZER_PIN, HIGH);
  delay(80);
  digitalWrite(BUZZER_PIN, LOW);

  delay(1800);
  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
  showReadyScreen();
}

void showReadyScreen() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("EduPulse System");
  lcd.setCursor(0, 1);
  lcd.print("Tap RFID Card...");
}
