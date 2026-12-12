/**
 * @file hv_lowalt.ino
 * @brief 低空漂移抑制实现
 *
 * 注意：所有静态变量带 hvLa 前缀 —— Arduino 会把所有 .ino 拼成一个编译单元，
 * 通用名（s_v 之类）会和其他模块冲突。
 */

#include "hv_lowalt.h"
#include "hv_config.h"
#include "drone_types.h"

static const float hvLaGacc = 9.80665f;

static bool  hvLaOn = (HV2_LOWALT_DAMP != 0);
static bool  hvLaActive = false;

static float hvLaVf = 0.0f;   // 前向速度估计
static float hvLaVr = 0.0f;   // 右向速度估计
static float hvLaG[3] = {0.0f, 0.0f, 1.0f};
static bool  hvLaGInit = false;

void hvLowAltBegin() {
  hvLaOn = (HV2_LOWALT_DAMP != 0);
  hvLaActive = false;
  hvLaVf = hvLaVr = 0.0f;
  hvLaGInit = false;
}

void hvLowAltSetEnabled(bool on) { hvLaOn = on; if (!on) hvLaActive = false; }
bool hvLowAltEnabled() { return hvLaOn; }
bool hvLowAltActive() { return hvLaOn && hvLaActive; }
float hvLowAltVx() { return hvLaVf; }
float hvLowAltVy() { return hvLaVr; }

void hvLowAltStep(float dt, bool armed, bool allow, float z,
                  float ax_g, float ay_g, float az_g,
                  float stickRoll, float stickPitch,
                  float *roll_corr_deg, float *pitch_corr_deg) {
  if (roll_corr_deg) *roll_corr_deg = 0.0f;
  if (pitch_corr_deg) *pitch_corr_deg = 0.0f;

  dt = clampf(dt, 0.0f, 0.05f);

  if (!hvLaOn || !armed) {
    hvLaActive = false;
    hvLaVf = hvLaVr = 0.0f;
    hvLaGInit = false;
    return;
  }

  // 重力低通（机体坐标，g）
  if (!hvLaGInit) {
    hvLaG[0] = ax_g; hvLaG[1] = ay_g; hvLaG[2] = az_g;
    hvLaGInit = true;
  } else {
    const float a = clampf(dt / 0.4f, 0.0f, 0.25f);
    hvLaG[0] += a * (ax_g - hvLaG[0]);
    hvLaG[1] += a * (ay_g - hvLaG[1]);
    hvLaG[2] += a * (az_g - hvLaG[2]);
  }
  const float af = (ax_g - hvLaG[0]) * hvLaGacc;
  const float ar = (ay_g - hvLaG[1]) * hvLaGacc;

  // 地面静止：清零，别把推油门时的振动积成速度
  if (z < 0.02f) {
    hvLaVf = hvLaVr = 0.0f;
    hvLaActive = false;
    return;
  }

  // 速度积分 + 泄漏
  hvLaVf += af * dt;
  hvLaVr += ar * dt;
  const float leak = clampf(dt / kHvLaLeakS, 0.0f, 0.5f);
  hvLaVf -= hvLaVf * leak;
  hvLaVr -= hvLaVr * leak;
  hvLaVf = clampf(hvLaVf, -kHvLaVelMax, kHvLaVelMax);
  hvLaVr = clampf(hvLaVr, -kHvLaVelMax, kHvLaVelMax);

  // 只在低空、允许、未打杆时工作；高度越高越弱（交给定点）
  const bool sticks_centered = (fabsf(stickRoll) < 0.10f) && (fabsf(stickPitch) < 0.10f);
  if (!allow || !sticks_centered || z >= kHvLaMaxZ) {
    hvLaActive = false;
    return;
  }

  const float fade = clampf((kHvLaMaxZ - z) / kHvLaMaxZ, 0.0f, 1.0f);
  if (fade < 0.1f) { hvLaActive = false; return; }

  hvLaActive = true;
  // 向前漂(vf>0) → 需要向后加速度 → 抬头(pitch 正)；向右漂 → 左倾(roll 负)
  const float ang_f =  kHvLaGain * hvLaVf * fade;
  const float ang_r = -kHvLaGain * hvLaVr * fade;

  if (pitch_corr_deg) *pitch_corr_deg = clampf(ang_f, -kHvLaAngMax, kHvLaAngMax);
  if (roll_corr_deg)  *roll_corr_deg  = clampf(ang_r, -kHvLaAngMax, kHvLaAngMax);
}
