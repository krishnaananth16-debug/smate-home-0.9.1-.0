#ifndef RELAY_MANAGER_H
#define RELAY_MANAGER_H

#include <EEPROM.h>

class RelayManager {
private:
  static const int NUM_RELAYS = 8;
  int relayPins[NUM_RELAYS];
  bool relayStates[NUM_RELAYS];
  unsigned long lastToggleTime[NUM_RELAYS];
  const unsigned long DEBOUNCE_TIME = 100; // ms
  const int EEPROM_START = 0;
  
public:
  RelayManager() {
    // Initialize relay pins
    int pins[NUM_RELAYS] = {12, 13, 14, 15, 16, 17, 18, 19};
    for (int i = 0; i < NUM_RELAYS; i++) {
      relayPins[i] = pins[i];
      relayStates[i] = false;
      lastToggleTime[i] = 0;
    }
  }
  
  void begin() {
    for (int i = 0; i < NUM_RELAYS; i++) {
      pinMode(relayPins[i], OUTPUT);
      digitalWrite(relayPins[i], LOW);
    }
    loadStatesFromEEPROM();
  }
  
  void setRelayState(int relayNum, bool state) {
    if (relayNum < 0 || relayNum >= NUM_RELAYS) return;
    
    // Debounce protection
    if (millis() - lastToggleTime[relayNum] < DEBOUNCE_TIME) {
      return;
    }
    
    relayStates[relayNum] = state;
    digitalWrite(relayPins[relayNum], state ? HIGH : LOW);
    lastToggleTime[relayNum] = millis();
    
    saveStatesToEEPROM();
    
    #if DEBUG_MODE
    Serial.print("[RelayManager] Relay ");
    Serial.print(relayNum);
    Serial.print(" -> ");
    Serial.println(state ? "ON" : "OFF");
    #endif
  }
  
  bool getRelayState(int relayNum) {
    if (relayNum < 0 || relayNum >= NUM_RELAYS) return false;
    return relayStates[relayNum];
  }
  
  void toggleRelay(int relayNum) {
    if (relayNum < 0 || relayNum >= NUM_RELAYS) return;
    setRelayState(relayNum, !relayStates[relayNum]);
  }
  
  void allRelaysOFF() {
    for (int i = 0; i < NUM_RELAYS; i++) {
      setRelayState(i, false);
    }
  }
  
  void allRelaysON() {
    for (int i = 0; i < NUM_RELAYS; i++) {
      setRelayState(i, true);
    }
  }
  
  void saveStatesToEEPROM() {
    for (int i = 0; i < NUM_RELAYS; i++) {
      EEPROM.write(EEPROM_START + i, relayStates[i] ? 1 : 0);
    }
    EEPROM.commit();
  }
  
  void loadStatesFromEEPROM() {
    for (int i = 0; i < NUM_RELAYS; i++) {
      relayStates[i] = EEPROM.read(EEPROM_START + i) ? true : false;
      digitalWrite(relayPins[i], relayStates[i] ? HIGH : LOW);
    }
  }
};

#endif
