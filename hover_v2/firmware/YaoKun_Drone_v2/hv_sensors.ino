/**
 * @file hv_sensors.ino
 * @brief 传感器层实现
 */

#include "hv_sensors.h"
#include "hv_config.h"
#include "hv_est_alt.h"
#include "drone_tof.h"
#include "drone_types.h"
#include <Preferences.h>

extern float g_roll_deg;
extern float g_pitch_deg;

static const float hvSsG = 9.80665f;

// 地面零点
static float    hvSsGo = kHvGroundOffDefaultM;  // 默认 10mm（本机镜头离地约 10mm）
static bool     hvSsGoOk  = false;
static float    hvSsCalAcc    = 0.0f;
static uint16_t hvSsCalN      = 0;

// 最近一帧处理结果
static bool     hvSsUsable = false;
static float    hvSsZ      = 0.0f;
static float    hvSsRaw    = 0.0f;
static float    hvSsSigma  = kHvTofSigma;
static uint8_t  hvSsQ      = 0;
static uint32_t hvSsLastCnt   = 0;
static bool     hvSsArmed      = false;

// 加速度死区：地面静止时抑制积分漂移（0.04 m/s² ≈ 4mg）
static const float hvSsAccDead = 0.04f;

// ----------------------------------------------------------------------------
bool hvSensorsBegin() {
  hvSsLastCnt = tofSamples();
  hvSsUsable = false;
  hvSsGoOk  = false;
  hvSsCalN      = 0;
  hvSsCalAcc    = 0.0f;

  // 读上次标定的地面零点（换机架/换 TOF 安装高度时要清掉）
  Preferences p;
  if (p.begin("hv2", true)) {
    hvSsGo = p.getFloat("goff", kHvGroundOffDefaultM);
    hvSsGoOk  = p.getBool("goff_ok", false);
    p.end();
  }
  if (hvSsGo < kHvGroundOffMinM || hvSsGo > kHvGroundOffMaxM) {
    hvSsGo = kHvGroundOffDefaultM;
    hvSsGoOk  = false;
  }

  // 未标定过（ok=0）时不要沿用 NVS 里的旧值：
  // 旧固件曾把 60mm 写进 NVS，会让离地高度系统性少算 50mm。
  if (!hvSsGoOk) hvSsGo = kHvGroundOffDefaultM;

  // [TUNE] kHvGroundOffForceDefault=true：上电强制 10mm，忽略 NVS 旧值，
  // 免得每次进网页都要点一次"应用"。本次运行中仍可用 HVGOFF,SET 临时改。
  if (kHvGroundOffForceDefault) {
    hvSsGo   = kHvGroundOffDefaultM;
    hvSsGoOk = true;      // 视为已就绪，不触发"未标定"路径
  }
  Serial.printf("HV sensors: ground_off=%.1fmm ok=%d%s\n",
                (double)(hvSsGo * 1000.0f), hvSsGoOk ? 1 : 0,
                kHvGroundOffForceDefault ? " (forced-default)" : "");
  return true;
}

void hvSensorsSetArmed(bool armed) {
  hvSsArmed = armed;
  if (armed) { hvSsCalN = 0; hvSsCalAcc = 0.0f; }
}

// ----------------------------------------------------------------------------
// 地面零点自动标定：未解锁 + 机身基本水平 + TOF 有效
// ----------------------------------------------------------------------------
static void hvSsGroundCalStep(float raw_m, float tilt_deg) {
  if (hvSsArmed) return;
  // 本机镜头离地约 10mm，落地时读数在 40mm 盲区 ⇒ 永远等不到 tofValid()。
  // 这种情况不应反复清零，也不该判故障：直接用 kHvGroundOffDefaultM / 手工设定值。
  if (tofNearSaturated()) {
    static bool warned = false;
    if (!warned) {
      warned = true;
      Serial.println("HV ground cal: TOF in blind zone (<40mm) on ground -> using configured offset");
    }
    return;
  }
  if (!tofValid()) { hvSsCalN = 0; hvSsCalAcc = 0.0f; return; }
  if (tilt_deg > 5.0f) { hvSsCalN = 0; hvSsCalAcc = 0.0f; return; }
  if (hvSsGoOk) return;      // 已标定就不再重复（避免飞行前挪动机器把零点改掉）

  hvSsCalAcc += raw_m;
  ++hvSsCalN;
  if (hvSsCalN < kHvGroundCalN) return;

  const float off = hvSsCalAcc / (float)hvSsCalN;
  hvSsCalN = 0;
  hvSsCalAcc = 0.0f;

  if (off < kHvGroundOffMinM || off > kHvGroundOffMaxM) {
    Serial.printf("HV ground cal rejected: %.1fmm\n", (double)(off * 1000.0f));
    return;
  }
  hvSsGo = off;
  hvSsGoOk  = true;

  Preferences p;
  if (p.begin("hv2", false)) {
    p.putFloat("goff", hvSsGo);
    p.putBool("goff_ok", true);
    p.end();
  }
  Serial.printf("HV ground cal OK: %.1fmm\n", (double)(hvSsGo * 1000.0f));
}

void hvGroundSet(float meters) {
  if (!isFinitef(meters)) return;
  if (meters < kHvGroundOffMinM || meters > kHvGroundOffMaxM) {
    Serial.printf("HV ground set rejected: %.1fmm\n", (double)(meters * 1000.0f));
    return;
  }
  hvSsGo = meters;
  hvSsGoOk  = true;
  Preferences p;
  if (p.begin("hv2", false)) {
    p.putFloat("goff", hvSsGo);
    p.putBool("goff_ok", true);
    p.end();
  }
  Serial.printf("HV ground set OK: %.1fmm\n", (double)(hvSsGo * 1000.0f));
}

bool hvTofNearGround() { return tofNearSaturated(); }

void hvGroundCalReset() {
  hvSsGoOk = false;
  hvSsGo   = kHvGroundOffDefaultM;
  hvSsCalN = 0;
  hvSsCalAcc = 0.0f;
  Preferences p;
  if (p.begin("hv2", false)) {
    p.putBool("goff_ok", false);
    p.putFloat("goff", hvSsGo);      // 旧值一起覆盖，否则下次上电又读回 60mm
    p.end();
  }
  Serial.printf("HV ground cal reset -> %.1fmm (uncalibrated)\n",
                (double)(hvSsGo * 1000.0f));
}

// ----------------------------------------------------------------------------
void hvSensorsUpdate() {
  // 只有新的 TOF 帧才处理（tofUpdate 在主循环里以 100Hz 轮询）
  const uint32_t cnt = tofSamples();
  if (cnt == hvSsLastCnt) return;
  hvSsLastCnt = cnt;

  const float tilt_deg = fmaxf(fabsf(g_roll_deg), fabsf(g_pitch_deg));

  // 近端饱和（<40mm）：本机镜头离地 10mm，落地必进盲区。
  // 但"饱和"也可能是空中被手/异物挡住的假象 —— 那会把高度误判成 0 并触发落地收桨。
  // 因此只在"未解锁"或"估计高度已经很低"时才把它当作贴地观测。
  if (tofNearSaturated()) {
    const bool plausible_ground = (!hvSsArmed) || (hvAltZ() < 0.15f);
    if (plausible_ground) {
      hvSsRaw = 0.0f;
      hvSsZ   = 0.0f;
      hvSsSigma = 0.01f;
      hvSsUsable = true;
      hvSsQ = 100;
      hvAltUpdateTof(0.0f, hvSsSigma, millis());
    } else {
      // 空中近距离遮挡：不采信，按无效数据处理，让控制器降级
      hvSsUsable = false;
      hvSsQ = 0;
    }
    return;
  }

  if (!tofValid()) {
    hvSsUsable = false;
    hvSsQ = 0;
    return;
  }

  const float d = (float)tofFilteredMm() * 0.001f;

  // 倾斜补偿：cos(tilt) = cos(roll)·cos(pitch)
  float cos_t = 1.0f;
  if (tilt_deg <= kHvTiltCompMaxDeg) {
    const float r = g_roll_deg  * (float)M_PI / 180.0f;
    const float p = g_pitch_deg * (float)M_PI / 180.0f;
    cos_t = cosf(r) * cosf(p);
    if (cos_t < 0.5f) cos_t = 0.5f;
  } else {
    // 倾角过大：光斑可能打到侧墙，数据不可信
    hvSsUsable = false;
    hvSsQ = 0;
    return;
  }

  const float z_raw = d * cos_t;
  hvSsRaw = z_raw;

  // 未标定时按默认零点处理，并继续尝试标定
  hvSsGroundCalStep(z_raw, tilt_deg);
  const float z = z_raw - hvSsGo;

  // 有效范围：4cm ~ 3m（含地面结构高度）
  if (z < -0.02f || z > 3.0f) {
    hvSsUsable = false;
    hvSsQ = 0;
    return;
  }

  // 观测噪声随距离增大（VL53L1X 在 1m 以上抖动明显变大）
  hvSsSigma = kHvTofSigma * (1.0f + 0.6f * clampf(z, 0.0f, 3.0f));
  hvSsZ = z;
  hvSsUsable = true;
  hvSsQ = (uint8_t)(100.0f - clampf(z / 3.0f, 0.0f, 1.0f) * 60.0f);

  hvAltUpdateTof(z, hvSsSigma, millis());
}

// ----------------------------------------------------------------------------
bool  hvTofUsable() { return hvSsUsable && tofValid(); }
float hvTofZM()     { return hvSsZ; }
float hvTofRawM()   { return hvSsRaw; }
float hvTofSigmaM() { return hvSsSigma; }
uint8_t hvTofQuality() { return hvSsQ; }
float hvGroundOffsetM() { return hvSsGo; }
bool  hvGroundCalibrated() { return hvSsGoOk; }

// ----------------------------------------------------------------------------
// 垂直加速度投影
//   机体比力 f = (ax, ay, az)，欧拉角 φ(roll)、θ(pitch)：
//     f_up = -sinθ·ax + sinφcosθ·ay + cosφcosθ·az
//   静止时 f_up = 1，因此 a_up = (f_up - 1)·g
// ----------------------------------------------------------------------------
float hvAccUpMps2(float ax, float ay, float az, float roll_deg, float pitch_deg) {
  const float r = roll_deg  * (float)M_PI / 180.0f;
  const float p = pitch_deg * (float)M_PI / 180.0f;
  const float sr = sinf(r), cr = cosf(r);
  const float sp = sinf(p), cp = cosf(p);

  const float f_up = -sp * ax + sr * cp * ay + cr * cp * az;
  float a = (f_up - 1.0f) * hvSsG;

  // 死区 + 限幅：落地碰撞/装机震动会给出 ±20g 的尖峰，不能让它进积分
  if (fabsf(a) < hvSsAccDead) a = 0.0f;
  return clampf(a, -30.0f, 30.0f);
}
