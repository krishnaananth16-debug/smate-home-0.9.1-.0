// ============================================
// ESP32 #1: MASTER SMART HOME CONTROLLER
// ============================================

#include <WiFi.h>
#include <BlynkSimpleWiFi.h>
#include <Preferences.h>
#include <esp_now.h>
#include <esp_wifi.h>

// ============================================
// CONFIGURATION - UPDATE THESE
// ============================================

#define BLYNK_TEMPLATE_ID "YOUR_BLYNK_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "SmartHomeSystem"
#define BLYNK_AUTH_TOKEN "YOUR_BLYNK_AUTH_TOKEN"
#define BLYNK_PRINT Serial
#define BLYNK_DEBUG

const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";

uint8_t ESP2_MAC[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// ============================================
// GPIO DEFINITIONS
// ============================================

#define RELAY1_PIN 25
#define RELAY2_PIN 26
#define RELAY3_PIN 27
#define RELAY4_PIN 14
#define RELAY5_PIN 12
#define RELAY6_PIN 13
#define RELAY7_PIN 15
#define RELAY8_PIN 2
#define BUZZER_PIN 5

const uint8_t RELAY_PINS[8] = {RELAY1_PIN, RELAY2_PIN, RELAY3_PIN, RELAY4_PIN,
                               RELAY5_PIN, RELAY6_PIN, RELAY7_PIN, RELAY8_PIN};

const char* RELAY_NAMES[8] = {"Light", "Fan", "Socket", "TV", 
                              "BedroomLight", "KitchenLight", "OutdoorLight", "WaterPump"};

// ============================================
// ENUMS & STRUCTURES
// ============================================

enum RelayMode { MANUAL, AUTO_MOTION, AUTO_TEMP, EMERGENCY };

typedef struct {
  float temp;
  int smoke;
  bool motion;
  bool smokeAlert;
  bool tempAlert;
} SensorPacket;

typedef struct {
  bool relay[8];
  bool wifiConnected;
  bool alertState;
  int rssi;
} StatusPacket;

// ============================================
// GLOBAL STATE
// ============================================

Preferences preferences;

struct {
  bool state[8] = {false, false, false, false, false, false, false, false};
  uint32_t lastChangeTime[8] = {0};
  RelayMode mode[8] = {MANUAL, MANUAL, MANUAL, MANUAL, MANUAL, MANUAL, MANUAL, MANUAL};
  bool smokeLocked = false;
  uint32_t smokeLockTime = 0;
} relayState;

struct {
  float temperature = 0.0;
  int smoke = 0;
  bool motion = false;
  bool smokeAlert = false;
  bool tempAlert = false;
  uint32_t lastPacketTime = 0;
  bool connectionActive = false;
} sensorData;

struct {
  bool wifiConnected = false;
  bool blynkConnected = false;
  int rssi = 0;
  uint32_t lastHeartbeat = 0;
} systemStatus;

const uint32_t MOTION_COOLDOWN = 30000;
const uint32_t TEMP_CONTROL_DELAY = 5000;
const uint32_t ESP_NOW_TIMEOUT = 10000;
const uint32_t HEARTBEAT_INTERVAL = 5000;
const uint32_t SMOKE_LOCK_TIME = 60000;

// ============================================
// SETUP
// ============================================

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\n=== ESP32 #1 MASTER CONTROLLER ===");
  Serial.print("Master MAC: ");
  Serial.println(WiFi.macAddress());
  
  initGPIO();
  initPreferences();
  restoreRelayStates();
  initWiFi();
  initBlynk();
  initESPNOW();
  
  systemStatus.lastHeartbeat = millis();
  Serial.println("✓ System initialized");
}

// ============================================
// LOOP
// ============================================

void loop() {
  handleWiFi();
  handleBlynk();
  handleAutomation();
  handleSafety();
  sendHeartbeat();
  delay(50);
}

// ============================================
// GPIO INIT
// ============================================

void initGPIO() {
  for (int i = 0; i < 8; i++) {
    pinMode(RELAY_PINS[i], OUTPUT);
    digitalWrite(RELAY_PINS[i], HIGH);
  }
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  Serial.println("✓ GPIO initialized");
}

// ============================================
// PREFERENCES
// ============================================

void initPreferences() {
  preferences.begin("relay_state", false);
}

void saveRelayState(int relayNum) {
  String key = "relay_" + String(relayNum);
  preferences.putBool(key.c_str(), relayState.state[relayNum]);
}

void restoreRelayStates() {
  for (int i = 0; i < 8; i++) {
    String key = "relay_" + String(i);
    relayState.state[i] = preferences.getBool(key.c_str(), false);
    setRelayState(i, relayState.state[i], false);
  }
  Serial.println("✓ Relay states restored");
}

// ============================================
// RELAY CONTROL
// ============================================

void setRelayState(int relayNum, bool state, bool savePreference) {
  if (relayNum < 0 || relayNum >= 8) return;
  if (relayState.state[relayNum] == state) return;
  
  relayState.state[relayNum] = state;
  digitalWrite(RELAY_PINS[relayNum], state ? LOW : HIGH);
  relayState.lastChangeTime[relayNum] = millis();
  
  Serial.printf("Relay %d (%s): %s\n", relayNum + 1, RELAY_NAMES[relayNum], state ? "ON" : "OFF");
  
  if (savePreference) {
    saveRelayState(relayNum);
  }
  syncToCloud(relayNum);
}

void setAllRelaysOff() {
  for (int i = 0; i < 8; i++) {
    setRelayState(i, false, true);
  }
}

void buzzerAlert(uint16_t duration, uint8_t count) {
  for (int i = 0; i < count; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(duration);
    digitalWrite(BUZZER_PIN, LOW);
    delay(duration);
  }
}

// ============================================
// WIFI
// ============================================

void initWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  
  Serial.print("Connecting to WiFi");
  uint32_t timeout = millis() + 15000;
  
  while (WiFi.status() != WL_CONNECTED && millis() < timeout) {
    delay(500);
    Serial.print(".");
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    systemStatus.wifiConnected = true;
    Serial.printf("\n✓ WiFi connected: %s\nIP: %s\n", WIFI_SSID, WiFi.localIP().toString().c_str());
  } else {
    Serial.println("\n✗ WiFi failed");
  }
}

void handleWiFi() {
  static uint32_t lastCheck = 0;
  if (millis() - lastCheck < 5000) return;
  lastCheck = millis();
  
  if (WiFi.status() != WL_CONNECTED) {
    systemStatus.wifiConnected = false;
    systemStatus.blynkConnected = false;
    WiFi.reconnect();
  } else {
    systemStatus.wifiConnected = true;
    systemStatus.rssi = WiFi.RSSI();
  }
}

// ============================================
// BLYNK
// ============================================

void initBlynk() {
  if (systemStatus.wifiConnected) {
    Blynk.config(BLYNK_AUTH_TOKEN);
    Blynk.connect();
  }
}

void handleBlynk() {
  if (systemStatus.wifiConnected && Blynk.connected()) {
    Blynk.run();
    systemStatus.blynkConnected = true;
    Blynk.virtualWrite(V0, sensorData.temperature);
    Blynk.virtualWrite(V1, sensorData.smoke);
    Blynk.virtualWrite(V2, sensorData.motion ? 1 : 0);
    Blynk.virtualWrite(V3, systemStatus.rssi);
  } else {
    systemStatus.blynkConnected = false;
    if (systemStatus.wifiConnected) Blynk.connect();
  }
}

BLYNK_WRITE(V10) { setRelayState(0, param.asInt(), true); }
BLYNK_WRITE(V11) { setRelayState(1, param.asInt(), true); }
BLYNK_WRITE(V12) { setRelayState(2, param.asInt(), true); }
BLYNK_WRITE(V13) { setRelayState(3, param.asInt(), true); }
BLYNK_WRITE(V14) { setRelayState(4, param.asInt(), true); }
BLYNK_WRITE(V15) { setRelayState(5, param.asInt(), true); }
BLYNK_WRITE(V16) { setRelayState(6, param.asInt(), true); }
BLYNK_WRITE(V17) { setRelayState(7, param.asInt(), true); }

// ============================================
// ESP-NOW
// ============================================

void initESPNOW() {
  WiFi.mode(WIFI_AP_STA);
  
  if (esp_now_init() != ESP_OK) {
    Serial.println("✗ ESP-NOW init failed");
    return;
  }
  
  esp_now_register_recv_cb(onDataReceived);
  esp_now_register_send_cb(onDataSent);
  
  esp_now_peer_info_t peerInfo = {};
  for (int i = 0; i < 6; i++) peerInfo.peer_addr[i] = ESP2_MAC[i];
  peerInfo.channel = 0;
  peerInfo.encrypt = false;
  
  if (esp_now_add_peer(&peerInfo) == ESP_OK) {
    Serial.println("✓ ESP-NOW peer added");
  }
  Serial.println("✓ ESP-NOW initialized");
}

void onDataReceived(const esp_now_recv_info_t *recvInfo, const uint8_t *incomingData, int len) {
  if (len == sizeof(SensorPacket)) {
    SensorPacket packet;
    memcpy(&packet, incomingData, sizeof(packet));
    
    sensorData.temperature = packet.temp;
    sensorData.smoke = packet.smoke;
    sensorData.motion = packet.motion;
    sensorData.smokeAlert = packet.smokeAlert;
    sensorData.tempAlert = packet.tempAlert;
    sensorData.lastPacketTime = millis();
    sensorData.connectionActive = true;
    
    Serial.printf("Sensor: Temp=%.1f°C Smoke=%d Motion=%d\n", sensorData.temperature, sensorData.smoke, sensorData.motion);
  }
}

void onDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {}

void sendHeartbeat() {
  if (millis() - systemStatus.lastHeartbeat < HEARTBEAT_INTERVAL) return;
  systemStatus.lastHeartbeat = millis();
  
  if (!sensorData.connectionActive) return;
  
  StatusPacket statusPkt;
  for (int i = 0; i < 8; i++) statusPkt.relay[i] = relayState.state[i];
  statusPkt.wifiConnected = systemStatus.wifiConnected;
  statusPkt.alertState = relayState.smokeLocked;
  statusPkt.rssi = systemStatus.rssi;
  
  esp_now_send(ESP2_MAC, (uint8_t *)&statusPkt, sizeof(statusPkt));
}

// ============================================
// AUTOMATION
// ============================================

void handleAutomation() {
  if (!sensorData.connectionActive) return;
  
  static uint32_t lastMotionTime = 0, lastTempTime = 0;
  
  if (sensorData.motion && (millis() - lastMotionTime) > MOTION_COOLDOWN) {
    if (relayState.mode[0] == AUTO_MOTION) {
      setRelayState(0, true, true);
      lastMotionTime = millis();
      Serial.println("Motion → Light ON");
    }
  }
  
  if ((millis() - lastTempTime) < TEMP_CONTROL_DELAY) return;
  lastTempTime = millis();
  
  if (relayState.mode[1] == AUTO_TEMP) {
    if (sensorData.temperature > 30.0 && !relayState.state[1]) {
      setRelayState(1, true, true);
      Serial.println("High temp → Fan ON");
    } else if (sensorData.temperature < 25.0 && relayState.state[1]) {
      setRelayState(1, false, true);
      Serial.println("Normal temp → Fan OFF");
    }
  }
}

// ============================================
// SAFETY
// ============================================

void handleSafety() {
  if (sensorData.smokeAlert && !relayState.smokeLocked) {
    Serial.println("⚠ SMOKE DETECTED - EMERGENCY SHUTDOWN");
    setAllRelaysOff();
    relayState.smokeLocked = true;
    relayState.smokeLockTime = millis();
    buzzerAlert(200, 10);
    
    if (systemStatus.blynkConnected) {
      Blynk.logEvent("smoke_alert", "SMOKE DETECTED!");
    }
  }
  
  if (relayState.smokeLocked && (millis() - relayState.smokeLockTime) > SMOKE_LOCK_TIME) {
    if (!sensorData.smokeAlert) {
      relayState.smokeLocked = false;
      Serial.println("✓ Smoke cleared");
      buzzerAlert(100, 2);
    }
  }
  
  if ((millis() - sensorData.lastPacketTime) > ESP_NOW_TIMEOUT) {
    if (sensorData.connectionActive) {
      sensorData.connectionActive = false;
      Serial.println("✗ ESP-NOW timeout");
    }
  }
}

void syncToCloud(int relayNum) {
  if (systemStatus.blynkConnected) {
    Blynk.virtualWrite(10 + relayNum, relayState.state[relayNum] ? 1 : 0);
  }
}
