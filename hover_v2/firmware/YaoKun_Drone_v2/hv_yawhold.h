/**
 * @file hv_yawhold.h
 * @brief 航向保持（无光流阶段最重要的"防飘"手段之一）
 *
 * 为什么需要它：
 *   没有光流/外部定位时，水平位置**不可能**被锁住（没有绝对参考）。
 *   但"转着飘"会让漂移看起来更严重、也更难用手修正：
 *   机头慢慢转，飞手每次修正的方向都跟着变，越修越乱。
 *   把航向锁住以后，漂移方向固定，飞手只需要往一个方向轻推，操控负担小很多。
 *
 * 实现：摇杆回中时，用 AHRS 的偏航角做 P 控制（目标角 = 松杆瞬间的角度）。
 *   · 只用陀螺积分的偏航角，不依赖磁罗盘（磁罗盘默认关闭）；
 *   · 误差超过 reanchor 角度就重新锚定，绝不和飞机"对着干"；
 *   · 打杆时完全让位，松杆瞬间以当前角度为新目标。
 *
 * ⚠️ 首次使用必须做符号检查（见 docs/03 B4.5）：
 *   如果航向保持让机头越转越快，把 kHvYawHoldSign 改成 -1.0f。
 */
#ifndef HV_YAW_HOLD_H_
#define HV_YAW_HOLD_H_

#include <Arduino.h>
#include "hv_config.h"

void  hvYawHoldBegin();
void  hvYawHoldSetEnabled(bool on);
bool  hvYawHoldEnabled();
bool  hvYawHoldActive();

// 每个控制周期调用；返回应送给偏航角速率环的目标（度/秒）
float hvYawHoldUpdate(float stick, float max_rate_dps, float dt, bool armed);

float hvYawHoldErrorDeg();
float hvYawHoldTargetDeg();

#endif // HV_YAW_HOLD_H_
