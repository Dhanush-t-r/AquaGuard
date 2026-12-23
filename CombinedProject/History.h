
#ifndef AQUAGUARD_HISTORY_H
#define AQUAGUARD_HISTORY_H

#include <Arduino.h>
#include <LittleFS.h>
#include <vector>

extern WebServer server;
extern float waterLevel;
extern float flowRate;
extern float totalConsumption;
extern bool systemStatus;

const char* HISTORY_FILE = "/history.csv";
const int MAX_HISTORY = 100;

unsigned long lastHistorySave = 0;
bool historyReady = false;

// Initialize permanent storage
void historyBegin() {
  historyReady = LittleFS.begin(true);

  if (historyReady) {
    if (!LittleFS.exists(HISTORY_FILE)) {
      File file = LittleFS.open(HISTORY_FILE, FILE_WRITE);
      if (file) {
        file.println("uptime_seconds,water_level,flow_rate,total_consumption,status");
        file.close();
      }
    }

    Serial.println("History storage ready!");
  } else {
    Serial.println("History storage unavailable!");
  }
}

// Save one record
void saveHistoryRecord() {
  if (!historyReady) return;

  std::vector<String> records;

  File file = LittleFS.open(HISTORY_FILE, FILE_READ);

  if (file) {
    if (file.available()) file.readStringUntil('\n');

    while (file.available()) {
      String line = file.readStringUntil('\n');
      line.trim();
      if (line.length() > 0) records.push_back(line);
    }

    file.close();
  }

  records.push_back(
    String(millis() / 1000) + "," +
    String(waterLevel, 1) + "," +
    String(flowRate, 2) + "," +
    String(totalConsumption, 2) + "," +
    (systemStatus ? "ONLINE" : "OFFLINE")
  );

  while (records.size() > MAX_HISTORY) {
    records.erase(records.begin());
  }

  file = LittleFS.open(HISTORY_FILE, FILE_WRITE);

  if (!file) {
    Serial.println("Could not write history!");
    return;
  }

  file.println("uptime_seconds,water_level,flow_rate,total_consumption,status");

  for (const String& record : records) {
    file.println(record);
  }

  file.close();

  Serial.println("History record saved!");
}

// Automatically save every 60 seconds
void updateHistory() {
  if (!historyReady) return;

  if (lastHistorySave == 0 ||
      millis() - lastHistorySave >= 60000UL) {

    lastHistorySave = millis();
    saveHistoryRecord();
  }
}

// Return history as JSON
void handleHistoryApi() {
  if (!historyReady) {
    server.send(503, "application/json", "{\"error\":\"Storage unavailable\"}");
    return;
  }

  File file = LittleFS.open(HISTORY_FILE, FILE_READ);

  if (!file) {
    server.send(500, "application/json", "{\"error\":\"Read failed\"}");
    return;
  }

  String json = "[";
  bool first = true;

  if (file.available()) file.readStringUntil('\n');

  while (file.available()) {
    String line = file.readStringUntil('\n');
    line.trim();

    if (line.length() == 0) continue;

    int a = line.indexOf(',');
    int b = line.indexOf(',', a + 1);
    int c = line.indexOf(',', b + 1);
    int d = line.indexOf(',', c + 1);

    if (a < 0 || b < 0 || c < 0 || d < 0) continue;

    if (!first) json += ",";
    first = false;

    json += "{";
    json += "\"uptime\":" + line.substring(0, a) + ",";
    json += "\"waterLevel\":" + line.substring(a + 1, b) + ",";
    json += "\"flowRate\":" + line.substring(b + 1, c) + ",";
    json += "\"consumption\":" + line.substring(c + 1, d) + ",";
    json += "\"status\":\"" + line.substring(d + 1) + "\"";
    json += "}";
  }

  file.close();
  json += "]";

  server.send(200, "application/json", json);
}

// Download history as CSV
void handleHistoryCsv() {
  if (!historyReady || !LittleFS.exists(HISTORY_FILE)) {
    server.send(503, "text/plain", "History storage unavailable");
    return;
  }

  File file = LittleFS.open(HISTORY_FILE, FILE_READ);

  if (!file) {
    server.send(500, "text/plain", "Could not open history");
    return;
  }

  server.sendHeader(
    "Content-Disposition",
    "attachment; filename=aquaguard_history.csv"
  );

  server.streamFile(file, "text/csv");
  file.close();
}

// History webpage
void handleHistoryPage() {
  String page = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>AquaGuard History</title>
<style>
body {
  font-family: Arial;
  background: #f0f5fa;
  color: #263746;
  margin: 0;
}
header {
  background: linear-gradient(135deg,#087eaa,#075985);
  color: white;
  padding: 22px;
  text-align: center;
}
main {
  max-width: 1000px;
  margin: 25px auto;
  padding: 15px;
}
.card {
  background: white;
  padding: 20px;
  border-radius: 14px;
  box-shadow: 0 4px 15px #0001;
  overflow-x: auto;
}
a, button {
  display: inline-block;
  padding: 11px 16px;
  margin: 5px;
  border: 0;
  border-radius: 7px;
  background: #087eaa;
  color: white;
  text-decoration: none;
  cursor: pointer;
}
table {
  width: 100%;
  border-collapse: collapse;
  margin-top: 18px;
  min-width: 600px;
}
th, td {
  padding: 12px;
  border-bottom: 1px solid #e2e8f0;
  text-align: center;
}
th {
  background: #e0f2fe;
  color: #075985;
}
.note {
  color: #64748b;
  font-size: 13px;
}
</style>
</head>
<body>
<header>
<h1>AquaGuard</h1>
<p>Water Usage History</p>
</header>

<main>
<div class="card">
<h2>Recorded readings</h2>

<a href="/">Dashboard</a>
<a href="/history.csv">Export CSV</a>

<p id="count">Loading history...</p>

<table>
<thead>
<tr>
<th>Uptime (seconds)</th>
<th>Water Level (%)</th>
<th>Flow (L/min)</th>
<th>Total (L)</th>
<th>Status</th>
</tr>
</thead>
<tbody id="records"></tbody>
</table>

<p class="note">
Time is measured since the ESP32 last restarted.
Records are saved approximately every 60 seconds.
</p>
</div>
</main>

<script>
async function loadHistory() {
  try {
    const response = await fetch('/history-api');
    if (!response.ok) throw new Error('History unavailable');

    const data = await response.json();
    const tbody = document.getElementById('records');

    tbody.replaceChildren();

    data.slice().reverse().forEach(item => {
      const row = document.createElement('tr');

      [
        item.uptime,
        Number(item.waterLevel).toFixed(1),
        Number(item.flowRate).toFixed(2),
        Number(item.consumption).toFixed(2),
        item.status
      ].forEach(value => {
        const cell = document.createElement('td');
        cell.textContent = value;
        row.appendChild(cell);
      });

      tbody.appendChild(row);
    });

    document.getElementById('count').textContent =
      'Total records: ' + data.length;

  } catch (error) {
    document.getElementById('count').textContent =
      'Could not load history.';
  }
}

loadHistory();
setInterval(loadHistory, 10000);
</script>
</body>
</html>
)rawliteral";

  server.send(200, "text/html", page);
}

#endif
