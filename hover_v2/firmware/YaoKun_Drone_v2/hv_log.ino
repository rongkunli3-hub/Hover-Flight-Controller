/**
 * @file hv_log.ino
 * @brief 高频日志实现
 */

#include "hv_log.h"
#include "drone_types.h"

static HvLogRec hvLogBuf[kHvLogCapacity];
static uint16_t hvLogHead  = 0;   // 下一个写入位置
static uint16_t hvLogCountF = 0;   // 有效条数
static uint32_t hvLogTotalF = 0;
static uint32_t hvLogLastMs = 0;

void hvLogBegin() {
  hvLogReset();
  hvLogLastMs = 0;
}

void hvLogReset() {
  hvLogHead  = 0;
  hvLogCountF = 0;
  hvLogTotalF = 0;
}

static inline int16_t hvLogI16(float v, float scale) {
  if (!isFinitef(v)) return 0;
  const float x = v * scale;
  if (x > 32767.0f) return 32767;
  if (x < -32768.0f) return -32768;
  return (int16_t)lrintf(x);
}

void hvLogStep(float z, float vz, float zsp, float vzsp,
               float thr, float hover, float corr,
               float roll, float pitch, float yaw,
               uint16_t tof_mm, float acc_up, float vx, float vy,
               uint8_t mode, uint8_t state, bool tof_ok, bool alt_ok,
               bool landed, bool armed) {
#if !HV2_LOG_ENABLE
  (void)z; (void)vz; (void)zsp; (void)vzsp; (void)thr; (void)hover; (void)corr;
  (void)roll; (void)pitch; (void)yaw; (void)tof_mm; (void)acc_up; (void)vx; (void)vy;
  (void)mode; (void)state; (void)tof_ok; (void)alt_ok; (void)landed; (void)armed;
  return;
#else
  const uint32_t now = millis();
  if (hvLogLastMs != 0 && (now - hvLogLastMs) < kHvLogPeriodMs) return;
  hvLogLastMs = now;

  HvLogRec &r = hvLogBuf[hvLogHead];
  r.t10ms    = (uint16_t)((now / 10u) & 0xFFFFu);
  r.z_mm     = hvLogI16(z,    1000.0f);
  r.vz_mm    = hvLogI16(vz,   1000.0f);
  r.zsp_mm   = hvLogI16(zsp,  1000.0f);
  r.vzsp_mm  = hvLogI16(vzsp, 1000.0f);
  r.thr_pm   = hvLogI16(thr,  1000.0f);
  r.hover_pm = hvLogI16(hover,1000.0f);
  r.corr_pm  = hvLogI16(corr, 1000.0f);
  r.roll_d10 = hvLogI16(roll, 10.0f);
  r.pitch_d10= hvLogI16(pitch,10.0f);
  r.yaw_d10  = hvLogI16(yaw,  10.0f);
  r.tof_mm   = tof_mm;
  r.acc_cms2 = hvLogI16(acc_up, 100.0f);
  r.vx_mm    = hvLogI16(vx, 1000.0f);
  r.vy_mm    = hvLogI16(vy, 1000.0f);
  r.mode     = mode;
  r.state    = state;
  r.flags    = (uint8_t)((tof_ok ? 0x01 : 0) | (alt_ok ? 0x02 : 0) |
                         (landed ? 0x04 : 0) | (armed ? 0x08 : 0));

  hvLogHead = (uint16_t)((hvLogHead + 1) % kHvLogCapacity);
  if (hvLogCountF < kHvLogCapacity) ++hvLogCountF;
  ++hvLogTotalF;
#endif
}

uint16_t hvLogCount()    { return hvLogCountF; }
uint16_t hvLogCapacity() { return kHvLogCapacity; }
uint32_t hvLogTotal()    { return hvLogTotalF; }

const HvLogRec *hvLogAt(uint16_t i) {
  if (i >= hvLogCountF) return nullptr;
  // 环形缓冲：最旧的一条在 (head - count + capacity) % capacity
  uint16_t idx = (uint16_t)((hvLogHead + kHvLogCapacity - hvLogCountF + i) % kHvLogCapacity);
  return &hvLogBuf[idx];
}
