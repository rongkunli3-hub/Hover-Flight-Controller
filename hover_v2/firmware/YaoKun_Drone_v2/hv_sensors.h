/**
 * @file hv_sensors.h
 * @brief 悬停 v2 传感器层：TOF 倾斜补偿 / 地面零点自动标定 / 加速度投影
 *
 * 这一层解决三个"旧版没做、但直接影响定高精度"的小问题：
 *
 *   1) 倾斜补偿
 *      VL53L1X 测的是"沿光轴的距离"。机身倾斜 θ 时，它读到的是 d，
 *      真实离地高度是 d·cosθ。悬停时倾角 8° → 误差 1%（3cm 高度差 3mm，
 *      可忽略）；但打杆爬升/刹车瞬间倾角能到 20° → 误差 6%，这时就不能忽略了。
 *
 *   2) 地面零点
 *      TOF 装在机身上，静止放在桌上读到的是 50~70mm（结构安装高度），
 *      不是 0。旧版直接把原始距离当高度，所以"定高 30cm"其实是 30cm+结构高度，
 *      而且一键起飞用"地面读数+40mm"判离地，换个机架就失效。
 *      v2 在未解锁、静止时自动取 40 帧均值作为零点，掉电不丢（存 NVS）。
 *
 *   3) 垂直加速度投影
 *      加速度计读的是机体三轴比力，要投影到世界垂直方向才能积分成速度。
 *      公式用与姿态解算完全一致的欧拉角约定，避免符号错误：
 *        f_up = -sinθ·ax + sinφcosθ·ay + cosφcosθ·az
 *        a_up = (f_up - 1) · 9.80665
 *      （静止时 f_up ≡ 1，加速度为 0，可直接用台架验证）
 */
#ifndef HV_SENSORS_H_
#define HV_SENSORS_H_

#include <Arduino.h>
#include "hv_config.h"

bool  hvSensorsBegin();
void  hvSensorsUpdate();          // 主循环调用；有新 TOF 帧时喂给估计器
void  hvSensorsSetArmed(bool armed);

bool  hvTofUsable();              // 最近一帧 TOF 是否可用（已做倾斜/量程判定）
float hvTofZM();                  // 倾斜补偿 + 扣零点后的离地高度（m）
float hvTofRawM();                 // 倾斜补偿后、未扣零点的距离（m）
float hvTofSigmaM();              // 本次观测的建议标准差（m）
uint8_t hvTofQuality();           // 0~100，给界面/日志用

float hvGroundOffsetM();
bool  hvGroundCalibrated();
void  hvGroundCalReset();         // 强制重新标定
void  hvGroundSet(float meters);  // 手工设置地面零点（尺量镜头到地面）
bool  hvTofNearGround();          // TOF 处于 40mm 盲区（已贴地）

// 纯函数：把机体比力投影成世界垂直加速度（m/s²，向上为正，已扣 1g）
float hvAccUpMps2(float ax, float ay, float az, float roll_deg, float pitch_deg);

#endif // HV_SENSORS_H_
