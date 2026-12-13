/**
 * @file hv_poshold.ino
 * @brief 光流定点实现：速度卡尔曼 + 位置积分 + 位置/速度串级
 *
 * 坐标系：**机体系**（x 前、y 右）。航向保持已经把机头锁住，
 * 机体系≈世界系，避免再做 yaw 旋转（少一处符号风险）。
 *
 * 数据流：
 *   flowTakeAccum() → 轴向映射 → 陀螺补偿 → v_meas → 卡尔曼
 *   加速度（扣重力）→ 预测 → 卡尔曼
 *   卡尔曼速度 → 积分位置 → 位置 P → 速度 P → 倾角修正
 */

#include "hv_poshold.h"
#include "hv_config.h"
#include "drone_types.h"
#include "drone_flow.h"
#include <Preferences.h>

static const float hvPsGacc = 9.80665f;
static const float hvPsDeg = 57.29578f;

// ============================================================================
// 状态
// ============================================================================
static bool    hvPsOn = (HV2_POS_ENABLE != 0);
static uint8_t hvPsState = HV_POS_OFF;

static float hvPsPosF = 0.0f, hvPsPosR = 0.0f;   // 相对锁定点：前 / 右
static float hvPsHoldF = 0.0f, hvPsHoldR = 0.0f;

// 每轴 [v, b]
static float hvPsVf = 0.0f, hvPsBf = 0.0f;
static float hvPsVr = 0.0f, hvPsBr = 0.0f;
static float hvPsPf[2][2] = {{0.04f, 0.0f}, {0.0f, 0.01f}};
static float hvPsPr[2][2] = {{0.04f, 0.0f}, {0.0f, 0.01f}};

// 重力低通（机体坐标，g）
static float hvPsG[3] = {0.0f, 0.0f, 1.0f};
static bool  hvPsGInit = false;
static float hvPsAccF = 0.0f, hvPsAccR = 0.0f;   // 线性加速度 m/s²

// 光流
static uint32_t hvPsSamples = 0;
static uint32_t hvPsLastFlowMs = 0;   // 上次"可用观测"
static uint32_t hvPsLastFrameMs = 0;  // 上次收到任何运动帧（含低质量）
static uint32_t hvPsFlowOkSince = 0;
static uint8_t  hvPsLastSqual = 0;
static bool     hvPsHoldSet = false;

// 松杆制动（2026-12-13）：记住"上一拍是否在飞手让位"，用于松杆后立即接管并制动，
// 而不是先等 200ms 数据稳定（那段时间不输出修正，飞机会继续惯性滑）。
static bool     hvPsWasPilot = false;

// 位置环积分状态（单位：m·s，即 ∫位置误差 dt）与输出低通状态
static float hvPsIntF = 0.0f, hvPsIntR = 0.0f;
static float hvPsFiltF = 0.0f, hvPsFiltR = 0.0f;

// 光流轴向（可运行时改，存 NVS）
static bool  hvPsSwap = kHvFlowSwapXY;
static bool  hvPsInvX = kHvFlowInvX;
static bool  hvPsInvY = kHvFlowInvY;
static float hvPsFwd  = kHvFlowFwdSign;

static void hvPsLoadAxis() {
  Preferences p;
  if (!p.begin("hv2", true)) return;
  hvPsSwap = p.getBool("f_swap", kHvFlowSwapXY);
  hvPsInvX = p.getBool("f_ix", kHvFlowInvX);
  hvPsInvY = p.getBool("f_iy", kHvFlowInvY);
  hvPsFwd  = p.getFloat("f_fwd", kHvFlowFwdSign);
  p.end();
}
static void hvPsSaveAxis() {
  Preferences p;
  if (!p.begin("hv2", false)) return;
  p.putBool("f_swap", hvPsSwap);
  p.putBool("f_ix", hvPsInvX);
  p.putBool("f_iy", hvPsInvY);
  p.putFloat("f_fwd", hvPsFwd);
  p.end();
}

bool hvPosSetFlowAxis(bool swapXY, bool invX, bool invY, float fwdSign) {
  hvPsSwap = swapXY;
  hvPsInvX = invX;
  hvPsInvY = invY;
  hvPsFwd  = (fwdSign < 0.0f) ? -1.0f : 1.0f;
  hvPsSaveAxis();
  Serial.printf("FLOW axis swap=%d ix=%d iy=%d fwd=%.0f\n", hvPsSwap, hvPsInvX, hvPsInvY, hvPsFwd);
  return true;
}

void hvPosGetFlowAxis(bool *swapXY, bool *invX, bool *invY, float *fwdSign) {
  if (swapXY) *swapXY = hvPsSwap;
  if (invX) *invX = hvPsInvX;
  if (invY) *invY = hvPsInvY;
  if (fwdSign) *fwdSign = hvPsFwd;
}

// ============================================================================
// 一维卡尔曼（v, b）
// ============================================================================
static void kfPredict(float *v, float *b, float P[2][2], float a, float dt) {
  const float v0 = *v, b0 = *b;
  *v = v0 + (a - b0) * dt;
  *v = clampf(*v, -2.0f, 2.0f);
  *b = clampf(b0, -1.0f, 1.0f);

  // F = [[1, -dt], [0, 1]]
  const float p00 = P[0][0], p01 = P[0][1], p11 = P[1][1];
  P[0][0] = p00 - dt * (p01 + p01) + dt * dt * p11;
  P[0][1] = p01 - dt * p11;
  P[1][0] = P[0][1];
  P[1][1] = p11;

  P[0][0] += kHvFlowQv * dt;
  P[1][1] += kHvFlowQb * dt;
}

static void kfUpdate(float *v, float *b, float P[2][2], float meas, float r) {
  const float S = P[0][0] + r;
  if (S <= 1e-9f) return;
  const float k0 = P[0][0] / S;
  const float k1 = P[0][1] / S;
  const float innov = meas - *v;
  *v += k0 * innov;
  *b += k1 * innov;
  *v = clampf(*v, -2.0f, 2.0f);
  *b = clampf(*b, -1.0f, 1.0f);

  const float p00 = P[0][0], p01 = P[0][1], p11 = P[1][1];
  P[0][0] = (1.0f - k0) * p00;
  P[0][1] = (1.0f - k0) * p01;
  P[1][0] = P[0][1];
  P[1][1] = p11 - k1 * p01;
}

// ============================================================================
// 生命周期
// ============================================================================
void hvPosBegin() {
  hvPsOn = (HV2_POS_ENABLE != 0);
  hvPsState = HV_POS_OFF;
  hvPsPosF = hvPsPosR = 0.0f;
  hvPsHoldF = hvPsHoldR = 0.0f;
  hvPsVf = hvPsVr = hvPsBf = hvPsBr = 0.0f;
  hvPsPf[0][0] = hvPsPr[0][0] = 0.04f;
  hvPsPf[0][1] = hvPsPf[1][0] = 0.0f;
  hvPsPr[0][1] = hvPsPr[1][0] = 0.0f;
  hvPsPf[1][1] = hvPsPr[1][1] = 0.01f;
  hvPsGInit = false;
  hvPsSamples = 0;
  hvPsLastFlowMs = 0;
  hvPsLastFrameMs = 0;
  hvPsFlowOkSince = 0;
  hvPsLastSqual = 0;
  hvPsHoldSet = false;
  hvPsWasPilot = false;
  hvPsIntF = hvPsIntR = 0.0f;
  hvPsFiltF = hvPsFiltR = 0.0f;
}

void hvPosSetEnabled(bool on) {
  hvPsOn = on;
  if (!on) {
    hvPsState = HV_POS_OFF;
    hvPsHoldSet = false;     // 重开时必须重新锁定当前位置，不能沿用旧锁定点
    hvPsWasPilot = false;
    hvPsIntF = hvPsIntR = 0.0f;
    hvPsFiltF = hvPsFiltR = 0.0f;
    hvPsVf = hvPsVr = 0.0f;
  }
}
bool hvPosEnabled() { return hvPsOn; }
bool hvPosActive()  { return hvPsOn && hvPsState == HV_POS_HOLD; }
uint8_t hvPosState() { return hvPsState; }
float hvPosVx() { return hvPsVf; }
float hvPosVy() { return hvPsVr; }
float hvPosX()  { return hvPsPosF; }
float hvPosY()  { return hvPsPosR; }
uint32_t hvPosSamples() { return hvPsSamples; }
float hvPosFlowAgeMs() {
  if (hvPsLastFlowMs == 0) return 1e6f;
  return (float)(millis() - hvPsLastFlowMs);
}

// ============================================================================
// 主步进
// ============================================================================
void hvPosStep(float dt, bool armed, bool allow, float z,
               float ax_g, float ay_g, float az_g,
               float gx_dps, float gy_dps,
               float stickRoll, float stickPitch,
               float *roll_corr_deg, float *pitch_corr_deg) {
  if (roll_corr_deg)  *roll_corr_deg  = 0.0f;
  if (pitch_corr_deg) *pitch_corr_deg = 0.0f;

  dt = clampf(dt, 0.0f, 0.05f);
  if (!hvPsOn) {
    hvPsState = HV_POS_OFF;
    hvPsHoldSet = false;
    hvPsWasPilot = false;
    hvPsIntF = hvPsIntR = 0.0f;
    hvPsFiltF = hvPsFiltR = 0.0f;
    hvPsPosF = hvPsPosR = 0.0f;
    // ⚠️ 不 return：关掉定点（POSHOLD,0）时仍要跑速度估计，
    //    否则网页 pvx/pvy 恒 0，台架上根本没法标 FLOWAXIS 方向。
    //    控制段由下面的 `if (!armed || !hvPsOn) return;` 挡住。
  }

  // 未解锁：**仍然跑速度估计**（台架拆桨标定 FLOWAXIS 时要看 pvx/pvy），
  // 但不接管、不积分位置、不输出修正。
  if (!armed) {
    hvPsState = HV_POS_OFF;
    hvPsHoldSet = false;
    hvPsWasPilot = false;
    hvPsIntF = hvPsIntR = 0.0f;
    hvPsFiltF = hvPsFiltR = 0.0f;
    hvPsPosF = hvPsPosR = 0.0f;
  }

  // ---------------------------------------------------------------
  // 1) 重力低通（0.5s）→ 线性加速度（机体系）
  // ---------------------------------------------------------------
  if (!hvPsGInit) {
    hvPsG[0] = ax_g; hvPsG[1] = ay_g; hvPsG[2] = az_g;
    hvPsGInit = true;
  } else {
    const float a = clampf(dt / 0.5f, 0.0f, 0.2f);
    hvPsG[0] += a * (ax_g - hvPsG[0]);
    hvPsG[1] += a * (ay_g - hvPsG[1]);
    hvPsG[2] += a * (az_g - hvPsG[2]);
  }
  hvPsAccF = (ax_g - hvPsG[0]) * hvPsGacc;
  hvPsAccR = (ay_g - hvPsG[1]) * hvPsGacc;

  // ---------------------------------------------------------------
  // 2) 卡尔曼预测
  // ---------------------------------------------------------------
  kfPredict(&hvPsVf, &hvPsBf, hvPsPf, hvPsAccF, dt);
  kfPredict(&hvPsVr, &hvPsBr, hvPsPr, hvPsAccR, dt);

  // ---------------------------------------------------------------
  // 3) 取光流累积量 → 速度观测
  // ---------------------------------------------------------------
  const bool z_est_ok = (z >= kHvFlowEstMinZ) && (z <= kHvFlowVzMax);  // 仅供参考/估计

  // 没离地（z 无效）又没解锁：光流不出观测，卡尔曼只剩预测会慢慢漂。
  // 台架上这种情况会让 pvx/pvy 显示成奇怪的数，直接清零更诚实。
  if (!armed && !z_est_ok) {
    hvPsVf = hvPsVr = 0.0f;
    hvPsBf = hvPsBr = 0.0f;
    hvPsGInit = false;
    return;
  }
  const bool z_ok     = (z >= kHvFlowMinZ)    && (z <= kHvFlowVzMax);  // 允许接管控制
  int32_t dx = 0, dy = 0;
  uint16_t dtms = 0;
  uint8_t squal = 0;
  bool got = false;

  if (flowPresent()) {
    got = flowTakeAccum(&dx, &dy, &dtms, &squal);
  }

  if (got) {
    hvPsLastFrameMs = millis();
    hvPsLastSqual = squal;
    const float dts = (float)dtms * 0.001f;
    bool ok = z_est_ok && (squal >= kHvFlowMinSqual) && (dts >= 0.008f) && (dts <= 0.12f);

    // 轴向映射
    float px = (float)dx;
    float py = (float)dy;
    if (hvPsSwap) { const float t = px; px = py; py = t; }
    if (hvPsInvX) px = -px;
    if (hvPsInvY) py = -py;

    // 陀螺补偿：转动也会产生像移（与高度无关，纯角度）
    if (kHvFlowGyroComp) {
      const float rad_s = (float)M_PI / 180.0f;
      px += kHvFlowGyroSign * (gy_dps * rad_s) * dts / kHvFlowRadPerPix;
      py -= kHvFlowGyroSign * (gx_dps * rad_s) * dts / kHvFlowRadPerPix;
    }

    // 像素 → 速度（机体系：前 / 右）
    const float vR = px * kHvFlowRadPerPix * z / dts;
    const float vF = hvPsFwd * py * kHvFlowRadPerPix * z / dts;

    if (ok && fabsf(vF) < kHvFlowVelMax && fabsf(vR) < kHvFlowVelMax) {
      const float r = kHvFlowSigma * kHvFlowSigma;
      kfUpdate(&hvPsVf, &hvPsBf, hvPsPf, vF, r);
      kfUpdate(&hvPsVr, &hvPsBr, hvPsPr, vR, r);
      hvPsLastFlowMs = millis();
      if (hvPsFlowOkSince == 0) hvPsFlowOkSince = millis();
      ++hvPsSamples;
    } else {
      if (hvPsFlowOkSince != 0 && (millis() - hvPsFlowOkSince) > 200) hvPsFlowOkSince = 0;
    }
  }

  // PMW3901 只有"检测到运动"才置位数据帧：完全静止时可能长时间没有新帧。
  // 若按"无帧=断流"处理，悬停最稳的时候反而会丢定点。
  // 处理：静止 60ms 以上、且最近质量正常、距上次真实帧 <2s → 喂一个零速观测。
  float age = hvPosFlowAgeMs();
  if (!got && flowPresent() && z_est_ok &&
      hvPsLastSqual >= kHvFlowMinSqual &&
      hvPsLastFrameMs != 0 && (millis() - hvPsLastFrameMs) < 2000 &&
      age > 60.0f) {
    const float r0 = 0.25f;   // 零速观测权重低一些，真动起来帧会立刻回来
    kfUpdate(&hvPsVf, &hvPsBf, hvPsPf, 0.0f, r0);
    kfUpdate(&hvPsVr, &hvPsBr, hvPsPr, 0.0f, r0);
    hvPsLastFlowMs = millis();
    if (hvPsFlowOkSince == 0) hvPsFlowOkSince = millis();
    age = 0.0f;
  } else if (!got && age > 300.0f) {
    hvPsFlowOkSince = 0;
  }

  const bool flow_ok = (hvPsFlowOkSince != 0) && (age < 300.0f);

  // ---------------------------------------------------------------
  // 4) 位置积分（只在光流有效时积，避免加速度二次积分跑飞）
  // ---------------------------------------------------------------
  if (flow_ok && z_ok) {
    hvPsPosF = clampf(hvPsPosF + hvPsVf * dt, -6.0f, 6.0f);
    hvPsPosR = clampf(hvPsPosR + hvPsVr * dt, -6.0f, 6.0f);
  }

  // ---------------------------------------------------------------
  // 5) 状态机（以下只在解锁后才走）
  // ---------------------------------------------------------------
  if (!armed || !hvPsOn) return;

  if (!allow) {
    hvPsState = HV_POS_WAIT;
    hvPsHoldSet = false;
    hvPsWasPilot = false;
    hvPsIntF = hvPsIntR = 0.0f;
    hvPsFiltF = hvPsFiltR = 0.0f;
    return;
  }

  if (!flow_ok) {
    hvPsState = (hvPsLastFlowMs != 0) ? HV_POS_FAULT : HV_POS_WAIT;
    hvPsHoldSet = false;
    hvPsWasPilot = false;
    hvPsIntF = hvPsIntR = 0.0f;
    hvPsFiltF = hvPsFiltR = 0.0f;
    return;
  }

  // 高度门限（HOLD 时用更低的退出门限，形成回差）
  const float z_gate = (hvPsState == HV_POS_HOLD) ? kHvPosExitZ : kHvPosEnterZ;
  if (z < z_gate || z > kHvPosMaxZ) {
    hvPsState = HV_POS_WAIT;
    hvPsHoldSet = false;
    hvPsWasPilot = false;
    hvPsIntF = hvPsIntR = 0.0f;
    hvPsFiltF = hvPsFiltR = 0.0f;
    return;
  }

  // 打杆：让位（不输出修正）。记录"刚才在让位"，松杆后立即接管制动。
  if (fabsf(stickRoll) > kHvStickDead || fabsf(stickPitch) > kHvStickDead) {
    hvPsState = HV_POS_PILOT;
    hvPsHoldSet = false;
    hvPsWasPilot = true;
    hvPsIntF = hvPsIntR = 0.0f;   // 让位期间清积分，避免松杆后突然一拉
    hvPsFiltF = hvPsFiltR = 0.0f;
    return;
  }

  // 接管：正常需数据稳定 200ms；但"松杆回归"要立刻接管并制动，
  // 否则这 200ms 内不输出修正，飞机会继续惯性滑行（用户反馈"松杆仍往原方向飞"）。
  if (!hvPsHoldSet) {
    const bool from_pilot = hvPsWasPilot;
    if (!from_pilot && (millis() - hvPsFlowOkSince) < 200) {
      hvPsState = HV_POS_WAIT;
      return;
    }
    hvPsHoldF = hvPsPosF;   // 就地锁定：停在松手时的位置，不回原点
    hvPsHoldR = hvPsPosR;
    hvPsHoldSet = true;
    hvPsWasPilot = false;
    hvPsIntF = hvPsIntR = 0.0f;
    hvPsFiltF = hvPsFiltR = 0.0f;
  }

  hvPsState = HV_POS_HOLD;

  // ---------------------------------------------------------------
  // 6) 位置 P + I → 速度指令 → 倾角
  // ---------------------------------------------------------------
  float eF = hvPsPosF - hvPsHoldF;
  float eR = hvPsPosR - hvPsHoldR;
  if (fabsf(eF) < kHvPosDead) eF = 0.0f;
  if (fabsf(eR) < kHvPosDead) eR = 0.0f;

  // 位置积分：仅在小误差区积分（积分分离），严格限幅。
  // ⚠️ 积分是"消除慢飘"的手段，但最容易把光流噪声积进去——故限幅收紧、大误差时停积。
  const float intLim = kHvPosIMax / kHvPosKi;
  if (fabsf(eF) <= kHvPosIZone) hvPsIntF = clampf(hvPsIntF + eF * dt, -intLim, intLim);
  if (fabsf(eR) <= kHvPosIZone) hvPsIntR = clampf(hvPsIntR + eR * dt, -intLim, intLim);

  const float vcmdF = clampf(-(kHvPosKp * eF + kHvPosKi * hvPsIntF), -kHvPosVmax, kHvPosVmax);
  const float vcmdR = clampf(-(kHvPosKp * eR + kHvPosKi * hvPsIntR), -kHvPosVmax, kHvPosVmax);

  const float evF = vcmdF - hvPsVf;
  const float evR = vcmdR - hvPsVr;

  // 前向误差 → 俯仰（低头加速），右向误差 → 横滚（右倾加速）
  const float pitch_corr_raw = -(atanf(kHvPosKv * evF / hvPsGacc) * hvPsDeg);
  const float roll_corr_raw  =  (atanf(kHvPosKv * evR / hvPsGacc) * hvPsDeg);

  // 一阶低通：压掉"每帧光流更新→期望角跳变"的高频抖动（tau 越大越平滑、越迟钝）。
  const float a = clampf(dt / kHvPosCorrTau, 0.0f, 1.0f);
  hvPsFiltF += a * (pitch_corr_raw - hvPsFiltF);
  hvPsFiltR += a * (roll_corr_raw  - hvPsFiltR);

  if (roll_corr_deg)  *roll_corr_deg  = clampf(hvPsFiltR, -kHvPosAngMax, kHvPosAngMax);
  if (pitch_corr_deg) *pitch_corr_deg = clampf(hvPsFiltF, -kHvPosAngMax, kHvPosAngMax);
}
