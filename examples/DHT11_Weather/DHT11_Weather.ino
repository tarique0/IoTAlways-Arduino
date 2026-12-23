/*
  DHT11_Weather - temperature and humidity from a DHT11 (or DHT22) on a NodeMCU.

  Wiring: DHT data -> D4 (GPIO2), VCC -> 3V3, GND -> GND.
  Needs the "DHT sensor library" by Adafruit (Library Manager).
  In "Configure" name field 1 "Temperature" (unit °C) and field 2 "Humidity" (unit %).
  Light 1 turns on when it is hotter than 35 °C.
*/
#include <IoTAlways.h>
#include <DHT.h>

const char *WIFI_NAME = "your-wifi";
const char *WIFI_PASS = "your-password";
const char *API_KEY   = "your-api-key";

#define DHT_PIN  2        // D4 on a NodeMCU
#define DHT_TYPE DHT11    // or DHT22

DHT dht(DHT_PIN, DHT_TYPE);
IoTAlways iot(API_KEY);

void setup() {
  Serial.begin(115200);
  dht.begin();
  iot.connectWiFi(WIFI_NAME, WIFI_PASS);
}

void loop() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (isnan(t) || isnan(h)) {
    Serial.println("Could not read the DHT sensor");
  } else {
    iot.setField(1, t, 1);
    iot.setField(2, h, 0);
    iot.setField(3, dht.computeHeatIndex(t, h, false), 1);   // field 3: feels like
    iot.setLight(1, t > 35);
    Serial.printf("%.1f C, %.0f %% -> %s\n", t, h, IoTAlways::errorText(iot.send()));
  }
  delay(20000);
}
