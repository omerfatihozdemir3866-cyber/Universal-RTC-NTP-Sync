#pragma once
inline void checkBackup(rtcntp::Clock &) {}  // Other RTCs
inline void checkBackup(rtcntp::Pcf8523 &chip) {
  if (ENABLE_PCF8523_BACKUP && !chip.enableStandardBackup()) {
    Serial.println("PCF8523: cannot verify standard battery mode");
    return;
  }
  uint8_t mode;
  if (!chip.readPowerMode(mode)) Serial.println("PCF8523: cannot read battery mode");
  else if ((mode & 2) != 0)
    Serial.println("PCF8523: battery switch disabled or invalid. Check wiring and ENABLE_PCF8523_BACKUP.");
  else Serial.println("PCF8523: battery switching enabled. Battery health unknown.");
}
