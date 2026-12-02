#if __has_include("credentials.h")
#include "credentials.h"
#else
static const char MQTT_CA_CERT[] = "";
#endif

#ifndef BLYNK_TEMPLATE_ID
#define BLYNK_TEMPLATE_ID "TMPL_REPLACE_ME"
#endif
#ifndef BLYNK_TEMPLATE_NAME
#define BLYNK_TEMPLATE_NAME "Bedroom Curtain"
#endif
#ifndef BLYNK_AUTH_TOKEN
#define BLYNK_AUTH_TOKEN ""
#endif

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>
#include <AccelStepper.h>
#include <ArduinoJson.h>
#include <math.h>


#ifndef MQTT_HOST
#define MQTT_HOST ""
#endif
#ifndef MQTT_PORT
#define MQTT_PORT 8883
#endif
#ifndef MQTT_USERNAME
#define MQTT_USERNAME ""
#endif
#ifndef MQTT_PASSWORD
#define MQTT_PASSWORD ""
#endif
#ifndef CURTAIN_WIFI_SSID
#define CURTAIN_WIFI_SSID "Wokwi-GUEST"
#endif
#ifndef CURTAIN_WIFI_PASSWORD
#define CURTAIN_WIFI_PASSWORD ""
#endif
#ifndef CURTAIN_WIFI_CHANNEL
#define CURTAIN_WIFI_CHANNEL 6
#endif
namespace {
constexpr char WIFI_SSID[] = CURTAIN_WIFI_SSID;
constexpr char WIFI_PASSWORD[] = CURTAIN_WIFI_PASSWORD;
constexpr int WIFI_CHANNEL = CURTAIN_WIFI_CHANNEL;

constexpr uint8_t LDR_PIN = 34;
constexpr uint8_t DHT_PIN = 4;
constexpr uint8_t STEPPER_STEP_PIN = 18;
constexpr uint8_t STEPPER_DIR_PIN = 19;
constexpr uint8_t DHT_TYPE = DHT22;

constexpr long CURTAIN_TRAVEL_STEPS = 800;
constexpr float LDR_VCC = 3.3F;
constexpr float LDR_FIXED_RESISTOR_OHMS = 10000.0F;
constexpr float LDR_RL10_KOHMS = 50.0F;
constexpr float LDR_GAMMA = 0.7F;
constexpr float MAX_DISPLAY_LUX = 200000.0F;
constexpr unsigned long SENSOR_PERIOD_MS = 5000;
constexpr unsigned long WIFI_RETRY_MS = 10000;
constexpr unsigned long MQTT_RETRY_MS = 5000;
constexpr uint16_t MQTT_KEEPALIVE_SECONDS = 45;
// Wokwi's simulated clock can slow down when the browser tab is in the background.
constexpr uint16_t WOKWI_MQTT_KEEPALIVE_SECONDS = 180;
constexpr unsigned long BLYNK_RETRY_MS = 10000;

constexpr char TELEMETRY_TOPIC[] = "iot-curtain-demo-5a82bdcf/bedroom/telemetry";
constexpr char COMMAND_TOPIC[] = "iot-curtain-demo-5a82bdcf/bedroom/command";
constexpr char AVAILABILITY_TOPIC[] = "iot-curtain-demo-5a82bdcf/bedroom/availability";
constexpr char CLIENT_ID[] = "iot-curtain-demo-5a82bdcf-esp32";

DHT dht(DHT_PIN, DHT_TYPE);
AccelStepper stepper(AccelStepper::DRIVER, STEPPER_STEP_PIN, STEPPER_DIR_PIN);
WiFiClientSecure mqttTlsClient;
WiFiClient mqttDemoClient;
PubSubClient mqttClient(mqttTlsClient);

float latestLux = NAN;
float latestTemperatureC = NAN;
bool manualMode = false;
bool blynkConfigured = false;
bool mqttUsingDemoTransport = false;
long previousDistanceToGo = 0;
unsigned long lastSensorReadMs = 0;
unsigned long lastWifiAttemptMs = 0UL - WIFI_RETRY_MS;
unsigned long lastMqttAttemptMs = 0;
unsigned long lastBlynkAttemptMs = 0;

int curtainPositionPercent() {
  const long steps = constrain(stepper.currentPosition(), 0L, CURTAIN_TRAVEL_STEPS);
  return static_cast<int>((steps * 100L) / CURTAIN_TRAVEL_STEPS);
}

float readLux() {
  const int raw = analogRead(LDR_PIN);
  const float voltage = (static_cast<float>(raw) / 4095.0F) * LDR_VCC;

  // The Wokwi photoresistor module returns a lower voltage as illumination rises.
  if (voltage <= 0.015F) {
    return MAX_DISPLAY_LUX;
  }
  if (voltage >= LDR_VCC - 0.015F) {
    return 0.0F;
  }

  const float resistance =
      LDR_FIXED_RESISTOR_OHMS * voltage / (LDR_VCC - voltage);
  const float rl10Ohms = LDR_RL10_KOHMS * 1000.0F;
  const float lux = powf(
      (rl10Ohms * powf(10.0F, LDR_GAMMA)) / resistance,
      1.0F / LDR_GAMMA);
  if (!isfinite(lux) || lux < 0.0F) {
    return MAX_DISPLAY_LUX;
  }
  return fminf(lux, MAX_DISPLAY_LUX);
}

void publishAvailability(const char *state) {
  if (mqttClient.connected()) {
    JsonDocument doc;
    doc["online"] = (strcmp(state, "online") == 0);
    char payload[48];
    const size_t length = serializeJson(doc, payload, sizeof(payload));
    mqttClient.publish(AVAILABILITY_TOPIC,
                       reinterpret_cast<const uint8_t *>(payload), length,
                       true);
  }
}

void syncBlynkState() {
  if (!Blynk.connected()) {
    return;
  }
  Blynk.virtualWrite(V2, curtainPositionPercent());
  Blynk.virtualWrite(V3, manualMode ? 1 : 0);
  Blynk.virtualWrite(V4, stepper.targetPosition() >= CURTAIN_TRAVEL_STEPS / 2 ? 1 : 0);
}

void publishTelemetry() {
  const int position = curtainPositionPercent();

  if (mqttClient.connected() && isfinite(latestLux)) {
    JsonDocument doc;
    doc["lux"] = latestLux;
    if (isfinite(latestTemperatureC)) {
      doc["temperature_c"] = latestTemperatureC;
    } else {
      doc["temperature_c"] = nullptr;
    }
    doc["position_pct"] = position;
    doc["target"] = stepper.targetPosition() >= (CURTAIN_TRAVEL_STEPS / 2) ? "open" : "close";
    const long targetSteps =
        constrain(stepper.targetPosition(), 0L, CURTAIN_TRAVEL_STEPS);
    doc["target_position_pct"] =
        static_cast<int>((targetSteps * 100L) / CURTAIN_TRAVEL_STEPS);
    doc["moving"] = stepper.distanceToGo() != 0;
    doc["mode"] = manualMode ? "manual" : "auto";
    doc["uptime_s"] = millis() / 1000UL;
    char payload[256];
    const size_t length = serializeJson(doc, payload, sizeof(payload));
    mqttClient.publish(TELEMETRY_TOPIC,
                       reinterpret_cast<const uint8_t *>(payload), length,
                       false);
  }

  if (Blynk.connected()) {
    if (isfinite(latestLux)) {
      Blynk.virtualWrite(V0, latestLux);
    }
    if (isfinite(latestTemperatureC)) {
      Blynk.virtualWrite(V1, latestTemperatureC);
    }
    syncBlynkState();
  }
}

void setCurtainTarget(bool open, const char *source) {
  const int positionPercent = open ? 100 : 0;
  if (manualMode && strcmp(source, "app") != 0 &&
      strcmp(source, "voice") != 0) {
    Serial.println("Ignored automatic command while Manual mode is active.");
    return;
  }

  const long target =
      (CURTAIN_TRAVEL_STEPS * positionPercent + 50L) / 100L;
  if (stepper.targetPosition() == target) {
    return;
  }
  stepper.moveTo(target);
  Serial.printf("Curtain target: %s (%s)\n", open ? "open" : "close", source);
}

void setCurtainPositionPercent(int positionPercent, const char *source) {
  if (positionPercent < 0 || positionPercent > 100) {
    return;
  }
  if (manualMode && strcmp(source, "app") != 0 &&
      strcmp(source, "voice") != 0) {
    Serial.println("Ignored automatic command while Manual mode is active.");
    return;
  }

  const long target =
      (CURTAIN_TRAVEL_STEPS * positionPercent + 50L) / 100L;
  if (stepper.targetPosition() == target) {
    return;
  }
  stepper.moveTo(target);
  Serial.printf("Curtain target: %d%% (%s)\n", positionPercent, source);
}

void mqttCallback(char *topic, byte *payload, unsigned int length) {
  if (strcmp(topic, COMMAND_TOPIC) != 0 || length == 0 || length > 256) {
    return;
  }

  char message[257];
  memcpy(message, payload, length);
  message[length] = '\0';

  JsonDocument doc;
  const DeserializationError error = deserializeJson(doc, message);
  if (error) {
    Serial.printf("Invalid MQTT command JSON: %s\n", error.c_str());
    return;
  }

  const char *mode = doc["mode"] | "";
  bool accepted = false;
  if (strcmp(mode, "manual") == 0) {
    manualMode = true;
    accepted = true;
  } else if (strcmp(mode, "auto") == 0) {
    manualMode = false;
    accepted = true;
  }

  const char *target = doc["target"] | "";
  const char *source = doc["source"] | "node-red";
  if (strcmp(target, "open") == 0) {
    setCurtainTarget(true, source);
    accepted = true;
  } else if (strcmp(target, "close") == 0) {
    setCurtainTarget(false, source);
    accepted = true;
  } else if (strcmp(target, "stop") == 0) {
    if (!manualMode || strcmp(source, "app") == 0 ||
        strcmp(source, "voice") == 0) {
      stepper.stop();
      accepted = true;
    }
  } else if (doc["position_pct"].is<int>()) {
    const int positionPercent = doc["position_pct"].as<int>();
    if (positionPercent >= 0 && positionPercent <= 100) {
      setCurtainPositionPercent(positionPercent, source);
      accepted = true;
    }
  }

  if (accepted) {
    publishTelemetry();
  }
}

void connectWifiIfNeeded() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }
  const unsigned long now = millis();
  if (now - lastWifiAttemptMs < WIFI_RETRY_MS) {
    return;
  }
  lastWifiAttemptMs = now;
  Serial.printf("Connecting to Wi-Fi: %s\n", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD, WIFI_CHANNEL);
}

void connectMqttIfNeeded() {
  if (WiFi.status() != WL_CONNECTED || MQTT_HOST[0] == '\0' ||
      mqttClient.connected() || stepper.distanceToGo() != 0) {
    return;
  }

  const unsigned long now = millis();
  if (now - lastMqttAttemptMs < MQTT_RETRY_MS) {
    return;
  }
  lastMqttAttemptMs = now;

  Serial.printf("Connecting to MQTT broker %s:%d...\n", MQTT_HOST,
                mqttUsingDemoTransport ? 1883 : MQTT_PORT);
  const bool connected = MQTT_USERNAME[0] == '\0'
                             ? mqttClient.connect(
                                   CLIENT_ID, AVAILABILITY_TOPIC, 1, true,
                                   "{\"online\":false}")
                             : mqttClient.connect(
                                   CLIENT_ID, MQTT_USERNAME, MQTT_PASSWORD,
                                   AVAILABILITY_TOPIC, 1, true,
                                   "{\"online\":false}");

  if (!connected) {
    Serial.printf("MQTT connection failed, state=%d\n", mqttClient.state());
    lastMqttAttemptMs = millis();
    // The public Wokwi gateway can close TLS sockets before the handshake.
    // Fall back to the demo broker's TCP port only with its demo credentials.
    if (!mqttUsingDemoTransport && strcmp(WIFI_SSID, "Wokwi-GUEST") == 0 &&
        strcmp(MQTT_HOST, "broker.emqx.io") == 0 && MQTT_PORT == 8883 &&
        MQTT_USERNAME[0] == '\0' && MQTT_PASSWORD[0] == '\0' &&
        BLYNK_AUTH_TOKEN[0] == '\0') {
      mqttUsingDemoTransport = true;
      mqttClient.setClient(mqttDemoClient);
      mqttClient.setServer(MQTT_HOST, 1883);
      Serial.println("Wokwi demo: retrying MQTT over TCP port 1883.");
    }
    return;
  }

  mqttClient.subscribe(COMMAND_TOPIC, 1);
  publishAvailability("online");
  Serial.println("MQTT connected and command topic subscribed.");
  publishTelemetry();
}

void connectBlynkIfNeeded() {
  if (WiFi.status() != WL_CONNECTED || BLYNK_AUTH_TOKEN[0] == '\0' ||
      Blynk.connected() || stepper.distanceToGo() != 0) {
    return;
  }

  const unsigned long now = millis();
  if (now - lastBlynkAttemptMs < BLYNK_RETRY_MS) {
    return;
  }
  lastBlynkAttemptMs = now;
  Serial.println("Connecting to Blynk...");
  Blynk.connect(1500);
}

void readSensorsIfDue() {
  const unsigned long now = millis();
  if (now - lastSensorReadMs < SENSOR_PERIOD_MS) {
    return;
  }
  lastSensorReadMs = now;
  latestLux = readLux();
  latestTemperatureC = dht.readTemperature();
  publishTelemetry();

  Serial.printf("Lux: %.1f | Temperature: ", latestLux);
  if (isfinite(latestTemperatureC)) {
    Serial.printf("%.1f C", latestTemperatureC);
  } else {
    Serial.print("unavailable");
  }
  Serial.printf(" | Curtain: %d%% | Mode: %s\n",
                curtainPositionPercent(),
                manualMode ? "manual" : "auto");
}

void handleWokwiSerialDemo() {
  if (strcmp(WIFI_SSID, "Wokwi-GUEST") != 0 || Serial.available() == 0) {
    return;
  }

  const int key = Serial.read();
  if (key == 'A' || key == 'a') {
    manualMode = false;
    Serial.println("Auto mode (serial demo)");
  } else if (key == 'O' || key == 'o' || key == 'C' || key == 'c') {
    manualMode = true;
    setCurtainTarget(key == 'O' || key == 'o', "app");
  } else {
    return;
  }
  publishTelemetry();
}
}  // namespace

BLYNK_CONNECTED() {
  // The ESP32 also receives MQTT controls while Blynk is disconnected.
  // Publish its latest state so stored app values cannot replay an old command.
  publishTelemetry();
}

BLYNK_WRITE(V3) {
  manualMode = param.asInt() == 1;
  publishTelemetry();
}

BLYNK_WRITE(V4) {
  if (!manualMode) {
    syncBlynkState();
    return;
  }
  setCurtainTarget(param.asInt() == 1, "app");
  publishTelemetry();
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  analogSetPinAttenuation(LDR_PIN, ADC_11db);
  dht.begin();

  stepper.setMaxSpeed(700.0F);
  stepper.setAcceleration(250.0F);
  stepper.setCurrentPosition(0L);  // Virtual model starts fully closed.

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  mqttClient.setServer(MQTT_HOST, MQTT_PORT);
  mqttClient.setCallback(mqttCallback);
  mqttClient.setKeepAlive(strcmp(WIFI_SSID, "Wokwi-GUEST") == 0
                              ? WOKWI_MQTT_KEEPALIVE_SECONDS
                              : MQTT_KEEPALIVE_SECONDS);
  mqttClient.setSocketTimeout(4);
  mqttClient.setBufferSize(512);

  if (MQTT_HOST[0] != '\0') {
    mqttTlsClient.setCACert(MQTT_CA_CERT);
    mqttTlsClient.setHandshakeTimeout(8);
  }
  if (BLYNK_AUTH_TOKEN[0] != '\0') {
    Blynk.config(BLYNK_AUTH_TOKEN);
    blynkConfigured = true;
  }

  Serial.println("Smart curtain simulation starting.");
  if (strcmp(WIFI_SSID, "Wokwi-GUEST") == 0) {
    Serial.println("Serial demo: enter O to open, C to close, A for Auto.");
  }
  connectWifiIfNeeded();
}

void loop() {
  connectWifiIfNeeded();
  connectMqttIfNeeded();
  connectBlynkIfNeeded();

  if (mqttClient.connected()) {
    mqttClient.loop();
  }
  if (blynkConfigured && Blynk.connected()) {
    Blynk.run();
  }
  handleWokwiSerialDemo();

  stepper.run();
  const long distance = stepper.distanceToGo();
  if (previousDistanceToGo != 0 && distance == 0) {
    publishTelemetry();
  }
  previousDistanceToGo = distance;

  readSensorsIfDue();
  delay(2);
}
