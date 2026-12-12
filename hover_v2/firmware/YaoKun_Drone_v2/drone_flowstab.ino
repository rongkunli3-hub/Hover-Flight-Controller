/**
 * @file drone_flowstab.ino
 * @brief 光流增稳 + 自动配平 —— 2026-12-06 v2
 *
 * 控制律：
 *   修正 = -kp × 速度  +  自动配平量
 *   配平量在“摇杆回中 + 速度不大”时缓慢学习，用来抵消固定偏移
 *   （重心偏、电机座略歪这类机械偏差）。
 *
 * 配平量只在本次上电内有效，断电复位。
 */

#include "drone_flowstab.h"
#include "drone_types.h"
#include "drone_flow.h"
#include "drone_alt.h"
#include "drone_tof.h"
#include "drone_log.h"

// 0 = 只计算不输出；1 = 真正叠加到 roll/pitch
#define FLOWSTAB_ACTUATE 1

static const float kGain      = 15.0f;   // 度 / (m/s)
static const float kMaxDeg    = 10.0f;   // 修正量总限幅
static const float kDeadMps   = 0.02f;   // 速度死区
static const float kTrimGain  = 1.5f;    // 配平学习速度：度/(m/s·s)
static const float kTrimMax   = 5.0f;    // 配平量限幅
static const float kStickDead = 0.15f;   // 摇杆回中判定
static const float kTrimVelGate = 0.50f; // 速度超过此值时不学习
static const float kStickFull   = 0.60f;  // 摇杆超过此比例时增稳完全让位给手动

static bool    fs_on    = false;
static bool    fs_trimPause = false;   // true = 暂停自动配平学习（定点接管时）
static float   fs_roll  = 0.0f;
static float   fs_pitch = 0.0f;
static float   fs_trimR = 0.0f;   // 横滚自动配平（度）
static float   fs_trimP = 0.0f;   // 俯仰自动配平（度）
static uint32_t fs_dbgMs = 0;
static uint8_t fs_state = FST_ST_OFF;

void flowstabBegin() {
  fs_on = true;    // 默认开启：离地后自动生效，不需要按键
  fs_roll = 0.0f;
  fs_pitch = 0.0f;
  fs_trimR = 0.0f;
  fs_trimP = 0.0f;
  fs_state = FST_ST_OFF;
}

void flowstabSetEnabled(bool on) {
  fs_on = on;
  if (!on) {
    fs_roll = 0.0f;
    fs_pitch = 0.0f;
    fs_state = FST_ST_OFF;
  }
}

bool flowstabEnabled() { return fs_on; }

void flowstabPauseTrim(bool pause) { fs_trimPause = pause; }

void flowstabUpdate(float stickRoll, float stickPitch, float dt) {
  if (!fs_on) {
    fs_roll = 0.0f;
    fs_pitch = 0.0f;
    fs_state = FST_ST_OFF;
    return;
  }
  if (!flowVelValid()) {
    fs_roll = 0.0f;
    fs_pitch = 0.0f;
    fs_state = FST_ST_NO_FLOW;
    return;
  }

  float vx = flowVxMps();
  float vy = flowVyMps();

  // ---- 自动配平：只在摇杆回中、速度不大时慢慢学 ----
  const bool centered = (fabsf(stickRoll) < kStickDead) && (fabsf(stickPitch) < kStickDead);
  const bool slowEnough = (fabsf(vx) < kTrimVelGate) && (fabsf(vy) < kTrimVelGate);
  if (centered && slowEnough && !fs_trimPause && dt > 0.0f) {
    fs_trimR = clampf(fs_trimR - kTrimGain * vx * dt, -kTrimMax, kTrimMax);
    fs_trimP = clampf(fs_trimP - kTrimGain * vy * dt, -kTrimMax, kTrimMax);
  }

  if (fabsf(vx) < kDeadMps) vx = 0.0f;
  if (fabsf(vy) < kDeadMps) vy = 0.0f;

  // 打杆时让位：摇杆越大，增稳越弱；满杆时完全不干预，保证手动操控手感
  const float stickMag = fmaxf(fabsf(stickRoll), fabsf(stickPitch));
  const float auth = 1.0f - clampf(stickMag / kStickFull, 0.0f, 1.0f);

  // 向右漂(vx>0) → 往左压(roll<0)；向后漂(vy>0) → 往前压(pitch<0)
  fs_roll  = clampf(auth * (-kGain * vx + fs_trimR), -kMaxDeg, kMaxDeg);
  fs_pitch = clampf(auth * (-kGain * vy + fs_trimP), -kMaxDeg, kMaxDeg);
  fs_state = FST_ST_OK;

  if ((millis() - fs_dbgMs) >= 1000) {
    fs_dbgMs = millis();
    dlogf("FST on=%d st=%u vx=%.2f vy=%.2f roll=%.1f pitch=%.1f trim=%+.1f/%+.1f a=%.2f z=%.2f tof=%d",
                  fs_on ? 1 : 0, fs_state, vx, vy, fs_roll, fs_pitch,
          fs_trimR, fs_trimP, auth, altPosM(), tofValid() ? 1 : 0);
  }
}

float flowstabRollDeg()   { return fs_roll; }
float flowstabPitchDeg()  { return fs_pitch; }
float flowstabTrimRoll()  { return fs_trimR; }
float flowstabTrimPitch() { return fs_trimP; }
uint8_t flowstabState()   { return fs_state; }

float flowstabApplyRoll(float manual_deg) {
#if FLOWSTAB_ACTUATE
  if (fs_on && fs_state == FST_ST_OK) return manual_deg + fs_roll;
#endif
  return manual_deg;
}

float flowstabApplyPitch(float manual_deg) {
#if FLOWSTAB_ACTUATE
  if (fs_on && fs_state == FST_ST_OK) return manual_deg + fs_pitch;
#endif
  return manual_deg;
}