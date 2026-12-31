#pragma once
#include <Wire.h>
// CrowPanel Basic V3.0. PCA9557 IO0 drives reset and IO1 selects GT911 address.
namespace touchpad {
static uint8_t address;
inline bool expander(uint8_t reg, uint8_t data) {
  Wire.beginTransmission(0x18);
  Wire.write(reg);
  Wire.write(data);
  return Wire.endTransmission() == 0;
}
inline bool readReg(uint16_t reg, uint8_t *buf, uint8_t count) {
  Wire.beginTransmission(address);
  Wire.write(uint8_t(reg >> 8));
  Wire.write(uint8_t(reg));
  if (Wire.endTransmission(false) != 0)
    return false;
  if (Wire.requestFrom(address, count) != count)
    return false;
  for (int i = 0; i < count; i++)
    buf[i] = Wire.read();
  return true;
}
inline void begin() {
  Wire.begin(19, 20, 400000);
  if (expander(3, 0xfc)) {
    expander(1, 0);
    delay(20);
    expander(1, 1);
    delay(100);
    expander(3, 0xfe);
  }
  uint8_t id[4];
  address = 0x5d;
  if (!readReg(0x8140, id, 4)) {
    address = 0x14;
    if (!readReg(0x8140, id, 4))
      address = 0;
  }
}
inline void poll(pinball::Game &g) {
  static bool down = false;
  static uint32_t last = 0;
  if (!address || millis() - last < 12)
    return;
  last = millis();
  uint8_t status, point[4];
  if (!readReg(0x814e, &status, 1) || !(status & 128))
    return;
  bool active = (status & 15) != 0;
  if (active && !down && readReg(0x8150, point, 4)) {
    int x = point[0] + 256 * point[1], y = point[2] + 256 * point[3];
    if (x < 800 && y < 480)
      g.tap(y, 799 - x);
  }
  down = active;
  Wire.beginTransmission(address);
  Wire.write(0x81);
  Wire.write(0x4e);
  Wire.write(0);
  Wire.endTransmission();
}
} // namespace touchpad
