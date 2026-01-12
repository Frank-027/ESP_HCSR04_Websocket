// WIFI credentials
#define SECRET_SSID "E109-E110"
#define SECRET_PASS "DBHaacht24"

// Mosquitto Broker credentials
#define broker  "192.168.0.35" // IP adres van de MQTT host IP adres thuis Raspberry Pi
#define port    1883
#define topic   "MQTT_SENSOR_OUT"   // Topic waarop je zal publiceren in MQTT
#define DEVICE_NAME "ArduinoR4-001"
#define LOCATION  "E109"

// DHT11 Sensor data config
#define SENSORDATA_INTERVAL 1000  // Interval timer in ms between sensor readings