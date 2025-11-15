#include <WiFi.h>
#include <OneWire.h>

#define LED 2
#define TEMPSENS 15
#define RELAY 19
#define SETTEMP 50.0

const char* ssid = "";  //your WiFi SSID
const char* password = "";  //your WiFi password

WiFiServer server(80); //Initializing WiFiServer instance on port 80
WiFiClient client;  //WiFiClient instance
String request = "";
byte addr[8]; //temperature sensor's address
byte relay = LOW; //relay state
int LED_Status;
float temperature;
unsigned long previousMillis = 0;

OneWire ds(TEMPSENS); //OneWire object

void html(float);
float checkTemperature(byte *);

void setup() {
  pinMode(LED, OUTPUT);
  pinMode(RELAY, OUTPUT);
  digitalWrite(LED, LOW);
  digitalWrite(RELAY, LOW);
  Serial.begin(115200);
  Serial.print("Connecting to: ");
  Serial.println(ssid);

  //Connecting to Wifi
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(100);
  }
  Serial.print("\n");
  Serial.print("Connected to Wi-Fi ");
  Serial.println(WiFi.SSID());
  delay(1000);
  server.begin();
  Serial.print("Connect to IP Address: ");
  Serial.print("http://");
  Serial.println(WiFi.localIP());


  while ( !ds.search(addr)) { //searches for the next device; if found, fills addr with device address and returns true; if no more devices found, returns false
    Serial.println("No more addresses.");
    Serial.println();
    ds.reset_search(); //begins new search
    delay(250);
  }

}

void loop() {

  unsigned long currentMillis;

  client = server.available();
  if (!client) {
    return;
  }
  while (client.connected()) {
    currentMillis = millis();
    if (client.available()) {
      char c = client.read();
      request += c;
      if (c == '\n') {
        if (request.indexOf("GET /TEMP") != -1) {
          digitalWrite(LED, HIGH);
          temperature = checkTemperature(addr);
          Serial.println(temperature);
          Serial.println();
          digitalWrite(LED, LOW);
        }
        if (request.indexOf("GET /ON") != -1) {
          Serial.println("Kettle is ON");
          digitalWrite(RELAY, HIGH);
          relay = HIGH;
        }
        if (request.indexOf("GET /OFF") != -1) {
          Serial.println("Kettle is OFF");
          digitalWrite(RELAY, LOW);
          relay = LOW;
        }
        html(temperature);
        break;
      }
    }
    //if kettle is on
    if (relay) {
      //check the temperature every 3 seconds
      if (currentMillis - previousMillis >= 3000) {
        previousMillis = currentMillis;
        temperature = checkTemperature(addr);
        //kettle switch off condition - max degrees Celsius
        if (temperature > SETTEMP) {
          relay = LOW;
          digitalWrite(RELAY, LOW);
        }
      }
    }

  }
  delay(1);
  client.stop();
  request = "";
}

//kettle control web page
void html(float temp) {
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html");
  client.println("Connection: close");
  client.println();

  client.println("<!DOCTYPE HTML>");
  client.println("<html>");

  client.println("<head>");
  client.println("<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">");
  client.println("<link rel=\"icon\" href=\"data:,\">");
  client.println("<style>");
  client.println("html { font-family: Roboto; display: inline-block; margin: 0px auto; text-align: center;}");
  client.println(".button {background-color: #4CAF50; border: none; color: white; padding: 15px 32px; text-align: center; text-decoration: none; display: inline-block; font-size: 16px; margin: 4px 2px; cursor: pointer;");
  client.println("text-decoration: none; font-size: 25px; margin: 2px; cursor: pointer;}");
  client.println(".button_ON {background-color: white; color: black; border: 2px solid #4CAF50;}");
  client.println(".button_OFF {background-color: white; color: black; border: 2px solid #f44336;}");
  client.println("</style>");
  client.println("</head>");
  client.println("<body>");
  client.println("<h2>Kettle temperature check</h2>");
  client.println("<p>Click to check the temperature</p>");
  client.print("<p><a href=\"/TEMP\n\"><button class=\"button button_ON\">Check </button></a></p>");
  client.print("<p>Current temperature is: ");
  //Print the current temperature with 2 decimal places
  client.print(temp, 2);
  client.println("</p>");
  client.println("<p>Click to turn on and off the kettle</p>");

  if (relay == LOW)
  {
    client.print("<p><a href=\"/ON\n\"><button class=\"button button_ON\">ON</button></a></p>");
  }

  else
  {
    client.print("<p><a href=\"/OFF\n\"><button class=\"button button_OFF\">OFF</button></a></p>");
  }

  client.println("</body>");
  client.println("</html>");
}

//OneWire sensor read 
float checkTemperature(byte * addr) {
  byte i;
  byte present = 0;
  byte type_s;
  byte data[9];
  byte disconnect = true;

  if (OneWire::crc8(addr, 7) != addr[7]) {  //checksum
    Serial.println("CRC is not valid!");
    //the value 200 will switch off the kettle in the loop()
    return 200.0;
  }
  Serial.println();

  // the first ROM byte indicates which chip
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
      //the value 200 will switch off the kettle in the loop()
      return 200.0;
  }

  ds.reset(); //resets the bus, usually needed befor communicating
  ds.select(addr); //choose the device to communicate, required after reset
  ds.write(0x44, 1);        // start conversion, with parasite power on at the end

  delay(1000);     // maybe 750ms is enough, maybe not
  // we might do a ds.depower() here, but the reset will take care of it.

  present = ds.reset();
  ds.select(addr);
  ds.write(0xBE);         // Read Scratchpad
  for ( i = 0; i < 9; i++) {           // we need 9 bytes
    data[i] = ds.read();
    if (data[i] != 255)
      disconnect = false;
  }

  if (disconnect == true) {
    return 200.0;
  }
  Serial.println();

  // Convert the data to actual temperature
  // because the result is a 16 bit signed integer, it should
  // be stored to an "int16_t" type, which is always 16 bits
  // even when compiled on a 32 bit processor.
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
  return (float)raw / 16.0;
}
