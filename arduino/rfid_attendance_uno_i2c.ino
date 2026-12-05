/*
  =============================================================================
  EduPulse - Arduino UNO + MFRC522 RFID + 16x2 LCD (I2C Backpack Module)
  =============================================================================
  Baud Rate: 9600
  Format: Prints one UID per line over Serial (e.g. "A3 5F 8B 2C")
  Compatible with EduPulse Web Serial Attendance Portal (Web Serial API)

  FIX FOR "LiquidCrystal_I2C.h: No such file or directory":
  This sketch includes a BUILT-IN I2C LCD driver using only standard Wire.h!
  You DO NOT need to install any LiquidCrystal_I2C external library!
  It compiles cleanly out-of-the-box in the Arduino IDE.

  ONLY REQUIRED 3RD-PARTY LIBRARY:
  - MFRC522 by GithubCommunity
    (In Arduino IDE: Tools -> Manage Libraries... -> Search "MFRC522" -> Install)

  BUILT-IN ARDUINO LIBRARIES (Already included in Arduino IDE):
  - Wire.h
  - SPI.h

  HARDWARE PIN CONNECTIONS:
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

  16x2 Character LCD with I2C Backpack (4 Pins):
    - GND   -> Arduino GND
    - VCC   -> Arduino 5V
    - SDA   -> Arduino Analog Pin A4 (or dedicated SDA pin next to AREF)
    - SCL   -> Arduino Analog Pin A5 (or dedicated SCL pin next to AREF)

  Breadboard Indicators:
    - Green LED Anode (+)-> Arduino Digital Pin 7 (via 220 Ohm resistor)
    - Red LED Anode (+)  -> Arduino Digital Pin 6 (via 220 Ohm resistor)
    - Piezo Buzzer (+)   -> Arduino Digital Pin 8 (audio chime)
    - All Negatives (-)  -> Arduino GND
  =============================================================================
*/

#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>

// RFID MFRC522 & Indicator Pins
#define RST_PIN       9
#define SS_PIN        10
#define BUZZER_PIN    8
#define LED_GREEN_PIN 7
#define LED_RED_PIN   6

// ============================================================================
// Built-in Lightweight I2C LCD Driver (No LiquidCrystal_I2C library required!)
// Uses standard Wire.h. Works with all PCF8574 16x2 I2C backpacks (0x27 or 0x3F).
// ============================================================================
#define LCD_CLEARDISPLAY   0x01
#define LCD_RETURNHOME     0x02
#define LCD_ENTRYMODESET   0x04
#define LCD_DISPLAYCONTROL 0x08
#define LCD_FUNCTIONSET    0x20
#define LCD_SETDDRAMADDR   0x80

#define LCD_ENTRYLEFT      0x02
#define LCD_DISPLAYON      0x04
#define LCD_2LINE          0x08
#define LCD_4BITMODE       0x00

#define LCD_BACKLIGHT      0x08
#define LCD_NOBACKLIGHT    0x00
#define LCD_EN_BIT         0b00000100  // Enable bit
#define LCD_RS_BIT         0b00000001  // Register select bit

class BuiltInI2CLCD {
private:
  uint8_t _addr;
  uint8_t _backlightval;
  
  void pulseEnable(uint8_t data) {
    Wire.beginTransmission(_addr);
    Wire.write(data | LCD_EN_BIT);
    Wire.endTransmission();
    delayMicroseconds(1);
    Wire.beginTransmission(_addr);
    Wire.write(data & ~LCD_EN_BIT);
    Wire.endTransmission();
    delayMicroseconds(50);
  }

  void write4bits(uint8_t value) {
    Wire.beginTransmission(_addr);
    Wire.write(value | _backlightval);
    Wire.endTransmission();
    pulseEnable(value | _backlightval);
  }

  void send(uint8_t value, uint8_t mode) {
    uint8_t highnib = value & 0xf0;
    uint8_t lownib = (value << 4) & 0xf0;
    write4bits(highnib | mode);
    write4bits(lownib | mode);
  }

public:
  BuiltInI2CLCD(uint8_t addr = 0x27) : _addr(addr), _backlightval(LCD_BACKLIGHT) {}

  void setAddress(uint8_t addr) { _addr = addr; }
  uint8_t getAddress() const { return _addr; }

  bool begin() {
    Wire.begin();
    // Auto-probe I2C address: test 0x27, fallback to 0x3F if not responding
    Wire.beginTransmission(_addr);
    if (Wire.endTransmission() != 0) {
      uint8_t alt = (_addr == 0x27) ? 0x3F : 0x27;
      Wire.beginTransmission(alt);
      if (Wire.endTransmission() == 0) {
        _addr = alt;
      }
    }

    _backlightval = LCD_BACKLIGHT;
    delay(50); // Wait for LCD power up

    // 4-bit initialization sequence per HD44780
    write4bits(0x30);
    delayMicroseconds(4500);
    write4bits(0x30);
    delayMicroseconds(4500);
    write4bits(0x30);
    delayMicroseconds(150);
    write4bits(0x20); // switch to 4-bit mode

    command(LCD_FUNCTIONSET | LCD_2LINE | LCD_4BITMODE);
    command(LCD_DISPLAYCONTROL | LCD_DISPLAYON);
    clear();
    command(LCD_ENTRYMODESET | LCD_ENTRYLEFT);
    return true;
  }

  void command(uint8_t value) { send(value, 0); }
  void writeChar(uint8_t value) { send(value, LCD_RS_BIT); }

  void clear() {
    command(LCD_CLEARDISPLAY);
    delayMicroseconds(2000);
  }

  void home() {
    command(LCD_RETURNHOME);
    delayMicroseconds(2000);
  }

  void setCursor(uint8_t col, uint8_t row) {
    int row_offsets[] = { 0x00, 0x40 };
    command(LCD_SETDDRAMADDR | (col + row_offsets[row % 2]));
  }

  void print(const char* str) {
    while (*str) {
      writeChar(*str++);
    }
  }

  void print(const String &str) {
    print(str.c_str());
  }

  void backlight() {
    _backlightval = LCD_BACKLIGHT;
    Wire.beginTransmission(_addr);
    Wire.write(_backlightval);
    Wire.endTransmission();
  }

  void noBacklight() {
    _backlightval = LCD_NOBACKLIGHT;
    Wire.beginTransmission(_addr);
    Wire.write(_backlightval);
    Wire.endTransmission();
  }
};

// Initialize MFRC522 instance
MFRC522 mfrc522(SS_PIN, RST_PIN);

// Initialize Built-in I2C LCD (Auto-probes 0x27 / 0x3F)
BuiltInI2CLCD lcd(0x27);

// Timestamp tracker to avoid double-triggering on held card
unsigned long lastScanTime = 0;
const unsigned long DEBOUNCE_DELAY = 1200; // 1.2 second debounce

void setup() {
  // Initialize Serial interface at 9600 baud for laptop Web Serial API
  Serial.begin(9600);
  while (!Serial && millis() < 3000) {
    // Wait for serial port
  }

  // Initialize Indicators (Buzzer, Green LED, Red LED)
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_GREEN_PIN, OUTPUT);
  pinMode(LED_RED_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_GREEN_PIN, LOW);
  digitalWrite(LED_RED_PIN, LOW);

  // Initialize SPI bus for MFRC522
  SPI.begin();

  // Initialize MFRC522 RFID reader
  mfrc522.PCD_Init();
  delay(10);
  mfrc522.PCD_SetAntennaGain(mfrc522.RxGain_max);

  // Initialize 16x2 I2C LCD (Auto probes address 0x27 or 0x3F)
  lcd.begin();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("EduPulse Portal");
  lcd.setCursor(0, 1);
  lcd.print("RFID Initialized");

  // Welcome beep & Green LED blink
  digitalWrite(LED_GREEN_PIN, HIGH);
  digitalWrite(BUZZER_PIN, HIGH);
  delay(100);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_GREEN_PIN, LOW);

  delay(1200);
  showReadyScreen();

  // Transmit startup message
  Serial.println("EduPulse_RFID_Ready");
}

void loop() {
  // Check if a new RFID card is presented
  if (!mfrc522.PICC_IsNewCardPresent()) {
    return;
  }

  // Read card serial UID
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

  // 1. TRANSMIT TO LAPTOP OVER SERIAL (WEB SERIAL API)
  Serial.println(uidString);

  // 2. DISPLAY SCAN STATUS ON 16x2 LCD
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Card Scanned!");
  lcd.setCursor(0, 1);
  if (uidString.length() > 16) {
    lcd.print(uidString.substring(0, 16));
  } else {
    lcd.print(uidString);
  }

  // 3. HARDWARE FEEDBACK: Green LED ON + 2 Short Chimes
  digitalWrite(LED_GREEN_PIN, HIGH);
  digitalWrite(BUZZER_PIN, HIGH);
  delay(80);
  digitalWrite(BUZZER_PIN, LOW);
  delay(50);
  digitalWrite(BUZZER_PIN, HIGH);
  delay(80);
  digitalWrite(BUZZER_PIN, LOW);

  // Hold green LED illuminated for confirmation period (1.8s)
  delay(1800);
  digitalWrite(LED_GREEN_PIN, LOW);

  // Ready reader for next scan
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
