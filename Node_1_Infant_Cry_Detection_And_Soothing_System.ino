/*
=======================================================================
Project: Smart Infant Care System - Node 1 (Cry Detection & Soothing)
Author: Ng Chun Peng
SN: 230682274

Description:
  This Node 1 utilizes a MAX9814 microphone to detect infant cries by converting analog ADC readings into decibels (dB). 
To differentiate actual crying from background noise, the system continuously monitors the sound level and only triggers 
the soothing mechanism if the detected dB level exceeds a predefined threshold for at least 3 consecutive seconds. 
This ensures that brief loud noises, such as talking, clapping, or sudden environmental sounds, do not mistakenly 
activate the system.

  When an infant cry is confirmed, the system activates the soothing mechanism, which consists of an RGB LED displaying a 
smooth, color-changing effect and a buzzer playing a calming melody (Twinkle Twinkle Little Star). The RGB LED softly 
transitions between colors to create a visually soothing atmosphere rather than abrupt flashing, which might startle the baby.

  Users can manually activate or stop the soothing mechanism via a physical button switch or through the Blynk dashboard 
and HTTP web dashboard. Both dashboards provide real-time monitoring of the system status and allow users to adjust the 
cooldown period to prevent the system from immediately retriggering after deactivation.

  To ensure real-time updates, a WebSocket is utilized, enabling instant synchronization between the device and the web dashboard. 
The web dashboard also includes a JSON data view for system insights and a direct link to another node in the system.

  For remote monitoring, the system sends a Telegram notification when an infant cry is detected. Additionally, 
Arduino OTA updates are supported, allowing seamless wireless firmware updates without requiring physical access to the device.

  This setup ensures efficient cry detection, automated soothing with a gentle RGB effect, real-time monitoring, 
remote notifications, and seamless control, making it a smart and reliable infant care solution.

Hardware Components:
  - ESP8266 NodeMCU
  - MAX9814 Microphone Sensor  → (A0)
  - OLED Display               → (SSD1306, I2C)
  - RGB LED Module             → (PWM: D6, D7, D8)
  - Buzzer                     → (PWM: D5)
  - Push Button                → (D4)

Libraries Used:
  - ESP8266WiFi         → Enables WiFi connectivity for ESP8266 to connect to the network.
  - BlynkSimpleEsp8266  → Integrates with Blynk IoT dashboard for remote monitoring and control.
  - ArduinoJson         → Handles JSON data formatting for web API responses and WebSockets.
  - ESP8266WebServer    → Sets up an HTTP web server for the dashboard and remote control.
  - WebSocketsServer    → Enables real-time updates between the ESP8266 and the web dashboard.
  - Adafruit_GFX        → Provides graphical support for displaying text and elements on the OLED screen.
  - Adafruit_SSD1306    → Controls the OLED display, allowing system status and sensor data to be shown.
  - ArduinoOTA          → Supports Over-the-Air (OTA) updates, enabling wireless firmware updates.
  - math.h              → Provides mathematical functions, such as logarithm operations, which are used for converting analog microphone readings to decibel (dB) values.

Key Functions:
  - void setup()        → Initializes WiFi, Blynk, WebSocket, OLED, and other components.
  - void loop()         → Handles real-time processing, checking sensors, and updating dashboards.

  << Core Functionalities >>
  - float getSoundLevelDB()  → Converts ADC readings into decibels (dB SPL).
  - void detectCry()         → Detects an infant cry based on a threshold and duration.
  - void checkButton()       → Handles the manual button to stop the soothing mechanism.
  - void updateOLED()        → Displays real-time system status on the OLED screen.
  
  << Soothing Mechanism >>
  - void fadeRGB()                   → Creates a smooth color-changing effect for the RGB LED.
  - void rgbLed(int r, int g, int b) → Controls the RGB LED with specific colors.
  - void playTwinkleTwinkle()        → Plays a lullaby using the buzzer for soothing.
  
  << Web Server & WebSocket Communication >>
  - void get_index()         → Serves the web dashboard for user control.
  - void get_json()          → Provides system status in JSON format.
  - void sendWebSocketData() → Sends real-time updates via WebSocket.
  - void webSocketEvent()    → Handles incoming WebSocket messages and updates.
  
  << HTTP Controls >>
  - void setSoothing()       → Allows HTTP requests to start/stop the soothing mechanism.
  - void setCooldown()       → Allows users to set a cooldown period via web.
  - void resetCooldown()     → Resets the cooldown period to default.
  
  << Blynk Controls >>
  - BLYNK_WRITE(V1)          → Allows manual activation of soothing via the Blynk app.
  - BLYNK_WRITE(V12)         → Sets the cooldown period via Blynk input.
  - BLYNK_WRITE(V13)         → Resets the cooldown period via Blynk.
  
  << Telegram Notification System >>
  - void sendTelegramAlert(String message) → Sends a Telegram notification when an infant cry is detected.
=======================================================================
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP8266WebServer.h>
#include <WebSocketsServer.h>
#include <ArduinoJson.h>
#include <math.h>
#include <ArduinoOTA.h>

// Blynk Configuration
#define BLYNK_TEMPLATE_ID "TMPL6SO9jY9i6"
#define BLYNK_TEMPLATE_NAME "Smart Infant Care System"
#define BLYNK_AUTH_TOKEN "726veu_N16KXPoH2EliLxsYD1RToa3BO"

// WiFi & Web & WebSocket Server Configuration
#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
const char* ssid = "CP";
const char* password = "12345678";
ESP8266WebServer server(80);
WebSocketsServer webSocket(81);

// JSON Configuration
DynamicJsonDocument doc(1024);

// OLED Display Configuration (SSD1306, I2C)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Hardware Pin Definitions
const int buzzer = D5;      // GPIO14   - Buzzer
const int red_led = D6;     // GPIO12   - RGB Red
const int green_led = D7;   // GPIO13   - RGB Green
const int blue_led = D8;    // GPIO15   - RGB Blue
const int button = D4;      // GPIO2    - Switch Button
const int mic_sensor = A0;  // Analog 0 - MAX9814 Mic

// System Variables
bool isSoothingActive = false;
bool isManuallyActivated = false;
int lastButtonState = HIGH;
unsigned long lastMicRead = 0;
float micDB = 0;

// Cry Detection Configuration
unsigned long cryStartTime = 0;
const int cry_threshold = 80;   // dB threshold to detect cry
const int cry_duration = 3000;  // 3 sec (3000 ms)

// Cooldown Configuration
bool inCooldown = false;
unsigned long cooldownStartTime = 0;
int cooldown_period = 120000;  // 2 mins (120000 ms)

// Blynk Configuration
unsigned long lastBlynkUpdate = 0;

// Telegram Notification
unsigned long lastTelegramAlertTime = 0;
const unsigned long telegramAlertInterval = 30000;

// Twinkle Twinkle Notes and Durations
int melody[] = {
  262, 262, 392, 392, 440, 440, 392,
  349, 349, 330, 330, 294, 294, 262,
  392, 392, 349, 349, 330, 330, 294,
  392, 392, 349, 349, 330, 330, 294,
  262, 262, 392, 392, 440, 440, 392,
  349, 349, 330, 330, 294, 294, 255
};

int noteDurations[] = {
  500, 500, 500, 500, 500, 500, 560,
  500, 500, 500, 500, 500, 500, 560,
  500, 500, 500, 500, 500, 500, 560,
  500, 500, 500, 500, 500, 500, 560,
  500, 500, 500, 500, 500, 500, 560,
  500, 500, 500, 500, 500, 500, 600
};

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);                     // WiFi Connection
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, password);  // Connect to Blynk cloud for IoT dashboard

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.println("Waiting to connect...");
  }

  // OTA setup
  ArduinoOTA.setPort(8266);
  ArduinoOTA.setHostname("Node1");
  ArduinoOTA.setPassword("admin");
  ArduinoOTA.begin();

  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // Web Server Routes
  server.on("/", get_index);                   // Main dashboard
  server.on("/setSoothing", setSoothing);      // Enable/Disable soothing mechanism
  server.on("/json", get_json);                // JSON data
  server.on("/setCooldown", setCooldown);      // Set cooldown duration
  server.on("/resetCooldown", resetCooldown);  // Reset cooldown to default
  server.begin();
  Serial.println("Server listening");

  // WebSocket Initialization for real-time updates
  webSocket.begin();
  webSocket.onEvent(webSocketEvent);

  // OLED Setup
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;)
      ;
  }

  // Pin Modes
  pinMode(buzzer, OUTPUT);
  pinMode(red_led, OUTPUT);
  pinMode(green_led, OUTPUT);
  pinMode(blue_led, OUTPUT);
  pinMode(button, INPUT);

  // Sync Cooldown and Soothing Status with Blynk
  Blynk.virtualWrite(V2, cooldown_period / 1000);
  Blynk.syncVirtual(V1);
  Blynk.syncVirtual(V2);
}

void loop() {
  ArduinoOTA.handle();    // Check for OTA updates
  Blynk.run();            // Blynk service
  server.handleClient();  // Web server handling
  webSocket.loop();       // WebSocket service
  checkButton();          // Handle button input

  // Read microphone sensor every 100ms to monitor sound levels
  if (millis() - lastMicRead >= 100) {
    lastMicRead = millis();
    micDB = getSoundLevelDB();  // Convert ADC reading to dB

    Serial.print("dB SPL:");
    Serial.println(micDB, 2);

    detectCry();          // Detect infant cry based on threshold and duration
    updateOLED();         // Update OLED display with system status
    sendWebSocketData();  // Send real-time data to web dashboard via WebSocket
  }

  // Update cooldown timer in Blynk if cooldown is active
  if (inCooldown) {
    unsigned long elapsedTime = millis() - cooldownStartTime;
    int remainingTime = max(0, (int)((cooldown_period - elapsedTime) / 1000));
    Blynk.virtualWrite(V2, remainingTime);
  } else {
    Blynk.virtualWrite(V2, 0);
  }

  // Update Blynk dashboard every 5 seconds with system status
  if (millis() - lastBlynkUpdate >= 5000) {
    lastBlynkUpdate = millis();
    Blynk.virtualWrite(V0, micDB);
    Blynk.virtualWrite(V1, isSoothingActive);

    String system_status = isSoothingActive
                             ? (isManuallyActivated ? "Soothing Activated" : "Cry Detected")
                             : "Normal";
    Blynk.virtualWrite(V3, system_status);
  }

  // If soothing is active, play RGB fade effect and music, otherwise turn off
  if (isSoothingActive) {
    fadeRGB();
    playTwinkleTwinkle();
  } else {
    rgbLed(0, 0, 0);
    noTone(buzzer);
  }

  // Reset cooldown state when time expires
  if (inCooldown && millis() - cooldownStartTime >= cooldown_period) {
    inCooldown = false;
    Serial.println("Cooldown ended. System ready to detect crying again.");
    Blynk.virtualWrite(V2, 0);
  }

  delay(10);
}

// Detects infant crying based on sound level exceeding a threshold for a set duration
void detectCry() {
  if (micDB > cry_threshold) {
    if (cryStartTime == 0) {
      cryStartTime = millis();  // Start timing when loud sound detected
    } else if (millis() - cryStartTime >= cry_duration) {
      // If sound remains above threshold for 3 sec, confirm crying event
      if (!isSoothingActive && !inCooldown && !isManuallyActivated) {
        isSoothingActive = true;
        Serial.println("Infant Cry Detected! Activating Soothing Mechanism...");

        // Update Blynk dashboard
        Blynk.virtualWrite(V1, isSoothingActive);
        Blynk.virtualWrite(V3, "Cry Detected");

        // Send Telegram notification every 30 seconds to avoid spam
        if (millis() - lastTelegramAlertTime >= telegramAlertInterval) {
          sendTelegramAlert("🚨 [Node 1] Infant Cry Detected! Soothing Mechanism Activated.");
          lastTelegramAlertTime = millis();
        }
      }
    }
  } else {
    cryStartTime = 0;  // Reset if sound drops below threshold
  }
}

// Checks if the button is pressed to stop the soothing mechanism
void checkButton() {
  int buttonState = digitalRead(button);
  if (buttonState == LOW && lastButtonState == HIGH) {
    Serial.println("Button Pressed! Stopping Soothing Mechanism...");

    isSoothingActive = false;      // Stop soothing mechanism
    inCooldown = true;             // Activate cooldown to prevent re-triggering
    cooldownStartTime = millis();  // Start cooldown timer

    delay(50);
  }
  lastButtonState = buttonState;

  // Reset cooldown after timeout
  if (inCooldown && millis() - cooldownStartTime >= cooldown_period) {
    inCooldown = false; 
    Serial.println("Cooldown ended. System ready to detect crying again.");
  }
}

// Reads the analog microphone sensor value and converts it to decibels (dB SPL)
float getSoundLevelDB() {
  int rawADC = analogRead(mic_sensor);
  Serial.print("Raw ADC:");
  Serial.println(rawADC);
  float voltage = (rawADC / 1023.0) * 1.0;  // Convert ADC to voltage
  return 20.0 * log10(voltage / 0.007);  // dB SPL conversion
}

// Updates the OLED display with real-time system information
void updateOLED() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);

  int16_t x1, y1;
  uint16_t textWidth, textHeight;

  // Display Title
  String title = "<< Cry Detection >>";
  display.getTextBounds(title, 0, 0, &x1, &y1, &textWidth, &textHeight);
  display.setCursor((SCREEN_WIDTH - textWidth) / 2, 0);
  display.println(title);

  // Display Sound Level
  String soundLevelLabel = "< Sound Level >";
  display.getTextBounds(soundLevelLabel, 0, 0, &x1, &y1, &textWidth, &textHeight);
  display.setCursor((SCREEN_WIDTH - textWidth) / 2, 16);
  display.println(soundLevelLabel);

  String soundLevelValue = String(micDB, 2) + " dB";
  display.getTextBounds(soundLevelValue, 0, 0, &x1, &y1, &textWidth, &textHeight);
  display.setCursor((SCREEN_WIDTH - textWidth) / 2, 28);
  display.println(soundLevelValue);

  // Display Status
  String statusLabel = "< Status >";
  display.getTextBounds(statusLabel, 0, 0, &x1, &y1, &textWidth, &textHeight);
  display.setCursor((SCREEN_WIDTH - textWidth) / 2, 42);
  display.println(statusLabel);

  // Determine the system status text
  String statusText;
  if (isSoothingActive) {
    if (isManuallyActivated) {
      statusText = "Soothing Activated";
    } else {
      statusText = "Cry Detected";
    }
  } else {
    statusText = "Normal";
  }

  display.getTextBounds(statusText, 0, 0, &x1, &y1, &textWidth, &textHeight);
  display.setCursor((SCREEN_WIDTH - textWidth) / 2, 54);
  display.println(statusText);

  display.display();
}

// Controls the RGB LED brightness by setting PWM values for each color channel
void rgbLed(int red, int green, int blue) {
  analogWrite(red_led, red);
  analogWrite(green_led, green);
  analogWrite(blue_led, blue);
}

// Smoothly transitions the RGB LED through different colors
void fadeRGB() {
  static int colorStage = 0, colorValue = 0, fadeSpeed = 2;
  static unsigned long lastUpdate = 0;
  if (millis() - lastUpdate < 20) return;
  lastUpdate = millis();
  checkButton(); // Allow button press detection during effect

  switch (colorStage) {
    case 0:
      rgbLed(colorValue, 0, 0);
      colorValue += fadeSpeed;
      if (colorValue >= 255) {
        colorStage++;
        colorValue = 255;
      }
      break;
    case 1:
      rgbLed(255 - colorValue, colorValue, 0);
      colorValue -= fadeSpeed;
      if (colorValue <= 0) {
        colorStage++;
        colorValue = 0;
      }
      break;
    case 2:
      rgbLed(0, colorValue, 0);
      colorValue += fadeSpeed;
      if (colorValue >= 255) {
        colorStage++;
        colorValue = 255;
      }
      break;
    case 3:
      rgbLed(0, 255 - colorValue, colorValue);
      colorValue -= fadeSpeed;
      if (colorValue <= 0) {
        colorStage++;
        colorValue = 0;
      }
      break;
    case 4:
      rgbLed(0, 0, colorValue);
      colorValue += fadeSpeed;
      if (colorValue >= 255) {
        colorStage++;
        colorValue = 255;
      }
      break;
    case 5:
      rgbLed(colorValue, 0, 255 - colorValue);
      colorValue -= fadeSpeed;
      if (colorValue <= 0) {
        colorStage = 0;
        colorValue = 0;
      }
      break;
  }
}

// Plays "Twinkle Twinkle Little Star" on the buzzer in a loop
void playTwinkleTwinkle() {
  static int noteIndex = 0, pauseState = false;
  static unsigned long lastNoteTime = 0, pauseStartTime = 0;

  // If in pause state, wait for 1.5 seconds before restarting
  if (pauseState && millis() - pauseStartTime >= 1500) {
    pauseState = false;
    noteIndex = 0;
  } else if (millis() - lastNoteTime > noteDurations[noteIndex]) {
    lastNoteTime = millis();
    tone(buzzer, melody[noteIndex], noteDurations[noteIndex]);
    if (++noteIndex >= sizeof(melody) / sizeof(melody[0])) pauseState = true, pauseStartTime = millis();
  }
}

// Web Server Handler
void get_index() {
  String html = "<!DOCTYPE html><html><head>";

  // WebSocket JavaScript
  html += "<script>var ws = new WebSocket('ws://' + window.location.hostname + ':81/');";
  html += "ws.onmessage = function(event) {";
  html += "var data = JSON.parse(event.data);";
  html += "document.getElementById('soundLevel').innerText = data.MicSensor.soundLevel.toFixed(2) + ' dB';";
  html += "var statusElement = document.getElementById('status');";
  html += "statusElement.innerText = data.System_Status;";
  html += "statusElement.className = 'status ';";  // Reset classes
  html += "if (data.System_Status === 'Normal') {";
  html += "    statusElement.classList.add('normal');";
  html += "} else if (data.System_Status === 'Cry Detected') {";
  html += "    statusElement.classList.add('crying');";
  html += "} else if (data.System_Status === 'Soothing Activated') {";
  html += "    statusElement.classList.add('soothing');";
  html += "}";
  html += "document.getElementById('cooldown').innerText = data.Cooldown.currentCooldown;";
  html += "};";

  // Function to Send Cooldown Data
  html += "function sendCooldown() {";
  html += "var cooldownTime = document.getElementById('cooldownInput').value;";
  html += "if (cooldownTime >= 5 && cooldownTime <= 600) {";
  html += "ws.send(JSON.stringify({ 'setCooldown': cooldownTime }));";
  html += "} else { alert('Cooldown must be between 5 and 600 seconds.'); }";
  html += "}";
  html += "</script>";

  // Styling
  html += "<style>";
  html += "body { font-family: Arial, sans-serif; text-align: center; background-color: #f0f0f5; color: #333; }";
  html += "h1 { color: #333366; }";
  html += "p, strong { font-size: 18px; }";
  html += "button, input { margin: 10px; padding: 10px 15px; font-size: 16px; border: none; cursor: pointer; border-radius: 5px; }";
  html += "button { background-color: #333366; color: white; }";
  html += "button:hover { background-color: #4d4d99; }";
  html += "input { border: 2px solid #333366; text-align: center; width: 80px; }";
  html += "div { margin-top: 20px; padding: 15px; background: white; border-radius: 10px; box-shadow: 0 4px 8px rgba(0,0,0,0.1); display: inline-block; width: 80%; max-width: 800px; }";
  html += ".status { font-size: 20px; font-weight: bold; padding: 10px; border-radius: 5px; display: inline-block; }";
  html += ".normal { background-color: #28a745; color: white; }";    // Green (Normal)
  html += ".crying { background-color: #dc3545; color: white; }";    // Red (Cry Detected)
  html += ".soothing { background-color: #007BFF; color: white; }";  // Blue (Soothing Activated)
  html += "</style></head>";

  html += "<body>";

  // Title
  html += "<h1>Smart Infant Care System</h1>";
  html += "<p><b><em>~ Ensuring Comfort, Enhancing Care ~</em></b></p>";

  // Cry Detection System
  html += "<div>";
  html += "<h2>Infant Cry Detection System</h2>";
  html += "<p><strong>Sound Level: <span id='soundLevel'>Loading...</span></strong></p>";
  html += "<p><strong>Status: <span id='status'>Loading...</span></strong></p>";
  html += "</div>";

  // Soothing Mechanism Control
  html += "<div>";
  html += "<h2>Soothing Mechanism Control</h2>";
  html += "<p>Use the buttons below to activate or deactivate the soothing mechanism:</p>";
  html += "<a href=\"/setSoothing?s=1\"><button>Activate Soothing</button></a>";
  html += "<a href=\"/setSoothing?s=0\"><button>Stop Soothing</button></a>";
  html += "</div>";

  // Cooldown Period Input Section
  html += "<div>";
  html += "<h2>Set Cooldown Period</h2>";
  html += "<p>Current Cooldown Period: <strong><span id='cooldown'>Loading...</span></strong></p>";
  html += "<label for='cooldownInput'>Cooldown Time (Seconds):</label>";
  html += "<input type='number' id='cooldownInput' min='5' max='600' required>";
  html += "<span style='margin-top: 10px; display: flex; gap: 10px; justify-content: center;'>";
  html += "<button onclick='sendCooldown()'>Set Cooldown</button>";
  html += "<a href='/resetCooldown'><button>Reset Cooldown</button></a></span>";
  html += "</div>";

  // JSON View Button
  html += "<div>";
  html += "<h2>View System JSON Data</h2>";
  html += "<p>Click the button below to see real-time system data in JSON format:</p>";
  html += "<a href='/json'><button>View JSON Data</button></a>";
  html += "</div>";

  // Link to Node 2
  html += "<div>";
  html += "<h2>Go to Node 2 (Safe Sleeping Environment)</h2>";
  html += "<p>Click the button below to view sleeping environment data from Node 2.</p>";
  html += "<a href='http://192.168.136.119'><button>Go to Node 2</button></a>";
  html += "</div>";

  html += "</body></html>";
  server.send(200, "text/html", html);
}

// Generates and serves a JSON response containing real-time system data
void get_json() {
  doc.clear();

  doc["Content-Type"] = "application/json";
  doc["Status"] = 200;

  // Microphone Sensor Data
  JsonObject micSensor = doc.createNestedObject("MicSensor");
  micSensor["sensorName"] = "MAX9814 Mic";
  micSensor["sensorPin"] = "A0";
  micSensor["soundLevel"] = String(micDB, 2) + " dB";

  // RGB LED Module Status
  JsonObject rgbModule = doc.createNestedObject("RGB_Module");
  rgbModule["Red_Pin"] = "D6";
  rgbModule["Green_Pin"] = "D7";
  rgbModule["Blue_Pin"] = "D8";
  rgbModule["status"] = isSoothingActive ? "Activated" : "Deactivated";  // LED active only when soothing is ON

  // Buzzer Status
  JsonObject buzzerModule = doc.createNestedObject("Buzzer");
  buzzerModule["buzzerPin"] = "D5";
  buzzerModule["status"] = isSoothingActive ? "Playing" : "Stopped";  // Playing only when soothing is ON

  // Cooldown Information
  JsonObject cooldownInfo = doc.createNestedObject("Cooldown");
  cooldownInfo["currentCooldown"] = String(cooldown_period / 1000) + " seconds";  // Display cooldown in seconds
  cooldownInfo["isCooldownActive"] = inCooldown ? "No" : "Yes";

  // System Status (Crying detection & soothing status)
  if (isSoothingActive) {
    if (isManuallyActivated) {
      doc["System_Status"] = "Soothing Activated";
    } else {
      doc["System_Status"] = "Cry Detected";
    }
  } else {
    doc["System_Status"] = "Normal";
  }

  // Convert JSON object to string and send response
  String jsonString;
  serializeJson(doc, jsonString);

  webSocket.broadcastTXT(jsonString); // Send to all WebSocket clients
  server.send(200, "application/json", jsonString);
}

// Sends real-time system updates to WebSocket clients
void sendWebSocketData() {
  DynamicJsonDocument json(512);

  // Collect current system status data
  json["MicSensor"]["soundLevel"] = micDB;
  json["RGB_Module"]["status"] = isSoothingActive ? "Activated" : "Deactivated";
  json["Buzzer"]["status"] = isSoothingActive ? "Playing" : "Stopped";
  json["Cooldown"]["currentCooldown"] = String(cooldown_period / 1000) + " seconds";
  json["Cooldown"]["isCooldownActive"] = inCooldown ? "No" : "Yes";
  json["System_Status"] = isSoothingActive ? (isManuallyActivated ? "Soothing Activated" : "Cry Detected") : "Normal";

  String jsonString;
  serializeJson(json, jsonString);

  // Broadcast the data to all connected WebSocket clients
  webSocket.broadcastTXT(jsonString);
}

// Handles WebSocket events for communication with the web interface
void webSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_DISCONNECTED:
      Serial.println("WebSocket Client Disconnected");
      break;

    case WStype_CONNECTED:
      Serial.println("WebSocket Client Connected");
      break;

    case WStype_TEXT:
      // Receive and process WebSocket messages from clients
      String message = (char*)payload;
      DynamicJsonDocument json(256);
      deserializeJson(json, message);

      // Handle cooldown update request from WebSocket client
      if (json.containsKey("setCooldown")) {
        int newCooldown = json["setCooldown"].as<int>();

        // Prevent cooldown being set to an incorrect default value
        if (newCooldown < 5 || newCooldown > 600) {
          Serial.println("Invalid Cooldown Value. Ignoring...");
          return;
        }

        cooldown_period = newCooldown * 1000;
        Serial.println("New Cooldown Set: " + String(cooldown_period) + "ms");

        // Update Blynk with the new cooldown value
        Blynk.virtualWrite(V2, cooldown_period / 1000);
      }
      break;
  }
}

// Handles HTTP request to manually activate or stop the soothing mechanism
void setSoothing() {
  int query_string = 0;

  if (server.arg("s") != "") {
    query_string = server.arg("s").toInt();

    if (query_string == 1) {
      isSoothingActive = true;
      isManuallyActivated = true;
      inCooldown = false;
      Serial.println("Soothing Mechanism Manually Activated!");
    } else {
      isSoothingActive = false;
      isManuallyActivated = false;
      inCooldown = true;  // Prevent immediate retriggering
      cooldownStartTime = millis();
      Serial.println("Soothing Mechanism Manually Stopped!");
    }
  }

  updateOLED();

  // Redirect back to the dashboard page
  server.sendHeader("Location", "/", true);
  server.send(302, "text/plain", "");
}

// Handles HTTP request to update the cooldown period from the web dashboard
void setCooldown() {
  if (server.hasArg("time")) {
    int newCooldown = server.arg("time").toInt();
    cooldown_period = newCooldown * 1000;
    Serial.println("Cooldown Period Updated: " + String(cooldown_period) + "ms");
  }
  server.sendHeader("Location", "/", true);
  server.send(302, "text/plain", "");
}

// Resets the cooldown period to the default 120 seconds
void resetCooldown() {
  cooldown_period = 120000;
  Blynk.virtualWrite(V2, cooldown_period / 1000);
  server.sendHeader("Location", "/", true);
  server.send(302, "text/plain", "");
}

// Handles the Soothing Mechanism toggle button in Blynk
BLYNK_WRITE(V1) {
  int value = param.asInt();

  if (value == 1) {
    isSoothingActive = true;
    isManuallyActivated = true;
    inCooldown = false;
    Serial.println("Soothing Activated via Blynk!");
  } else {
    isSoothingActive = false;
    isManuallyActivated = false;
    inCooldown = true;
    cooldownStartTime = millis();
    Serial.println("Soothing Stopped via Blynk!");
  }

  // Update system status in Blynk
  String system_status = isSoothingActive
                           ? (isManuallyActivated ? "Soothing Activated" : "Cry Detected")
                           : "Normal";
  Blynk.virtualWrite(V3, system_status);
}

// Handles user-defined cooldown period input from Blynk
BLYNK_WRITE(V12) {
  int userCooldown = param.asInt();  // Read user input from Blynk

  if (userCooldown >= 5 && userCooldown <= 600) {  // Ensure valid range
    cooldown_period = 120000;
    cooldown_period = userCooldown * 1000;
    Serial.println("Updated Cooldown Period: " + String(cooldown_period / 1000) + " sec");
    Blynk.virtualWrite(V2, cooldown_period / 1000);  // Show updated cooldown period
  } else {
    Serial.println("Invalid Cooldown Value! Ignoring.");
  }
}

// Resets cooldown period to default 120 seconds
BLYNK_WRITE(V13) {
  cooldown_period = 120000;
  Serial.println("Cooldown Reset to 120 sec.");
  Blynk.virtualWrite(V2, cooldown_period / 1000);
}

// Sends a notification message to a Telegram chat using the Telegram Bot API
void sendTelegramAlert(String message) {
  WiFiClientSecure client;
  client.setInsecure(); // Allows HTTPS connection without certificate validation

  const char* server = "api.telegram.org";
  String botToken = "7015610692:AAGMsLvxLz76q0lJxT2YvPq5ZFMJXHy5aLU";
  String chatID = "5135628785";

  // Encode message to be URL safe
  String encodedMessage = "";
  for (size_t i = 0; i < message.length(); i++) {
    char c = message[i];
    if (c == ' ') encodedMessage += "%20";  // Replace spaces with %20
    else encodedMessage += c;
  }

  // Construct API request URL
  String url = "/bot" + botToken + "/sendMessage?chat_id=" + chatID + "&text=" + encodedMessage;

  Serial.print("Sending Telegram Alert: ");
  Serial.println(message);

  // Connect to Telegram API server
  if (client.connect(server, 443)) { 
    client.print(String("GET ") + url + " HTTP/1.1\r\n" + "Host: " + server + "\r\n" + "User-Agent: ESP8266\r\n" + "Connection: close\r\n\r\n");

    delay(1000);

    // Read response from Telegram API
    while (client.available()) {
      String line = client.readStringUntil('\r');
      Serial.print(line);
    }
    Serial.println("\nTelegram Alert Sent!");
  } else {
    Serial.println("Failed to connect to Telegram API!");
  }
  client.stop();
}