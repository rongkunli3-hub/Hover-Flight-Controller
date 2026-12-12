#pragma once
#include <Arduino.h>

// ============================================================================
// 光流定点保持 —— 2026-12-07
//
// 参考乐鑫 ESP-Drone 的串级结构：
//   position_controller_pid.c：位置 P → 速度 PID → 姿态角
//   位置 P = 1.9 (m/s)/m，速度 PID = Kp 25 / Ki 1.0（原版角度限幅 20°）
//   planner.c：起飞时目标 x/y 取当前位置，只升 z
//
// 本机适配：
//   · 光流速度积分得到相对位置 x/y（机体坐标：x 右、y 后）
//   · 只在“定高 / 一键起飞 + 摇杆回中 + 光流有效”时接管横滚/俯仰
//   · 角度限幅收到 8°，积分限幅 3°，先求稳再求快
//   · 光流无效时输出 0，不猜、不积分
//   · 偏航累计超过 25° 自动重锚，避免机体坐标旋转后位置算错
// ============================================================================

enum PosHoldState : uint8_t {
  PH_ST_OFF     = 0,   // 未启用
  PH_ST_OK      = 1,   // 正在定点
  PH_ST_NO_FLOW = 2,   // 光流/高度无效
  PH_ST_MANUAL  = 3    // 正在打杆，定点让位
};

void  posholdBegin();
void  posholdReset();                              // 清位置估计和锁定点
void  posholdSetEnabled(bool on);
bool  posholdEnabled();
bool  posholdActive();                             // 当前是否真正在定点

void  posholdUpdate(float stickRoll, float stickPitch, float dt);

float posholdRollDeg();                            // 定点横滚修正（度）
float posholdPitchDeg();                           // 定点俯仰修正（度）
float posholdX();
float posholdY();
float posholdVx();
float posholdVy();
uint8_t posholdState();
