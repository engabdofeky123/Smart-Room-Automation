/*
Smart Room Automation System
- An IoT-based smart room system powered by ESP32, designed to monitor room conditions and automate lighting and fan control.
- The system uses PIR, DHT22, and LDR sensors to detect motion, measure temperature and humidity, and monitor ambient light.
- It supports three operating modes: AUTO, MANUAL, and ENERGY SAVING.
- Users can control room devices through physical push buttons or a web-based dashboard.
- The ESP32 communicates with the dashboard through an MQTT Broker, enabling real-time monitoring and remote control.
- Technologies: ESP32, Arduino C++, MQTT, Wokwi, HTML, CSS, JavaScript, and MQTT.js.

Note: The fan is simulated using a PWM-controlled LED in Wokwi.
*/


#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ArduinoJson.h>

const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* mqtt_server = "broker.emqx.io";
const int mqtt_port = 1883;

const char* topic_telemetry = "abdelrahman/smartroom/telemetry";
const char* topic_cmd_mode  = "abdelrahman/smartroom/cmd/mode";
const char* topic_cmd_light = "abdelrahman/smartroom/cmd/light";
const char* topic_cmd_fan   = "abdelrahman/smartroom/cmd/fan";

WiFiClient espClient;
PubSubClient client(espClient);

#define PIR_PIN        13
#define DHT_PIN        15
#define DHT_TYPE       DHT22
#define LDR_PIN        34

#define BTN_MODE_PIN   32
#define BTN_LIGHT_PIN  33
#define BTN_FAN_PIN    25

#define LED_LIGHT_PIN  26
#define LED_FAN_PIN    27  // PWM
#define LED_STATUS_PIN 14
#define BUZZER_PIN     12

DHT dht(DHT_PIN, DHT_TYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);

enum Mode { AUTO, MANUAL, ENERGY_SAVING };
Mode currentMode = AUTO;

float temperature = 0.0;
float humidity = 0.0;
int ldrRaw = 0;
bool motionDetected = false;

bool lightState = false;
int fanSpeedPct = 0; 

const int LDR_DARK_AUTO = 2000;    
const int LDR_DARK_ECO  = 2800;
const unsigned long MOTION_TIMEOUT_AUTO = 10000; 
const unsigned long MOTION_TIMEOUT_ECO  = 5000;  

unsigned long lastMotionTime = 0;
unsigned long lastDhtRead = 0;
unsigned long lastLcdUpdate = 0;
unsigned long lastTelemetryPublish = 0;
unsigned long lastReconnectAttempt = 0;

unsigned long lastBtnModeTime = 0;
unsigned long lastBtnLightTime = 0;
unsigned long lastBtnFanTime = 0;
const unsigned long DEBOUNCE_DELAY = 250;

bool forcePublish = false;

String getModeString() {
  if (currentMode == AUTO) return "AUTO";
  if (currentMode == MANUAL) return "MANUAL";
  return "ENERGY_SAVING";
}

String getModeShort() {
  if (currentMode == AUTO) return "AUT";
  if (currentMode == MANUAL) return "MAN";
  return "ECO";
}

void beep(int durationMs = 80) {
  tone(BUZZER_PIN, 2000, durationMs);
}

void setFanSpeed(int pct) {
  fanSpeedPct = constrain(pct, 0, 100);
  int pwmValue = map(fanSpeedPct, 0, 100, 0, 255);
  analogWrite(LED_FAN_PIN, pwmValue);
}

void setLight(bool state) {
  lightState = state;
  digitalWrite(LED_LIGHT_PIN, lightState ? HIGH : LOW);
}

void publishTelemetry() {
  if (!client.connected()) return;

  StaticJsonDocument<256> doc;
  doc["mode"] = getModeString();
  doc["temp"] = round(temperature * 10) / 10.0;
  doc["hum"] = round(humidity * 10) / 10.0;
  doc["ldr"] = ldrRaw;
  doc["motion"] = motionDetected;
  doc["light"] = lightState;
  doc["fan"] = fanSpeedPct;

  char buffer[256];
  serializeJson(doc, buffer);
  client.publish(topic_telemetry, buffer);
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String message = "";
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  message.trim();
  String topicStr = String(topic);

  if (topicStr == topic_cmd_mode) {
    if (message == "AUTO") currentMode = AUTO;
    else if (message == "MANUAL") currentMode = MANUAL;
    else if (message == "ENERGY_SAVING") currentMode = ENERGY_SAVING;
    beep(100);
    forcePublish = true;
  } 
  else if (topicStr == topic_cmd_light && currentMode == MANUAL) {
    if (message == "ON" || message == "1") setLight(true);
    else if (message == "OFF" || message == "0") setLight(false);
    forcePublish = true;
  } 
  else if (topicStr == topic_cmd_fan && currentMode == MANUAL) {
    int speed = message.toInt();
    setFanSpeed(speed);
    forcePublish = true;
  }
}

void setupWiFi() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Connecting WiFi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    digitalWrite(LED_STATUS_PIN, !digitalRead(LED_STATUS_PIN));
    delay(250);
  }
  lcd.setCursor(0, 1);
  lcd.print("WiFi Connected!");
  delay(500);
}

boolean reconnectMQTT() {
  String clientId = "ESP32-SmartRoom-" + String(random(0xffff), HEX);
  if (client.connect(clientId.c_str())) {
    digitalWrite(LED_STATUS_PIN, HIGH); // ثابت = متصل
    client.subscribe(topic_cmd_mode);
    client.subscribe(topic_cmd_light);
    client.subscribe(topic_cmd_fan);
    forcePublish = true;
    return true;
  }
  digitalWrite(LED_STATUS_PIN, LOW);
  return false;
}

void handleButtons() {
  unsigned long now = millis();

  if (digitalRead(BTN_MODE_PIN) == LOW && (now - lastBtnModeTime > DEBOUNCE_DELAY)) {
    lastBtnModeTime = now;
    if (currentMode == AUTO) currentMode = MANUAL;
    else if (currentMode == MANUAL) currentMode = ENERGY_SAVING;
    else currentMode = AUTO;
    beep(100);
    forcePublish = true;
  }

  if (digitalRead(BTN_LIGHT_PIN) == LOW && (now - lastBtnLightTime > DEBOUNCE_DELAY)) {
    lastBtnLightTime = now;
    if (currentMode == MANUAL) {
      setLight(!lightState);
      beep(50);
      forcePublish = true;
    }
  }

  if (digitalRead(BTN_FAN_PIN) == LOW && (now - lastBtnFanTime > DEBOUNCE_DELAY)) {
    lastBtnFanTime = now;
    if (currentMode == MANUAL) {
      if (fanSpeedPct == 0) setFanSpeed(50);
      else if (fanSpeedPct < 100) setFanSpeed(100);
      else setFanSpeed(0);
      beep(50);
      forcePublish = true;
    }
  }
}

void applyAutomation() {
  if (currentMode == MANUAL) return;

  unsigned long now = millis();

  if (currentMode == AUTO) {
    if (motionDetected && ldrRaw > LDR_DARK_AUTO) {
      setLight(true);
    } else if (!motionDetected && (now - lastMotionTime > MOTION_TIMEOUT_AUTO)) {
      setLight(false);
    } else if (ldrRaw <= LDR_DARK_AUTO) {
      setLight(false);
    }

    if (temperature > 28.0) {
      int speed = (temperature >= 32.0) ? 100 : 75;
      setFanSpeed(speed);
    } else if (temperature < 25.0) {
      setFanSpeed(0);
    }
  } 
  else if (currentMode == ENERGY_SAVING) {
    if (motionDetected && ldrRaw > LDR_DARK_ECO) {
      setLight(true);
    } else if (!motionDetected && (now - lastMotionTime > MOTION_TIMEOUT_ECO)) {
      setLight(false);
    } else if (ldrRaw <= LDR_DARK_ECO) {
      setLight(false);
    }

    if (temperature > 30.0) {
      setFanSpeed(50);
    } else if (temperature < 26.0) {
      setFanSpeed(0);
    }
  }
}

void updateLCD() {
  char line1[17];
  char line2[17];

  snprintf(line1, sizeof(line1), "T:%4.1fC H:%2.0f%% %s", temperature, humidity, getModeShort().c_str());
  snprintf(line2, sizeof(line2), "L:%-3s F:%3d%% M:%d", lightState ? "ON" : "OFF", fanSpeedPct, motionDetected ? 1 : 0);

  lcd.setCursor(0, 0);
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

void setup() {
  Serial.begin(115200);

  pinMode(PIR_PIN, INPUT);
  pinMode(LDR_PIN, INPUT);
  pinMode(BTN_MODE_PIN, INPUT_PULLUP);
  pinMode(BTN_LIGHT_PIN, INPUT_PULLUP);
  pinMode(BTN_FAN_PIN, INPUT_PULLUP);

  pinMode(LED_LIGHT_PIN, OUTPUT);
  pinMode(LED_FAN_PIN, OUTPUT);
  pinMode(LED_STATUS_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  dht.begin();
  lcd.init();
  lcd.backlight();

  setupWiFi();

  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(mqttCallback);

  lastMotionTime = millis();
  lcd.clear();
}

void loop() {
  unsigned long now = millis();

  if (!client.connected()) {
    if (now - lastReconnectAttempt > 3000) {
      lastReconnectAttempt = now;
      reconnectMQTT();
    }
  } else {
    client.loop();
  }

  handleButtons();

  bool currentMotion = (digitalRead(PIR_PIN) == HIGH);
  if (currentMotion) {
    lastMotionTime = now;
  }
  motionDetected = currentMotion;

  ldrRaw = analogRead(LDR_PIN);

  if (now - lastDhtRead >= 2000) {
    lastDhtRead = now;
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t) && !isnan(h)) {
      temperature = t;
      humidity = h;
    }
  }

  applyAutomation();

  if (now - lastLcdUpdate >= 500) {
    lastLcdUpdate = now;
    updateLCD();
  }

  if (forcePublish || (now - lastTelemetryPublish >= 2000)) {
    lastTelemetryPublish = now;
    forcePublish = false;
    publishTelemetry();
  }
}