# Professional Industrial Smart Home System
## Dual ESP32 Distributed Architecture with ESP-NOW

### Quick Start
1. Update WiFi & Blynk credentials in both sketches
2. Find MAC addresses using MAC_finder.ino
3. Upload ESP32_Master.ino to ESP32 #1
4. Upload ESP32_Sensor.ino to ESP32 #2
5. Monitor Serial output for boot messages

### System Overview
- **ESP32 #1**: Master controller, 8-relay control, WiFi, Blynk, SinricPro
- **ESP32 #2**: Sensor node, LCD display, PIR/MQ135/LM35, ESP-NOW TX
- **Communication**: ESP-NOW bidirectional wireless protocol
- **Cloud**: Blynk IoT + SinricPro (Google Home)

### Documentation
See `DOCUMENTATION.md` for complete system architecture, GPIO mapping, wiring diagrams, and troubleshooting.
