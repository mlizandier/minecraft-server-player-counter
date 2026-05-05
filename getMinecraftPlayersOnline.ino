#include <Arduino.h>
#include <NetworkClientSecure.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include "secrets.h"

#define FOUR_LED 13
#define TWO_LED 14
#define ONE_LED 27

const char *ssid = WIFI_SSID;
const char *password = WIFI_PASSWORD;
const char *server = "api.mcsrvstat.us";
unsigned long previousMillis = 0;
const int INTERVAL_MS = 60000;
NetworkClientSecure client;

void initLights() {
  pinMode(FOUR_LED, OUTPUT);
  pinMode(TWO_LED, OUTPUT);
  pinMode(ONE_LED, OUTPUT);
}

void setup() {
  initLights();
  Serial.begin(115200);
  delay(100);

  Serial.print("Attempting to connect to SSID: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(1000);
  }

  Serial.print("Connected to ");
  Serial.println(ssid);

  Serial.println("\nStarting connection to server...");
  client.setInsecure();
}

int getOnlinePlayersCount() {
  if (!client.connect(server, 443)) {
    Serial.println("Connection failed!");
    return -1;
  } else {
    JsonDocument doc;
    Serial.println("Connected to server!");
    client.println(GET_CALL_WITH_HIDDEN_IP);
    client.println("Host: api.mcsrvstat.us");
    client.println("User-Agent: ESP32");
    client.println("Connection: close");
    client.println();

    while (client.connected()) {
      String line = client.readStringUntil('\n');
      if (line == "\r") {
        Serial.println("headers received");
        break;
      }
    }

    DeserializationError error = deserializeJson(doc, client);
    // Test if parsing succeeds.
    if (error) {
      Serial.print(F("deserializeJson() failed: "));
      Serial.println(error.f_str());
      return -1;
    }
    int players = doc["players"]["online"];
    Serial.println(players);

    client.stop();
    return players;
  }
}

void setLeds(int onlinePlayerCount) {
  int clamp = constrain(onlinePlayerCount, 0, 7);
  digitalWrite(FOUR_LED, (clamp >> 2) & 1);
  digitalWrite(TWO_LED, (clamp >> 1) & 1);
  digitalWrite(ONE_LED, (clamp >> 0) & 1);
}

void loop() {
  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= INTERVAL_MS) {
    int onlinePlayersCount = getOnlinePlayersCount();
    setLeds(onlinePlayersCount);
    previousMillis = currentMillis;
  }
}
