/**
 * @file hv_poshold.h
 * @brief 光流定点悬停（按高度自动启用）
 *
 * 设计要点（针对本机实际安装）：
 *   1) PMW3901 落地时镜头离地 5~10mm，图像是糊的；升到 80mm 以上后镜头到地面
 *      ≥90mm，进入 80mm~∞ 的合焦区 ⇒ **低空禁用、高空启用**，不是"必须改机架"。
 *   2) 高度门限带回差：>9cm 进入，<7cm 退出，避免在门限附近反复切。
 *   3) 光流速度先做轴向映射与陀螺补偿，再进卡尔曼；不合格的帧直接丢弃，
 *      绝不让脏数据进积分。
 *   4) 打杆即让位（纯手动）；松杆才锁定当前位置。
 *   5) 光流一断（>300ms）立即停止修正并释放锁定，退回"定高 + 航向保持"。
 *
 * 输出：横滚/俯仰的**修正角**（度），叠加到姿态期望上；不直接碰油门。
 */
#ifndef HV_POS_HOLD_H_
#define HV_POS_HOLD_H_

#include <Arduino.h>
#include "hv_config.h"

enum HvPosState : uint8_t {
  HV_POS_OFF    = 0,   // 未启用/未解锁
  HV_POS_WAIT   = 1,   // 高度不足或光流数据无效
  HV_POS_HOLD   = 2,   // 定点锁定中
  HV_POS_PILOT  = 3,   // 飞手打杆，暂时让位
  HV_POS_FAULT  = 4    // 光流断流
};

void    hvPosBegin();
void    hvPosSetEnabled(bool on);
bool    hvPosEnabled();
bool    hvPosActive();          // 正在输出修正
uint8_t hvPosState();

// 每个控制周期调用一次。
//   allow : 允许定点（一般 = 定高模式且已解锁）
// 输出修正角（度），无修正时为 0。
void hvPosStep(float dt, bool armed, bool allow, float z,
               float ax_g, float ay_g, float az_g,
               float gx_dps, float gy_dps,
               float stickRoll, float stickPitch,
               float *roll_corr_deg, float *pitch_corr_deg);

float hvPosVx();        // 前后速度（前为正）
float hvPosVy();        // 左右速度（右为正）
float hvPosX();         // 相对锁定点前后位移（前为正）
float hvPosY();         // 相对锁定点左右位移（右为正）
uint32_t hvPosSamples();
float hvPosFlowAgeMs();

// 光流轴向/符号（现场标定用，存 NVS，不必重编译）
// fwdSign 取 +1/-1；改完立刻生效。方向判定见 docs/04 §4.3。
bool  hvPosSetFlowAxis(bool swapXY, bool invX, bool invY, float fwdSign);
void  hvPosGetFlowAxis(bool *swapXY, bool *invX, bool *invY, float *fwdSign);

#endif // HV_POS_HOLD_H_
