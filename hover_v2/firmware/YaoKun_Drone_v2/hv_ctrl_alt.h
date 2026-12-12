/**
 * @file hv_ctrl_alt.h
 * @brief 悬停定高 v2 —— 高度控制状态机（串级：高度 P → 速度 PID → 油门）
 *
 * 与旧版 drone_althold.ino 的区别（每一条都是旧版实测暴露出来的问题）：
 *   1) 旧版速度环的输入是"位置低通后差分"，滞后 120ms+；
 *      v2 用卡尔曼估计出的 vz，滞后 ~20ms，阻尼才真正起作用。
 *   2) 旧版基准油门锁死在"进入那一刻"，电池掉压后整机缓慢下沉，
 *      积分只能补 ±0.12；v2 加了电池电压前馈 + 更宽的积分，能自己找回来。
 *   3) 旧版没有"打杆 = 改目标高度"的语义，只能靠开/关定高切换，
 *      操作上很别扭；v2 里 W/S 直接给目标垂直速度，松手即锁定当前高度。
 *   4) 旧版进/退条件散落在主循环，状态不可见；v2 所有状态从 telemetry 可见。
 *   5) 旧版没有落地检测，落到地上还保持 0.5 油门会把电机烧了。
 *
 * 本模块只做"油门"这一件事，姿态/混控仍由主循环负责。
 */
#ifndef HV_CTRL_ALT_H_
#define HV_CTRL_ALT_H_

#include <Arduino.h>
#include "hv_config.h"

enum HvMode : uint8_t {
  HV_MODE_MANUAL = 0,     // 手动油门（旧行为）
  HV_MODE_ALT    = 1,     // 定高悬停
  HV_MODE_TAKEOFF= 2      // 一键起飞（自动转定高）
};

enum HvAltState : uint8_t {
  HV_ST_OFF      = 0,     // 未启用
  HV_ST_ENGAGED  = 1,     // 定高正常
  HV_ST_NO_ALT   = 2,     // 高度不可用，已退回手动（带斜坡）
  HV_ST_TILT     = 3,     // 倾角超限
  HV_ST_LOW_THR  = 4,     // 进入时油门过低
  HV_ST_LANDED   = 5,     // 落地检测触发
  HV_ST_TAKEOFF  = 6,     // 起飞斜坡中
  HV_ST_ABORT    = 7      // 起飞超时/中止
};

struct HvCtrlIn {
  float dt;            // s
  float manual_thr;    // 手动油门 0~1（网页/摇杆）
  float vz_stick;      // -1(下降) ~ +1(爬升)
  float z;             // 估计高度 m
  float vz;            // 估计垂直速度 m/s
  bool  alt_ok;        // 高度估计可用
  bool  armed;
  float tilt_deg;      // max(|roll|,|pitch|)
  float vbatt;         // 电池电压 V（无效传 NAN）
  bool  auto_engage;   // 自动进入定高的请求（跳过"手动油门低于 kHvEngageMinThr"的检查）
};

struct HvCtrlOut {
  float   throttle;    // 最终油门
  bool    owns_thr;    // true = 本模块接管油门
  uint8_t state;       // HvAltState
};

void      hvCtrlBegin();
void      hvCtrlForceManual();
bool      hvCtrlRequestMode(HvMode m);      // 请求切换（条件不满足时保持原状态）
HvMode    hvCtrlMode();
uint8_t   hvCtrlState();
HvCtrlOut hvCtrlStep(const HvCtrlIn &in);

void      hvCtrlSetTargetZ(float z);
float     hvCtrlTargetZ();
float     hvCtrlHover();       // 当前悬停基准油门（含电池补偿前）
float     hvCtrlThrottle();    // 最近一次输出
float     hvCtrlVzSp();        // 最近一次目标垂直速度
float     hvCtrlCorr();        // 最近一次修正量（P+I）
bool      hvCtrlLandDetected();
void      hvCtrlClearLandDetected();
uint32_t  hvCtrlUptimeMs();    // 进入定高后的时间
bool      hvCtrlAutoSuppressed();  // 用户手动退出定高后为 true（本次飞行不再自动进入）

// 目标垂直速度输入（网页 W/S 键，-1 下降 ~ +1 爬升）。
// 从 WebSocket 异步任务写入、控制循环读取，用 volatile + 单次 32 位写保证原子性。
void      hvSetVzStick(float v);
float     hvGetVzStick();

// 链路失效：WebSocket 全断时不再"立刻停桨"，改为转定高缓降。
// 没有可用高度估计时由调用方退回旧的"立即上锁"行为。
void      hvCtrlLinkLost();
void      hvCtrlLinkOk();
bool      hvCtrlLinkIsLost();
float     hvCtrlLinkFailVzCmd();

#endif // HV_CTRL_ALT_H_
