#include <WiFi.h>
#include <PubSubClient.h>

#include "credentials.h"

String clientID = "ESP32-";

WiFiClient espClient;
PubSubClient client(espClient);

extern bool relay;
extern byte relayPin;
extern int goalTemperature;
int * goalTempPnt = &goalTemperature;

void reconnect()
{
  while (!client.connected())
  {
    Serial.print("Attempting MQTT connection...");
    clientID += String(random(0xffff), HEX);
    if (client.connect(clientID.c_str(), mqtt_user, mqtt_password))
    {
      Serial.println("connect to MQTT");
      client.subscribe("fromNodeRed");
    }
    else
    {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      // Wait 5 seconds before retrying
      delay(5000);
    }
  }
}

void callback(char *topic, byte *message, unsigned int length)
{
  // Serial.print("Message arrived on topic: ");
  // Serial.print(topic);
  // Serial.print(". Message: ");


  String messageTemp;

  for (int i = 0; i < length; i++)
  {
    Serial.print((char)message[i]);
    messageTemp += (char)message[i];
  }

  if (String(topic) == "fromNodeRed")
  {
    StaticJsonDocument<256> doc;

    DeserializationError error = deserializeJson(doc, messageTemp);

    if (error)
    {
      Serial.print("deserializeJson() failed: ");
      Serial.println(error.c_str());
      return;
    }

    byte relaySet = doc["relaySet"];
    Serial.println(relaySet);
    int temperatureSet = doc["temperatureSet"];
    Serial.println(temperatureSet);
    String output = String(relaySet);
    Serial.println(output);
    if (relaySet) {
      relay = HIGH;
      digitalWrite(relayPin, relay);
      *goalTempPnt = temperatureSet;
      String output = String(relaySet) + " " + String(temperatureSet);
      Serial.println(output);
    } else {
      relay = LOW;
      digitalWrite(relayPin, relay);
      String output = String(relaySet);
    }
  }
}



void sendMQTTvalues(byte relayGet, int temperatureGet)
{
  JsonDocument doc;

  doc["kettleState"] = relayGet;
  doc["temperature"] = temperatureGet;

  char buff[256];

  serializeJson(doc, buff);
  client.publish("toNodeRed", buff);
}

void connectAP()
{
  WiFi.mode(WIFI_STA);
  Serial.println("Connect to my WiFi");
  WiFi.begin(ssid, password);
  byte cnt = 0;

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(1000);
    Serial.print(".");
    cnt++;

    if (cnt > 30)
    {
      ESP.restart();
    }
  }

  Serial.print("\n");
  Serial.print("Connected to Wi-Fi ");
  Serial.println(WiFi.SSID());
}
