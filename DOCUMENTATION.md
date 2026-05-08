# PROFESSIONAL INDUSTRIAL SMART HOME SYSTEM
## Complete Technical Documentation

## 1. SYSTEM ARCHITECTURE

**Professional Distributed Smart Home System** with 2×ESP32-WROOM-32 boards using ESP-NOW wireless protocol for real-time sensor monitoring and relay automation integrated with Blynk IoT and Google Home (via SinricPro).

**Architecture:**
- **ESP32 #2**: Sensor aggregator with LCD display (no relay control)
- **ESP32 #1**: Master controller with 8-relay management, cloud integration, automation logic
- **Communication**: ESP-NOW (low-latency, range-optimized, ~250m)
- **Cloud**: Blynk IoT + SinricPro for voice/mobile control

## 2. GPIO MAPPING

### ESP32 #1 (Master Controller):
| GPIO | Function | Type | Notes |
|------|----------|------|-------|
| 25 | Relay 1 (Light) | OUTPUT | Active Low |
| 26 | Relay 2 (Fan) | OUTPUT | Active Low |
| 27 | Relay 3 (Socket) | OUTPUT | Active Low |
| 14 | Relay 4 (TV) | OUTPUT | Active Low |
| 12 | Relay 5 (Bedroom Light) | OUTPUT | Active Low |
| 13 | Relay 6 (Kitchen Light) | OUTPUT | Active Low |
| 15 | Relay 7 (Outdoor Light) | OUTPUT | Active Low |
| 2 | Relay 8 (Water Pump) | OUTPUT | Active Low |
| 5 | Buzzer | OUTPUT | Active High |

### ESP32 #2 (Sensor Node):
| GPIO | Function | Type | Notes |
|------|----------|------|-------|
| 35 | PIR Motion Sensor | INPUT | Active High |
| 34 | MQ Smoke Sensor | INPUT (ADC) | Analog 0-4095 |
| 39 | LM35 Temperature | INPUT (ADC) | Analog 0-4095 |
| 21 | I2C SDA (LCD) | I2C | Communication |
| 22 | I2C SCL (LCD) | I2C | Communication |

## 3. REQUIRED LIBRARIES

Install via Arduino IDE → Sketch → Include Library → Manage Libraries:

```
1. BlynkSimpleWiFi - v0.6.1
2. LiquidCrystal_I2C - v1.1.2
3. SinricPro - v3.1.0
4. WiFi - Built-in
5. Preferences - Built-in
6. esp_now - Built-in
```

## 4. BLYNK VIRTUAL PIN MAPPING

| V-Pin | Function | Type |
|-------|----------|------|
| V0 | Temperature | DISPLAY |
| V1 | Smoke Level | GRAPH |
| V2 | Motion Status | LED |
| V3 | RSSI Signal | DISPLAY |
| V10-V17 | Relay 1-8 | BUTTON |
| V20 | Automation Mode | SELECTOR |

## 5. TROUBLESHOOTING

| Issue | Cause | Solution |
|-------|-------|----------|
| Relays not responding | Active LOW not triggered | Check GPIO → LOW voltage test |
| LCD blank | I2C address incorrect | Scan with I2C scanner |
| ESP-NOW timeout | Peer MAC wrong | Verify MAC from Serial |
| WiFi drops | Antenna issue | Use external antenna |
| Smoke false alarms | Sensor sensitivity | Calibrate MQ-135 |
