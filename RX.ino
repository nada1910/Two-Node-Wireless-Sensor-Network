#include <Wire.h>
#include <SPI.h>
#include <LiquidCrystal_I2C.h>
#include <RF24.h>

#define LCD_ADDRESS 0x27
#define LCD_COLUMNS 16
#define LCD_ROWS 2
#define CE_PIN 9
#define CSN_PIN 10

typedef struct {
  float temperature;
  float humidity;
  float heat;
} packet;

LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLUMNS, LCD_ROWS);
RF24 radio(CE_PIN, CSN_PIN);  

const byte address[6] = "NODE1";
const uint8_t channel = 108;

packet p;
bool haveData = false;
unsigned long lastRxMs = 0;
const unsigned long TIMEOUT_MS = 6000;

unsigned long lastDisplayMs = 0;
const unsigned long DISPLAY_INTERVAL = 2000;

void showMessage(const __FlashStringHelper *msg)
{
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("Welcome"));

  lcd.setCursor(0, 1);
  lcd.print(msg);
}

void showData()
{
  lcd.clear();

  // First row: Temperature and humidity
  lcd.setCursor(0, 0);
  lcd.print(F("T:"));
  lcd.print(p.temperature, 1);
  lcd.print(F(" H:"));
  lcd.print(p.humidity, 1);

  // Second row: Heat index
  lcd.setCursor(0, 1);
  lcd.print(F("HI:"));
  lcd.print(p.heat, 1);
  lcd.print(F(" C"));
}


void setup() {
  Serial.begin(9600);

  
  // Initialize LCD
  lcd.init();
  lcd.backlight();

  showMessage(F("Starting..."));

  Serial.println(F("LCD initialized"));
  
  if (!radio.begin()) {
    Serial.println(F("NRF24 not responding - check wiring/power"));
    showMessage(F("RADIO ERR"));
    while (true);
  }
  if(!radio.isChipConnected())
  {
    Serial.println(F("Not Connecting"));
    showMessage(F("Not Connecting"));
    while(1);
  }

  radio.setChannel(channel);               
  radio.setDataRate(RF24_1MBPS);
  radio.setPALevel(RF24_PA_LOW);
  radio.setAutoAck(false);                      
  radio.setPayloadSize(sizeof(packet));    
  radio.openReadingPipe(1, address);
  radio.startListening();

  showMessage(F("Waiting.."));
  

}
void loop() {

  while (radio.available())
  {
    radio.read(&p, sizeof(p));
    haveData = true;
    lastRxMs = millis();

    Serial.print(F("T="));  Serial.print(p.temperature);
    Serial.print(F(" H=")); Serial.print(p.humidity);
    Serial.print(F(" HI=")); Serial.println(p.heat);
  }

  if (haveData && (millis() - lastDisplayMs >= DISPLAY_INTERVAL))
  {
    showData();
    lastDisplayMs = millis();
  }

  if (haveData && (millis() - lastRxMs > TIMEOUT_MS))
  {
    showMessage(F("NO SIGNAL"));
    haveData = false;
    lastDisplayMs = 0;
    Serial.print(haveData);
  }

}
