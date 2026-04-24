#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <ir_Voltas.h>             // Adds Voltas AC support!
#include <SinricPro.h>
#include <SinricProLight.h>        // For the LED Cube
#include <SinricProThermostat.h>   // For the AC

// --- Wi-Fi & Sinric Credentials ---
const char* ssid = "Airtel_263A";
const char* password = "Home@263";

#define APP_KEY           "ac43cc5a-bb02-47fa-b7d2-5a04b5167a34"
#define APP_SECRET        "a70adb7a-4d1e-4c76-b6e5-655706c081e2-fe361ab5-3713-483a-b249-13cb6494c5ed"
#define LIGHT_ID          "69dcef20a221de787933bc05"   // Smart Light Bulb ID
#define AC_ID             "69e9c26ea221de78793b84d6"     // Thermostat ID
#define BAUD_RATE         115200

// --- IR Setup ---
const uint16_t kIrLed = 4; // GPIO 4 (D2)
IRsend irsend(kIrLed);     // Used for sending raw Cube hex codes
IRVoltas ac(kIrLed);       // Used for generating complex Voltas AC data bursts

// --- Web Server Setup ---
ESP8266WebServer server(80);

// Global variable for Cube brightness tracking
int globalBrightness = 50; 

// --- HTML Interface ---
const char htmlPage[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8"><meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Smart IR Hub</title>
  <style>
    body { font-family: 'Segoe UI', sans-serif; background: #1a1a1a; color: white; text-align: center; padding: 20px; margin: 0; }
    h2 { font-weight: 300; margin: 10px 0 20px 0; }
    .remote-grid { display: grid; grid-template-columns: repeat(4, 1fr); gap: 10px; max-width: 380px; margin: 0 auto 30px auto; }
    button { padding: 16px 4px; font-weight: bold; font-size: 13px; border: none; border-radius: 8px; color: white; box-shadow: 0 4px 6px rgba(0,0,0,0.3); transition: transform 0.1s; }
    button:active { transform: scale(0.95); }
    .r { background: #e74c3c; } .g { background: #2ecc71; } .b { background: #3498db; }
    .w { background: #f1f2f6; color: #333; } .ctrl { background: #34495e; } .eff { background: #9b59b6; }
    .ac { background: #16a085; } .empty { visibility: hidden; }
    .divider { grid-column: span 4; height: 2px; background: #333; margin: 5px 0; }
  </style>
  <script>
    function sendIR(hex) { fetch('/send?code=' + hex); }
    function sendAC(cmd) { fetch('/ac?cmd=' + cmd); }
  </script>
</head>
<body>
  <h2>LED Cube</h2>
  <div class="remote-grid">
    <button class="ctrl" style="background: #c0392b;" onclick="sendIR('0xF7C03F')">PWR ON</button>
    <button class="ctrl" onclick="sendIR('0xF740BF')">PWR OFF</button>
    <button class="ctrl" onclick="sendIR('0xF700FF')">BRI ➕</button>
    <button class="ctrl" onclick="sendIR('0xF7807F')">BRI ➖</button>
    <div class="divider"></div>
    <button class="r" onclick="sendIR('0xF720DF')">R0</button><button class="g" onclick="sendIR('0xF7A05F')">G0</button><button class="b" onclick="sendIR('0xF7609F')">B0</button><button class="w" onclick="sendIR('0xF7E01F')">W</button>
    <button class="r" onclick="sendIR('0xF710EF')">R1</button><button class="g" onclick="sendIR('0xF7906F')">G1</button><button class="b" onclick="sendIR('0xF750AF')">B1</button><div class="empty"></div>
    <button class="r" onclick="sendIR('0xF730CF')">R2</button><button class="g" onclick="sendIR('0xF7B04F')">G2</button><button class="b" onclick="sendIR('0xF7708F')">B2</button><div class="empty"></div>
    <button class="r" onclick="sendIR('0xF708F7')">R3</button><button class="g" onclick="sendIR('0xF78877')">G3</button><button class="b" onclick="sendIR('0xF748B7')">B3</button><div class="empty"></div>
    <div class="divider"></div>
    <button class="eff" onclick="sendIR('0xF7D02F')">CYC 0</button><button class="eff" onclick="sendIR('0xF7F00F')">CYC 1</button>
    <button class="eff" onclick="sendIR('0xF7C837')">PUL 0</button><button class="eff" onclick="sendIR('0xF7E817')">PUL 1</button>
  </div>

  <h2>Voltas AC</h2>
  <div class="remote-grid">
    <button class="ac" style="background: #c0392b;" onclick="sendAC('pwr')">AC PWR</button>
    <button class="ac" onclick="sendAC('cool')">COOL</button>
    <button class="ac" onclick="sendAC('tup')">TEMP ➕</button>
    <button class="ac" onclick="sendAC('tdn')">TEMP ➖</button>
  </div>
</body>
</html>
)=====";

// --- Web Handlers ---
void handleRoot() { server.send(200, "text/html", htmlPage); }

void handleCube() {
  if (server.hasArg("code")) {
    uint32_t code = strtoul(server.arg("code").c_str(), NULL, 16);
    for (int i = 0; i < 3; i++) { irsend.sendNEC(code, 32); delay(40); }
    server.send(200, "text/plain", "OK");
  }
}

void handleAC() {
  if (server.hasArg("cmd")) {
    String cmd = server.arg("cmd");
    if (cmd == "pwr") { ac.setPower(!ac.getPower()); } 
    else if (cmd == "tup") { ac.setTemp(ac.getTemp() + 1); } 
    else if (cmd == "tdn") { ac.setTemp(ac.getTemp() - 1); } 
    else if (cmd == "cool") { ac.setMode(kVoltasCool); ac.setPower(true); }
    
    ac.send(); // Broadcasts the entire AC state
    server.send(200, "text/plain", "OK");
  }
}

// --- Sinric Pro: LED Cube Callbacks ---
bool onCubePower(const String &deviceId, bool &state) {
  uint32_t code = state ? 0xF7C03F : 0xF740BF;
  for (int i = 0; i < 3; i++) { irsend.sendNEC(code, 32); delay(40); }
  return true;
}
bool onCubeBrightness(const String &deviceId, int &brightness) {
  uint32_t code = (brightness > globalBrightness) ? 0xF700FF : 0xF7807F;
  for (int i = 0; i < 3; i++) { irsend.sendNEC(code, 32); delay(40); }
  globalBrightness = brightness;
  return true;
}
bool onCubeColor(const String &deviceId, byte &r, byte &g, byte &b) {
  uint32_t code = 0xF7E01F; // Default White
  if (r > 200 && g > 200 && b > 200) code = 0xF7E01F;
  else if (r > g && r > b) code = 0xF720DF;
  else if (g > r && g > b) code = 0xF7A05F;
  else if (b > r && b > g) code = 0xF7609F;
  
  for (int i = 0; i < 3; i++) { irsend.sendNEC(code, 32); delay(40); }
  return true;
}

// --- Sinric Pro: Voltas AC Callbacks ---
bool onACPower(const String &deviceId, bool &state) {
  ac.setPower(state);
  ac.send();
  return true;
}
bool onACTargetTemp(const String &deviceId, float &temperature) {
  ac.setTemp((uint8_t)temperature);
  ac.setPower(true); // Turn on if temperature is changed
  ac.send();
  return true;
}
bool onACMode(const String &deviceId, String &mode) {
  if (mode == "COOL") ac.setMode(kVoltasCool);
  else if (mode == "HEAT") ac.setMode(kVoltasHeat); // Note: Voltas Window ACs rarely have heat, but it handles the voice command safely
  else if (mode == "FAN-ONLY") ac.setMode(kVoltasFan);
  
  ac.setPower(true);
  ac.send();
  return true;
}

// --- Setup ---
void setup() {
  Serial.begin(BAUD_RATE);
  
  // Init IR devices
  irsend.begin();
  ac.begin(); 
  
  // Set default state for the Voltas AC memory
  ac.setPower(false);
  ac.setMode(kVoltasCool);
  ac.setFan(kVoltasFanHigh);
  ac.setTemp(24);

  // Connect WiFi
  WiFi.begin(ssid, password);
  Serial.print("\nConnecting WiFi");
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nIP: " + WiFi.localIP().toString());

  // Web Server Routing
  server.on("/", handleRoot);
  server.on("/send", handleCube);
  server.on("/ac", handleAC);
  server.begin();

  // Init Sinric Pro Devices
  SinricProLight &myCube = SinricPro[LIGHT_ID];
  myCube.onPowerState(onCubePower);
  myCube.onBrightness(onCubeBrightness);
  myCube.onColor(onCubeColor);

  SinricProThermostat &myAC = SinricPro[AC_ID];
  myAC.onPowerState(onACPower);
  myAC.onTargetTemperature(onACTargetTemp);
  myAC.onThermostatMode(onACMode);

  SinricPro.begin(APP_KEY, APP_SECRET);
}

// --- Main Loop ---
void loop() {
  server.handleClient(); // Web Server
  SinricPro.handle();    // Google Home
}