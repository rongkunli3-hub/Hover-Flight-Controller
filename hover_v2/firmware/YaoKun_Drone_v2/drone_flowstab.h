#pragma once
#include <Arduino.h>

// ============================================================================
// 光流增稳 —— 2026-12-06
//
// 作用：用光流测到的水平速度，反向给 roll/pitch 一个小的角度修正，
//       让飞机“抗拒”水平漂移。它不记忆位置，所以不会积分漂移。
//
// 控制律：
//   roll_corr  = -kp * vx  （向右漂 → 往左压）
//   pitch_corr = -kp * vy  （向后漂 → 往前压）
//
// v2：FLOWSTAB_ACTUATE = 1 真正生效；新增自动配平（断电复位）。
// ============================================================================

enum FlowStabState : uint8_t {
  FST_ST_OFF     = 0,   // 未启用
  FST_ST_OK      = 1,   // 正常
  FST_ST_NO_FLOW = 2    // 光流/高度无效
};

void  flowstabBegin();
void  flowstabUpdate(float stickRoll, float stickPitch, float dt);  // 每个控制周期调用
void  flowstabSetEnabled(bool on);
void  flowstabPauseTrim(bool pause);    // 定点接管时暂停自动配平学习
bool  flowstabEnabled();
float flowstabRollDeg();                // 横滚修正（度，含配平）
float flowstabPitchDeg();               // 俯仰修正（度）
float flowstabTrimRoll();               // 自动配平量（度）
float flowstabTrimPitch();
uint8_t flowstabState();

float flowstabApplyRoll(float manual_deg);    // ACTUATE=1 时才真正叠加
float flowstabApplyPitch(float manual_deg);