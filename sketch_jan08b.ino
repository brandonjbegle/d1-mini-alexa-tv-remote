
#include <Arduino.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <ESP8266WiFi.h>
#include "fauxmoESP.h"
#include "credentials.h"

fauxmoESP fauxmo;

const uint16_t kIrLed = 4;  // ESP8266 GPIO pin to use. Recommended: 4 (D2).

IRsend irsend(kIrLed);  // Set the GPIO to be used to sending the message.

// Example of data captured by IRrecvDumpV2.ino
// Consider using IRrecvDumpV2 to identify the protocol (NEC, Samsung, etc.)
// and switch to a protocol-specific send method (e.g. irsend.sendNEC())
// for better reliability, automatic repeat handling, and less memory usage.
uint16_t rawData[] = {
  8996, 4432, 600, 524, 600, 532, 600,
  1640, 604, 520, 604, 528, 604, 520,
  604, 528, 600, 524, 608, 1632, 604,
  1640, 604, 528, 604, 1640, 600, 1640,
  604, 1640, 604, 1640, 596, 1640, 604,
  528, 604, 528, 596, 524, 604, 1640,
  604, 528, 604, 520, 604, 528, 604,
  520, 604, 1640, 604, 1636, 604, 1640,
  604, 520, 604, 1640, 604, 1640, 604,
  1636, 604, 1640, 604, 30008
};

const unsigned long WIFI_TIMEOUT_MS = 30000;

void setup() {
  irsend.begin();
  Serial.begin(115200);
  Serial.println();

  // WiFi setup
  WiFi.mode(WIFI_STA);
  WiFi.hostname("d1-mini-tv-remote");
  Serial.printf("[WIFI] Connecting to %s ", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - startAttempt >= WIFI_TIMEOUT_MS) {
      Serial.println("\n[WIFI] Connection timed out. Restarting...");
      ESP.restart();
    }
    Serial.print(".");
    delay(500);
  }
  Serial.println();
  Serial.printf("[WIFI] STATION Mode, SSID: %s, IP address: %s\n", WiFi.SSID().c_str(), WiFi.localIP().toString().c_str());

  // Reconnect WiFi automatically if connection drops
  WiFi.setAutoReconnect(true);
  WiFi.persistent(true);

  // Fauxmo setup
  fauxmo.createServer(true);
  fauxmo.setPort(80); // Required for gen3 Alexa devices
  fauxmo.enable(true);
  fauxmo.addDevice("TV");
  fauxmo.onSetState([](unsigned char device_id, const char * device_name, bool state, unsigned char value) {
    Serial.printf("[MAIN] Device #%d (%s) state: %s value: %d\n", device_id, device_name, state ? "ON" : "OFF", value);
    if (strcmp(device_name, "TV") == 0) {
      irsend.sendRaw(rawData, sizeof(rawData) / sizeof(rawData[0]), 38);
    }
  });
}

void loop() {
  fauxmo.handle();
}
