// ============================================
// ESP32 #2: SENSOR NODE WITH LCD
// ============================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <WiFi.h>

// ============================================
// CONFIGURATION
// ============================================

#define PIR_PIN 35
#define SMOKE_PIN 34
#define TEMP_PIN 39

LiquidCrystal_I2C lcd(0x27, 16, 2);

// ============================================
// STRUCTURES
// ============================================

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

enum LCDScreen { SCREEN_TEMP_SMOKE, SCREEN_RELAYS, SCREEN_WIFI_RSSI, SCREEN_ESP_NOW, SCREEN_ALERT };

// ============================================
// GLOBAL STATE
// ============================================

struct {
  float temperature = 0.0;
  int smoke = 0;
  bool motion = false;
  uint32_t lastReadTime = 0;
} sensorData;

struct {
  SensorPacket outgoing;
  StatusPacket incomingStatus;
  uint32_t lastSendTime = 0;
  uint32_t lastRecvTime = 0;
  bool masterConnected = false;
} espNow;

struct {
  LCDScreen current = SCREEN_TEMP_SMOKE;
  uint32_t lastSwitch = 0;
  uint32_t lastRefresh = 0;
  bool alertMode = false;
} lcdState;

uint8_t ESP1_MAC[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

const uint32_t SENSOR_READ_INTERVAL = 1000;
const uint32_t ESP_NOW_SEND_INTERVAL = 2000;
const uint32_t LCD_REFRESH_INTERVAL = 500;
const uint32_t LCD_SWITCH_INTERVAL = 5000;
const uint32_t ESP_NOW_TIMEOUT = 15000;
const int SMOKE_THRESHOLD = 300;
const float TEMP_ALERT_THRESHOLD = 35.0;

// ============================================
// SETUP
// ============================================

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\n=== ESP32 #2 SENSOR NODE ===");
  Serial.print("Sensor MAC: ");
  Serial.println(WiFi.macAddress());
  
  initGPIO();
  initLCD();
  initESPNOW();
  
  espNow.lastSendTime = millis();
  lcdState.lastSwitch = millis();
  lcdState.lastRefresh = millis();
  
  Serial.println("✓ Sensor node initialized");
}

// ============================================
// LOOP
// ============================================

void loop() {
  readSensors();
  sendSensorData();
  updateLCD();
  handleCommunication();
  delay(50);
}

// ============================================
// GPIO INIT
// ============================================

void initGPIO() {
  pinMode(PIR_PIN, INPUT);
  pinMode(SMOKE_PIN, INPUT);
  pinMode(TEMP_PIN, INPUT);
  Serial.println("✓ GPIO initialized");
}

// ============================================
// LCD CONTROL
// ============================================

void initLCD() {
  Wire.begin(22, 21);
  lcd.init();
  lcd.backlight();
  
  lcd.setCursor(0, 0);
  lcd.print("  SMART HOME");
  lcd.setCursor(0, 1);
  lcd.print("   BOOTING...");
  
  delay(2000);
  lcd.clear();
  Serial.println("✓ LCD initialized");
}

void updateLCD() {
  if (millis() - lcdState.lastRefresh < LCD_REFRESH_INTERVAL) return;
  lcdState.lastRefresh = millis();
  
  if (lcdState.alertMode) {
    displayAlertScreen();
    if (millis() - lcdState.lastSwitch > 3000) {
      lcdState.alertMode = false;
      lcdState.lastSwitch = millis();
    }
    return;
  }
  
  if (millis() - lcdState.lastSwitch > LCD_SWITCH_INTERVAL) {
    lcdState.current = (LCDScreen)((lcdState.current + 1) % 4);
    lcdState.lastSwitch = millis();
    lcd.clear();
  }
  
  switch (lcdState.current) {
    case SCREEN_TEMP_SMOKE:
      displayTempSmokeScreen();
      break;
    case SCREEN_RELAYS:
      displayRelaysScreen();
      break;
    case SCREEN_WIFI_RSSI:
      displayWiFiScreen();
      break;
    case SCREEN_ESP_NOW:
      displayESPNOWScreen();
      break;
    case SCREEN_ALERT:
      displayAlertScreen();
      break;
  }
}

void displayTempSmokeScreen() {
  lcd.setCursor(0, 0);
  lcd.print("T:");
  lcd.print(sensorData.temperature, 1);
  lcd.print("C S:");
  lcd.print(sensorData.smoke);
  
  lcd.setCursor(0, 1);
  lcd.print("PIR:");
  lcd.print(sensorData.motion ? "ON " : "OFF");
  lcd.print(" [1/4]");
}

void displayRelaysScreen() {
  lcd.setCursor(0, 0);
  lcd.print("Relays:");
  for (int i = 0; i < 4; i++) {
    lcd.print(espNow.incomingStatus.relay[i] ? "1" : "0");
  }
  
  lcd.setCursor(0, 1);
  for (int i = 4; i < 8; i++) {
    lcd.print(espNow.incomingStatus.relay[i] ? "1" : "0");
  }
  lcd.print("    [2/4]");
}

void displayWiFiScreen() {
  lcd.setCursor(0, 0);
  lcd.print("WiFi:");
  lcd.print(espNow.incomingStatus.wifiConnected ? "OK" : "NO");
  lcd.print(" RSSI:");
  lcd.print(espNow.incomingStatus.rssi);
  
  lcd.setCursor(0, 1);
  lcd.print("Master:");
  lcd.print(espNow.masterConnected ? "OK" : "NO");
  lcd.print("     [3/4]");
}

void displayESPNOWScreen() {
  lcd.setCursor(0, 0);
  lcd.print("ESP-NOW Status");
  
  lcd.setCursor(0, 1);
  uint32_t timeSinceRecv = millis() - espNow.lastRecvTime;
  lcd.print("RX:");
  lcd.print(timeSinceRecv < 5000 ? "OK" : "TIMEOUT");
  lcd.print("    [4/4]");
}

void displayAlertScreen() {
  lcd.setCursor(0, 0);
  lcd.print("  *** ALERT ***");
  
  lcd.setCursor(0, 1);
  if (sensorData.smoke > SMOKE_THRESHOLD) {
    lcd.print("SMOKE DETECTED!");
  } else if (sensorData.temperature > TEMP_ALERT_THRESHOLD) {
    lcd.print("HIGH TEMP!!");
  }
}

// ============================================
// SENSOR READING
// ============================================

void readSensors() {
  if (millis() - sensorData.lastReadTime < SENSOR_READ_INTERVAL) return;
  sensorData.lastReadTime = millis();
  
  int adcTemp = analogRead(TEMP_PIN);
  sensorData.temperature = (adcTemp * 3.3 / 4095.0) * 100.0;
  
  sensorData.smoke = analogRead(SMOKE_PIN);
  sensorData.motion = digitalRead(PIR_PIN) == HIGH;
  
  if (sensorData.smoke > SMOKE_THRESHOLD || sensorData.temperature > TEMP_ALERT_THRESHOLD) {
    lcdState.alertMode = true;
    lcdState.lastSwitch = millis();
  }
}

// ============================================
// ESP-NOW
// ============================================

void initESPNOW() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.disconnect();
  
  if (esp_now_init() != ESP_OK) {
    Serial.println("✗ ESP-NOW init failed");
    return;
  }
  
  esp_now_register_send_cb(onDataSent);
  esp_now_register_recv_cb(onDataReceived);
  
  esp_now_peer_info_t peerInfo = {};
  for (int i = 0; i < 6; i++) peerInfo.peer_addr[i] = ESP1_MAC[i];
  peerInfo.channel = 0;
  peerInfo.encrypt = false;
  
  if (esp_now_add_peer(&peerInfo) == ESP_OK) {
    Serial.println("✓ ESP-NOW peer added");
  } else {
    Serial.println("✗ Failed to add peer");
  }
  
  Serial.println("✓ ESP-NOW initialized");
}

void onDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  espNow.masterConnected = (status == ESP_NOW_SEND_SUCCESS);
}

void onDataReceived(const esp_now_recv_info_t *recvInfo, const uint8_t *incomingData, int len) {
  if (len == sizeof(StatusPacket)) {
    memcpy(&espNow.incomingStatus, incomingData, sizeof(StatusPacket));
    espNow.lastRecvTime = millis();
    espNow.masterConnected = true;
    Serial.println("Status packet received");
  }
}

void sendSensorData() {
  if (millis() - espNow.lastSendTime < ESP_NOW_SEND_INTERVAL) return;
  espNow.lastSendTime = millis();
  
  espNow.outgoing.temp = sensorData.temperature;
  espNow.outgoing.smoke = sensorData.smoke;
  espNow.outgoing.motion = sensorData.motion;
  espNow.outgoing.smokeAlert = (sensorData.smoke > SMOKE_THRESHOLD);
  espNow.outgoing.tempAlert = (sensorData.temperature > TEMP_ALERT_THRESHOLD);
  
  esp_now_send(ESP1_MAC, (uint8_t *)&espNow.outgoing, sizeof(espNow.outgoing));
}

void handleCommunication() {
  if ((millis() - espNow.lastRecvTime) > ESP_NOW_TIMEOUT) {
    espNow.masterConnected = false;
  }
}
