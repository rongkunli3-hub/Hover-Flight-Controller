#pragma once
#include <Arduino.h>

// ============================================================================
// 一键起飞 —— 2026-12-07
//
// 流程：
//   1. 油门慢升（0.25/秒），用原始 ToF 判离地
//   2. 离地瞬间用“离地油门-0.05”作定高基准，0.15m/s 爬升
//   3. 到 30cm 转高度 P 环，超过 80cm 强制下降
//
// 目的：不用手动找油门/高度，起飞后立刻进入稳定悬停。
// 必须先进 ARM，再点"起飞"。
// ============================================================================

enum TakeoffState : uint8_t {
  TK_ST_IDLE  = 0,
  TK_ST_RAMP  = 1,
  TK_ST_UP    = 2,
  TK_ST_HOLD  = 3
};

void takeoffBegin();
void takeoffRequest();          // 触发一键起飞
void takeoffCancel();
bool takeoffActive();
void takeoffUpdate(float dt, float *throttle_io);
uint8_t takeoffState();