// ============================================
// MAC ADDRESS FINDER UTILITY
// ============================================

void setup() {
  Serial.begin(115200);
  delay(2000);
  
  Serial.println("\n\n=== ESP32 MAC ADDRESS FINDER ===");
  Serial.print("\nESP32 MAC Address: ");
  Serial.println(WiFi.macAddress());
  Serial.println("\nCopy this MAC address to your ESP-NOW peer configuration.");
}

void loop() {
  delay(1000);
}
