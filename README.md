README.md

Piotr Makulec, 15NO25
Remote kettle v1.0

This is the documentation for remotely controlled kettle.
The project contains:
- 1 microcontroller - ESP32;
- 1 sensor: DS18B20 waterproof probe;
- 1 actuator: SSR-40 DA.

The kettle is controlled using a device connected to the same WiFi network as the ESP32, e. g. the smartphone.
To use the kettle:
- change the ssid and password variables according to personal WiFi network;
- change the SENSTEMP value to set the desired water temperature;
- check the ESP32's IP in the Serial Monitor.

On the webpage one can check the current water temperature, turn on and off the kettle. The keetle will also automatically switch itself off after reaching the maximum temperature set.

Link to the video demonstration: https://youtu.be/KRCIjCpQCkY
