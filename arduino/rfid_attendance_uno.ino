/*
  =============================================================================
  EduPulse - Arduino UNO + MFRC522 RFID + 16x2 LCD Attendance Terminal
  =============================================================================
  Baud Rate: 9600
  Format: Prints one UID per line over Serial (e.g. "A3 5F 8B 2C")
  Compatible with EduPulse Web Serial Attendance Portal (Web Serial API)

  REQUIRED LIBRARIES:
  1. MFRC522 by GithubCommunity (Install via Arduino Library Manager)
  2. LiquidCrystal (Built-in with Arduino IDE)
  3. SPI (Built-in with Arduino IDE)

  HARDWARE PINOUT CONNECTIONS:
  -----------------------------------------------------------------------------
  MFRC522 RFID Module (SPI):
    - 3.3V  -> Arduino 3.3V  [CRITICAL: DO NOT CONNECT TO 5V! RC522 is 3.3V ONLY]
    - RST   -> Arduino Digital Pin 9
    - GND   -> Arduino GND
    - IRQ   -> [Not connected]
    - MISO  -> Arduino Digital Pin 12
    - MOSI  -> Arduino Digital Pin 11
    - SCK   -> Arduino Digital Pin 13
    - SDA/SS-> Arduino Digital Pin 10

  16x2 Character LCD (16-pin Parallel Interface - 4-bit mode):
    - Pin 1  (VSS) -> Arduino GND
    - Pin 2  (VDD) -> Arduino 5V
    - Pin 3  (VO)  -> Center Wiper of 10k Potentiometer (for contrast adjustment)
    - Pin 4  (RS)  -> Arduino Digital Pin 7
    - Pin 5  (RW)  -> Arduino GND (Write mode)
    - Pin 6  (E)   -> Arduino Digital Pin 6
    - Pin 7  (D0)  -> Not connected
    - Pin 8  (D1)  -> Not connected
    - Pin 9  (D2)  -> Not connected
    - Pin 10 (D3)  -> Not connected
    - Pin 11 (D4)  -> Arduino Digital Pin 5
    - Pin 12 (D5)  -> Arduino Digital Pin 4
    - Pin 13 (D6)  -> Arduino Digital Pin 3
    - Pin 14 (D7)  -> Arduino Digital Pin 2
    - Pin 15 (A)   -> Arduino 5V through 220-Ohm Resistor (Backlight Anode)
    - Pin 16 (K)   -> Arduino GND (Backlight Cathode)

  Optional Feedback (Audio / Visual):
    - Buzzer / Status LED (+) -> Arduino Digital Pin 8 (through 220 Ohm resistor)
    - Buzzer / Status LED (-) -> Arduino GND
  =============================================================================
*/

#include <SPI.h>
#include <MFRC522.h>
#include <LiquidCrystal.h>

// RFID MFRC522 Configuration Pins
#define RST_PIN   9
#define SS_PIN    10

// Optional Buzzer / LED Pin
#define BUZZER_PIN 8

// Initialize MFRC522 instance
MFRC522 mfrc522(SS_PIN, RST_PIN);

// Initialize 16x2 LCD instance in 4-bit mode
// LiquidCrystal(rs, enable, d4, d5, d6, d7)
LiquidCrystal lcd(7, 6, 5, 4, 3, 2);

// Timestamp tracker to avoid double-triggering on held card
unsigned long lastScanTime = 0;
const unsigned long DEBOUNCE_DELAY = 1200; // 1.2 second debounce

void setup() {
  // Initialize Serial interface at 9600 baud for laptop Web Serial API
  Serial.begin(9600);
  while (!Serial && millis() < 3000) {
    // Wait for serial connection on native USB boards
  }

  // Initialize Buzzer/LED Pin
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // Initialize SPI bus for MFRC522
  SPI.begin();

  // Initialize MFRC522 RFID reader
  mfrc522.PCD_Init();
  delay(10);
  mfrc522.PCD_SetAntennaGain(mfrc522.RxGain_max);

  // Initialize 16x2 LCD
  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("EduPulse Portal");
  lcd.setCursor(0, 1);
  lcd.print("RFID Initialized");

  // Welcome beep
  digitalWrite(BUZZER_PIN, HIGH);
  delay(100);
  digitalWrite(BUZZER_PIN, LOW);

  delay(1200);
  showReadyScreen();

  // Send startup message over serial
  Serial.println("EduPulse_RFID_Ready");
}

void loop() {
  // Check if a new RFID card is presented
  if (!mfrc522.PICC_IsNewCardPresent()) {
    return;
  }

  // Read the serial number from card
  if (!mfrc522.PICC_ReadCardSerial()) {
    return;
  }

  // Debounce check
  if (millis() - lastScanTime < DEBOUNCE_DELAY) {
    mfrc522.PICC_HaltA();
    mfrc522.PCD_StopCrypto1();
    return;
  }
  lastScanTime = millis();

  // Format the RFID UID into uppercase space-separated string (e.g. "A3 5F 8B 2C")
  String uidString = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (mfrc522.uid.uidByte[i] < 0x10) {
      uidString += "0";
    }
    uidString += String(mfrc522.uid.uidByte[i], HEX);
    if (i < mfrc522.uid.size - 1) {
      uidString += " ";
    }
  }
  uidString.toUpperCase();

  // =========================================================================
  // 1. TRANSMIT TO LAPTOP OVER SERIAL (WEB SERIAL API)
  // Prints exactly one newline-terminated UID per line at 9600 baud
  // =========================================================================
  Serial.println(uidString);

  // =========================================================================
  // 2. DISPLAY SCAN STATUS ON 16x2 LCD
  // =========================================================================
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Card Scanned!");
  lcd.setCursor(0, 1);
  // Truncate or fit UID into 16 characters for LCD line 2
  if (uidString.length() > 16) {
    lcd.print(uidString.substring(0, 16));
  } else {
    lcd.print(uidString);
  }

  // Audio/Visual Feedback: 2 short beeps
  digitalWrite(BUZZER_PIN, HIGH);
  delay(80);
  digitalWrite(BUZZER_PIN, LOW);
  delay(50);
  digitalWrite(BUZZER_PIN, HIGH);
  delay(80);
  digitalWrite(BUZZER_PIN, LOW);

  // Keep result visible on LCD for 1.8 seconds
  delay(1800);

  // Halt PICC and stop encryption to ready reader for next card
  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();

  // Return LCD to ready state
  showReadyScreen();
}

/**
 * Display the default awaiting card screen on the 16x2 LCD
 */
void showReadyScreen() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("EduPulse System");
  lcd.setCursor(0, 1);
  lcd.print("Tap RFID Card...");
}
