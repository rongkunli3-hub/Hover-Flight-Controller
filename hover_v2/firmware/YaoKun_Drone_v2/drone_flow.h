#pragma once
#include <Arduino.h>

// ============================================================================
// PMW3901 光流（只读）—— 2026-12-06
//
// 硬件：板载光流座，SPI  SCK=GPIO38  MISO=GPIO21  MOSI=GPIO18  CS=GPIO17
// 有效距离：约 8cm ~ 数米（地面 5~10mm 时读不到是正常的）
//
// 本阶段只读：不做速度换算、不接控制。
// ============================================================================

bool flowBegin();        // 初始化（失败返回 false，不影响飞行）
void flowUpdate();       // 主循环调用，内部 10ms 限速
bool flowPresent();      // 初始化是否成功
bool flowOk();           // 最近一次读取是否有效
int16_t flowDx();        // 最近一帧 X 位移（counts，右为正，具体方向以实测为准）
int16_t flowDy();        // 最近一帧 Y 位移
uint8_t flowSqual();     // 表面质量：>20 好，<10 纹理不足/太暗
uint32_t flowSamples();  // 累计有效帧数
bool  flowVelValid();    // 速度是否有效（需要高度有效）
// 取走"自上次调用以来"累积的像素位移（供 v2 定点模块自己算速度）。
// dt 是距上次取走的毫秒数；超过 150ms 无新帧会丢弃并返回 false。
bool  flowTakeAccum(int32_t *dx, int32_t *dy, uint16_t *dt_ms, uint8_t *squal);
float flowVxMps();       // 光流速度 X（右为正，m/s）
float flowVyMps();       // 光流速度 Y（后为正，m/s）