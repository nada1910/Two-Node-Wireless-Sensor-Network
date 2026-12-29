#include <DHT.h>
#include <RF24.h>
#include <SPI.h>

#define DHT_PIN 2
#define CE_PIN 9
#define CSN_PIN 10

typedef struct {
  float temperature;
  float humidity;
  float heat;

} packet;

const byte address[6] = "NODE1";  // must match the receiver
const uint8_t channel = 108;

DHT dht(DHT_PIN, DHT11);  //creates the object(arduino pin,sensor type)
RF24 radio(CE_PIN, CSN_PIN);     //creates RF24 object(control radio operating mode,selects the radio for SPI communication)

void setup() {

  Serial.begin(9600);
  dht.begin();    //initializes the DHT sensor

  if (!radio.begin()) {//calls spi.begin internally

  Serial.println("Radio hardware not responding!");
  while (1);
  }

  Serial.println("Radio initialized successfully");

radio.setChannel(channel);
radio.setDataRate(RF24_1MBPS);
radio.setPALevel(RF24_PA_LOW);
radio.setAutoAck(false);
radio.setPayloadSize(sizeof(packet));
radio.openWritingPipe(address);
radio.stopListening();

Serial.println("Radio configuration completed");

if (!radio.isChipConnected()) {
  Serial.println("NRF24 NOT CONNECTED!");
} else {
  Serial.println("NRF24 CONNECTED!");
}
}
void loop() {
  Serial.println("start loop"); //test
  packet p;
  
  p.temperature = dht.readTemperature();  //selects the temperature unit Celsius
  p.humidity = dht.readHumidity();
  
   if (isnan(p.temperature) || isnan(p.humidity)) {
    Serial.println(F("DHT read failed"));
    delay(2000);
    return;
  }
  p.heat = dht.computeHeatIndex(p.temperature,
                            p.humidity,
                            false);

  bool ok = radio.write(&p, sizeof(packet));
  Serial.println("Transmission finished");
  Serial.println(p.temperature);
  Serial.println(ok ? F("sent") : F("send FAILED"));

  delay(2500);

}