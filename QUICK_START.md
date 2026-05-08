# QUICK START GUIDE

## Prerequisites
1. Arduino IDE installed
2. ESP32 board package (v2.0.0+)
3. Required libraries installed
4. Two ESP32-WROOM-32 boards

## Step 1: Install Libraries

1. Arduino IDE → Sketch → Include Library → Manage Libraries
2. Search and install:
   - BlynkSimpleWiFi
   - LiquidCrystal_I2C

## Step 2: Find MAC Addresses

1. Flash `Tools/MAC_Finder/MAC_Finder.ino` to first ESP32
2. Open Serial Monitor (115200 baud)
3. Note the MAC address
4. Repeat for second ESP32
5. Update both sketches with MAC addresses

## Step 3: Configure Credentials

Edit sketch files:
```cpp
const char* WIFI_SSID = "YOUR_SSID";
const char* WIFI_PASS = "YOUR_PASSWORD";
#define BLYNK_AUTH_TOKEN "YOUR_TOKEN"
```

## Step 4: Flash Sketches

1. Select Board: ESP32 Dev Module
2. Select Port: COM...
3. Flash ESP32_Master.ino to ESP32 #1
4. Flash ESP32_Sensor.ino to ESP32 #2
5. Monitor Serial (115200)

## Step 5: Verify

Serial should show:
- "✓ GPIO initialized"
- "✓ WiFi connected" (Master)
- "✓ ESP-NOW initialized"

## Troubleshooting

**LCD blank:** Run I2C Scanner to find address
**Relays not working:** Check GPIO voltages
**ESP-NOW fails:** Verify MAC addresses match
