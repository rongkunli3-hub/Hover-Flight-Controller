/**
 * @file hv_ctrl_alt.ino
 * @brief 定高控制器实现
 *
 * 控制链路：
 *   z_err = z_target - z
 *   vz_sp = clamp(KpZ * z_err, ±VzMax)         （打杆时改为直接给速度，松手重锚目标）
 *   thr   = hover * batt_comp + KpV*(vz_sp - vz) + I
 *   输出再经过限幅与速率限制
 *
 * 积分抗饱和用"条件积分"：输出饱和且误差同向时停止积分，
 * 而不是先积到限幅再夹住（后者在退饱和时会有明显滞后）。
 */

#include "hv_ctrl_alt.h"
#include "hv_config.h"
#include "hv_est_alt.h"
#include "drone_types.h"     // clampf / isFinitef
#include "drone_log.h"

extern float g_roll_deg;
extern float g_pitch_deg;

// ============================================================================
// 内部状态
// ============================================================================
static HvMode   hvCtMode       = HV_MODE_MANUAL;
static HvMode   hvCtReqMode   = HV_MODE_MANUAL;   // 待生效的请求
static uint8_t  hvCtState      = HV_ST_OFF;

static float    hvCtTargetZVar   = kHvHoldZDefault;
static float    hvCtHover      = kHvHoverInit;
static float    hvCtI          = 0.0f;
static float    hvCtOut        = 0.0f;
static float    hvCtVzSp      = 0.0f;
static float    hvCtCorr       = 0.0f;
static bool     hvCtLand       = false;
static uint32_t hvCtT0         = 0;

// 自动定高：用户手动退回手动后置 true，本次飞行不再自动进入；落地/上锁清零
static bool     hvCtAutoSuppress = false;

// 起飞子状态
static float    hvCtTkRamp    = 0.0f;
static uint32_t hvCtTkT0      = 0;

// 进入时的手动油门（无扰切换用）
static float    hvCtEntryThr  = 0.0f;

// 网页 W/S 写入的目标垂直速度（异步任务 → 控制循环）
static volatile float hvCtVzStick = 0.0f;

// 链路失效保护
static volatile bool hvCtLinkLost = false;

// ============================================================================
// 生命周期
// ============================================================================
void hvCtrlBegin() {
  hvCtMode     = HV_MODE_MANUAL;
  hvCtReqMode = HV_MODE_MANUAL;
  hvCtState    = HV_ST_OFF;
  hvCtTargetZVar = kHvHoldZDefault;
  hvCtHover    = kHvHoverInit;
  hvCtI        = 0.0f;
  hvCtOut      = 0.0f;
  hvCtVzSp    = 0.0f;
  hvCtCorr     = 0.0f;
  hvCtLand     = false;
  hvCtT0       = 0;
  hvCtTkRamp  = 0.0f;
  hvCtTkT0    = 0;
  hvCtEntryThr= 0.0f;
  hvCtAutoSuppress = false;
}

static void hvCtEnterManual(uint8_t st) {
  hvCtMode  = HV_MODE_MANUAL;
  hvCtState = st;
  hvCtI     = 0.0f;
  hvCtCorr  = 0.0f;
  hvCtVzSp = 0.0f;
}

void hvCtrlForceManual() {
  hvCtReqMode = HV_MODE_MANUAL;
  hvCtEnterManual(HV_ST_OFF);
  // 注意：这里【不清】hvCtAutoSuppress。主循环"油门归零"分支也会调用本函数，
  // 若在此清零，用户主动退回手动后会被自动逻辑再次拉回定高。
  // suppress 只在上锁（!in.armed）与落地时清零。
}

bool hvCtrlRequestMode(HvMode m) {
  if (m > HV_MODE_TAKEOFF) return false;
  hvCtReqMode = m;
  return true;
}

HvMode  hvCtrlMode()  { return hvCtMode; }
uint8_t hvCtrlState() { return hvCtState; }
float   hvCtrlTargetZ(){ return hvCtTargetZVar; }
float   hvCtrlHover() { return hvCtHover; }
float   hvCtrlThrottle(){ return hvCtOut; }
float   hvCtrlVzSp()  { return hvCtVzSp; }
float   hvCtrlCorr()  { return hvCtCorr; }
bool    hvCtrlLandDetected() { return hvCtLand; }
void    hvCtrlClearLandDetected() { hvCtLand = false; }
uint32_t hvCtrlUptimeMs() { return (hvCtT0 == 0) ? 0 : (millis() - hvCtT0); }
bool    hvCtrlAutoSuppressed() { return hvCtAutoSuppress; }

void hvCtrlSetTargetZ(float z) {
  hvCtTargetZVar = clampf(z, 0.15f, kHvMaxZ);
}

// ============================================================================
// 目标垂直速度输入 / 链路失效保护
// ============================================================================
void hvSetVzStick(float v) {
  if (!isFinitef(v)) return;
  hvCtVzStick = clampf(v, -1.0f, 1.0f);
}

float hvGetVzStick() { return hvCtVzStick; }

void hvCtrlLinkLost() {
  hvCtLinkLost = true;
  // 失联立刻转定高；定高不可用时 hvCtrlStep 会自己退回手动（不会锁死飞机）
  hvCtReqMode = HV_MODE_ALT;
  Serial.println("HV link lost -> auto descend");
}

void hvCtrlLinkOk() {
  hvCtLinkLost = false;
}

bool hvCtrlLinkIsLost() { return hvCtLinkLost; }

float hvCtrlLinkFailVzCmd() { return kHvLinkFailVz; }

// ============================================================================
// 电池前馈
// ============================================================================
static float hvCtBattComp(float vbatt) {
  if (!isFinitef(vbatt) || vbatt < 2.5f || vbatt > 5.0f) return 1.0f;
  const float ratio = kHvBattRefV / vbatt;
  float comp = powf(ratio, kHvBattExp);
  return clampf(comp, kHvBattCompMin, kHvBattCompMax);
}

// ============================================================================
// 主步进
// ============================================================================
HvCtrlOut hvCtrlStep(const HvCtrlIn &in) {
  HvCtrlOut out;
  out.throttle = in.manual_thr;
  out.owns_thr = false;
  out.state    = hvCtState;

  const float dt = clampf(in.dt, 0.0f, 0.05f);

  // ---------------------------------------------------------------
  // 上锁：任何模式都立即退出，输出交给手动（主循环会直接写 0）
  // ---------------------------------------------------------------
  if (!in.armed) {
    if (hvCtMode != HV_MODE_MANUAL) dlogf("HV disarm -> manual");
    hvCtEnterManual(HV_ST_OFF);
    hvCtAutoSuppress = false;   // 上锁清零：下次解锁仍可自动进入
    hvCtLand = false;
    hvCtOut  = in.manual_thr;
    out.throttle = in.manual_thr;
    out.state    = hvCtState;
    return out;
  }

  // ---------------------------------------------------------------
  // 处理模式请求
  // ---------------------------------------------------------------
  if (hvCtReqMode != hvCtMode) {
    if (hvCtReqMode == HV_MODE_MANUAL) {
      // 退出定高：油门从当前输出平滑回到手动值，避免"一关就掉"
      if (hvCtMode == HV_MODE_ALT) {
        dlogf("HV off z=%.2f out=%.2f", (double)hvAltZ(), (double)hvCtOut);
        hvCtAutoSuppress = true;   // 用户主动退回手动：本次飞行不再自动进入
      }
      hvCtEnterManual(HV_ST_OFF);
    } else if (hvCtMode == HV_MODE_MANUAL) {
      // 进入前先检查条件
      if (!in.alt_ok) {
        hvCtState = HV_ST_NO_ALT;
        hvCtReqMode = hvCtMode;          // 拒绝请求
      } else if (fabsf(in.tilt_deg) > kHvEngageMaxTilt) {
        hvCtState = HV_ST_TILT;
        hvCtReqMode = hvCtMode;
      } else if (hvCtReqMode == HV_MODE_ALT && !hvCtLinkLost &&
                 in.manual_thr < kHvEngageMinThr && !in.auto_engage) {
        hvCtState = HV_ST_LOW_THR;
        hvCtReqMode = hvCtMode;
      } else if (hvCtReqMode == HV_MODE_ALT && in.z < 0.08f) {
        hvCtState = HV_ST_LOW_THR;      // 还在地上：拒绝，先起飞
        hvCtReqMode = hvCtMode;
      } else if (hvCtReqMode == HV_MODE_ALT) {
        // ---- 正式进入定高：无扰切换 ----
        hvCtMode    = HV_MODE_ALT;
        hvCtState   = HV_ST_ENGAGED;
        // 失联接管时手动油门可能已经不可信（页面已关），用保守默认值
        hvCtHover   = hvCtLinkLost ? kHvHoverInit
                    : (in.auto_engage ? clampf(fmaxf(in.manual_thr, kHvHoverInit), kHvHoverMin, kHvHoverMax)
                                      : clampf(in.manual_thr, kHvHoverMin, kHvHoverMax));
        hvCtEntryThr = in.manual_thr;
        hvCtI       = 0.0f;
        hvCtCorr    = 0.0f;
        // 自动进入时手动油门可能已收到底，直接给悬停基准，避免瞬间掉高
        hvCtOut     = in.auto_engage ? hvCtHover : in.manual_thr;
        hvCtVzSp   = 0.0f;
        hvCtT0      = millis();
        hvCtLand    = false;
        hvCtrlSetTargetZ(in.z);       // 锁当前高度
        dlogf("HV ON z=%.2f thr=%.2f", (double)in.z, (double)hvCtHover);
      } else {
        // ---- 一键起飞 ----
        if (in.z > 0.10f) {
          hvCtState    = HV_ST_LOW_THR; // 已经在空中，不重复起飞
          hvCtReqMode = hvCtMode;
        } else if (!in.alt_ok) {
          hvCtState    = HV_ST_NO_ALT;
          hvCtReqMode = hvCtMode;
        } else {
          hvCtMode    = HV_MODE_TAKEOFF;
          hvCtState   = HV_ST_TAKEOFF;
          hvCtTkRamp = 0.0f;
          hvCtTkT0   = millis();
          hvCtI       = 0.0f;
          hvCtOut     = 0.0f;
          hvCtLand    = false;
          dlogf("HV takeoff start z=%.2f", (double)in.z);
        }
      }
    }
  }

  // ---------------------------------------------------------------
  // 一键起飞：开环斜坡 → 检测离地 → 转定高
  // ---------------------------------------------------------------
  if (hvCtMode == HV_MODE_TAKEOFF) {
    hvCtState = HV_ST_TAKEOFF;
    const uint32_t elapsed = millis() - hvCtTkT0;

    // 超时保护：5s 还没离地，说明推不动/没电/桨装反
    if (elapsed > 5000) {
      dlogf("HV takeoff timeout z=%.2f", (double)in.z);
      hvCtTkRamp = 0.0f;
      hvCtOut = 0.0f;
      hvCtEnterManual(HV_ST_ABORT);
      out.throttle = 0.0f;
      out.owns_thr = true;
      out.state = hvCtState;
      hvCtReqMode = HV_MODE_MANUAL;
      return out;
    }

    // 高度传感器丢失：立刻中止，避免"蒙着眼睛推油门"
    if (!in.alt_ok) {
      dlogf("HV takeoff abort: no alt");
      hvCtTkRamp = 0.0f;
      hvCtOut = 0.0f;
      hvCtEnterManual(HV_ST_NO_ALT);
      out.throttle = 0.0f;
      out.owns_thr = true;
      out.state = hvCtState;
      hvCtReqMode = HV_MODE_MANUAL;
      return out;
    }

    hvCtTkRamp = clampf(hvCtTkRamp + 0.30f * dt, 0.0f, 0.62f);

    // 离地判定：估计高度 > 8cm（卡尔曼已扣除地面零点，比原始 TOF 稳）
    if (in.z > 0.08f) {
      hvCtHover = clampf(hvCtTkRamp * 0.85f, kHvHoverMin, kHvHoverMax);
      hvCtTargetZVar = kHvHoldZDefault;
      hvCtMode  = HV_MODE_ALT;
      hvCtState = HV_ST_ENGAGED;
      hvCtI     = 0.0f;
      hvCtCorr  = 0.0f;
      hvCtOut   = hvCtTkRamp;
      hvCtT0    = millis();
      dlogf("HV lift z=%.2f ramp=%.2f hover=%.2f", (double)in.z, (double)hvCtTkRamp, (double)hvCtHover);
    } else {
      hvCtOut = hvCtTkRamp;
    }
    out.throttle = hvCtOut;
    out.owns_thr = true;
    out.state    = hvCtState;
    return out;
  }

  // ---------------------------------------------------------------
  // 手动模式：不再接管油门
  // ---------------------------------------------------------------
  if (hvCtMode != HV_MODE_ALT) {
    hvCtOut = in.manual_thr;
    out.throttle = in.manual_thr;
    out.owns_thr = false;
    out.state    = hvCtState;
    return out;
  }

  // ---------------------------------------------------------------
  // 保护：高度估计失效 / 倾角超限
  // ---------------------------------------------------------------
  if (!in.alt_ok) {
    if (hvCtState != HV_ST_NO_ALT) dlogf("HV lost alt -> manual");
    hvCtState = HV_ST_NO_ALT;
    // 平滑退回手动：以 1.0 油门/秒 跟随，避免瞬间掉高
    const float step = 1.0f * dt;
    const float d = in.manual_thr - hvCtOut;
    hvCtOut += clampf(d, -step, step);
    out.throttle = hvCtOut;
    out.owns_thr = true;
    out.state    = hvCtState;
    // 已经完全跟上手动值，正式退出
    if (fabsf(in.manual_thr - hvCtOut) < 0.005f) {
      hvCtEnterManual(HV_ST_NO_ALT);
      out.owns_thr = false;
      out.throttle = in.manual_thr;
    }
    return out;
  }

  if (fabsf(in.tilt_deg) > kHvExitMaxTilt) {
    if (hvCtState != HV_ST_TILT) dlogf("HV tilt %.1f -> manual", (double)in.tilt_deg);
    hvCtEnterManual(HV_ST_TILT);
    out.throttle = in.manual_thr;
    out.owns_thr = false;
    out.state    = hvCtState;
    return out;
  }

  // ---------------------------------------------------------------
  // 正常定高
  // ---------------------------------------------------------------
  hvCtState = HV_ST_ENGAGED;

  // 打杆：直接给目标垂直速度，并在松杆时把目标高度重锚到当前高度，
  // 这样"爬 20cm 后松手"就是停在新高度，而不是弹回原目标。
  const float stick = clampf(in.vz_stick, -1.0f, 1.0f);
  const bool stick_active = fabsf(stick) > 0.08f;

  if (hvCtLinkLost) {
    // 链路失效：忽略摇杆，按固定小速度下降，落地后由主循环上锁
    hvCtVzSp    = kHvLinkFailVz;
    hvCtTargetZVar = in.z;
  } else if (stick_active) {
    hvCtVzSp = stick * kHvVzCmdMax;
    hvCtTargetZVar = in.z;                     // 连续重锚，松手瞬间即锁定
  } else {
    float vz_cmd = kHvKpZ * (hvCtTargetZVar - in.z);
    vz_cmd = clampf(vz_cmd, -kHvVzCmdMax, kHvVzCmdMax);
    hvCtVzSp = vz_cmd;
  }

  // 高度上限：超过后只允许下降
  if (in.z > kHvMaxZ && hvCtVzSp > 0.0f) hvCtVzSp = 0.0f;

  // 落地检测：贴地 + 速度小 + 持续 0.8s
  if (in.z < kHvLandZ && fabsf(in.vz) < kHvLandVz) {
    if (!hvCtLand && (millis() - hvCtT0) > kHvLandHoldMs) {
      hvCtLand  = true;
      hvCtState = HV_ST_LANDED;
      hvCtAutoSuppress = false;   // 落地清零：下次起飞仍可自动进入
      dlogf("HV landed z=%.2f", (double)in.z);
    }
  } else {
    hvCtLand = false;
  }

  if (hvCtLand) {
    // 落地：收油门（主循环看到 landed 会 disarm）
    hvCtOut = 0.0f;
    out.throttle = 0.0f;
    out.owns_thr = true;
    out.state    = hvCtState;
    return out;
  }

  // ---- 速度环 ----
  float evz = hvCtVzSp - in.vz;
  if (fabsf(evz) < kHvVzDeadMps) evz = 0.0f;

  const float hover_c = clampf(hvCtHover * hvCtBattComp(in.vbatt), kHvHoverMin, kHvHoverMax);
  float raw = hover_c + kHvKpV * evz + hvCtI;

  const bool sat_hi = (raw >= kHvThrMax) && (evz > 0.0f);
  const bool sat_lo = (raw <= kHvThrMin) && (evz < 0.0f);
  if (!sat_hi && !sat_lo) {
    hvCtI = clampf(hvCtI + kHvKiV * evz * dt, -kHvIMax, kHvIMax);
    raw = hover_c + kHvKpV * evz + hvCtI;
  }
  hvCtCorr  = clampf(raw - hover_c, -kHvIMax - 0.15f, kHvIMax + 0.15f);
  float thr = clampf(raw, kHvThrMin, kHvThrMax);

  // 速率限制：从上一拍输出平滑过渡
  const float max_step = kHvThrSlewPerS * dt;
  const float dthr = thr - hvCtOut;
  if (fabsf(dthr) > max_step) thr = hvCtOut + (dthr > 0.0f ? max_step : -max_step);
  hvCtOut = clampf(thr, 0.0f, 1.0f);

  out.throttle = hvCtOut;
  out.owns_thr = true;
  out.state    = hvCtState;
  return out;
}
