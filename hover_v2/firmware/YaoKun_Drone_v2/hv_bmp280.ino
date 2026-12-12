/**
 * @file hv_bmp280.ino
 * @brief BMP280 驱动实现（float 补偿公式，来自 Bosch 数据手册）
 *
 * 设计原则：
 *   1) 失败只打印日志返回 false，绝不影响飞行（气压计是可选项）；
 *   2) 每次测量用 forced 模式，读完就休眠，避免持续自加热影响读数；
 *   3) 全流程非阻塞：10Hz 触发 + 读 6 字节，约 1ms。
 */

#include "hv_bmp280.h"
#include "hv_config.h"
#include "config.h"
#include <Wire.h>

static const uint8_t kBmpAddrCandidates[2] = {0x76, 0x77};
static const uint8_t kBmpRegId    = 0xD0;
static const uint8_t kBmpRegReset = 0xE0;
static const uint8_t kBmpRegCalib = 0x88;
static const uint8_t kBmpRegCtrl  = 0xF4;
static const uint8_t kBmpRegData  = 0xF7;

static bool     hvBmpPresent = false;
static bool     hvBmpValid   = false;
static uint8_t  hvBmpAddr    = 0;
static float    hvBmpPress   = 0.0f;
static float    hvBmpTemp    = 0.0f;
static float    hvBmpAlt     = 0.0f;
static float    hvBmpP0      = 0.0f;
static uint32_t hvBmpSamples = 0;
static uint32_t hvBmpLastMs = 0;      // 上次轮询时刻
static uint32_t hvBmpLastOkMs = 0;   // 上次成功读数时刻（断线判定用）
static uint32_t hvBmpStartMs = 0;

// 标定系数
static uint16_t dig_T1;
static int16_t  dig_T2, dig_T3;
static uint16_t dig_P1;
static int16_t  dig_P2, dig_P3, dig_P4, dig_P5, dig_P6, dig_P7, dig_P8, dig_P9;

// ----------------------------------------------------------------------------
static bool hvBmpRead(uint8_t reg, uint8_t *buf, uint8_t len) {
  Wire.beginTransmission(hvBmpAddr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  const uint8_t n = Wire.requestFrom((int)hvBmpAddr, (int)len, (int)true);
  if (n != len) return false;
  for (uint8_t i = 0; i < len; ++i) buf[i] = Wire.read();
  return true;
}

static bool hvBmpWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(hvBmpAddr);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission(true) == 0;
}

static bool hvBmpLoadCalib() {
  uint8_t c[24];
  if (!hvBmpRead(kBmpRegCalib, c, 24)) return false;
  dig_T1 = (uint16_t)(c[0] | (c[1] << 8));
  dig_T2 = (int16_t)(c[2] | (c[3] << 8));
  dig_T3 = (int16_t)(c[4] | (c[5] << 8));
  dig_P1 = (uint16_t)(c[6] | (c[7] << 8));
  dig_P2 = (int16_t)(c[8] | (c[9] << 8));
  dig_P3 = (int16_t)(c[10] | (c[11] << 8));
  dig_P4 = (int16_t)(c[12] | (c[13] << 8));
  dig_P5 = (int16_t)(c[14] | (c[15] << 8));
  dig_P6 = (int16_t)(c[16] | (c[17] << 8));
  dig_P7 = (int16_t)(c[18] | (c[19] << 8));
  dig_P8 = (int16_t)(c[20] | (c[21] << 8));
  dig_P9 = (int16_t)(c[22] | (c[23] << 8));
  return dig_T1 != 0 && dig_P1 != 0;
}

// ----------------------------------------------------------------------------
bool hvBaroBegin() {
  hvBmpPresent = false;
  hvBmpValid   = false;

  // IMU 若走 SPI 会 Wire.end()，这里无条件重建一次总线（幂等）。
  Wire.begin(kI2cSda, kI2cScl);
  Wire.setClock(100000);
  delay(5);

  for (uint8_t i = 0; i < 2; ++i) {
    hvBmpAddr = kBmpAddrCandidates[i];
    uint8_t id = 0;
    if (!hvBmpRead(kBmpRegId, &id, 1)) continue;
    if (id != 0x58) continue;          // BMP280 的 chip id
    if (!hvBmpLoadCalib()) continue;

    // 软复位，等待标定区就绪
    hvBmpWrite(kBmpRegReset, 0xB6);
    delay(10);
    if (!hvBmpLoadCalib()) continue;

    // 配置：t_sb=0.5ms, filter=x4, 不启用 SPI 3-wire（bit0=0）
    hvBmpWrite(0xF5, 0x10);
    hvBmpPresent = true;
    hvBmpSamples = 0;
    hvBmpLastMs = 0;
    hvBmpStartMs = millis();
    Serial.printf("BMP280: ready @0x%02X (T1=%u P1=%u)\n", hvBmpAddr, dig_T1, dig_P1);
    return true;
  }
  Serial.println("BMP280: not found (optional, continue)");
  return false;
}

// ----------------------------------------------------------------------------
// forced 模式测一次：写 0x25 = osrs_t x1 | osrs_p x1 | mode forced(01)
// 测量时间约 6.4ms（x1 oversampling），下个周期再来读。
// ----------------------------------------------------------------------------
static void hvBmpStartMeas() {
  hvBmpWrite(kBmpRegCtrl, 0x25);
}

static bool hvBmpReadMeas() {
  uint8_t d[6];
  if (!hvBmpRead(kBmpRegData, d, 6)) return false;
  const int32_t adc_p = (int32_t)(((uint32_t)d[0] << 12) | ((uint32_t)d[1] << 4) | (d[2] >> 4));
  const int32_t adc_t = (int32_t)(((uint32_t)d[3] << 12) | ((uint32_t)d[4] << 4) | (d[5] >> 4));
  if (adc_p == 0 || adc_t == 0 || adc_p == 0xFFFFF) return false;

  // --- 温度（float 版数据手册公式）---
  const float var1 = (((float)adc_t) / 16384.0f - ((float)dig_T1) / 1024.0f) * ((float)dig_T2);
  const float var2 = ((((float)adc_t) / 131072.0f - ((float)dig_T1) / 8192.0f) *
                      (((float)adc_t) / 131072.0f - ((float)dig_T1) / 8192.0f)) * ((float)dig_T3);
  const float t_fine = var1 + var2;
  hvBmpTemp = t_fine / 5120.0f;

  // --- 气压 ---
  float p1 = t_fine / 2.0f - 64000.0f;
  float p2 = p1 * p1 * ((float)dig_P6) / 32768.0f;
  p2 = p2 + p1 * ((float)dig_P5) * 2.0f;
  p2 = (p2 / 4.0f) + (((float)dig_P4) * 65536.0f);
  p1 = (((float)dig_P3) * p1 * p1 / 524288.0f + ((float)dig_P2) * p1) / 524288.0f;
  p1 = (1.0f + p1 / 32768.0f) * ((float)dig_P1);
  if (p1 == 0.0f) return false;
  float p = 1048576.0f - (float)adc_p;
  p = (p - (p2 / 4096.0f)) * 6250.0f / p1;
  p1 = ((float)dig_P9) * p * p / 2147483648.0f;
  p2 = p * ((float)dig_P8) / 32768.0f;
  p = p + (p1 + p2 + ((float)dig_P7)) / 16.0f;

  if (p < 30000.0f || p > 110000.0f) return false;   // 明显异常
  hvBmpPress = p;

  if (hvBmpP0 <= 0.0f) hvBmpP0 = p;
  // 国际标准大气近似：z = 44330 * (1 - (p/p0)^0.1903)
  const float ratio = p / hvBmpP0;
  hvBmpAlt = 44330.0f * (1.0f - powf(ratio, 0.190295f));
  hvBmpValid = true;
  hvBmpLastOkMs = millis();
  ++hvBmpSamples;
  return true;
}

void hvBaroUpdate() {
  if (!hvBmpPresent) return;
  const uint32_t now = millis();
  // 刚上电 100ms 内不读，等模块内部稳定
  if ((now - hvBmpStartMs) < 100) return;
  if ((now - hvBmpLastMs) < 100) return;   // 10Hz
  hvBmpLastMs = now;

  // 上一轮 forced 转换此时已完成，先读结果，再触发下一轮
  hvBmpReadMeas();
  hvBmpStartMeas();

  // 连续 3s 读不到有效气压 → 判失效（拔线/模块坏）
  if (hvBmpValid && (now - hvBmpLastOkMs) > 3000) hvBmpValid = false;
}

// ----------------------------------------------------------------------------
bool  hvBaroPresent() { return hvBmpPresent; }
bool  hvBaroValid()   { return hvBmpPresent && hvBmpValid; }
float hvBaroPressurePa() { return hvBmpPress; }
float hvBaroTempC()   { return hvBmpTemp; }
float hvBaroAltM()    { return hvBmpAlt; }
uint32_t hvBaroSamples() { return hvBmpSamples; }
uint8_t hvBaroAddr()  { return hvBmpAddr; }

void hvBaroSetReference() {
  if (hvBmpValid) {
    hvBmpP0 = hvBmpPress;
    hvBmpAlt = 0.0f;
    Serial.printf("BMP280: ref = %.1f Pa\n", hvBmpP0);
  }
}
