
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "arduino_secrets.h"
#include "thingProperties.h"

WebServer server(80);

bool serverStarted = false;
bool ipPrinted = false;

void handleRoot() {
  String page = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta http-equiv="refresh" content="3">
<title>AquaGuard Dashboard</title>
<style>
body {
  font-family: Arial;
  background: #eef5f9;
  text-align: center;
  margin: 0;
  padding: 20px;
}
h1 { color: #087eaa; }
.card {
  background: white;
  padding: 25px;
  margin: 15px auto;
  max-width: 400px;
  border-radius: 15px;
  box-shadow: 0 3px 12px #ccc;
}
.value {
  font-size: 30px;
  color: #087eaa;
  font-weight: bold;
}
</style>
</head>
<body>
<h1>AquaGuard</h1>
<p>Smart Water Monitoring System</p>

<div class="card">
<h2>Water Level</h2>
<div class="value">WATER_VALUE %</div>
</div>

<div class="card">
<h2>Flow Rate</h2>
<div class="value">FLOW_VALUE L/min</div>
</div>

<div class="card">
<h2>Total Consumption</h2>
<div class="value">TOTAL_VALUE L</div>
</div>

<div class="card">
<h2>System Status</h2>
<div class="value">STATUS_VALUE</div>
</div>
</body>
</html>
)rawliteral";

  page.replace("WATER_VALUE", String(waterLevel, 1));
  page.replace("FLOW_VALUE", String(flowRate, 2));
  page.replace("TOTAL_VALUE", String(totalConsumption, 2));
  page.replace("STATUS_VALUE", systemStatus ? "ONLINE" : "OFFLINE");

  server.send(200, "text/html", page);
}

void setup() {
  Serial.begin(9600);
  delay(1500);

  initProperties();
  ArduinoCloud.begin(ArduinoIoTPreferredConnection);

  setDebugMessageLevel(2);
  ArduinoCloud.printDebugInfo();

  server.on("/", handleRoot);

  Serial.println("AquaGuard combined system starting...");
  Serial.println("Waiting for Wi-Fi...");
}

void loop() {
  ArduinoCloud.update();

  if (WiFi.status() == WL_CONNECTED && !serverStarted) {
    server.begin();
    serverStarted = true;

    Serial.println("AquaGuard Dashboard Started!");
    Serial.print("Dashboard IP: http://");
    Serial.println(WiFi.localIP());
  }

  if (serverStarted) {
    server.handleClient();
  }

  // Temporary test values
  waterLevel = 50.0;
  flowRate = 2.5;
  totalConsumption = 10.0;
  systemStatus = true;
}
