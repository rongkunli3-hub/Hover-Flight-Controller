/**
 * @file hv_diag.ino
 * @brief I2C 总线扫描实现
 */

#include "hv_diag.h"
#include <Wire.h>

void hvI2cScan() {
  Serial.println("I2C scan 0x08~0x77:");
  uint8_t found = 0;
  for (uint8_t a = 0x08; a <= 0x77; ++a) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission(true) == 0) {
      const char *tag = "";
      if (a == 0x68 || a == 0x69) tag = "  <- MPU6050/6500";
      else if (a == 0x76 || a == 0x77) tag = "  <- BMP280";
      else if (a == 0x2C) tag = "  <- QMC5883P（已移除驱动）";
      else if (a == 0x0D) tag = "  <- QMC5883L（已移除驱动）";
      else if (a == 0x1E) tag = "  <- HMC5883L";
      else if (a == 0x29) tag = "  <- VL53L1X?（本机走 I2C 时应出现）";
      Serial.printf("  0x%02X%s\n", a, tag);
      ++found;
    }
  }
  if (found == 0) {
    Serial.println("  none! 先量传感器 VCC-GND 是否有 3.3V，再查 SDA/SCL 是否接反");
  }
}
