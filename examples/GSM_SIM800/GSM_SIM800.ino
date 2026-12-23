/*
  GSM_SIM800 - send data over a SIM800 GSM modem, no WiFi needed.

  Works on any board (Arduino Uno, Mega, ESP32 ...). Needs the "TinyGSM" library.
  Uses plain HTTP (port 80), which SIM800 handles best.
  Wiring for an Uno: SIM800 TX -> pin 7, SIM800 RX -> pin 8, common GND,
  and a 4 V / 2 A supply for the modem.
*/
#define TINY_GSM_MODEM_SIM800
#include <TinyGsmClient.h>
#include <IoTAlways.h>

#if defined(ESP32)
  #define SerialAT Serial1
#else
  #include <SoftwareSerial.h>
  SoftwareSerial SerialAT(7, 8);   // RX, TX
#endif

const char APN[]      = "internet";   // your mobile network's APN
const char GPRS_USER[] = "";
const char GPRS_PASS[] = "";
const char *API_KEY   = "your-api-key";

TinyGsm modem(SerialAT);
TinyGsmClient client(modem);
IoTAlways iot(client, API_KEY, false);   // false = plain HTTP

void setup() {
  Serial.begin(115200);
  SerialAT.begin(9600);
  Serial.println("Starting modem...");
  modem.restart();
  iot.setServer("iotalways.com", 80, false);
}

void loop() {
  if (!modem.isGprsConnected()) {
    Serial.println("Connecting to GPRS...");
    if (!modem.waitForNetwork(60000L) || !modem.gprsConnect(APN, GPRS_USER, GPRS_PASS)) {
      delay(10000);
      return;
    }
  }
  iot.setField(1, (long)modem.getSignalQuality());   // field 1: signal 0-31
  iot.setField(2, analogRead(A0));                   // field 2: a sensor
  Serial.println(IoTAlways::errorText(iot.send()));

  if (iot.readButtons() == 200) {
    Serial.print("Buttons: ");
    Serial.println(iot.buttons());
  }
  delay(30000);
}
