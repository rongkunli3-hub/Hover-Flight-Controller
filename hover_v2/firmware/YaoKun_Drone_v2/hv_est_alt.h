/**
 * @file hv_est_alt.h
 * @brief 悬停定高 v2 —— 高度/垂直速度估计器（1 维卡尔曼，3 状态）
 *
 * 状态向量 x = [ z, vz, b ]
 *   z  : 离地高度（m，向上为正）
 *   vz : 垂直速度（m/s，向上为正）
 *   b  : 加速度计垂直方向零偏（m/s²），用来吸收安装误差与缓慢的传感器漂移
 *
 * 为什么不像旧版那样"位置低通 + 差分求速度"：
 *   位置低通（α=0.45@25Hz）等效 τ≈70ms，再差分得速度，相位滞后 120ms 以上。
 *   高度环靠这个速度做阻尼，滞后一大，增益就上不去 —— 于是表现为
 *   "要么软绵绵跟不住、要么一加增益就上下点头"，这正是旧版调不动的根因。
 *   加速度积分能给出几乎无滞后的速度，缺点是会漂；用 TOF 做观测修正即可
 *   把漂移按住。这就是"预测（加速度）+ 观测（TOF）"的卡尔曼结构。
 *
 * 单位与符号约定（与全工程一致）：
 *   · 高度、速度向上为正；油门增大 → 高度上升；
 *   · accUp 由主循环用姿态旋转后的比力算好再传进来（本模块不碰 IMU）。
 *
 * 调用顺序（每个控制周期 500Hz）：
 *   1) hvAltPredict(accUp, dt)      —— 每周期都调用
 *   2) hvAltUpdateTof(z, sigma, ms) —— 有新 TOF 帧时调用（由传感器层负责）
 *   3) 读 hvAltZ() / hvAltVz()
 */
#ifndef HV_EST_ALT_H_
#define HV_EST_ALT_H_

#include <Arduino.h>
#include "hv_config.h"

enum HvAltStatus : uint8_t {
  HV_ALT_INIT     = 0,   // 还没有有效观测
  HV_ALT_OK       = 1,   // 观测新鲜，估计可信
  HV_ALT_TOF_LOST = 2,   // TOF 断流，惯性保持中（速度可短时使用）
  HV_ALT_FAULT    = 3    // 连续被新息门限拒绝 / 数值异常
};

bool  hvAltBegin();
void  hvAltReset(float z0 = 0.0f, float vz0 = 0.0f);
void  hvAltAbort();

void  hvAltPredict(float accUpMps2, float dt);
bool  hvAltUpdateTof(float zMeasM, float sigmaM, uint32_t nowMs);
void  hvAltUpdateBaro(float zMeasM);
void  hvAltGroundLock();          // 地面静止：把 z 拉回 0、vz 拉回 0

bool  hvAltFresh();               // TOF 是否新鲜
bool  hvAltValid();               // 估计值是否可用于闭环
float hvAltZ();
float hvAltVz();
float hvAltBias();
float hvAltAccUp();
uint32_t hvAltTofAgeMs();
uint8_t hvAltStatus();
uint16_t hvAltRejectCount();

#endif // HV_EST_ALT_H_
