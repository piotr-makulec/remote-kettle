README.md

Piotr Makulec, 25JA25
Remote kettle v1.1

The project contains:
- 1 microcontroller - ESP32;
- 1 sensor: DS18B20 waterproof probe;
- 1 actuator: SSR-40 DA relay.

The ESP32 code allows to remotely control via switching on/off an electric kettle. It also collects the temperature data from the sensor using OneWire protocol and allows to automatically switch off the device after reaching the limit given by the used.

The kettle subscribes to the commands from and publishes its data to MQTT broker, created in Mosquitto and controlled in Node-Red. The temperature and relay state data is forwarded to the influxDB database and then visualised via Grafana. Additionally, a MariaDB table was created in Adminer and is being updated instantly. All of those services are hosted on an external server and are available remotely.

What's new?
- added MQTT control,
- removed local WiFi server,
- added ability to remotely set the desired temperature.

Link to the video demonstration: https://youtu.be/YCu3e4JYhMo
