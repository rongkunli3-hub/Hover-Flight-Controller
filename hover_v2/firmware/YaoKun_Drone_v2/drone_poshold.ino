/**
 * @file drone_poshold.ino
 * @brief 光流定点保持 —— 2026-12-07
 *
 * 参考乐鑫 ESP-Drone：
 *   components/core/crazyflie/modules/src/position_controller_pid.c
 *     位置 P 1.9 (m/s)/m → 速度 PID（Kp 25 / Ki 1.0）→ 姿态角（原版限幅 20°）
 *   components/core/crazyflie/modules/src/planner.c
 *     起飞时把目标 x/y 设成当前位置，只升 z
 *
 * 本机适配：
 *   · 光流速度积分得到相对位置 x/y（机体坐标：x 右、y 后）
 *   · 只在“定高 / 一键起飞 + 摇杆回中 + 光流有效”时接管横滚/俯仰
 *   · 角度限幅收到 8°，积分限幅 3°，先求稳再求快
 *   · 光流无效时输出 0，不猜、不积分
 *   · 偏航累计超过 25° 自动重锚（避免机体坐标旋转后位置算错）
 */

#include "drone_poshold.h"
#include "drone_types.h"
#include "drone_flow.h"
#include "drone_alt.h"
#include "drone_tof.h"
#include "drone_log.h"

// ---------- 可调参数（量级参考 ESP-Drone position_controller_pid.c） ----------
static const float kPhPPos           = 1.9f;    // 位置 P：(m/s)/m
static const float kPhPVel           = 15.0f;   // 速度 P：度/(m/s)
static const float kPhIVel           = 1.0f;    // 速度 I：度/(m/s·s)
static const float kPhIMaxDeg        = 3.0f;    // 积分限幅（度）
static const float kPhVelCmdMax      = 0.50f;   // 位置环输出的速度指令限幅（m/s）
static const float kPhAngMaxDeg      = 8.0f;    // 定点修正总限幅（度）
static const float kPhPosDeadM       = 0.02f;   // 位置死区（m）
static const float kPhVelDeadMps     = 0.02f;   // 速度死区（m/s）
static const float kPhStickDead      = 0.15f;   // 摇杆回中判定
static const float kPhYawReanchorDeg = 25.0f;   // 偏航超过此角度重锚
static const float kPhMaxPosM        = 5.0f;    // 位置估计防跑飞限幅
static const float kPhMaxIntDt       = 0.05f;   // 积分 dt 上限

static bool     ph_on    = false;
static bool     ph_hold  = false;
static float    ph_x     = 0.0f;
static float    ph_y     = 0.0f;
static float    ph_hx    = 0.0f;
static float    ph_hy    = 0.0f;
static float    ph_vx    = 0.0f;
static float    ph_vy    = 0.0f;
static float    ph_roll  = 0.0f;
static float    ph_pitch = 0.0f;
static float    ph_ir    = 0.0f;
static float    ph_ip    = 0.0f;
static float    ph_yaw0  = 0.0f;
static float    ph_ramp  = 0.0f;   // 接管软启动：1 秒内从 0 升到 1
static uint8_t  ph_state = PH_ST_OFF;
static uint32_t ph_dbgMs = 0;

static void phClearOutputs() {
  ph_roll = 0.0f;
  ph_pitch = 0.0f;
  ph_ir = 0.0f;
  ph_ip = 0.0f;
}

static void phResetCore() {
  ph_hold = false;
  ph_x = ph_y = 0.0f;
  ph_hx = ph_hy = 0.0f;
  ph_vx = ph_vy = 0.0f;
  phClearOutputs();
  ph_yaw0 = g_yaw_deg;
  ph_ramp = 0.0f;
  ph_state = PH_ST_OFF;
}

void posholdBegin() {
  ph_on = false;
  phResetCore();
}

void posholdReset() {
  phResetCore();
  if (ph_on) ph_state = PH_ST_NO_FLOW;
}

void posholdSetEnabled(bool on) {
  if (on == ph_on) return;
  ph_on = on;
  if (!on) {
    phResetCore();
    return;
  }
  // 新一次起飞/定高：从当前位置重新记 0 点
  ph_x = ph_y = 0.0f;
  ph_hx = ph_hy = 0.0f;
  ph_hold = false;
  phClearOutputs();
  ph_yaw0 = g_yaw_deg;
  ph_ramp = 0.0f;
  ph_state = PH_ST_NO_FLOW;
  dlogf("PH enable");
}

bool posholdEnabled() { return ph_on; }
bool posholdActive()  { return ph_on && (ph_state == PH_ST_OK); }

float posholdRollDeg()  { return ph_roll; }
float posholdPitchDeg() { return ph_pitch; }
float posholdX()        { return ph_x; }
float posholdY()        { return ph_y; }
float posholdVx()       { return ph_vx; }
float posholdVy()       { return ph_vy; }
uint8_t posholdState()  { return ph_state; }

void posholdUpdate(float stickRoll, float stickPitch, float dt) {
  if (!ph_on) {
    phClearOutputs();
    ph_state = PH_ST_OFF;
    return;
  }

  // 光流/高度无效：不积分、不输出，保留原来的锁定点
  if (!flowVelValid()) {
    ph_vx = ph_vy = 0.0f;
    phClearOutputs();
    ph_state = PH_ST_NO_FLOW;
    return;
  }

  ph_vx = flowVxMps();
  ph_vy = flowVyMps();

  // ---- 位置积分（极小速度按 0 处理，避免原地积噪声） ----
  const float vx = (fabsf(ph_vx) < kPhVelDeadMps) ? 0.0f : ph_vx;
  const float vy = (fabsf(ph_vy) < kPhVelDeadMps) ? 0.0f : ph_vy;
  const float dtc = clampf(dt, 0.0f, kPhMaxIntDt);
  ph_x = clampf(ph_x + vx * dtc, -kPhMaxPosM, kPhMaxPosM);
  ph_y = clampf(ph_y + vy * dtc, -kPhMaxPosM, kPhMaxPosM);

  // ---- 偏航转太多：重锚，避免机体坐标和地面坐标对不上 ----
  if (fabsf(g_yaw_deg - ph_yaw0) > kPhYawReanchorDeg) {
    ph_yaw0 = g_yaw_deg;
    ph_hx = ph_x;
    ph_hy = ph_y;
  }

  // ---- 打杆时完全让位，松杆瞬间锁定当前位置 ----
  const bool centered = (fabsf(stickRoll) < kPhStickDead) && (fabsf(stickPitch) < kPhStickDead);
  if (!centered) {
    ph_hold = false;
    phClearOutputs();
    ph_state = PH_ST_MANUAL;
    return;
  }

  if (!ph_hold) {
    ph_hx = ph_x;
    ph_hy = ph_y;
    ph_hold = true;
    ph_ir = ph_ip = 0.0f;
  }

  // ---- 位置 P → 速度指令 ----
  float ex = ph_x - ph_hx;
  float ey = ph_y - ph_hy;
  if (fabsf(ex) < kPhPosDeadM) ex = 0.0f;
  if (fabsf(ey) < kPhPosDeadM) ey = 0.0f;

  const float vcx = clampf(-kPhPPos * ex, -kPhVelCmdMax, kPhVelCmdMax);
  const float vcy = clampf(-kPhPPos * ey, -kPhVelCmdMax, kPhVelCmdMax);

  // ---- 速度 PI → 姿态角 ----
  const float evx = vcx - vx;
  const float evy = vcy - vy;

  float outr = kPhPVel * evx + ph_ir;
  float outp = kPhPVel * evy + ph_ip;

  const bool sat_r = (outr >  kPhAngMaxDeg) || (outr < -kPhAngMaxDeg);
  const bool sat_p = (outp >  kPhAngMaxDeg) || (outp < -kPhAngMaxDeg);
  if (!sat_r) {
    ph_ir = clampf(ph_ir + kPhIVel * evx * dtc, -kPhIMaxDeg, kPhIMaxDeg);
    outr = kPhPVel * evx + ph_ir;
  }
  if (!sat_p) {
    ph_ip = clampf(ph_ip + kPhIVel * evy * dtc, -kPhIMaxDeg, kPhIMaxDeg);
    outp = kPhPVel * evy + ph_ip;
  }

  // 软启动：刚接管的 1 秒内修正量线性放开，避免突然压 8°
  if (ph_ramp < 1.0f) ph_ramp = fminf(1.0f, ph_ramp + dtc);
  ph_roll  = clampf(outr * ph_ramp, -kPhAngMaxDeg, kPhAngMaxDeg);
  ph_pitch = clampf(outp * ph_ramp, -kPhAngMaxDeg, kPhAngMaxDeg);
  ph_state = PH_ST_OK;

  if ((millis() - ph_dbgMs) >= 1000) {
    ph_dbgMs = millis();
    dlogf("PH st=%u a=%.2f x=%.2f y=%.2f vx=%.2f vy=%.2f vc=%.2f/%.2f r=%.1f p=%.1f",
          ph_state, ph_ramp, ph_x, ph_y, ph_vx, ph_vy, vcx, vcy, ph_roll, ph_pitch);
  }
}
