
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "arduino_secrets.h"
#include "thingProperties.h"
#include "History.h"
WebServer server(80);

bool serverStarted = false;

// Temporary demonstration readings
// These will be replaced with actual sensor readings later.
void updateDemoValues() {
  waterLevel = 50.0;
  flowRate = 2.5;
  totalConsumption = 10.0;

  systemStatus = (WiFi.status() == WL_CONNECTED);
}

// API endpoint: sends current readings to the dashboard
void handleApi() {
  String json = "{";

  json += "\"waterLevel\":" + String(waterLevel, 1) + ",";
  json += "\"flowRate\":" + String(flowRate, 2) + ",";
  json += "\"totalConsumption\":" + String(totalConsumption, 2) + ",";
  json += "\"systemStatus\":";
  json += systemStatus ? "true" : "false";

  json += "}";

  server.send(200, "application/json", json);
}

// Main dashboard page
void handleRoot() {

  String page = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">

<title>AquaGuard Dashboard</title>

<style>

* {
  box-sizing: border-box;
}

body {
  margin: 0;
  font-family: Arial, sans-serif;
  background: #f0f5fa;
  color: #263746;
}

header {
  background: linear-gradient(135deg, #087eaa, #075985);
  color: white;
  padding: 25px 20px;
  text-align: center;
}

header h1 {
  margin: 0;
  font-size: 30px;
}

header p {
  margin-bottom: 0;
  opacity: 0.9;
}

.container {
  max-width: 1050px;
  margin: 30px auto;
  padding: 0 18px;
}

.section-title {
  margin-bottom: 20px;
  color: #164e70;
}

.grid {
  display: grid;
  grid-template-columns: repeat(2, 1fr);
  gap: 18px;
}

.card {
  background: white;
  padding: 25px;
  border-radius: 16px;
  box-shadow: 0 4px 15px rgba(0,0,0,0.06);
}

.card h3 {
  margin-top: 0;
  color: #526575;
  font-size: 16px;
}

.value {
  font-size: 34px;
  font-weight: bold;
  color: #087eaa;
  margin: 15px 0;
}

.unit {
  font-size: 15px;
  color: #718096;
}

.status {
  display: inline-block;
  padding: 9px 16px;
  border-radius: 20px;
  font-weight: bold;
  background: #e2e8f0;
  color: #475569;
}

.online {
  background: #dcfce7;
  color: #15803d;
}

.offline {
  background: #fee2e2;
  color: #b91c1c;
}

.info {
  background: #e0f2fe;
  border-left: 4px solid #0284c7;
  padding: 15px;
  margin-top: 22px;
  border-radius: 8px;
  color: #164e70;
  font-size: 14px;
}

.footer {
  text-align: center;
  padding: 25px;
  color: #718096;
  font-size: 13px;
}

@media (max-width: 600px) {

  .grid {
    grid-template-columns: 1fr;
  }

  header h1 {
    font-size: 25px;
  }

  .value {
    font-size: 29px;
  }

}

</style>
</head>

<body>

<header>
  <h1>AquaGuard</h1>
  <p>Smart Water Monitoring and Consumption Management</p>
</header>

<div style="text-align:center; margin:20px;">
  <a href="/history" style="
    display:inline-block;
    background:#087eaa;
    color:white;
    padding:12px 22px;
    border-radius:8px;
    text-decoration:none;
    font-weight:bold;">
    View Water Usage History
  </a>
</div>

<div class="container">
  <h2 class="section-title">Monitoring Overview</h2>

  <div class="grid">

    <div class="card">
      <h3>Water Level</h3>
      <div class="value">
        <span id="water">--</span>
        <span class="unit">%</span>
      </div>
      <p>Current water level</p>
    </div>

    <div class="card">
      <h3>Water Flow Rate</h3>
      <div class="value">
        <span id="flow">--</span>
        <span class="unit">L/min</span>
      </div>
      <p>Current flow rate</p>
    </div>

    <div class="card">
      <h3>Total Consumption</h3>
      <div class="value">
        <span id="total">--</span>
        <span class="unit">L</span>
      </div>
      <p>Total water consumed</p>
    </div>

    <div class="card">
      <h3>System Status</h3>
      <div class="value">
        <span id="status" class="status">Checking...</span>
      </div>
      <p>ESP32 Wi-Fi connection</p>
    </div>

  </div>

  <div class="info">
    <strong>Development Mode:</strong>
    Currently displaying temporary demonstration values.
    Actual sensor readings will appear after hardware integration.
  </div>

</div>

<div class="footer">
  AquaGuard | ESP32 IoT Water Monitoring System
  <p>Dashboard updates automatically every 3 seconds.</p>
  <p id="updated">Waiting for data...</p>
</div>

<script>

async function updateDashboard() {

  try {

    const response = await fetch('/api');

    if (!response.ok) {
      throw new Error('Server response error');
    }

    const data = await response.json();

    document.getElementById('water').textContent =
      Number(data.waterLevel).toFixed(1);

    document.getElementById('flow').textContent =
      Number(data.flowRate).toFixed(2);

    document.getElementById('total').textContent =
      Number(data.totalConsumption).toFixed(2);

    const status = document.getElementById('status');

    if (data.systemStatus) {

      status.textContent = 'ONLINE';
      status.className = 'status online';

    } else {

      status.textContent = 'OFFLINE';
      status.className = 'status offline';

    }

    document.getElementById('updated').textContent =
      'Last updated: ' + new Date().toLocaleTimeString();

  }

  catch (error) {

    document.getElementById('status').textContent =
      'NO DATA';

    document.getElementById('status').className =
      'status offline';

    document.getElementById('updated').textContent =
      'Waiting for ESP32 connection...';

  }

}

updateDashboard();

setInterval(updateDashboard, 3000);

</script>

</body>
</html>
)rawliteral";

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
  server.on("/api", handleApi);
  server.on("/history", handleHistoryPage);
  server.on("/history-api", handleHistoryApi);
  server.on("/history.csv", handleHistoryCsv);

historyBegin();
  Serial.println("AquaGuard upgraded dashboard starting...");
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

  // Temporary values for dashboard testing
  updateDemoValues();
  updateHistory();

}
