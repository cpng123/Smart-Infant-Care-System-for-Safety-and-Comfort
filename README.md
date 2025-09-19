## Smart Infant Care System 👶✨
An IoT-based system designed to enhance **infant safety and comfort** through real-time monitoring, automated soothing, and smart environment regulation.
This project was developed as part of the **CM3040 Physical Computing & the IoT** coursework.

---

### 📖 Overview

The system consists of two interconnected **ESP8266 NodeMCU** nodes:
* **Node 1 – Infant Cry Detection & Soothing System**   
  Detects prolonged crying using a MAX9814 microphone, then activates a soothing response with an RGB LED and buzzer. Caregivers are also notified via Telegram alerts and can control the system via Blynk IoT dashboard or a physical button.

* **Node 2 – Safe Sleeping Environment Monitoring System**  
  Monitors infant heartbeat (KY-039 sensor) and environment (BME680 sensor: temperature, humidity, air quality, pressure). Provides multi-level alerts:
  * **Normal**: Green LED + slow beep
  * **Warning**: Amber LED + relay triggers cooling
  * **Danger**: Red LED + fast beep + Telegram alert

Both nodes include an **OLED display** for local status, a **web dashboard** with WebSocket integration, and support for **OTA updates**.

---

### 🎥 Demo Video

[Demo Video](https://youtu.be/vCGJn_X8DhY)

---

### 🚀 Features

* Infant Cry Detection with noise filtering
* Automated Soothing Mechanism (LED transitions + lullaby buzzer)
* Vital Signs Monitoring (heartbeat via KY-039)
* Environment Monitoring (temperature, humidity, air quality, pressure)
* Smart Responses (relay for cooling, tiered alerts)
* Cross-Platform Monitoring: OLED, web dashboard, Blynk IoT mobile app
* Remote Alerts: Real-time Telegram notifications
* OTA Firmware Updates for easy maintenance

---

### 🛠️ Hardware Used

* ESP8266 NodeMCU (x2)
* MAX9814 microphone (cry detection)
* KY-039 heartbeat sensor
* BME680 environmental sensor
* RGB LED module
* Passive buzzer
* Relay module (simulated AC control)
* OLED display (I2C)
* Push buttons

---

### 🔧 Setup Instructions

**1. Hardware Assembly**
  * Wire sensors and actuators according to the schematics in the report.
  * Ensure correct pin mapping for ESP8266 NodeMCU.

**2. Arduino Libraries Required**

  * Adafruit SSD1306 & GFX
  * BME680
  * ArduinoJson
  * ArduinoOTA
  * Blynk IoT
  * WebSockets (from [arduinoWebSockets](https://github.com/Links2004/arduinoWebSockets))

**3. Configuration**

  * Update WiFi SSID & Password in both .ino files.
  * Insert Blynk Auth Token and Telegram Bot API Token.

**3. Upload Firmware**

  * Flash the Node 1 and Node 2 sketches separately to two ESP8266 boards.
  * Use OTA for future updates.
