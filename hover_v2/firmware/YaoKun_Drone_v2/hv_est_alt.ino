/**
 * @file hv_est_alt.ino
 * @brief 高度/垂直速度卡尔曼估计器实现
 *
 * 结构说明（为什么这样写而不是上完整矩阵库）：
 *   3×3 对称矩阵，状态转移是常数矩阵，手写 F·P·Fᵀ 只有 27 次乘法，
 *   500Hz 下开销可以忽略，也避免引入额外库、编译体积和不确定性。
 *   所有数组都是 static，不动态分配，不会碎片化堆。
 */

#include "hv_est_alt.h"
#include "hv_config.h"
#include "drone_types.h"   // clampf / isFinitef

// ============================================================================
// 内部状态
// ============================================================================
static float    hvKfX[3]  = {0.0f, 0.0f, 0.0f};   // z, vz, bias
static float    hvKfP[3][3] = {{0}};              // 协方差
static bool     hvKfInit = false;

static uint32_t hvEsLastTofMs = 0;
static uint32_t hvEsTofFrames  = 0;
static uint8_t  hvEsStatus      = HV_ALT_INIT;
static uint16_t hvEsRejects     = 0;
static float    hvEsAccUp      = 0.0f;

// 观测与过程噪声（启动时换算成方差）
static float hvEsRTof  = 0.0f;
static float hvEsRBaro = 0.0f;

// ----------------------------------------------------------------------------
// 工具：3×3 对称矩阵置零 / 初始化协方差
// ----------------------------------------------------------------------------
static void hvKfInitCov() {
  for (uint8_t i = 0; i < 3; ++i)
    for (uint8_t j = 0; j < 3; ++j) hvKfP[i][j] = 0.0f;

  // 初始不确定性：高度 ±0.3m、速度 ±0.3m/s、零偏 ±0.5m/s²
  hvKfP[0][0] = 0.09f;
  hvKfP[1][1] = 0.09f;
  hvKfP[2][2] = 0.25f;
}

// ----------------------------------------------------------------------------
// 初始化 / 复位
// ----------------------------------------------------------------------------
bool hvAltBegin() {
  hvEsRTof  = kHvTofSigma * kHvTofSigma;
  hvEsRBaro = kHvBaroSigma * kHvBaroSigma;

  hvKfX[0] = hvKfX[1] = hvKfX[2] = 0.0f;
  hvKfInitCov();
  hvKfInit = false;
  hvEsLastTofMs = 0;
  hvEsTofFrames  = 0;
  hvEsStatus      = HV_ALT_INIT;
  hvEsRejects     = 0;
  hvEsAccUp      = 0.0f;
  return true;
}

void hvAltReset(float z0, float vz0) {
  hvKfX[0] = clampf(z0, -0.5f, 5.0f);
  hvKfX[1] = clampf(vz0, -2.0f, 2.0f);
  hvKfX[2] = 0.0f;
  hvKfInitCov();
  hvKfInit = true;
  hvEsRejects = 0;
  hvEsStatus  = HV_ALT_OK;
}

void hvAltAbort() {
  hvKfInit  = false;
  hvKfX[0]  = hvKfX[1] = hvKfX[2] = 0.0f;
  hvKfInitCov();
  hvEsStatus = HV_ALT_INIT;
  hvEsRejects = 0;
}

// ----------------------------------------------------------------------------
// 预测：x = F x + B u，P = F P Fᵀ + Q
//   F = [1 dt -0.5dt²; 0 1 -dt; 0 0 1]
//   u = accUp（比力投影，已扣 1g），零偏在 F 里直接扣掉
// ----------------------------------------------------------------------------
void hvAltPredict(float accUpMps2, float dt) {
  if (!isFinitef(accUpMps2) || !isFinitef(dt)) return;
  if (dt <= 0.0f || dt > 0.1f) return;   // dt 异常（调试暂停/卡顿）不推进

  hvEsAccUp = accUpMps2;

  const float a = accUpMps2 - hvKfX[2];   // 扣掉零偏后的真实垂直加速度

  // --- 状态传播 ---
  hvKfX[0] += hvKfX[1] * dt + 0.5f * a * dt * dt;
  hvKfX[1] += a * dt;
  // hvKfX[2] 不变（随机游走）

  if (!hvKfInit) return;   // 还没被观测校正过，只做积分，不传播协方差

  // --- F·P ---
  const float dt2 = 0.5f * dt * dt;
  float FP[3][3];
  for (uint8_t j = 0; j < 3; ++j) {
    FP[0][j] = hvKfP[0][j] + dt * hvKfP[1][j] - dt2 * hvKfP[2][j];
    FP[1][j] = hvKfP[1][j] - dt  * hvKfP[2][j];
    FP[2][j] = hvKfP[2][j];
  }
  // --- (F·P)·Fᵀ ---
  for (uint8_t i = 0; i < 3; ++i) {
    hvKfP[i][0] = FP[i][0] + dt * FP[i][1] - dt2 * FP[i][2];
    hvKfP[i][1] = FP[i][1] - dt  * FP[i][2];
    hvKfP[i][2] = FP[i][2];
  }

  // --- +Q（连续噪声按 dt 离散化）---
  hvKfP[0][0] += kHvQPos  * dt;
  hvKfP[1][1] += kHvQVel  * dt;
  hvKfP[2][2] += kHvQBias * dt;

  // 数值兜底：协方差出现非有限值直接判故障
  if (!isFinitef(hvKfP[0][0]) || !isFinitef(hvKfP[1][1]) || !isFinitef(hvKfP[2][2])) {
    hvEsStatus = HV_ALT_FAULT;
    hvAltAbort();
    hvEsStatus = HV_ALT_FAULT;
    return;
  }
}

// ----------------------------------------------------------------------------
// 标量观测更新（H = [1 0 0]）：K = P·Hᵀ / (H·P·Hᵀ + R)
// ----------------------------------------------------------------------------
static void hvKfUpdateZ(float zMeas, float rVar) {
  const float S = hvKfP[0][0] + rVar;
  if (S <= 1e-9f) return;
  const float k0 = hvKfP[0][0] / S;
  const float k1 = hvKfP[1][0] / S;
  const float k2 = hvKfP[2][0] / S;

  const float innov = zMeas - hvKfX[0];
  hvKfX[0] += k0 * innov;
  hvKfX[1] += k1 * innov;
  hvKfX[2] += k2 * innov;

  // P = (I - K H) P ；先存第一行再更新，避免用到已改写的元素
  const float p00 = hvKfP[0][0], p01 = hvKfP[0][1], p02 = hvKfP[0][2];
  for (uint8_t j = 0; j < 3; ++j) {
    hvKfP[0][j] -= k0 * (j == 0 ? p00 : (j == 1 ? p01 : p02));
    hvKfP[1][j] -= k1 * (j == 0 ? p00 : (j == 1 ? p01 : p02));
    hvKfP[2][j] -= k2 * (j == 0 ? p00 : (j == 1 ? p01 : p02));
  }
  // 对称化，抵消浮点误差
  hvKfP[0][1] = hvKfP[1][0] = 0.5f * (hvKfP[0][1] + hvKfP[1][0]);
  hvKfP[0][2] = hvKfP[2][0] = 0.5f * (hvKfP[0][2] + hvKfP[2][0]);
  hvKfP[1][2] = hvKfP[2][1] = 0.5f * (hvKfP[1][2] + hvKfP[2][1]);
}

// ----------------------------------------------------------------------------
// TOF 观测
// ----------------------------------------------------------------------------
bool hvAltUpdateTof(float zMeasM, float sigmaM, uint32_t nowMs) {
  if (!isFinitef(zMeasM) || !isFinitef(sigmaM) || sigmaM <= 0.0f) return false;

  const float r = sigmaM * sigmaM;

  // 第一帧：直接对齐，避免从 0 慢慢爬上来（会误判"高度突降"）
  if (!hvKfInit) {
    hvKfX[0] = clampf(zMeasM, -0.5f, 5.0f);
    hvKfX[1] = 0.0f;
    hvKfX[2] = 0.0f;
    hvKfInitCov();
    hvKfInit = true;
    hvEsLastTofMs = nowMs;
    ++hvEsTofFrames;
    hvEsStatus = HV_ALT_OK;
    return true;
  }

  // 新息门限：突跳多半是地面反射/遮挡，单帧不信
  const float innov = zMeasM - hvKfX[0];
  const float gate = kHvTofGateM + 3.0f * sqrtf(r);
  if (fabsf(innov) > gate) {
    if (hvEsRejects < 1000) ++hvEsRejects;
    if (hvEsRejects >= kHvTofGateN) hvEsStatus = HV_ALT_FAULT;
    return false;
  }
  hvEsRejects = 0;

  hvKfUpdateZ(zMeasM, r);
  hvEsLastTofMs = nowMs;
  ++hvEsTofFrames;
  hvEsStatus = HV_ALT_OK;

  // 物理约束：离地高度不能是负数（穿地），也不能一步跳到天上
  if (hvKfX[0] < -0.05f) hvKfX[0] = -0.05f;
  if (hvKfX[0] > 4.0f)   hvKfX[0] = 4.0f;
  if (hvKfX[1] >  3.0f)  hvKfX[1] = 3.0f;
  if (hvKfX[1] < -3.0f)  hvKfX[1] = -3.0f;
  return true;
}

// ----------------------------------------------------------------------------
// 气压计观测：只做慢修正（R 很大），并且要求已经由 TOF 建立基准
// ----------------------------------------------------------------------------
void hvAltUpdateBaro(float zMeasM) {
  if (!hvKfInit) return;
  if (!isFinitef(zMeasM)) return;
  if (hvEsStatus == HV_ALT_FAULT) return;
  // 只在 TOF 新鲜时融合，否则气压单独漂会污染高度
  if (!hvAltFresh()) return;
  hvKfUpdateZ(zMeasM, hvEsRBaro);
}

// ----------------------------------------------------------------------------
// 地面锁定：未解锁、静止、TOF 有效时调用
//   把 z 强拉回 0、vz 拉回 0，同时给协方差一个很小的值，
//   让"起飞瞬间"的估计既不滞后也不误判。
// ----------------------------------------------------------------------------
void hvAltGroundLock() {
  if (!hvKfInit) return;
  hvKfUpdateZ(0.0f, 0.0004f);    // σ = 2cm
  const float vz_gain = 0.15f;
  hvKfX[1] *= (1.0f - vz_gain);
  if (fabsf(hvKfX[1]) < 0.01f) hvKfX[1] = 0.0f;
}

// ----------------------------------------------------------------------------
// 查询
// ----------------------------------------------------------------------------
bool hvAltFresh() {
  if (hvEsLastTofMs == 0) return false;
  return (millis() - hvEsLastTofMs) <= kHvTofStaleMs;
}

bool hvAltValid() {
  if (!hvKfInit) return false;
  if (hvEsStatus == HV_ALT_FAULT) return false;
  return hvAltFresh();
}

float hvAltZ()    { return hvKfX[0]; }
float hvAltVz()   { return hvKfX[1]; }
float hvAltBias() { return hvKfX[2]; }
float hvAltAccUp(){ return hvEsAccUp; }

uint32_t hvAltTofAgeMs() {
  if (hvEsLastTofMs == 0) return 0xFFFFFFFFu;
  return millis() - hvEsLastTofMs;
}

uint8_t hvAltStatus() {
  // 断流状态在查询时实时判定，保证界面看到的和控制器用的一致
  if (hvEsStatus == HV_ALT_FAULT) return HV_ALT_FAULT;
  if (!hvKfInit) return HV_ALT_INIT;
  if (!hvAltFresh()) return HV_ALT_TOF_LOST;
  return hvEsStatus;
}

uint16_t hvAltRejectCount() { return hvEsRejects; }
