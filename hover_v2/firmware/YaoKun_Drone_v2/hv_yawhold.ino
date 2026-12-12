/**
 * @file hv_yawhold.ino
 * @brief 航向保持实现（单环 P：偏航角误差 → 目标角速度）
 *
 * 为什么不用磁罗盘：
 *   磁罗盘倒装、离电机近，满油时可能跳 10~30°；用它直接做航向保持会把跳变
 *   灌进控制。这里只用 AHRS 的偏航角（陀螺积分），短时间（1~2 分钟）足够稳；
 *   磁罗盘只在 P6 阶段做"慢修正"，不参与这里的快速环。
 */

#include "hv_yawhold.h"
#include "hv_config.h"
#include "drone_types.h"

extern float g_yaw_deg;

static bool  hvYhOn     = (HV2_YAW_HOLD != 0);
static bool  hvYhActive = false;
static float hvYhTarget = 0.0f;
static float hvYhErr    = 0.0f;

static inline float hvYhWrap180(float a) {
  while (a > 180.0f)  a -= 360.0f;
  while (a < -180.0f) a += 360.0f;
  return a;
}

void hvYawHoldBegin() {
  hvYhOn     = (HV2_YAW_HOLD != 0);
  hvYhActive = false;
  hvYhTarget = g_yaw_deg;
  hvYhErr    = 0.0f;
}

void hvYawHoldSetEnabled(bool on) { hvYhOn = on; if (!on) hvYhActive = false; }
bool hvYawHoldEnabled() { return hvYhOn; }
bool hvYawHoldActive()  { return hvYhOn && hvYhActive; }
float hvYawHoldErrorDeg() { return hvYhErr; }
float hvYawHoldTargetDeg() { return hvYhTarget; }

float hvYawHoldUpdate(float stick, float max_rate_dps, float dt, bool armed) {
  (void)dt;

  // 未解锁 / 关闭：完全透传（保持旧行为）
  if (!armed || !hvYhOn) {
    hvYhActive = false;
    hvYhErr = 0.0f;
    return stick * max_rate_dps;
  }

  // 打杆：让位，并把目标角持续更新为当前角（松手瞬间即锁定）
  if (fabsf(stick) > kHvYawStickDead) {
    hvYhActive = false;
    hvYhTarget = g_yaw_deg;
    hvYhErr = 0.0f;
    return stick * max_rate_dps;
  }

  if (!hvYhActive) {
    hvYhActive = true;
    hvYhTarget = g_yaw_deg;
  }

  hvYhErr = hvYhWrap180(hvYhTarget - g_yaw_deg);

  // 误差太大（被外力转了 / 陀螺漂了）：重新锚定，不和飞机硬顶
  if (fabsf(hvYhErr) > kHvYawReanchorDeg) {
    hvYhTarget = g_yaw_deg;
    hvYhErr = 0.0f;
    return 0.0f;
  }

  float rate = kHvYawHoldSign * kHvYawHoldKp * hvYhErr;
  const float lim = fminf(kHvYawHoldMaxDps, max_rate_dps * 0.4f);
  return clampf(rate, -lim, lim);
}
