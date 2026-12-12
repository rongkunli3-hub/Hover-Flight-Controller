/**
 * @file hv_lowalt.h
 * @brief 低空（<150mm）起飞漂移抑制：只用 IMU 的横向速度阻尼
 *
 * 适用场景：刚离地、光流尚未生效（<90mm）时，飞机往一个方向漂。
 *
 * 原理：
 *   1) 用加速度计（扣掉重力低通）积分出机体横向速度 v；
 *   2) 速度带泄漏（τ=1.2s），防止零偏积分跑飞；
 *   3) 修正角 = -K·v，并按高度淡出（到 150mm 归零，交给定点）；
 *   4) 打杆立即让位。
 *
 * 能力边界：
 *   没有绝对位置参考，**不可能把位置锁死**；它只是让 1~2 秒的上升过程
 *   更接近垂直，把横向漂移从 10~20cm 压到几厘米。
 *   持续往一个方向漂（每次都同向）通常是机械/配平问题，见 docs/03 B7。
 */
#ifndef HV_LOWALT_H_
#define HV_LOWALT_H_

#include <Arduino.h>
#include "hv_config.h"

void  hvLowAltBegin();
void  hvLowAltSetEnabled(bool on);
bool  hvLowAltEnabled();
bool  hvLowAltActive();

void  hvLowAltStep(float dt, bool armed, bool allow, float z,
                   float ax_g, float ay_g, float az_g,
                   float stickRoll, float stickPitch,
                   float *roll_corr_deg, float *pitch_corr_deg);

float hvLowAltVx();   // 估计的前向速度（m/s）
float hvLowAltVy();   // 估计的右向速度（m/s）

#endif // HV_LOWALT_H_
