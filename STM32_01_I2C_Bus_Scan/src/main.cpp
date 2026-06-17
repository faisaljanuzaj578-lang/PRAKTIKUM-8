#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ================= LCD =================
#define LCD_ADDR 0x27
#define LCD_COLS 16
#define LCD_ROWS 2

#define LCD_SDA_PIN PB11
#define LCD_SCL_PIN PB10

// ================= I2C SLAVE DARI ESP32 =================
#define STM32_SLAVE_ADDR 0x08

#define SLAVE_SDA_PIN PB7
#define SLAVE_SCL_PIN PB6

LiquidCrystal_I2C lcd(LCD_ADDR, LCD_COLS, LCD_ROWS);

// I2C khusus untuk menerima data dari ESP32
TwoWire WireSlave(SLAVE_SDA_PIN, SLAVE_SCL_PIN);

// ================= VARIABEL =================
volatile bool dataMasuk = false;
volatile uint8_t panjangData = 0;

char bufferISR[17];
char textLCD[17] = "WAIT ESP32";

uint32_t rxCounter = 0;
unsigned long lastLCDUpdate = 0;

// ================= CALLBACK I2C RECEIVE =================
void onReceiveData(int jumlahByte) {
  uint8_t i = 0;

  while (WireSlave.available() && i < 16) {
    char c = WireSlave.read();

    if (c >= 32 && c <= 126) {
      bufferISR[i] = c;
      i++;
    }
  }

  bufferISR[i] = '\0';
  panjangData = i;
  dataMasuk = true;
}

// ================= UPDATE LCD =================
void tampilLCD() {
  char line1[17];
  char line2[17];

  snprintf(line1, sizeof(line1), "RX:%lu", rxCounter);
  snprintf(line2, sizeof(line2), "%-16s", textLCD);

  lcd.setCursor(0, 0);
  lcd.print("                ");
  lcd.setCursor(0, 0);
  lcd.print(line1);

  lcd.setCursor(0, 1);
  lcd.print("                ");
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);
  delay(1000);

  // ---------- LCD ----------
  Wire.setSDA(LCD_SDA_PIN);   // PB11 = SDA
  Wire.setSCL(LCD_SCL_PIN);   // PB10 = SCL
  Wire.begin();
  Wire.setClock(100000);

  lcd.init();
  lcd.backlight();
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("STM32 SLAVE");
  lcd.setCursor(0, 1);
  lcd.print("LCD READY");
  delay(1000);

  // ---------- I2C SLAVE ----------
  WireSlave.setSDA(SLAVE_SDA_PIN);   // PB7 = SDA
  WireSlave.setSCL(SLAVE_SCL_PIN);   // PB6 = SCL
  WireSlave.begin(STM32_SLAVE_ADDR);
  WireSlave.onReceive(onReceiveData);

  lcd.clear();
  tampilLCD();
}

// ================= LOOP =================
void loop() {
  if (dataMasuk) {
    noInterrupts();

    strcpy(textLCD, bufferISR);
    dataMasuk = false;

    interrupts();

    rxCounter++;
    tampilLCD();
  }

  // refresh LCD berkala supaya tampilan tidak hilang
  if (millis() - lastLCDUpdate >= 500) {
    lastLCDUpdate = millis();
    tampilLCD();
  }
}