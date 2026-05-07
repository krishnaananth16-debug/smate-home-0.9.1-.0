#ifndef CONFIG_H
#define CONFIG_H

// ============================================
// PROFESSIONAL CONFIGURATION HEADER
// Master Controller ESP32 #1
// ============================================

// ===== WiFi Settings =====
#define WIFI_SSID "YOUR_SSID"
#define WIFI_PASSWORD "YOUR_PASSWORD"
#define WIFI_TIMEOUT 20000 // ms

// ===== Blynk IoT =====
#define BLYNK_AUTH_TOKEN "YOUR_BLYNK_AUTH_TOKEN"
#define BLYNK_SERVER "blynk.cloud"
#define BLYNK_PORT 80

// ===== SinricPro (Google Home) =====
#define SINRICPRO_API_KEY "YOUR_SINRICPRO_API_KEY"
#define SINRICPRO_APP_KEY "YOUR_SINRICPRO_APP_KEY"

// ===== Hardware Pins =====
#define RELAY_1_PIN 12
#define RELAY_2_PIN 13
#define RELAY_3_PIN 14
#define RELAY_4_PIN 15
#define RELAY_5_PIN 16
#define RELAY_6_PIN 17
#define RELAY_7_PIN 18
#define RELAY_8_PIN 19

#define BUZZER_PIN 25
#define STATUS_LED_PIN 32
#define ERROR_LED_PIN 33

// ===== Sensor Node MAC Address =====
#define SENSOR_NODE_MAC {0xA4, 0xCF, 0x12, 0x34, 0x56, 0x78}

// ===== Communication Timeouts =====
#define HEARTBEAT_INTERVAL 5000      // 5 seconds
#define SENSOR_TIMEOUT 15000          // 15 seconds
#define WIFI_RECONNECT_INTERVAL 30000 // 30 seconds

// ===== Temperature Thresholds =====
#define TEMP_HIGH_ALERT 35.0
#define TEMP_LOW_ALERT 5.0

// ===== Smoke Detection Threshold =====
#define SMOKE_THRESHOLD 300

// ===== EEPROM Settings =====
#define EEPROM_SIZE 512
#define RELAY_STATE_ADDR 0

// ===== Safety Features =====
#define ENABLE_WATCHDOG 1
#define WATCHDOG_TIMEOUT 30000 // 30 seconds

// ===== Debug Mode =====
#define DEBUG_MODE 1
#define DEBUG_BAUD 115200

#endif
