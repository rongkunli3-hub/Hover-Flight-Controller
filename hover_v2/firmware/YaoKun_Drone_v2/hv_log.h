/**
 * @file hv_log.h
 * @brief 悬停 v2 高频日志（50Hz 环形缓冲，CSV 导出）
 *
 * 为什么必须做这件事（这是 v1 最大的工程缺陷）：
 *   v1 用 dlogf 每秒打一行文本，最多存 150 行 —— 悬停振荡频率是 1~3Hz，
 *   1Hz 采样在数学上根本看不到振荡周期，调参只能靠"感觉"。
 *   定高要靠数据调：阶跃响应、超调、稳态误差、积分饱和，都得有 50Hz 曲线。
 *
 * 数据格式：每条 24 字节压缩记录（int16 定点），2000 条 ≈ 40 秒 @50Hz，
 * 直接通过 http://<ip>/log.csv 下载，用 tools/plot_hover_log.py 画图。
 */
#ifndef HV_LOG_H_
#define HV_LOG_H_

#include <Arduino.h>
#include "hv_config.h"

struct HvLogRec {
  uint16_t t10ms;      // 开机后 10ms 计数（655s 回绕）
  int16_t  z_mm;       // 估计高度
  int16_t  vz_mm;      // 估计垂直速度 mm/s
  int16_t  zsp_mm;     // 目标高度
  int16_t  vzsp_mm;    // 目标垂直速度 mm/s
  int16_t  thr_pm;     // 输出油门 ×1000
  int16_t  hover_pm;   // 悬停基准 ×1000
  int16_t  corr_pm;    // 修正量 ×1000
  int16_t  roll_d10;   // 姿态 ×10
  int16_t  pitch_d10;
  int16_t  yaw_d10;
  uint16_t tof_mm;     // 原始滤波距离
  int16_t  acc_cms2;   // 垂直加速度 cm/s²
  int16_t  vx_mm;      // 光流速度 mm/s（无光流为 0）
  int16_t  vy_mm;
  uint8_t  mode;       // HvMode
  uint8_t  state;      // HvAltState
  uint8_t  flags;      // bit0 tof_ok, bit1 alt_ok, bit2 landed, bit3 armed
};

void     hvLogBegin();
void     hvLogReset();
void     hvLogStep(float z, float vz, float zsp, float vzsp,
                   float thr, float hover, float corr,
                   float roll, float pitch, float yaw,
                   uint16_t tof_mm, float acc_up, float vx, float vy,
                   uint8_t mode, uint8_t state, bool tof_ok, bool alt_ok,
                   bool landed, bool armed);
uint16_t hvLogCount();               // 当前有效条数（<= capacity）
uint16_t hvLogCapacity();
const HvLogRec *hvLogAt(uint16_t i); // i=0 是最旧
uint32_t hvLogTotal();               // 累计写入（判断是否已回绕）

#endif // HV_LOG_H_
