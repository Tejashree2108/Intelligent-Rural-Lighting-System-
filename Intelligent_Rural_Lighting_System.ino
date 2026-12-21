/*
  ESP32 Intelligent Rural Lighting System
  Board: ESP32 DevKit V1
  Sensors: LDR + PIR HC-SR501
  Output: Logic-level N-channel MOSFET driving a 12V LED strip

  PIN CONNECTIONS (as shown in the project PPT):
    PIR OUT       -> GPIO 27
    LDR divider   -> GPIO 34 (ADC input)
    MOSFET GATE   -> GPIO 25
    Sensor GND    -> ESP32 GND (common ground)

  POWER:
    12V supply (+) -> LED strip (+)
    LED strip (-)  -> MOSFET drain
    MOSFET source  -> GND
    ESP32 GPIO 25  -> MOSFET gate (through the gate resistor)
    12V supply GND, MOSFET source GND and ESP32 GND must be common.
    Use a suitable 12V-to-5V buck converter to power the ESP32 VIN/5V pin.

  LDR DIVIDER ASSUMPTION:
    3.3V -> LDR -> junction -> 10K resistor -> GND
    Connect the junction to GPIO 34.
    With this arrangement, the ADC reading generally decreases in darkness.
    Adjust DARK_THRESHOLD after checking readings in your installation.

  Wi-Fi:
    ESP32 creates its own access point.
    Connect a phone/laptop to "RuralLight-ESP32" (password: "RuralLight123")
    Open http://192.168.4.1 in a browser.

  Note: This sketch uses the Arduino-ESP32 LEDC API for both core 2.x and 3.x.
*/

#include <WiFi.h>
#include <WebServer.h>
#include <esp_arduino_version.h>

// ---------------- PIN CONFIGURATION ----------------
const int PIR_PIN = 27;
const int LDR_PIN = 34;
const int LED_PWM_PIN = 25;

// ---------------- LIGHTING SETTINGS ----------------
const int PWM_FREQUENCY = 5000;
const int PWM_RESOLUTION = 8;       // 8-bit: duty range 0-255
const int DIM_PERCENT = 30;
const int BRIGHT_PERCENT = 100;

// Change this after observing your LDR readings.
// For the divider described above, lower readings usually mean darker conditions.
const int DARK_THRESHOLD = 1800;

// ---------------- WI-FI ACCESS POINT ----------------
const char* AP_SSID = "RuralLight-ESP32";
const char* AP_PASSWORD = "RuralLight123";

WebServer server(80);

enum ControlMode { MODE_AUTO, MODE_ON, MODE_OFF };
ControlMode controlMode = MODE_AUTO;

bool isDark = false;
bool motionDetected = false;
int brightnessPercent = 0;
int ldrValue = 0;

unsigned long lastSensorRead = 0;
const unsigned long SENSOR_INTERVAL_MS = 200;

// ---------------- PWM COMPATIBILITY ----------------
void setupPwm() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(LED_PWM_PIN, PWM_FREQUENCY, PWM_RESOLUTION);
#else
  ledcSetup(0, PWM_FREQUENCY, PWM_RESOLUTION);
  ledcAttachPin(LED_PWM_PIN, 0);
#endif
}

void writeLedPwm(int duty) {
  duty = constrain(duty, 0, 255);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(LED_PWM_PIN, duty);
#else
  ledcWrite(0, duty);
#endif
}

void setBrightness(int percent) {
  brightnessPercent = constrain(percent, 0, 100);
  int duty = map(brightnessPercent, 0, 100, 0, 255);
  writeLedPwm(duty);
}

// ---------------- WEB DASHBOARD ----------------
String modeName() {
  if (controlMode == MODE_ON) return "ON";
  if (controlMode == MODE_OFF) return "OFF";
  return "AUTO";
}

String dashboardPage() {
  String page = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ESP32 Rural Lighting</title>
  <style>
    body{font-family:Arial,sans-serif;background:#eef3f8;color:#102342;margin:0;padding:20px}
    .card{max-width:520px;margin:20px auto;background:white;padding:22px;border-radius:16px;box-shadow:0 3px 14px #0002}
    h2{margin-top:0;color:#102b50}
    button{border:0;border-radius:9px;padding:13px 18px;margin:5px;font-size:16px;font-weight:bold;cursor:pointer}
    .auto{background:#13b8a6;color:white}.on{background:#f5b51b;color:#14233b}.off{background:#263c5d;color:white}
    .status{background:#e8f5f3;padding:14px;border-radius:10px;line-height:1.8;margin-top:15px}
    .small{color:#607086;font-size:13px}
  </style>
</head>
<body>
  <div class="card">
    <h2>ESP32 Intelligent Rural Lighting</h2>
    <p>Select the lighting mode:</p>
    <button class="auto" onclick="setMode('AUTO')">AUTO</button>
    <button class="on" onclick="setMode('ON')">ON</button>
    <button class="off" onclick="setMode('OFF')">OFF</button>
    <div class="status">
      <b>Mode:</b> <span id="mode">--</span><br>
      <b>Light condition:</b> <span id="light">--</span><br>
      <b>Motion:</b> <span id="motion">--</span><br>
      <b>Brightness:</b> <span id="brightness">--</span>%
    </div>
    <p class="small">Connect to the ESP32 Wi-Fi network and open 192.168.4.1.</p>
  </div>
<script>
async function setMode(mode){
  await fetch('/mode?value=' + mode);
  updateStatus();
}
async function updateStatus(){
  try{
    const response = await fetch('/status');
    const s = await response.json();
    document.getElementById('mode').textContent = s.mode;
    document.getElementById('light').textContent = s.dark ? 'Dark' : 'Daylight';
    document.getElementById('motion').textContent = s.motion ? 'Detected' : 'Not detected';
    document.getElementById('brightness').textContent = s.brightness;
  }catch(e){}
}
setInterval(updateStatus,1000);
updateStatus();
</script>
</body>
</html>
)rawliteral";
  return page;
}

void handleRoot() {
  server.send(200, "text/html", dashboardPage());
}

void handleMode() {
  if (!server.hasArg("value")) {
    server.send(400, "text/plain", "Missing mode");
    return;
  }

  String requestedMode = server.arg("value");
  requestedMode.toUpperCase();

  if (requestedMode == "AUTO") {
    controlMode = MODE_AUTO;
  } else if (requestedMode == "ON") {
    controlMode = MODE_ON;
  } else if (requestedMode == "OFF") {
    controlMode = MODE_OFF;
  } else {
    server.send(400, "text/plain", "Invalid mode");
    return;
  }

  updateLighting();
  server.send(200, "text/plain", "Mode set to " + modeName());
}

void handleStatus() {
  String json = "{";
  json += "\"mode\":\"" + modeName() + "\",";
  json += "\"dark\":";
  json += (isDark ? "true" : "false");
  json += ",\"motion\":";
  json += (motionDetected ? "true" : "false");
  json += ",\"brightness\":";
  json += String(brightnessPercent);
  json += ",\"ldr\":";
  json += String(ldrValue);
  json += "}";

  server.send(200, "application/json", json);
}

// ---------------- AUTOMATIC LIGHTING LOGIC ----------------
void readSensors() {
  ldrValue = analogRead(LDR_PIN);
  motionDetected = (digitalRead(PIR_PIN) == HIGH);

  // Simple threshold with hysteresis to reduce flickering near the threshold.
  if (!isDark && ldrValue < DARK_THRESHOLD) {
    isDark = true;
  } else if (isDark && ldrValue > DARK_THRESHOLD + 150) {
    isDark = false;
  }
}

void updateLighting() {
  if (controlMode == MODE_ON) {
    setBrightness(BRIGHT_PERCENT);
  } else if (controlMode == MODE_OFF) {
    setBrightness(0);
  } else {
    // AUTO mode:
    // Daytime                  -> OFF
    // Night + no movement      -> DIM (30%)
    // Night + movement         -> BRIGHT (100%)
    if (!isDark) {
      setBrightness(0);
    } else if (motionDetected) {
      setBrightness(BRIGHT_PERCENT);
    } else {
      setBrightness(DIM_PERCENT);
    }
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(PIR_PIN, INPUT);
  pinMode(LDR_PIN, INPUT);
  analogReadResolution(12);  // ESP32 ADC reading: 0 to 4095

  setupPwm();
  setBrightness(0);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD);

  server.on("/", handleRoot);
  server.on("/mode", handleMode);
  server.on("/status", handleStatus);
  server.begin();

  Serial.println();
  Serial.println("ESP32 Intelligent Rural Lighting System started.");
  Serial.print("Wi-Fi name: ");
  Serial.println(AP_SSID);
  Serial.print("Dashboard: http://");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  server.handleClient();

  if (millis() - lastSensorRead >= SENSOR_INTERVAL_MS) {
    lastSensorRead = millis();
    readSensors();
    updateLighting();

    Serial.print("LDR: ");
    Serial.print(ldrValue);
    Serial.print(" | Motion: ");
    Serial.print(motionDetected ? "YES" : "NO");
    Serial.print(" | Dark: ");
    Serial.print(isDark ? "YES" : "NO");
    Serial.print(" | Mode: ");
    Serial.print(modeName());
    Serial.print(" | Brightness: ");
    Serial.print(brightnessPercent);
    Serial.println("%");
  }
}
