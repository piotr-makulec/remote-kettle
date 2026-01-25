/* Piotr Makulec, 25JA25

Remote kettle v1.1:
- added MQTT control,
- removed local WiFi server,
- added ability to remotely set the desired temperature
*/

#include <WiFi.h>
#include <OneWire.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>


#include "wifi_mqtt.h"

String request = "";
byte addr[8]; //temperature sensor's address
byte data[12];
bool relay = LOW; //relay state
int LED_Status;
int currentTemperature;
int goalTemperature = 30;
unsigned long previousMillis = 0;

byte ledPin = 2;
byte relayPin = 26;
byte tempSensPin = 27;
byte counter = 0;
int i = 0;

OneWire ds(tempSensPin); //OneWire object

void html(float);
int checkTemperature(byte *);



void setup() {
  pinMode(ledPin, OUTPUT);
  pinMode(relayPin, OUTPUT);

  digitalWrite(ledPin, LOW);
  digitalWrite(relayPin, LOW);

  Serial.begin(9600);

  if ( !ds.search(addr)) {
    ds.reset_search();
    ds.search(addr);
  }

  ds.reset();
  ds.select(addr);
  ds.write(0x44, 1);
  delay(1000);

  ds.reset();
  ds.select(addr);
  ds.write(0xBE);         // Read Scratchpad
  for ( i = 0; i < 9; i++) {
    data[i] = ds.read();
  }


  connectAP();

  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  if (!client.loop()) {
    client.connect("ESP32-");
  }

  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= 1000) {
    previousMillis = currentMillis;
    digitalWrite(ledPin, !digitalRead(ledPin));
    switch (counter) {
      case 0:
        if ( !ds.search(addr)) {
          ds.reset_search();
          ds.search(addr);
          counter++;
        }
        break;
      case 1:
        ds.reset();
        ds.select(addr);
        ds.write(0x44, 1);
        counter++;
        break;
      case 2:
        ds.reset();
        ds.select(addr);
        ds.write(0xBE);         // Read Scratchpad
        for ( i = 0; i < 9; i++) {
          data[i] = ds.read();
        }
        currentTemperature = checkTemperature(data);
        if (currentTemperature > goalTemperature) {
          relay = LOW;
          digitalWrite(relayPin, LOW);
        }
        counter = 0;
        if (relay) sendMQTTvalues(1, currentTemperature);
        else sendMQTTvalues(0, currentTemperature);
        break;
      default: break;
    }
  }
}





////OneWire sensor read
int checkTemperature(byte data[]) {

  byte type_s;
  
  switch (addr[0]) {
    case 0x10:
      type_s = 1;
      break;
    case 0x28:
      type_s = 0;
      break;
    case 0x22:
      type_s = 0;
      break;
    default:
      type_s = 0;
  }
  
  int16_t raw = (data[1] << 8) | data[0];
  if (type_s) {
    raw = raw << 3; // 9 bit resolution default
    if (data[7] == 0x10) {
      // "count remain" gives full 12 bit resolution
      raw = (raw & 0xFFF0) + 12 - data[6];
    }
  } else {
    byte cfg = (data[4] & 0x60);
    // at lower res, the low bits are undefined, so let's zero them
    if (cfg == 0x00) raw = raw & ~7;  // 9 bit resolution, 93.75 ms
    else if (cfg == 0x20) raw = raw & ~3; // 10 bit res, 187.5 ms
    else if (cfg == 0x40) raw = raw & ~1; // 11 bit res, 375 ms
    // default is 12 bit resolution, 750 ms conversion time
  }
  //Calibration
  return (int)raw / 16.0;
}
