# 🏠 Smart Room Automation System

An IoT-based Smart Room Automation System built using **ESP32, Wokwi, and MQTT**, designed to monitor room conditions, automate lighting and fan control, and provide real-time monitoring through a Web Dashboard.

The system combines embedded programming with web technologies to simulate a smart home environment without requiring a traditional backend or database.

---

## 📌 Project Overview

Smart Room Automation simulates an intelligent room that monitors environmental conditions and responds automatically based on sensor readings.

Users can also monitor room status and control connected devices remotely through a web-based dashboard or locally using physical push buttons.

### Key Features

- Real-time temperature and humidity monitoring.
- Motion detection using PIR sensor.
- Ambient light measurement using LDR.
- Automatic lighting control.
- PWM-based fan speed simulation.
- Three operating modes.
- Remote control through a Web Dashboard.
- Physical button control.
- Real-time synchronization using MQTT.
- Non-blocking firmware architecture.

---

## 🏗️ System Architecture

The system consists of three main components:

```text
+----------------------+
|    ESP32 (Wokwi)     |
|----------------------|
| Sensors              |
| Physical Buttons     |
| Automation Logic    |
| LCD & Outputs        |
+----------------------+
           |
           | MQTT
           |
           v
+----------------------+
|     MQTT Broker      |
|       EMQX           |
+----------------------+
           |
           | MQTT over WebSockets
           |
           v
+----------------------+
|    Web Dashboard     |
|----------------------|
| HTML                 |
| CSS                  |
| JavaScript           |
| MQTT.js              |
+----------------------+
```

**Communication Flow:**

- ESP32 publishes sensor readings and device status.
- Dashboard subscribes to MQTT topics to receive real-time updates.
- Dashboard publishes control commands.
- ESP32 subscribes to command topics and executes the requested actions.

No traditional Backend API or Database is required.

---

## 🔧 Hardware Components

The project is simulated using ESP32 DevKit V1 on Wokwi.

| Component | Function |
|---|---|
| ESP32 DevKit V1 | Main microcontroller |
| PIR Motion Sensor | Motion detection |
| DHT22 | Temperature and humidity monitoring |
| LDR | Ambient light measurement |
| LCD 16×2 I2C | Local status display |
| Push Buttons × 3 | Physical device control |
| Light LED | Room lighting simulation |
| Fan PWM LED | Fan speed simulation |
| Status LED | System status indication |
| Buzzer | Audio alerts |
| 220Ω Resistors | LED current limiting |

**Hardware Note:** The fan is represented by a PWM-controlled LED in Wokwi. It simulates fan speed through LED brightness rather than controlling a physical DC motor.

---

## 📍 ESP32 Pin Configuration

| GPIO | Component |
|---|---|
| GPIO 4 | DHT22 DATA |
| GPIO 13 | Fan Button |
| GPIO 14 | Light Button |
| GPIO 18 | Light LED |
| GPIO 19 | Fan PWM LED |
| GPIO 21 | LCD SDA |
| GPIO 22 | LCD SCL |
| GPIO 23 | Status LED |
| GPIO 25 | Buzzer |
| GPIO 26 | Mode Button |
| GPIO 27 | PIR OUT |
| GPIO 34 | LDR Analog Output |

Buttons use `INPUT_PULLUP` configuration.

---

## 📡 MQTT Communication

The system uses MQTT Publish/Subscribe communication through an EMQX broker.

### MQTT Topics

| Topic | Direction | Description |
|---|---|---|
| `smartroom/room1/telemetry` | ESP32 → Dashboard | Sensor readings |
| `smartroom/room1/status` | ESP32 → Dashboard | Current device status |
| `smartroom/room1/commands/light` | Dashboard → ESP32 | Lighting commands |
| `smartroom/room1/commands/fan` | Dashboard → ESP32 | Fan control commands |
| `smartroom/room1/commands/mode` | Dashboard → ESP32 | Operating mode commands |

### Example Telemetry Message

```json
{
  "temperature": 29.5,
  "humidity": 55,
  "motion": true,
  "lightLevel": 3200
}
```

### Example Light Command

```json
{
  "state": true
}
```

### Example Fan Command

```json
{
  "speed": 75
}
```

---

## ⚙️ Operating Modes

The system supports three operating modes:

### 1. AUTO Mode

The system automatically controls room devices based on sensor readings.

**Lighting Logic:**
- Turns on the light when motion is detected and ambient light is low.
- Turns off the light after a defined period without motion.

**Fan Logic:**
- Turns on the fan when temperature exceeds 28°C.
- Turns off the fan when temperature drops below 25°C.
- Uses Hysteresis to prevent frequent switching.

### 2. MANUAL Mode

Allows users to control devices manually through:

- Physical push buttons.
- Web Dashboard.

Users can switch the light on/off and adjust the simulated fan speed from 0% to 100%.

### 3. ENERGY SAVING Mode

Designed to reduce unnecessary energy consumption.

- Uses a shorter lighting inactivity timeout.
- Applies adjusted fan activation rules.
- Limits maximum fan speed to 50%.

---

## 💻 Software Technologies

| Technology | Purpose |
|---|---|
| C++ | ESP32 Firmware |
| Arduino Framework | Embedded development |
| MQTT | Device communication |
| EMQX | MQTT Broker |
| HTML | Dashboard structure |
| CSS | Dashboard styling |
| JavaScript | Dashboard functionality |
| MQTT.js | MQTT client for the browser |
| WebSockets | Browser-to-broker communication |
| Wokwi | Hardware simulation |

---

## 🧠 Engineering Concepts

The project applies several embedded and IoT engineering concepts:

- **Non-blocking Programming:** Using `millis()` instead of long blocking delays.
- **PWM:** Simulating variable fan speed.
- **Button Debouncing:** Preventing repeated button triggers.
- **INPUT_PULLUP:** Configuring physical button inputs.
- **MQTT Publish/Subscribe:** Implementing bidirectional communication.
- **JSON Messaging:** Exchanging structured data.
- **Hysteresis:** Preventing rapid fan state changes around temperature thresholds.
- **Real-time Synchronization:** Keeping physical controls and Dashboard status consistent.

---

## 🚀 Getting Started

### Prerequisites

- Wokwi account.
- ESP32 development environment.
- Arduino IDE or compatible development environment.
- MQTT Broker (EMQX).
- Modern web browser.

### 1. Run the ESP32 Simulation

1. Open the project in Wokwi.
2. Configure the ESP32 simulation.
3. Install the required Arduino libraries.
4. Configure the MQTT broker connection.
5. Start the simulation.

### 2. Configure MQTT

Set the MQTT broker connection details in the ESP32 firmware and Web Dashboard.

For the browser, use the broker's WebSocket endpoint.

Configure the following:

- Broker host.
- MQTT TCP port for ESP32.
- MQTT WebSocket port for the Dashboard.
- Username and password, if authentication is enabled.

**Security:** Avoid publishing broker credentials in a public repository. Use placeholders or a separate configuration file.

### 3. Run the Web Dashboard

1. Open the Dashboard project.
2. Configure its MQTT WebSocket connection.
3. Connect to the same MQTT broker.
4. Subscribe to telemetry and status topics.
5. Publish commands to control the room.

---

## 📊 Future Improvements

Potential enhancements for future versions:

- Integration with real DC fan hardware.
- Energy consumption monitoring.
- Scheduled automation.
- Multiple room support.
- Historical sensor data visualization.
- Mobile-friendly dashboard.
- MQTT authentication and access control.

---

## ⚠️ Project Limitations

- The current implementation is a Wokwi simulation.
- The fan is simulated using an LED and PWM.
- No physical energy consumption is measured.
- The system does not use a traditional backend or database.
- MQTT broker availability is required for remote Dashboard communication.

---

## 👨‍💻 Project Purpose

This project demonstrates the integration of **Embedded Systems, IoT Communication, and Web Development** into a single practical application.

It explores how ESP32 devices can communicate with web applications through MQTT to build responsive and connected smart environments.

**Built with ESP32 | MQTT | EMQX | Wokwi | JavaScript**
