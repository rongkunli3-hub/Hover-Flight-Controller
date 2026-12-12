/**
 * @file drone_takeoff.ino
 * @brief 一键起飞 —— 2026-12-07 v2（闭环慢速起飞）
 *
 * v2 修复：旧版用 0.8/秒 的开环油门斜坡，等高度估计确认离地时油门已经冲到 0.8+，
 *          定高把 0.89 当成基准 → 一路爬到 2 米。
 * 新版：
 *   1. 油门以 0.25/秒 慢升，最高 0.55；
 *   2. 用原始 ToF（不是滞后的高度估计）判断“比地面高 4cm”即离地；
 *   3. 离地瞬间把定高基准设为“离地油门 - 0.05”，并以 0.15m/s 爬升；
 *   4. 到 30cm 后改用高度 P 环（目标 30cm），漂高会主动下降；
 *   5. 超过 80cm 强制下降，防止再次飞丢。
 */

#include "drone_takeoff.h"
#include "drone_types.h"
#include "config.h"
#include "drone_alt.h"
#include "drone_tof.h"
#include "drone_althold.h"
#include "drone_log.h"

static const float kRampUp      = 0.25f;   // 找离地油门的斜坡：油门/秒
static const float kThrCap      = 0.55f;   // 找离地时的油门上限
static const float kBaseBackoff = 0.05f;   // 离地油门 - 这个值 = 定高基准
static const float kTargetZ     = 0.30f;   // 目标高度（m）
static const float kClimbVz     = 0.15f;   // 离地后目标爬升速度（m/s）
static const float kHoldKpZ     = 1.20f;   // 高度 P：m/s per m
static const float kHoldVzMax   = 0.15f;   // 高度环输出限幅（m/s）
static const uint32_t kMaxMs    = 8000;    // 总超时

extern bool g_armed;

static uint8_t  tk_st        = TK_ST_IDLE;
static float    tk_ramp      = 0.0f;
static uint32_t tk_t0        = 0;
static uint16_t tk_ground_mm = 60;         // 起飞前地面 ToF 读数

void takeoffBegin() {
  tk_st = TK_ST_IDLE;
  tk_ramp = 0.0f;
  tk_ground_mm = 60;
}

void takeoffRequest() {
  if (!g_armed) { dlogf("TK reject: not armed"); return; }
  if (tk_st != TK_ST_IDLE) return;
  if (!tofValid()) { dlogf("TK reject: no TOF"); return; }

  tk_ramp = 0.0f;
  tk_t0 = millis();
  tk_ground_mm = tofFilteredMm();
  tk_st = TK_ST_RAMP;
  dlogf("TK start ground=%umm", (unsigned)tk_ground_mm);
}

void takeoffCancel() {
  if (tk_st != TK_ST_IDLE) dlogf("TK cancel st=%u", tk_st);
  tk_st = TK_ST_IDLE;
  tk_ramp = 0.0f;
}

bool takeoffActive() { return tk_st != TK_ST_IDLE; }
uint8_t takeoffState() { return tk_st; }

void takeoffUpdate(float dt, float *throttle_io) {
  if (tk_st == TK_ST_IDLE || throttle_io == nullptr) return;
  if (!g_armed) { takeoffCancel(); return; }

  // ---------------- 总超时 ----------------
  if ((millis() - tk_t0) > kMaxMs) {
    if (tk_st == TK_ST_RAMP) {
      dlogf("TK timeout on ground");
      tk_st = TK_ST_IDLE;
      tk_ramp = 0.0f;
      *throttle_io = 0.0f;
      return;
    }
    dlogf("TK timeout in air z=%.2f", altPosM());
    if (!altholdEnabled()) {
      altholdSetBase(0.35f);
      altholdSetEnabled(true);
    }
    altholdSetVzCmd(0.0f);
    tk_st = TK_ST_HOLD;
  }

  switch (tk_st) {
    case TK_ST_RAMP: {
      tk_ramp = clampf(tk_ramp + kRampUp * dt, 0.0f, kThrCap);
      *throttle_io = tk_ramp;

      // 原始 ToF 比地面高 4cm（且至少 7.5cm）就判离地，比高度估计快
      uint16_t lift_mm = (uint16_t)(tk_ground_mm + 40);
      if (lift_mm < 75) lift_mm = 75;
      if (tofValid() && tofFilteredMm() >= lift_mm) {
        const float base = fmaxf(0.22f, tk_ramp - kBaseBackoff);
        dlogf("TK lift z=%.2f thr=%.2f base=%.2f",
              (double)tofFilteredMm() * 0.001, tk_ramp, base);
        altholdSetBase(base);          // 关键：不能再用 0.89 当基准
        altholdSetVzCmd(kClimbVz);
        altholdSetEnabled(true);
        tk_st = TK_ST_UP;
      }
      break;
    }

    case TK_ST_UP: {
      *throttle_io = tk_ramp;          // 只作为定高启用时的参考
      if (!altholdEnabled()) {
        dlogf("TK abort: AH off z=%.2f", altPosM());
        tk_st = TK_ST_IDLE;
        tk_ramp = 0.0f;
        *throttle_io = 0.0f;
        return;
      }
      if (altValid() && altPosM() >= kTargetZ) {
        dlogf("TK hold z=%.2f", altPosM());
        altholdSetVzCmd(0.0f);
        tk_st = TK_ST_HOLD;
      }
      break;
    }

    case TK_ST_HOLD: {
      if (!altholdEnabled()) {
        // 定高自己退出（TOF 失效/超倾角）：把最后油门交还手动，避免直接掉下来
        dlogf("TK end (althold off) thr=%.2f", altholdThrottle());
        *throttle_io = altholdThrottle();
        tk_st = TK_ST_IDLE;
        return;
      }
      *throttle_io = tk_ramp;
      if (altValid()) {
        float vz = kHoldKpZ * (kTargetZ - altPosM());
        vz = clampf(vz, -kHoldVzMax, kHoldVzMax);
        if (altPosM() > 0.80f) vz = -0.25f;   // 绝对保护：超过 80cm 强制下降
        altholdSetVzCmd(vz);
      }
      break;
    }

    default:
      tk_st = TK_ST_IDLE;
      break;
  }
}
