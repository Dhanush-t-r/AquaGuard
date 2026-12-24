
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "arduino_secrets.h"
#include "thingProperties.h"
#include "History.h"
WebServer server(80);

bool serverStarted = false;

const int trigPin = 5;
const int echoPin = 18;

float readWaterDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  unsigned long duration = pulseIn(echoPin, HIGH, 30000);

  if (duration == 0) {
    return -1;
  }

  return duration * 0.0343 / 2.0;
}

void updateDemoValues() {
  static float demoLevel = 75.0;
  static bool consuming = true;
  static unsigned long lastUpdate = 0;

  unsigned long now = millis();

  // Update demo readings every 3 seconds
  if (now - lastUpdate < 3000) {
    systemStatus = (WiFi.status() == WL_CONNECTED);
    return;
  }

  float elapsedMinutes = (lastUpdate == 0)
      ? 0.05
      : (now - lastUpdate) / 60000.0;

  lastUpdate = now;

  // Simulate water consumption and tank refill
  if (demoLevel <= 35.0) {
    consuming = false;
  }

  if (demoLevel >= 85.0) {
    consuming = true;
  }

  if (consuming) {
    flowRate = 2.0;
    demoLevel -= 0.4;
  } else {
    flowRate = 0.0;
    demoLevel += 0.4;
  }

  demoLevel = constrain(demoLevel, 0.0, 100.0);
  waterLevel = demoLevel;

  // Calculate simulated total consumption in litres
  totalConsumption += flowRate * elapsedMinutes;

  systemStatus = (WiFi.status() == WL_CONNECTED);

  Serial.println("===== AQUAGUARD DEMO MODE =====");

  Serial.print("Water Level: ");
  Serial.print(waterLevel);
  Serial.println("%");

  Serial.print("Flow Rate: ");
  Serial.print(flowRate);
  Serial.println(" L/min");

  Serial.print("Total Consumption: ");
  Serial.print(totalConsumption);
  Serial.println(" L");

  Serial.println("================================");
}



// API endpoint: sends current readings to the dashboard
void handleApi() {
  String json = "{";

  json += "\"waterLevel\":" + String(waterLevel, 1) + ",";
  json += "\"flowRate\":" + String(flowRate, 2) + ",";
  json += "\"totalConsumption\":" + String(totalConsumption, 2) + ",";

  json += "\"wifiStatus\":";
  json += (WiFi.status() == WL_CONNECTED ? "true" : "false");
  json += ",";

  json += "\"cloudStatus\":";
  json += (ArduinoCloud.connected() ? "true" : "false");
  json += ",";

  json += "\"systemStatus\":";
  json += (systemStatus ? "true" : "false");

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
      <h3>Wi-Fi Connection</h3>
      <div class="value">
        <span id="wifiStatus" class="status">Checking...</span>
      </div>
      <p>ESP32 Wi-Fi connectivity</p>
    </div>

    <div class="card">
      <h3>Dashboard Server</h3>
      <div class="value">
        <span id="serverStatus" class="status">Checking...</span>
      </div>
      <p>ESP32 Web Server / API</p>
    </div>

    <div class="card">
      <h3>Arduino IoT Cloud</h3>
      <div class="value">
        <span id="cloudStatus" class="status">Checking...</span>
      </div>
      <p>Cloud connectivity</p>
    </div>

  </div>

  <div class="info">
    <strong>Hardware Integration:</strong>
    Sensors are currently disconnected.
    Live measurements will resume after hardware reconnection.
  </div>
</div>

<div class="footer">
  AquaGuard | ESP32 IoT Water Monitoring System
  <p>Dashboard updates automatically every 3 seconds.</p>
  <p id="updated">Waiting for data...</p>
</div>

<script>

function setStatus(id, online) {
  const element = document.getElementById(id);

  element.textContent = online ? 'ONLINE' : 'OFFLINE';

  element.className = online
    ? 'status online'
    : 'status offline';
}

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

    setStatus('wifiStatus', data.wifiStatus);
    setStatus('serverStatus', true);
    setStatus('cloudStatus', data.cloudStatus);

    document.getElementById('updated').textContent =
      'Last updated: ' + new Date().toLocaleTimeString();

  }

  catch (error) {

    setStatus('wifiStatus', false);
    setStatus('serverStatus', false);
    setStatus('cloudStatus', false);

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

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  digitalWrite(trigPin, LOW);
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

  // Maintain Arduino IoT Cloud connection
  ArduinoCloud.update();

  // Check Wi-Fi connection
  bool wifiConnected = (WiFi.status() == WL_CONNECTED);

  systemStatus = wifiConnected;

  // Start dashboard server after Wi-Fi connects
  if (wifiConnected && !serverStarted) {

    server.begin();
    serverStarted = true;

    Serial.println("AquaGuard Dashboard Started!");

    Serial.print("Dashboard IP: http://");
    Serial.println(WiFi.localIP());

  }

  // Reset server state if Wi-Fi disconnects
  else if (!wifiConnected && serverStarted) {

    serverStarted = false;

    Serial.println("Wi-Fi disconnected!");
    Serial.println("Waiting for reconnection...");

  }

  // Handle dashboard requests
  if (serverStarted) {
    server.handleClient();
  }

  // Save water usage history
  updateHistory();

}

