#include <Arduino.h>
#include <WiFi.h>

// Enter your actual Wi-Fi credentials
const char* ssid = "Tab S10 Lite";
const char* password = "Dhanu2008";

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n===== AQUAGUARD =====");
  Serial.println("Connecting to Wi-Fi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  int attempts = 0;

  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWi-Fi Connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nWi-Fi Connection Failed!");
  }
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("AquaGuard: ONLINE");
  } else {
    Serial.println("AquaGuard: OFFLINE");
  }

  delay(3000);
}
