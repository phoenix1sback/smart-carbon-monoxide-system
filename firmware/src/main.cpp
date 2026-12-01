#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

namespace {
constexpr char FirmwareVersion[] = "0.3.0";
constexpr char ProjectTitle[] = "Smart CO System";
constexpr char DeviceId[] = "device01";

// Wi-Fi and MQTT configuration (Wokwi simulated network + public EMQX broker)
constexpr char WifiSsid[] = "Wokwi-GUEST";
constexpr char WifiPassword[] = "";
constexpr char MqttBrokerHost[] = "44.232.241.40";  // Temporary IPv4 diagnostic for broker.emqx.io
constexpr uint16_t MqttBrokerPort = 1883;
constexpr char MqttTopic[] = "smartco/phoenix1sback/device01/telemetry";

// Hardware pin assignments matching firmware/diagram.json
constexpr uint8_t PotentiometerPin = 34;  // ADC1_CH6 (input-only, safe with Wi-Fi)
constexpr uint8_t BuzzerPin = 25;
constexpr uint8_t RedLedPin = 26;
constexpr uint8_t GreenLedPin = 27;

// SSD1306 OLED configuration (I2C on default ESP32 pins SDA=21, SCL=22)
constexpr uint8_t ScreenWidth = 128;
constexpr uint8_t ScreenHeight = 64;
constexpr int8_t OledResetPin = -1;
constexpr uint8_t OledI2cAddress = 0x3C;

// Adjustable raw ADC threshold (0-4095). Simulated input only, not CO ppm.
constexpr uint16_t RawAlertThreshold = 2000;
constexpr uint16_t BuzzerToneHz = 1000;
constexpr unsigned long SampleIntervalMs = 250;
constexpr unsigned long PublishIntervalMs = 2000;
constexpr unsigned long NetworkRetryIntervalMs = 5000;

Adafruit_SSD1306 display(ScreenWidth, ScreenHeight, &Wire, OledResetPin);
WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

bool oledInitialized = false;
bool wasWifiConnected = false;
bool wasMqttConnected = false;
bool buzzerToneActive = false;

uint16_t latestRawReading = 0;
bool latestWarningActive = false;

unsigned long lastSampleMs = 0;
unsigned long lastPublishMs = 0;
unsigned long lastWifiAttemptMs = 0;
unsigned long lastMqttAttemptMs = 0;

void updateLocalAlarm(bool warningActive) {
  // Local indicators always operate independently of Wi-Fi or MQTT state.
  digitalWrite(GreenLedPin, warningActive ? LOW : HIGH);
  digitalWrite(RedLedPin, warningActive ? HIGH : LOW);

  if (warningActive && !buzzerToneActive) {
    tone(BuzzerPin, BuzzerToneHz);
    buzzerToneActive = true;
  } else if (!warningActive && buzzerToneActive) {
    noTone(BuzzerPin);
    buzzerToneActive = false;
  }
}

void updateDisplay(uint16_t rawReading, bool warningActive) {
  if (!oledInitialized) {
    return;
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(ProjectTitle);
  display.drawLine(0, 11, ScreenWidth - 1, 11, SSD1306_WHITE);

  display.setCursor(0, 18);
  display.print("Raw ADC: ");
  display.println(rawReading);

  display.setCursor(0, 30);
  display.print("Threshold: ");
  display.println(RawAlertThreshold);

  display.setTextSize(2);
  display.setCursor(0, 44);
  display.println(warningActive ? "WARNING" : "SAFE");

  display.display();
}

void processSensorCycle() {
  latestRawReading = analogRead(PotentiometerPin);
  latestWarningActive = latestRawReading >= RawAlertThreshold;

  updateLocalAlarm(latestWarningActive);
  updateDisplay(latestRawReading, latestWarningActive);

  Serial.print("Raw ADC: ");
  Serial.print(latestRawReading);
  Serial.print(" | Status: ");
  Serial.println(latestWarningActive ? "WARNING" : "SAFE");
}

void maintainWifiConnection(unsigned long now) {
  const bool wifiConnected = (WiFi.status() == WL_CONNECTED);

  if (wifiConnected && !wasWifiConnected) {
    Serial.print("Wi-Fi connected. IP: ");
    Serial.println(WiFi.localIP());
  } else if (!wifiConnected && wasWifiConnected) {
    Serial.println("Wi-Fi disconnected.");
  }
  wasWifiConnected = wifiConnected;

  if (!wifiConnected && (now - lastWifiAttemptMs >= NetworkRetryIntervalMs)) {
    lastWifiAttemptMs = now;
    Serial.print("Connecting to Wi-Fi SSID: ");
    Serial.println(WifiSsid);
    WiFi.disconnect(false);
    WiFi.begin(WifiSsid, WifiPassword);
  }
}

void maintainMqttConnection(unsigned long now) {
  if (WiFi.status() != WL_CONNECTED) {
    if (wasMqttConnected) {
      Serial.println("MQTT disconnected (Wi-Fi unavailable).");
      wasMqttConnected = false;
    }
    return;
  }

  const bool mqttConnected = mqttClient.connected();
  if (mqttConnected) {
    wasMqttConnected = true;
    mqttClient.loop();
    return;
  }

  if (wasMqttConnected) {
    Serial.print("MQTT disconnected. State: ");
    Serial.println(mqttClient.state());
    wasMqttConnected = false;
  }

  if (now - lastMqttAttemptMs >= NetworkRetryIntervalMs) {
    lastMqttAttemptMs = now;
    char clientId[40];
    snprintf(clientId, sizeof(clientId), "smartco-%s-%04X",
             DeviceId, static_cast<uint16_t>(ESP.getEfuseMac() & 0xFFFF));

    Serial.print("Connecting to MQTT broker ");
    Serial.print(MqttBrokerHost);
    Serial.print(":");
    Serial.print(MqttBrokerPort);
    Serial.print(" as ");
    Serial.println(clientId);

    if (mqttClient.connect(clientId)) {
      wasMqttConnected = true;
      Serial.println("MQTT connected.");
    } else {
      Serial.print("MQTT connection failed, rc=");
      Serial.println(mqttClient.state());
    }
  }
}

void publishTelemetry() {
  if (!mqttClient.connected()) {
    Serial.println("MQTT publish skipped: broker not connected.");
    return;
  }

  char payload[160];
  const char* statusStr = latestWarningActive ? "WARNING" : "SAFE";
  snprintf(
      payload,
      sizeof(payload),
      "{\"device_id\":\"%s\",\"raw_adc\":%u,\"threshold\":%u,\"status\":\"%s\",\"uptime_ms\":%lu}",
      DeviceId,
      latestRawReading,
      RawAlertThreshold,
      statusStr,
      millis());

  if (mqttClient.publish(MqttTopic, payload)) {
    Serial.print("MQTT published [");
    Serial.print(MqttTopic);
    Serial.print("]: ");
    Serial.println(payload);
  } else {
    Serial.print("MQTT publish failed [");
    Serial.print(MqttTopic);
    Serial.print("]: ");
    Serial.println(payload);
  }
}
}  // namespace

void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("Smart CO Detection & Alert System");
  Serial.print("Firmware version: ");
  Serial.println(FirmwareVersion);

  pinMode(PotentiometerPin, INPUT);
  pinMode(BuzzerPin, OUTPUT);
  pinMode(RedLedPin, OUTPUT);
  pinMode(GreenLedPin, OUTPUT);

  // Default to safe state until the first sample is read.
  updateLocalAlarm(false);

  Wire.begin();
  oledInitialized = display.begin(SSD1306_SWITCHCAPVCC, OledI2cAddress);
  if (!oledInitialized) {
    Serial.println("ERROR: SSD1306 OLED initialization failed at 0x3C.");
  } else {
    display.clearDisplay();
    display.display();
  }

  // Run initial local sensing before starting network setup.
  processSensorCycle();
  lastSampleMs = millis();

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  Serial.print("Starting Wi-Fi connection to ");
  Serial.println(WifiSsid);
  WiFi.begin(WifiSsid, WifiPassword);
  lastWifiAttemptMs = millis();

  mqttClient.setServer(MqttBrokerHost, MqttBrokerPort);
  mqttClient.setSocketTimeout(2);
  lastPublishMs = millis();
}

void loop() {
  const unsigned long now = millis();

  if (now - lastSampleMs >= SampleIntervalMs) {
    lastSampleMs = now;
    processSensorCycle();
  }

  maintainWifiConnection(now);
  maintainMqttConnection(now);

  if (now - lastPublishMs >= PublishIntervalMs) {
    lastPublishMs = now;
    publishTelemetry();
  }
}
