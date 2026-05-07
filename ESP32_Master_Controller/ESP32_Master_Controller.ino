#include <WiFi.h>
#include <esp_now.h>
#include <BlynkSimpleEsp32.h>
#include <SinricPro.h>
#include <Relay.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ============================================
// PROFESSIONAL MASTER CONTROLLER - ESP32 #1
// ============================================
// Responsibilities:
// - 8 Relay Control
// - Blynk IoT Integration
// - Google Home / SinricPro
// - WiFi Management
// - Automation Logic
// - Buzzer Alerts
// - Safety Systems
// - Relay State Memory
// - Cloud Synchronization
// ============================================

// ===== COMMUNICATION STRUCTURES =====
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

// ===== WiFi Configuration =====
const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

// ===== Blynk Configuration =====
char auth[] = "YOUR_BLYNK_AUTH_TOKEN";
char blynk_server[] = "blynk.cloud";

// ===== SinricPro Configuration =====
const char* sinricpro_apikey = "YOUR_SINRICPRO_API_KEY";
const char* sinricpro_appkey = "YOUR_SINRICPRO_APP_KEY";

// ===== GPIO Configuration =====
const int RELAY_PINS[8] = {12, 13, 14, 15, 16, 17, 18, 19};
const int BUZZER_PIN = 25;
const int STATUS_LED_PIN = 32;
const int ERROR_LED_PIN = 33;

// ===== Sensor Node MAC Address (ESP32 #2) =====
uint8_t sensorNodeMAC[6] = {0xA4, 0xCF, 0x12, 0x34, 0x56, 0x78}; // Update with actual MAC

// ===== Global Variables =====
bool relayState[8] = {false, false, false, false, false, false, false, false};
bool wifiConnected = false;
bool cloudConnected = false;
SensorPacket lastSensorData;
StatusPacket statusData;
unsigned long lastHeartbeat = 0;
unsigned long lastSensorUpdate = 0;
const unsigned long HEARTBEAT_INTERVAL = 5000;     // 5 seconds
const unsigned long SENSOR_TIMEOUT = 15000;        // 15 seconds

// ===== EEPROM for Relay State Memory =====
#include <EEPROM.h>
const int RELAY_STATE_ADDR = 0;
const int EEPROM_SIZE = 512;

// ===== Function Prototypes =====
void initializeSystem();
void setupWiFi();
void setupESPNOW();
void setupBlynk();
void setupSinricPro();
void sendHeartbeat();
void sendStatusPacket();
void onDataReceive(const uint8_t *mac, const uint8_t *incomingData, int len);
void controlRelay(int relayNum, bool state);
void saveRelayState();
void loadRelayState();
void handleAutomation();
void handleAlerts();
void updateCloudStatus();
void monitorSensorHealth();

// ============================================
// SETUP FUNCTION
// ============================================
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n=== PRO SMART HOME MASTER CONTROLLER ===");
  Serial.println("ESP32 #1 - Main Controller");
  Serial.println("Initializing System...");
  
  initializeSystem();
  setupWiFi();
  setupESPNOW();
  setupBlynk();
  setupSinricPro();
  
  Serial.println("System Ready!");
  digitalWrite(STATUS_LED_PIN, HIGH);
}

// ============================================
// LOOP FUNCTION
// ============================================
void loop() {
  // WiFi & Cloud Connectivity
  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    Blynk.run();
    SinricPro.handle();
  } else {
    wifiConnected = false;
    reconnectWiFi();
  }
  
  // Send periodic heartbeat
  if (millis() - lastHeartbeat > HEARTBEAT_INTERVAL) {
    sendHeartbeat();
    lastHeartbeat = millis();
  }
  
  // Check sensor health
  if (millis() - lastSensorUpdate > SENSOR_TIMEOUT) {
    monitorSensorHealth();
  }
  
  // Handle automation logic
  handleAutomation();
  
  // Handle alerts
  handleAlerts();
  
  // Update cloud status
  updateCloudStatus();
  
  delay(10);
}

// ============================================
// INITIALIZATION
// ============================================
void initializeSystem() {
  // Initialize pins
  for (int i = 0; i < 8; i++) {
    pinMode(RELAY_PINS[i], OUTPUT);
    digitalWrite(RELAY_PINS[i], LOW);
  }
  
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(STATUS_LED_PIN, OUTPUT);
  pinMode(ERROR_LED_PIN, OUTPUT);
  
  // Initialize EEPROM
  EEPROM.begin(EEPROM_SIZE);
  loadRelayState();
  
  // Restore relay states from memory
  for (int i = 0; i < 8; i++) {
    if (relayState[i]) {
      controlRelay(i, true);
    }
  }
  
  Serial.println("System initialized");
}

// ============================================
// WiFi Setup
// ============================================
void setupWiFi() {
  Serial.println("Connecting to WiFi...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
    wifiConnected = true;
  } else {
    Serial.println("\nWiFi Connection Failed!");
    wifiConnected = false;
  }
}

void reconnectWiFi() {
  static unsigned long lastReconnect = 0;
  if (millis() - lastReconnect > 30000) { // Try every 30 seconds
    Serial.println("Attempting WiFi reconnection...");
    WiFi.reconnect();
    lastReconnect = millis();
  }
}

// ============================================
// ESP-NOW Setup
// ============================================
void setupESPNOW() {
  Serial.println("Initializing ESP-NOW...");
  
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }
  
  // Set WiFi power save mode off for better reliability
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  
  // Register callback for receiving data
  esp_now_register_recv_cb(onDataReceive);
  
  // Add sensor node as peer
  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, sensorNodeMAC, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;
  
  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add sensor node peer");
    return;
  }
  
  Serial.println("ESP-NOW initialized successfully");
}

// ============================================
// ESP-NOW Receive Callback
// ============================================
void onDataReceive(const uint8_t *mac, const uint8_t *incomingData, int len) {
  if (len == sizeof(SensorPacket)) {
    memcpy(&lastSensorData, incomingData, sizeof(SensorPacket));
    lastSensorUpdate = millis();
    
    Serial.println("\n=== SENSOR DATA RECEIVED ===");
    Serial.print("Temperature: ");
    Serial.print(lastSensorData.temp);
    Serial.println(" °C");
    Serial.print("Smoke Level: ");
    Serial.println(lastSensorData.smoke);
    Serial.print("Motion Detected: ");
    Serial.println(lastSensorData.motion ? "YES" : "NO");
    Serial.print("Smoke Alert: ");
    Serial.println(lastSensorData.smokeAlert ? "ACTIVE" : "INACTIVE");
    Serial.print("Temp Alert: ");
    Serial.println(lastSensorData.tempAlert ? "ACTIVE" : "INACTIVE");
    Serial.println("=========================");
    
    // Update Blynk virtual pins
    if (Blynk.connected()) {
      Blynk.virtualWrite(V0, lastSensorData.temp);
      Blynk.virtualWrite(V1, lastSensorData.smoke);
      Blynk.virtualWrite(V2, lastSensorData.motion ? 1 : 0);
    }
  }
}

// ============================================
// Relay Control
// ============================================
void controlRelay(int relayNum, bool state) {
  if (relayNum < 0 || relayNum > 7) return;
  
  relayState[relayNum] = state;
  digitalWrite(RELAY_PINS[relayNum], state ? HIGH : LOW);
  
  Serial.print("Relay ");
  Serial.print(relayNum);
  Serial.print(" turned ");
  Serial.println(state ? "ON" : "OFF");
  
  saveRelayState();
}

// ============================================
// EEPROM State Management
// ============================================
void saveRelayState() {
  for (int i = 0; i < 8; i++) {
    EEPROM.write(RELAY_STATE_ADDR + i, relayState[i] ? 1 : 0);
  }
  EEPROM.commit();
}

void loadRelayState() {
  for (int i = 0; i < 8; i++) {
    relayState[i] = EEPROM.read(RELAY_STATE_ADDR + i) ? true : false;
  }
}

// ============================================
// Blynk Virtual Pins
// ============================================
BLYNK_WRITE(V3) {
  bool relayState0 = param.asInt();
  controlRelay(0, relayState0);
}

BLYNK_WRITE(V4) {
  bool relayState1 = param.asInt();
  controlRelay(1, relayState1);
}

BLYNK_WRITE(V5) {
  bool relayState2 = param.asInt();
  controlRelay(2, relayState2);
}

BLYNK_WRITE(V6) {
  bool relayState3 = param.asInt();
  controlRelay(3, relayState3);
}

BLYNK_WRITE(V7) {
  bool relayState4 = param.asInt();
  controlRelay(4, relayState4);
}

BLYNK_WRITE(V8) {
  bool relayState5 = param.asInt();
  controlRelay(5, relayState5);
}

BLYNK_WRITE(V9) {
  bool relayState6 = param.asInt();
  controlRelay(6, relayState6);
}

BLYNK_WRITE(V10) {
  bool relayState7 = param.asInt();
  controlRelay(7, relayState7);
}

// ============================================
// Blynk Setup
// ============================================
void setupBlynk() {
  Serial.println("Initializing Blynk...");
  Blynk.config(auth, blynk_server, 80);
  Blynk.connect();
}

BLYNK_CONNECTED() {
  Serial.println("Blynk connected!");
  cloudConnected = true;
  Blynk.syncVirtual(V3, V4, V5, V6, V7, V8, V9, V10);
}

// ============================================
// SinricPro Setup (Google Home)
// ============================================
void setupSinricPro() {
  Serial.println("Initializing SinricPro...");
  // Configuration would go here
}

// ============================================
// Heartbeat & Status Transmission
// ============================================
void sendHeartbeat() {
  statusData.wifiConnected = wifiConnected;
  statusData.alertState = (lastSensorData.smokeAlert || lastSensorData.tempAlert);
  statusData.rssi = WiFi.RSSI();
  
  for (int i = 0; i < 8; i++) {
    statusData.relay[i] = relayState[i];
  }
  
  esp_now_send(sensorNodeMAC, (uint8_t *) &statusData, sizeof(statusData));
}

void sendStatusPacket() {
  sendHeartbeat();
}

// ============================================
// Automation Logic
// ============================================
void handleAutomation() {
  // Example: Turn on light if motion detected and it's dark
  if (lastSensorData.motion && lastSensorData.temp < 25) {
    controlRelay(0, true); // Light relay
  }
  
  // Example: Activate cooling if temperature too high
  if (lastSensorData.temp > 30) {
    controlRelay(1, true); // AC relay
  } else if (lastSensorData.temp < 25) {
    controlRelay(1, false);
  }
}

// ============================================
// Alert Handling
// ============================================
void handleAlerts() {
  if (lastSensorData.smokeAlert) {
    Serial.println("!!! SMOKE ALERT DETECTED !!!");
    digitalWrite(ERROR_LED_PIN, HIGH);
    tone(BUZZER_PIN, 1000, 500); // 1kHz for 500ms
    controlRelay(7, true); // Emergency relay
  } else {
    digitalWrite(ERROR_LED_PIN, LOW);
    noTone(BUZZER_PIN);
  }
  
  if (lastSensorData.tempAlert) {
    Serial.println("!!! TEMPERATURE ALERT !!!");
    tone(BUZZER_PIN, 500, 200); // 500Hz for 200ms
  }
}

// ============================================
// Cloud Status Update
// ============================================
void updateCloudStatus() {
  if (Blynk.connected()) {
    Blynk.virtualWrite(V11, wifiConnected ? 1 : 0);
    Blynk.virtualWrite(V12, millis() / 1000); // Uptime in seconds
  }
}

// ============================================
// Sensor Health Monitoring
// ============================================
void monitorSensorHealth() {
  Serial.println("Warning: No sensor data received!");
  digitalWrite(ERROR_LED_PIN, HIGH);
  tone(BUZZER_PIN, 800, 300);
  delay(300);
  tone(BUZZER_PIN, 800, 300);
}
