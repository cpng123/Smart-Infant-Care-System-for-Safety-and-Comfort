/*
=======================================================================
Project: Smart Infant Care System - Node 2 (Safe Sleeping Environment Monitoring)
Author: Ng Chun Peng
SN: 230682274

Description:
  This node is designed to monitor the infant's vital signs and surrounding environment, ensuring a safe sleeping condition. 
This system primarily utilizes two key sensors: the KY-039 heartbeat sensor and the BME680 environmental sensor.

  The KY-039 heartbeat sensor is used to measure the infant's pulse rate (BPM) in real-time. To enhance accuracy and minimize noise 
fluctuations, the system employs a rolling average method to smooth out raw sensor readings. Additionally, a smoothing algorithm is 
integrated to filter sudden peaks or drops, ensuring a stable and reliable BPM output. Heartbeats are detected by analyzing rising 
edges in the sensor's analog readings, and if the BPM falls outside the normal range of 60-100 BPM, the system triggers alerts.

  In addition to monitoring heart rate, the BME680 environmental sensor continuously measures temperature, humidity, air pressure, 
and air quality (gas resistance). This allows the system to detect potentially unsafe conditions in the infant's sleeping environment. 
If the temperature exceeds 32°C, humidity falls below 30%, or air quality deteriorates due to high VOC levels, an alert is generated. 
To regulate the temperature, the system features a relay module that automatically turns on an external air conditioning system when 
the temperature surpasses 28°C.

  The system categorizes the infant's condition into three levels: Normal, Warning, and Danger. In a Normal Condition, the BPM remains 
stable (60-100 BPM), and all environmental readings are within safe limits. During this state, the RGB LED remains green, and the 
buzzer emits a soft periodic beep every 5 seconds as a system heartbeat indicator. If the system detects a Warning Condition, where 
BPM falls between 50-60 BPM or rises between 100-130 BPM, or if the temperature is between 28-32°C, it activates amber blinking LEDs 
and slow buzzer beeps (every 500ms) while engaging the relay-controlled cooling system. In a Danger Condition, the BPM exceeds 150 BPM 
or drops below 50 BPM, or the temperature surpasses 32°C. This triggers red blinking LEDs and fast emergency beeps (every 100ms), and an 
instant alert is sent via Telegram to notify caregivers.

  To enhance user accessibility, the system includes multiple real-time monitoring options. An OLED display (SSD1306) provides live 
updates on BPM, temperature, humidity, pressure, and gas resistance. The Blynk mobile dashboard allows users to remotely monitor and 
manually control the system. Additionally, a web dashboard offers real-time sensor readings, displays the infant's current status, and 
provides buttons to enable or disable monitoring mode. The dashboard also includes a button to view JSON-formatted sensor data, allowing 
external applications to integrate the system's data. Furthermore, a navigation button to Node 1 (Infant Cry Detection System) enables 
users to switch between the two monitoring nodes seamlessly.

  Additional features include a manual override button (D7), which allows caregivers to temporarily disable alerts for 2 minutes, 
preventing false alarms or disruptions. The system also supports Over-the-Air (OTA) firmware updates, ensuring continuous software 
improvements without requiring physical access to the device. The relay-controlled cooling system plays a crucial role in maintaining 
a safe sleeping environment by automatically turning on an external fan or air conditioner when necessary.

Hardware Components:
  - ESP8266 NodeMCU
  - KY-039 Heartbeat Sensor      → (A0)
  - BME680 Environmental Sensor  → (I2C: D1=SCL, D2=SDA)
  - OLED Display                 → (SSD1306, I2C)
  - RGB LED Module               → (PWM: D5, D8, D4)
  - Buzzer                       → (PWM: D6)
  - Relay Module                 → (D3)
  - Push Button                  → (D7)

Libraries Used:
  - ESP8266WiFi           → Enables WiFi connectivity, allowing the ESP8266 to connect to a network for remote monitoring and control.
  - BlynkSimpleEsp8266    → Integrates with the Blynk IoT dashboard for real-time monitoring and remote control of the system.
  - ArduinoJson           → Handles JSON data formatting for web API responses and WebSockets communication.
  - ESP8266WebServer      → Sets up an HTTP web server for serving the web dashboard and handling control requests.
  - Adafruit_Sensor       → Provides a standard interface for working with various sensors, including the BME680.
  - Adafruit_BME680       → Communicates with the BME680 environmental sensor to read temperature, humidity, air pressure, and gas resistance.
  - Adafruit_GFX          → Supports graphical operations for rendering text and UI elements on the OLED display.
  - Adafruit_SSD1306      → Manages the OLED display, allowing sensor readings and system status to be visually displayed.
  - ArduinoOTA            → Enables OTA firmware updates, allowing the ESP8266 to be updated wirelessly.

Key Functions:
  - void setup()          → Initializes WiFi, Blynk, Web Server, OLED, heartbeat sensor, BME680, and other components.
  - void loop()           → Handles real-time sensor data acquisition, system monitoring, and dashboard updates.

  << Core Functionalities >>
  - void processHeartbeat()          → Reads and processes heartbeat sensor (KY-039) data to calculate BPM.
  - void processBME680()             → Reads environmental data from the BME680 sensor (temperature, humidity, air quality).
  - void checkAlerts()               → Determines system status (Normal, Warning, Danger) and triggers alerts accordingly.
  - void setLED(int r, int g, int b) → Controls the RGB LED to reflect different statuses.
  - void checkButton()               → Handles manual button input to toggle monitoring mode or stop alerts.
  - void updateOLED()                → Displays live sensor readings and system status on the OLED screen.

  << Heartbeat Sensor Configuration >>
  - void initializeSensor()                 → Resets heartbeat sensor values to prepare for stable readings.
  - float getFilteredSensorValue()          → Reads multiple values over 20ms to smooth out noise and improve accuracy.
  - void updateRollingAverage(float reader) → Maintains a rolling average of recent heartbeat sensor readings for stability.
  - void detectHeartbeat()                  → Detects heartbeats by analyzing signal peaks and differentiating noise.
  - void computeBPM()                       → Uses a weighted rolling average to calculate BPM with enhanced accuracy.

  << Web Server Communication & HTTP Controls >>
  - void get_index()      → Serves the web dashboard for real-time system monitoring.
  - void get_json()       → Provides system status, sensor data, and environment interpretation in JSON format.
  - void setMonitoring()  → Enables or disables monitoring mode via HTTP request.

  << Blynk Controls >>
  - BLYNK_WRITE(V6)       → Allows enabling/disabling monitoring mode from the Blynk app.

  << Telegram Notification System >>
  - void sendTelegramAlert(String message) → Sends notifications via Telegram when a dangerous condition is detected.
=======================================================================
*/

#include <ESP8266WebServer.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME680.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ArduinoJson.h>
#include <ArduinoOTA.h>

// Blynk Configuration
#define BLYNK_TEMPLATE_ID "TMPL6SO9jY9i6"
#define BLYNK_TEMPLATE_NAME "Smart Infant Care System"
#define BLYNK_AUTH_TOKEN "726veu_N16KXPoH2EliLxsYD1RToa3BO"

// WiFi & Web Server Configuration
#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
const char* ssid = "CP";
const char* password = "12345678";
ESP8266WebServer server(80);

// JSON Configuration
DynamicJsonDocument doc(1024);

// BME680 Sensor (I2C on D1=SCL, D2=SDA)
Adafruit_BME680 bme;

// OLED Display Configuration (SSD1306, I2C)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Heartbeat Sensor Variables
const int sample_size = 2;
const int rise_threshold = 2;
float reads[sample_size], sum;
long int ptr;
float before;
bool rising = false;
int rise_count;
unsigned long last_beat = 0;
unsigned long first = 0, second = 0, third = 0;
float bpm = 0, smoothed_bpm = 0;
const float smoothing_factor = 0.2;

// Hardware Pin Definitions
const int sensorPin = A0;   // Analog 0 - KY-039 Heartbeat Sensor
const int buzzer = D6;      // GPIO12   - Buzzer
const int red_led = D5;     // GPIO14   - RGB Red
const int green_led = D8;   // GPIO15   - RGB Green
const int blue_led = D4;    // GPIO2    - RGB Blue
const int relay = D3;       // GPIO0    - Relay Module
const int stopButton = D7;  // GPIO13   - Switch Button

// Timing for sensor readings
unsigned long lastBPMReadTime = 0;
unsigned long lastBMEReadTime = 0;
unsigned long lastAlertTime = 0;
const unsigned long bpmInterval = 50;      // Read BPM every 50ms
const unsigned long bmeInterval = 2000;    // Read BME680 every 2 seconds
const unsigned long alertDuration = 3000;  // Alert lasts for 3 seconds

// Button to Stop Alerts
bool observationMode = true;                   // Flag to track if alerts are active
unsigned long lastButtonPressTime = 0;         // Timestamp of last button press
const unsigned long disableDuration = 120000;  // 2 minutes (120,000 ms)
unsigned long lastBlynkUpdate = 0;

// Telegram Notification
unsigned long lastTelegramAlertTime = 0;
const unsigned long telegramAlertInterval = 30000;  // 30 seconds delay between messages

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);                     // WiFi Connection
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, password);  // Connect to Blynk cloud for IoT dashboard

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print("Waiting to connect...");
  }

  // OTA setup
  ArduinoOTA.setPort(8267);
  ArduinoOTA.setHostname("Node2");
  ArduinoOTA.setPassword("admin");
  ArduinoOTA.begin();

  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // OLED Setup
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("SSD1306 OLED not found!");
    while (1)
      ;
  }
  display.clearDisplay();
  display.display();
  Serial.println("OLED initialized!");

  // Initialize BME680 Sensor (Environmental monitoring)
  Wire.begin(D2, D1);  // SDA=D2, SCL=D1 (I2C)
  if (!bme.begin()) {
    Serial.println("BME680 sensor not found!");
    while (1)
      ;
  }
  Serial.println("BME680 connected!");

  // Configure BME680 sensor parameters for accurate readings
  bme.setTemperatureOversampling(BME680_OS_8X);
  bme.setHumidityOversampling(BME680_OS_2X);
  bme.setPressureOversampling(BME680_OS_4X);
  bme.setGasHeater(320, 150);  // Heat gas sensor to 320°C for 150ms

  // Web Server Routes
  server.on("/", get_index);                   // Main dashboard
  server.on("/json", get_json);                // JSON data
  server.on("/setMonitoring", setMonitoring);  // Enable/Disable monitoring
  server.begin();
  Serial.println("Server started!");

  // Initialize heartbeat sensor processing
  initializeSensor();

  // Initialize buzzer and LED pins
  pinMode(buzzer, OUTPUT);
  pinMode(red_led, OUTPUT);
  pinMode(green_led, OUTPUT);
  pinMode(blue_led, OUTPUT);
  pinMode(stopButton, INPUT);
  pinMode(relay, OUTPUT);
  digitalWrite(relay, LOW);

  // Set LED to green (normal condition)
  setLED(0, 255, 0);

  // Synchronize Blynk dashboard with device state
  Blynk.syncVirtual(V6);
}

void loop() {
  ArduinoOTA.handle();    // Handle Over-the-Air (OTA) firmware updates
  Blynk.run();            // Run Blynk services for remote monitoring
  server.handleClient();  // Handle web server requests
  checkButton();          // Handle manual button press for toggling monitoring mode

  // Read heartbeat sensor every 50ms (fast updates)
  if (millis() - lastBPMReadTime >= bpmInterval) {
    lastBPMReadTime = millis();
    processHeartbeat();
  }

  // Read heartbeat sensor every 50ms (fast updates)
  if (millis() - lastBMEReadTime >= bmeInterval) {
    lastBMEReadTime = millis();
    processBME680();
  }

  // If monitoring mode is active, process sensor readings and trigger alerts
  if (observationMode) {
    checkAlerts();  // Check if conditions exceed thresholds and handle alarms
  }

  // Determine the system's current status
  String system_status = "Normal";
  if (!observationMode) {
    system_status = "Monitoring Off";
  } else if (bme.temperature > 32 || smoothed_bpm > 150 || smoothed_bpm < 50) {
    system_status = "Danger!";
  } else if (bme.temperature > 28 || smoothed_bpm > 130 || smoothed_bpm < 70) {
    system_status = "Warning!";
  }

  // Send data to Blynk every 5 seconds
  if (millis() - lastBlynkUpdate >= 5000) {
    lastBlynkUpdate = millis();

    Blynk.virtualWrite(V4, bme.temperature);                              // Temperature Update
    Blynk.virtualWrite(V5, smoothed_bpm);                                 // Heartbeat BPM Update
    Blynk.virtualWrite(V6, observationMode);                              // Monitoring Mode Update
    Blynk.virtualWrite(V7, system_status);                                // System Status Update
    Blynk.virtualWrite(V8, (digitalRead(relay) == HIGH) ? "ON" : "OFF");  // Air Conditioner Update
    Blynk.virtualWrite(V9, bme.humidity);                                 // Humidity Update
    Blynk.virtualWrite(V10, bme.pressure / 100.0);                        // Pressure Update
    Blynk.virtualWrite(V11, bme.gas_resistance / 1000.0);                 // Gas Resistance Update
  }

  // Update OLED Display
  updateOLED();
}

// Process Heartbeat Sensor Data
void processHeartbeat() {
  float reader = getFilteredSensorValue();  // Get filtered sensor value
  updateRollingAverage(reader);             // Update rolling average for noise reduction
  detectHeartbeat();                        // Check for a valid heartbeat signal
}

// Process BME680 Sensor Data
void processBME680() {
  if (!bme.performReading()) {
    Serial.println("Failed to read BME680 sensor!");
    return;
  }

  // Print readings in Serial Monitor
  Serial.print("Temp: ");
  Serial.print(bme.temperature);
  Serial.print(" °C, Humidity: ");
  Serial.print(bme.humidity);
  Serial.print(" %, Pressure: ");
  Serial.print(bme.pressure / 100.0);
  Serial.print(" hPa, Gas: ");
  Serial.print(bme.gas_resistance / 1000.0);
  Serial.println(" kΩ");
}

// Handles health and environmental alerts based on sensor data.
void checkAlerts() {
  if (!observationMode) return;  // If disabled, do nothing

  bool warning = false;
  bool danger = false;

  // Determine system status based on thresholds
  if (bme.temperature > 32 || smoothed_bpm > 150 || smoothed_bpm < 50) {
    danger = true;
  } else if (bme.temperature > 28 || smoothed_bpm > 130 || smoothed_bpm < 70) {
    warning = true;
  }

  unsigned long alertStart = millis();

  // Danger Condition Handling
  if (danger) {
    Serial.println("DANGER! Red Light Blinking & Fast Beeping!");

    // Send a Telegram alert if threshold exceeded and sufficient time has passed
    if (observationMode && millis() - lastTelegramAlertTime >= telegramAlertInterval) {
      sendTelegramAlert("🚨 [Node 2] DANGER ALERT! High Temperature: " + String(bme.temperature) + "°C | BPM: " + String(smoothed_bpm));
      lastTelegramAlertTime = millis();  // Update the last alert time
    }

    // Activate relay (for cooling system)
    digitalWrite(relay, HIGH);

    // Blink Red LED rapidly and emit fast beeping sound
    while (millis() - alertStart < alertDuration) {
      if (!observationMode) break;

      unsigned long blinkStart = millis();
      while (millis() - blinkStart < 100) {
        setLED(255, 0, 0);
        tone(buzzer, 3000);
        checkButton();
        processHeartbeat();
        if (!observationMode) break;
      }

      blinkStart = millis();
      while (millis() - blinkStart < 100) {
        setLED(0, 0, 0);
        noTone(buzzer);
        checkButton();
        processHeartbeat();
        if (!observationMode) break;
      }
    }

    // Warning Condition Handling
  } else if (warning) {
    Serial.println("WARNING! Amber Light Blinking & Slow Beeping!");

    // Send a warning alert via Telegram if enough time has passed
    if (observationMode && millis() - lastTelegramAlertTime >= telegramAlertInterval) {
      sendTelegramAlert("⚠️ [Node 2] WARNING! Temp: " + String(bme.temperature) + "°C | BPM: " + String(smoothed_bpm));
      lastTelegramAlertTime = millis();  // Update the last alert time
    }

    digitalWrite(relay, HIGH);

    // Blink Amber LED slowly with slow beeping
    while (millis() - alertStart < alertDuration) {
      if (!observationMode) break;

      unsigned long blinkStart = millis();
      while (millis() - blinkStart < 500) {
        setLED(150, 70, 0);
        tone(buzzer, 1000);
        checkButton();
        processHeartbeat();
        if (!observationMode) break;
      }

      blinkStart = millis();
      while (millis() - blinkStart < 500) {
        setLED(0, 0, 0);
        noTone(buzzer);
        checkButton();
        processHeartbeat();
        if (!observationMode) break;
      }
    }

    // Normal Condition Handling
  } else {
    Serial.println("NORMAL! Green Light ON & Single Beep");

    setLED(0, 255, 0);
    digitalWrite(relay, LOW);

    // Non-blocking buzzer alert
    static unsigned long beepStartTime = 0;
    static int beepStage = 0;
    static unsigned long lastBeepCycle = 0;
    const unsigned long beepGap = 5000;

    if (millis() - lastBeepCycle >= beepGap) {
      if (beepStage == 0) {
        tone(buzzer, 1500);  // Play first beep
        beepStartTime = millis();
        beepStage = 1;
      } else if (beepStage == 1 && millis() - beepStartTime >= 200) {
        noTone(buzzer);  // Pause between beeps
        beepStartTime = millis();
        beepStage = 2;
      } else if (beepStage == 2 && millis() - beepStartTime >= 250) {
        tone(buzzer, 2000);  // Play second beep
        beepStartTime = millis();
        beepStage = 3;
      } else if (beepStage == 3 && millis() - beepStartTime >= 200) {
        noTone(buzzer);  // End beep cycle
        beepStage = 4;
        lastBeepCycle = millis();
        beepStage = 0;
      }
    }
  }

  lastAlertTime = millis();
}

// Update LED Color
void setLED(int red, int green, int blue) {
  analogWrite(red_led, red);
  analogWrite(green_led, green);
  analogWrite(blue_led, blue);
}

void checkButton() {
  static bool lastButtonState = HIGH;
  bool buttonState = digitalRead(stopButton);

  if (buttonState == LOW && lastButtonState == HIGH) {  // Detect button press
    observationMode = !observationMode;                 // Toggle mode
    lastButtonPressTime = millis();                     // Store time of button press

    if (!observationMode) {  // If turned off, stop alerts immediately
      Serial.println("🛑 Observation Mode Disabled - Alerts Stopped Immediately");
      setLED(255, 255, 255);  // White LED
      noTone(buzzer);
    } else {
      Serial.println("Observation Mode Enabled - Resuming Monitoring");
    }
  }
  lastButtonState = buttonState;

  // Automatically re-enable observation mode after 2 minutes
  if (!observationMode && millis() - lastButtonPressTime >= disableDuration) {
    Serial.println("Auto-Resuming Observation Mode after 2 minutes...");
    observationMode = true;
  }
}

// Update OLED Display
void updateOLED() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);

  // Display Heartbeat BPM
  display.setCursor(0, 0);
  display.print("BPM: ");
  display.println(smoothed_bpm, 2);

  // Display BME680 Temperature Data
  display.setCursor(0, 16);
  display.print("Temp: ");
  display.print(bme.temperature);
  display.println(" C");

  // Humidity Data
  display.setCursor(0, 28);
  display.print("Humidity: ");
  display.print(bme.humidity);
  display.println(" %");

  // Pressure Data
  display.setCursor(0, 40);
  display.print("Pressure: ");
  display.print(bme.pressure / 100.0);  // Convert pressure to hPa
  display.println(" hPa");

  // Gas Resistance Data
  display.setCursor(0, 52);
  display.print("Gas: ");
  display.print(bme.gas_resistance / 1000.0);  // Convert resistance to kΩ
  display.println(" kOhms");

  display.display();
}

// Initializes heartbeat sensor by resetting stored values.
void initializeSensor() {
  for (int i = 0; i < sample_size; i++) reads[i] = 0;
  sum = 0;
  ptr = 0;
}

// Get filtered sensor value (averaging over 20ms)
// Reads multiple sensor values over a short time to smooth noise.
float getFilteredSensorValue() {
  float reader = 0.;               // Initialize total reading value
  int n = 0;                       // Counter for valid readings
  unsigned long start = millis();  // Get current time

  while (millis() - start < 20) {     // Sample data for 20ms
    reader += analogRead(sensorPin);  // Read analog value from sensor
    n++;                              // Increment sample count
  }
  return reader / n;  // Return average value
}

// Maintains a rolling average of sensor readings for stability
void updateRollingAverage(float reader) {
  sum -= reads[ptr];              // Subtract the oldest value from sum
  sum += reader;                  // Add the new reading to sum
  reads[ptr] = reader;            // Store new reading in buffer
  before = sum / sample_size;     // Compute new average
  ptr = (ptr + 1) % sample_size;  // Move pointer circularly
}

// Detect heartbeat by analyzing signal rises and falls
void detectHeartbeat() {
  if (before > reads[(ptr - 1 + sample_size) % sample_size]) {  // If current reading is greater than previous
    rise_count++;                                               // Increase rise count
    if (!rising && rise_count > rise_threshold) {               // Detect heartbeat only if threshold is crossed
      rising = true;                                            // Set rising flag
      computeBPM();                                             // Calculate BPM
      Serial.println("Heartbeat detected!");                    // Debug print
    }
  } else {
    rising = false;  // Reset rising flag if no peak detected
    rise_count = 0;  // Reset rise count
  }
}

// Compute BPM using rolling averages for accuracy
void computeBPM() {
  unsigned long now = millis();  // Get current time
  first = now - last_beat;       // Compute time difference from last beat
  last_beat = now;               // Update last beat timestamp

  if (first > 300 && first < 1500) {                                                    // Validate time interval (300ms - 1500ms)
    bpm = 60000.0 / (0.4 * first + 0.3 * second + 0.3 * third);                         // Weighted moving average for smoother BPM
    smoothed_bpm = (smoothing_factor * bpm) + ((1 - smoothing_factor) * smoothed_bpm);  // Apply smoothing filter

    // Print BPM to Serial Monitor
    Serial.print("BPM: ");
    Serial.println(smoothed_bpm, 2);  // Print with 2 decimal places

    // Shift previous beat values for next rolling average
    third = second;
    second = first;
  }
}

// Web Dashboard
void get_index() {
  // Determine the system status text and color
  String monitoringStatus = observationMode ? "Active" : "Disabled";
  String condition = "Normal";  // Default condition

  if (!observationMode) {
    condition = "Monitoring Off";
  } else if (bme.temperature > 32 || smoothed_bpm > 150 || smoothed_bpm < 50) {
    condition = "Danger!";
  } else if (bme.temperature > 28 || smoothed_bpm > 130 || smoothed_bpm < 70) {
    condition = "Warning!";
  }

  String conditionClass = (condition == "Danger!") ? "danger" : (condition == "Warning!") ? "warning"
                                                              : (condition == "Normal")   ? "normal"
                                                                                          : "disabled";

  // BPM Interpretation
  String bpmInterpretation;
  if (smoothed_bpm > 150) bpmInterpretation = "High BPM";
  else if (smoothed_bpm < 50) bpmInterpretation = "Low BPM";
  else bpmInterpretation = "Normal BPM";

  // Weather Interpretation
  String weather;
  if (bme.temperature > 35) weather = "Very Hot & Dry";
  else if (bme.temperature > 30) weather = "Hot & Sweaty";
  else if (bme.temperature > 20) weather = "Comfortably Warm ";
  else if (bme.temperature > 10) weather = "Cool & Breezy";
  else weather = "Cold & Chilly";

  // Humidity Interpretation
  String humidity;
  if (bme.humidity > 70) humidity = "Very Humid (Might Rain)";
  else if (bme.humidity > 50) humidity = "Comfortable Humidity";
  else if (bme.humidity > 30) humidity = "Dry Air (Might Cause Skin Dryness)";
  else humidity = "Very Dry (Need Humidifier)";

  // Pressure Interpretation
  String pressure;
  if (bme.pressure / 100.0 > 1020) pressure = "High Pressure (Stable, Sunny)";
  else if (bme.pressure / 100.0 > 1000) pressure = "Normal Pressure (Mild Weather)";
  else pressure = "Low Pressure (Possible Rain or Storm)";

  // Air Quality Interpretation
  String airQuality;
  float gas_resistance = bme.gas_resistance / 1000.0;
  if (gas_resistance > 200) airQuality = "Very Clean Air";
  else if (gas_resistance > 100) airQuality = "Good Air Quality";
  else if (gas_resistance > 50) airQuality = "Moderate (Some Pollutants Present)";
  else if (gas_resistance > 10) airQuality = "Poor (Unhealthy Air, High VOCs)";
  else airQuality = "Hazardous (Toxic Air, Smoke or Chemicals Present!)";

  // Start HTML
  String html = "<!DOCTYPE html> <html>";
  html += "<head><meta http-equiv=\"refresh\" content=\"2\">";
  html += "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">";

  html += "<style>";
  html += "body { font-family: Arial, sans-serif; text-align: center; background-color: #f0f0f5; color: #333; }";
  html += "h1 { color: #333366; }";
  html += "p, strong { font-size: 18px; }";
  html += "button, input { margin: 10px; padding: 10px 15px; font-size: 16px; border: none; cursor: pointer; border-radius: 5px; }";
  html += "button { background-color: #333366; color: white; }";
  html += "button:hover { background-color: #4d4d99; }";
  html += "div { margin-top: 20px; padding: 15px; background: white; border-radius: 10px; box-shadow: 0 4px 8px rgba(0,0,0,0.1); display: inline-block; width: 80%; max-width: 800px; }";
  html += "table { width: 100%; border-collapse: collapse; margin-top: 10px; text-align: center; }";
  html += "th, td { padding: 12px; border: 1px solid #ddd; text-align: center; }";
  html += "th { background-color: #333366; color: white; }";
  html += ".status { font-size: 20px; font-weight: bold; padding: 10px; border-radius: 5px; display: inline-block; }";
  html += ".active { background-color: #28a745; color: white; }";
  html += ".disabled { background-color: #dc3545; color: white; }";
  html += ".normal { background-color: #28a745; color: white; }";
  html += ".warning { background-color: #ffc107; color: black; }";
  html += ".danger { background-color: #dc3545; color: white; }";
  html += "</style></head>";

  // Start Body
  html += "<body>";
  html += "<h1>Smart Infant Care System</h1>";
  html += "<p><b><em>~ Ensuring Comfort, Enhancing Care ~</em></b></p>";

  // System Status Section
  html += "<div>";
  html += "<h2>System Status</h2>";
  html += "<p><strong>Monitoring Mode: <span class='status " + String(observationMode ? "active" : "disabled") + "'>" + monitoringStatus + "</span></strong></p>";
  html += "<p><strong>Condition: <span class='status " + conditionClass + "'>" + condition + "</span></strong></p>";
  html += "</div>";

  // Monitoring Mode Control Section (Follows Node 1 Button Style)
  html += "<div>";
  html += "<h2>Monitoring Mode Control</h2>";
  html += "<p>Use the buttons below to enable or disable monitoring mode:</p>";
  html += "<a href='/setMonitoring?s=1'><button>Enable Monitoring</button></a>";
  html += "<a href='/setMonitoring?s=0'><button>Disable Monitoring</button></a>";
  html += "</div>";

  // Health & Environment Monitoring section
  html += "<div>";
  html += "<h2>Health & Environment Monitoring</h2>";
  html += "<table>";
  html += "<tr><th>Parameter</th><th>Value</th><th>Interpretation</th></tr>";
  html += "<tr><td>Heartbeat BPM</td><td>" + String(smoothed_bpm, 2) + "</td><td>" + bpmInterpretation + "</td></tr>";
  html += "<tr><td>Temperature</td><td>" + String(bme.temperature) + " C</td><td>" + weather + "</td></tr>";
  html += "<tr><td>Humidity</td><td>" + String(bme.humidity) + " %</td><td>" + humidity + "</td></tr>";
  html += "<tr><td>Pressure</td><td>" + String(bme.pressure / 100.0) + " hPa</td><td>" + pressure + "</td></tr>";
  html += "<tr><td>Gas Resistance</td><td>" + String(gas_resistance) + " kOhms</td><td>" + airQuality + "</td></tr>";
  html += "<tr><td>Cooling System (Relay)</td><td>" + String(digitalRead(relay) == HIGH ? "ON (Cooling Activated)" : "OFF") + "</td><td>Triggered if Temp > 28 C</td></tr>";
  html += "</table>";
  html += "</div>";

  // JSON View Button
  html += "<div>";
  html += "<h2>View System JSON Data</h2>";
  html += "<p>Click the button below to see real-time system data in JSON format:</p>";
  html += "<a href='/json'><button>View JSON Data</button></a>";
  html += "</div>";

  // Link to Node 1
  html += "<div>";
  html += "<h2>Go to Node 1 (Cry Detection)</h2>";
  html += "<p>Click the button below to view cry detection data from Node 1.</p>";
  html += "<a href='http://192.168.136.105'><button>Go to Node 1</button></a>";
  html += "</div>";

  html += "</body></html>";

  server.send(200, "text/html", html);
}

// Enable or Disable monitoring mode
void setMonitoring() {
  int query_string = 0;

  if (server.arg("s") != "") {
    query_string = server.arg("s").toInt();

    if (query_string == 1) {
      observationMode = true;
      Serial.println("Monitoring Mode Enabled!");
    } else {
      observationMode = false;
      Serial.println("Monitoring Mode Disabled!");
      setLED(255, 255, 255);
      noTone(buzzer);
      digitalWrite(relay, LOW);
    }
  }

  // Redirect back to the main dashboard page
  server.sendHeader("Location", "/", true);
  server.send(302, "text/plain", "");
}

// Generate and send JSON data for system status
void get_json() {
  doc.clear();

  // General Response Information
  doc["Content-Type"] = "application/json";
  doc["Status"] = 200;

  // Determine heartbeat status based on BPM
  String bpmStatus;
  if (smoothed_bpm < 60) bpmStatus = "Low";
  else if (smoothed_bpm <= 100) bpmStatus = "Normal";
  else bpmStatus = "High";

  // Heartbeat Sensor Data
  JsonObject heartbeatSensor = doc.createNestedObject("HeartbeatSensor");
  heartbeatSensor["sensorName"] = "Pulse Sensor";
  heartbeatSensor["sensorPin"] = "A0";
  heartbeatSensor["BPM"] = String(smoothed_bpm, 2);
  heartbeatSensor["status"] = bpmStatus;

  // BME680 Sensor Data
  JsonObject bmeSensor = doc.createNestedObject("BME680_Sensor");
  bmeSensor["sensorName"] = "BME680";
  bmeSensor["temperature"] = String(bme.temperature) + " °C";
  bmeSensor["humidity"] = String(bme.humidity) + " %";
  bmeSensor["pressure"] = String(bme.pressure / 100.0) + " hPa";
  bmeSensor["gasResistance"] = String(bme.gas_resistance / 1000.0) + " kΩ";

  // Relay Status
  JsonObject relayStatus = doc.createNestedObject("Relay");
  relayStatus["pin"] = "D3";
  relayStatus["status"] = digitalRead(relay) == HIGH ? "ON (Cooling Activated)" : "OFF";

  // Interpretation of Environment Data
  JsonObject environmentStatus = doc.createNestedObject("Environment_Interpretation");
  if (bme.temperature > 35) environmentStatus["Temperature"] = "Very Hot & Dry";
  else if (bme.temperature > 30) environmentStatus["Temperature"] = "Hot & Sweaty";
  else if (bme.temperature > 20) environmentStatus["Temperature"] = "Comfortably Warm";
  else if (bme.temperature > 10) environmentStatus["Temperature"] = "Cool & Breezy";
  else environmentStatus["Temperature"] = "Cold & Chilly";

  if (bme.humidity > 70) environmentStatus["Humidity"] = "Very Humid (Might Rain)";
  else if (bme.humidity > 50) environmentStatus["Humidity"] = "Comfortable Humidity";
  else if (bme.humidity > 30) environmentStatus["Humidity"] = "Dry Air (Might Cause Skin Dryness)";
  else environmentStatus["Humidity"] = "Very Dry (Need Humidifier)";

  if (bme.pressure / 100.0 > 1020) environmentStatus["Pressure"] = "High Pressure (Stable, Sunny)";
  else if (bme.pressure / 100.0 > 1000) environmentStatus["Pressure"] = "Normal Pressure (Mild Weather)";
  else environmentStatus["Pressure"] = "Low Pressure (Possible Rain or Storm)";

  float gas_resistance = bme.gas_resistance / 1000.0;
  if (gas_resistance > 200) environmentStatus["AirQuality"] = "Very Clean Air";
  else if (gas_resistance > 100) environmentStatus["AirQuality"] = "Good Air Quality";
  else if (gas_resistance > 50) environmentStatus["AirQuality"] = "Moderate (Some Pollutants Present)";
  else if (gas_resistance > 10) environmentStatus["AirQuality"] = "Poor (Unhealthy Air, High VOCs)";
  else environmentStatus["AirQuality"] = "Hazardous (Toxic Air, Smoke or Chemicals Present!)";

  // RGB LED Module Status
  JsonObject rgbModule = doc.createNestedObject("RGB_Module");
  rgbModule["Red_Pin"] = "D5";
  rgbModule["Green_Pin"] = "D8";
  rgbModule["Blue_Pin"] = "D4";
  rgbModule["status"] = observationMode ? "Active" : "Disabled";

  // Buzzer Status
  JsonObject buzzerModule = doc.createNestedObject("Buzzer");
  buzzerModule["buzzerPin"] = "D6";
  buzzerModule["status"] = (observationMode && (bme.temperature > 37 || smoothed_bpm > 150 || smoothed_bpm < 50)) ? "Playing" : "Stopped";

  // System Status
  if (!observationMode) {
    doc["System_Status"] = "Monitoring Disabled";
  } else if (bme.temperature > 32 || smoothed_bpm > 150 || smoothed_bpm < 50) {
    doc["System_Status"] = "Danger Condition";
  } else if (bme.temperature > 28 || smoothed_bpm > 130 || smoothed_bpm < 70) {
    doc["System_Status"] = "Warning Condition";
  } else {
    doc["System_Status"] = "Normal Condition";
  }

  // Serialize JSON for API Response
  String jsonString;
  serializeJson(doc, jsonString);
  server.send(200, "application/json", jsonString);
}

// Monitoring mode toggle button in the Blynk dashboard
BLYNK_WRITE(V6) {
  int value = param.asInt();

  if (value == 1) {
    observationMode = true;
    Serial.println("Monitoring Mode Enabled via Blynk!");
  } else {
    observationMode = false;
    Serial.println("Monitoring Mode Disabled via Blynk!");
    setLED(255, 255, 255);
    noTone(buzzer);
    digitalWrite(relay, LOW);
  }
}

// Send Telegram Notification
void sendTelegramAlert(String message) {
  WiFiClientSecure client;
  client.setInsecure();

  const char* server = "api.telegram.org";
  String botToken = "7015610692:AAGMsLvxLz76q0lJxT2YvPq5ZFMJXHy5aLU";
  String chatID = "5135628785";

  // Encode message to be URL safe
  String encodedMessage = "";
  for (size_t i = 0; i < message.length(); i++) {
    char c = message[i];
    if (c == ' ') encodedMessage += "%20";
    else encodedMessage += c;
  }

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