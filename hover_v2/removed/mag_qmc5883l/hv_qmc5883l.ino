/**
 * @file hv_qmc5883l.ino
 * @brief 磁罗盘驱动实现（QMC5883P + QMC5883L 双兼容，支持倒装轴向映射）
 *
 * 关键点：
 *   · 两颗芯片寄存器完全不同，上电先探测：0x2C 读 ID=0x80 判 P，0x0D 有应答判 L；
 *   · 两颗都必须先软复位再配置，否则个别模块会停在 sleep；
 *   · ODR 用 200Hz，数据寄存器 6 字节一次读完，避免高低温两帧拼接；
 *   · 航向做倾斜补偿（pitch/roll 来自 AHRS），否则机体一倾航向就错 20°+；
 *   · 倒装模块的轴向由 swap/flip 四个开关修正，存 NVS，可运行时改；
 *   · 硬铁校准用 min/max 中点，软铁只做轴间比例归一 —— 这个级别够用。
 */

#include "hv_qmc5883l.h"
#include "hv_config.h"
#include "config.h"
#include "drone_types.h"
#include <Wire.h>
#include <Preferences.h>

// ============================================================================
// 芯片与寄存器
// ============================================================================
enum MagChip : uint8_t { MAG_NONE = 0, MAG_L = 1, MAG_P = 2 };

static MagChip  hvMagChipV   = MAG_NONE;
static uint8_t  hvMagAddrV   = 0;
static uint8_t  hvMagRegDataV = 0, hvMagRegStatusV = 0, hvMagRegCtrl1V = 0, hvMagRegCtrl2V = 0, hvMagRegSetRstV = 0;

static bool     hvMagPresentV = false;
static bool     hvMagValidV   = false;
static int16_t  hvMagRawV[3]  = {0, 0, 0};      // 已做轴向映射
static int16_t  hvMagRawHW[3] = {0, 0, 0};    // 芯片原始（未映射），校准用
static float    hvMagHeadV = 0.0f;
static uint32_t hvMagNSamples = 0;
static uint32_t hvMagPollMs = 0;
static uint32_t hvMagOkMs = 0;

// 轴向映射（倒装用）
static bool hvMagSw = kHvMagSwapXY;
static bool hvMagFx  = kHvMagFlipX;
static bool hvMagFy  = kHvMagFlipY;
static bool hvMagFz  = kHvMagFlipZ;
static float hvMagDir = kHvMagDir;      // 航向方向（+1/-1）

// 校准参数（作用在芯片原始轴向上）
static float hvMagOffV[3]   = {0, 0, 0};
static float hvMagScaleV[3] = {1, 1, 1};
static bool  hvMagCalOK = false;

// 校准采集中间量
static bool     hvMagCalRun = false;
static uint32_t hvMagCalT0 = 0;
static uint32_t hvMagCalDurV = 15000;
static int16_t  hvMagCalMinV[3] = {32767, 32767, 32767};
static int16_t  hvMagCalMaxV[3] = {-32768, -32768, -32768};

// 重力方向（机体坐标，单位向量），由 IMU 加速度低通而来
static float hvMagG[3] = {0.0f, 0.0f, 1.0f};

// 前置声明（Arduino 会把 .ino 拼成一个文件，顺序不保证）
static void hvMagLoadMapping();
static void hvMagSaveMapping();

// ============================================================================
// 底层读写
// ============================================================================
static bool hvMagWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(hvMagAddrV);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission(true) == 0;
}

static bool hvMagRead(uint8_t reg, uint8_t *buf, uint8_t len) {
  Wire.beginTransmission(hvMagAddrV);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  const uint8_t n = Wire.requestFrom((int)hvMagAddrV, (int)len, (int)true);
  if (n != len) return false;
  for (uint8_t i = 0; i < len; ++i) buf[i] = Wire.read();
  return true;
}

// ============================================================================
// 探测：先看 P（有 ID，判断确定），再看 L（无 ID，只看应答）
// ============================================================================
static bool probeP() {
  hvMagAddrV = 0x2C;
  uint8_t id = 0;
  if (!hvMagRead(0x00, &id, 1)) return false;
  // 有些 QMC5883P 克隆/批次 ID 不是 0x80（甚至读回 0x00）。
  // 只要 0x2C 有应答就按 P 的寄存器映射试一次 —— 比直接判"没装"有用，
  // 后面用原始值是否随转动变化来确认到底是不是磁力计。
  if (id != 0x80) {
    Serial.printf("MAG: @0x2C ACK but id=0x%02X (expect 0x80), try anyway\n", id);
  }

  hvMagChipV = MAG_P;
  hvMagRegDataV = 0x01; hvMagRegStatusV = 0x09; hvMagRegCtrl1V = 0x0A; hvMagRegCtrl2V = 0x0B; hvMagRegSetRstV = 0;
  return true;
}

static bool probeL() {
  hvMagAddrV = 0x0D;
  uint8_t st = 0;
  if (!hvMagRead(0x06, &st, 1)) return false;

  hvMagChipV = MAG_L;
  hvMagRegDataV = 0x00; hvMagRegStatusV = 0x06; hvMagRegCtrl1V = 0x09; hvMagRegCtrl2V = 0x0A; hvMagRegSetRstV = 0x0B;
  return true;
}

// ============================================================================
// I2C 总线上到底挂了谁（诊断"磁力计 no ACK"用）
// ============================================================================
void hvI2cScan() {
  Serial.println("I2C scan 0x08~0x77:");
  uint8_t found = 0;
  for (uint8_t a = 0x08; a <= 0x77; ++a) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission(true) == 0) {
      const char *tag = "";
      if (a == 0x68 || a == 0x69) tag = "  <- MPU6050/6500";
      else if (a == 0x76 || a == 0x77) tag = "  <- BMP280";
      else if (a == 0x2C) tag = "  <- QMC5883P";
      else if (a == 0x0D) tag = "  <- QMC5883L";
      else if (a == 0x1E) tag = "  <- HMC5883L";
      Serial.printf("  0x%02X%s\n", a, tag);
      ++found;
    }
  }
  if (found == 0) {
    Serial.println("  none! 先量磁力计 VCC-GND 是否有 3.3V，再查 SDA/SCL 是否接反");
  }
}

// ============================================================================
// 初始化
// ============================================================================
bool hvMagBegin() {
  hvMagPresentV = false;
  hvMagValidV   = false;
  hvMagChipV    = MAG_NONE;

  Wire.begin(kI2cSda, kI2cScl);
  Wire.setClock(100000);
  delay(5);

  hvMagCalLoad();
  hvMagLoadMapping();

  if (!probeP() && !probeL()) {
    Serial.println("MAG: no ACK @0x2C/0x0D -> 扫描总线看看是不是地址不同/没供电：");
    hvI2cScan();
    return false;
  }

  // 软复位
  hvMagWrite(hvMagRegCtrl2V, 0x80);
  delay(20);

  if (hvMagChipV == MAG_P) {
    // CTRL2: RNG=8G (bit3:2=10) + SET/RESET on (bit1:0=00) = 0x08
    hvMagWrite(hvMagRegCtrl2V, 0x08);
    // CTRL1: OSR2=8 (7:6=11) | OSR1=8 (5:4=00) | ODR=200Hz (3:2=11) | MODE=continuous (1:0=11)
    if (!hvMagWrite(hvMagRegCtrl1V, 0xCF)) {
      Serial.println("MAG: QMC5883P config failed");
      return false;
    }
  } else {
    // QMC5883L：set/reset 周期，CTRL1 = OSR512 | RNG8G | ODR200 | continuous = 0x1D
    hvMagWrite(hvMagRegSetRstV, 0x01);
    if (!hvMagWrite(hvMagRegCtrl1V, 0x1D)) {
      Serial.println("MAG: QMC5883L config failed");
      return false;
    }
  }
  delay(10);

  hvMagPresentV = true;
  hvMagNSamples = 0;
  hvMagOkMs = millis();
  Serial.printf("MAG: %s ready @0x%02X (200Hz, 8G) map sw=%d fx=%d fy=%d fz=%d\n",
                (hvMagChipV == MAG_P) ? "QMC5883P" : "QMC5883L", hvMagAddrV,
                hvMagSw, hvMagFx, hvMagFy, hvMagFz);
  return true;
}

// ============================================================================
// 重力方向更新（500Hz 调用，时间常数 0.5s）
// ============================================================================
void hvMagAccelUpdate(float ax_g, float ay_g, float az_g, float dt) {
  if (!isFinitef(ax_g) || !isFinitef(ay_g) || !isFinitef(az_g)) return;
  const float n = sqrtf(ax_g * ax_g + ay_g * ay_g + az_g * az_g);
  if (n < 0.5f || n > 1.5f) return;          // 剧烈加速/碰撞时不用

  const float alpha = clampf(dt / 0.5f, 0.0f, 0.2f);
  hvMagG[0] += alpha * (ax_g / n - hvMagG[0]);
  hvMagG[1] += alpha * (ay_g / n - hvMagG[1]);
  hvMagG[2] += alpha * (az_g / n - hvMagG[2]);

  const float nn = sqrtf(hvMagG[0]*hvMagG[0] + hvMagG[1]*hvMagG[1] + hvMagG[2]*hvMagG[2]);
  if (nn > 1e-3f) { hvMagG[0] /= nn; hvMagG[1] /= nn; hvMagG[2] /= nn; }
}

// ============================================================================
// 更新：50Hz 读取
// ============================================================================
void hvMagUpdate() {
  if (!hvMagPresentV) return;
  const uint32_t now = millis();
  if ((now - hvMagPollMs) < 20) return;
  hvMagPollMs = now;

  uint8_t st = 0;
  if (!hvMagRead(hvMagRegStatusV, &st, 1)) {
    if ((now - hvMagOkMs) > 1000) hvMagValidV = false;
    return;
  }
  if ((st & 0x01) == 0) return;               // 没有新数据

  uint8_t d[6];
  if (!hvMagRead(hvMagRegDataV, d, 6)) return;
  const int16_t mx = (int16_t)(d[0] | (d[1] << 8));
  const int16_t my = (int16_t)(d[2] | (d[3] << 8));
  const int16_t mz = (int16_t)(d[4] | (d[5] << 8));
  hvMagRawHW[0] = mx; hvMagRawHW[1] = my; hvMagRawHW[2] = mz;
  ++hvMagNSamples;
  hvMagOkMs = now;
  hvMagValidV = true;

  // ---- 校准采集（作用于硬件轴向，与映射无关）----
  if (hvMagCalRun) {
    const int16_t v[3] = {mx, my, mz};
    for (uint8_t i = 0; i < 3; ++i) {
      if (v[i] < hvMagCalMinV[i]) hvMagCalMinV[i] = v[i];
      if (v[i] > hvMagCalMaxV[i]) hvMagCalMaxV[i] = v[i];
    }
    if ((now - hvMagCalT0) > hvMagCalDurV) hvMagCalRun = false;
  }

  // ---- 扣硬铁 + 轴比例（硬件轴向）----
  float fx = ((float)mx - hvMagOffV[0]) * hvMagScaleV[0];
  float fy = ((float)my - hvMagOffV[1]) * hvMagScaleV[1];
  float fz = ((float)mz - hvMagOffV[2]) * hvMagScaleV[2];

  // ---- 倒装/换向映射 ----
  if (hvMagSw) { const float t = fx; fx = fy; fy = t; }
  if (hvMagFx) fx = -fx;
  if (hvMagFy) fy = -fy;
  if (hvMagFz) fz = -fz;

  hvMagRawV[0] = (int16_t)clampf(fx, -32768.0f, 32767.0f);
  hvMagRawV[1] = (int16_t)clampf(fy, -32768.0f, 32767.0f);
  hvMagRawV[2] = (int16_t)clampf(fz, -32768.0f, 32767.0f);

  // ---- 倾斜补偿航向（重力投影法）----
  // ĝ 直接用 IMU 加速度低通得到，和磁罗盘同处一个机体坐标系：
  // 不再从 roll/pitch 反推（那样一旦 IMU 轴映射/符号变化就会错）。
  // 水平磁场 = m − (m·ĝ)ĝ；再求机体前向水平投影与它的夹角。
  const float gx = hvMagG[0], gy = hvMagG[1], gz = hvMagG[2];

  const float md = fx * gx + fy * gy + fz * gz;
  float nx = fx - md * gx;
  float ny = fy - md * gy;
  float nz = fz - md * gz;
  const float nn = sqrtf(nx * nx + ny * ny + nz * nz);

  // 机体前向 (1,0,0) 在水平面的投影
  float fhx = 1.0f - gx * gx;
  float fhy = -gx * gy;
  float fhz = -gx * gz;
  const float fn = sqrtf(fhx * fhx + fhy * fhy + fhz * fhz);

  if (nn > 1e-3f && fn > 1e-3f) {
    nx /= nn; ny /= nn; nz /= nn;
    fhx /= fn; fhy /= fn; fhz /= fn;

    // sin = ĝ · (f_h × n)，cos = f_h · n
    const float cx = fhy * nz - fhz * ny;
    const float cy = fhz * nx - fhx * nz;
    const float cz = fhx * ny - fhy * nx;
    const float sin_a = gx * cx + gy * cy + gz * cz;
    const float cos_a = fhx * nx + fhy * ny + fhz * nz;

    float hdg = atan2f(-sin_a, cos_a) * 180.0f / (float)M_PI;
    if (hvMagDir < 0.0f) hdg = -hdg;
    if (hdg < 0.0f) hdg += 360.0f;
    hvMagHeadV = hdg;
  }
  // 接近垂直（机头朝天）时航向无定义：保留上一帧，不输出跳变值
}

// ============================================================================
// 查询
// ============================================================================
bool     hvMagPresent() { return hvMagPresentV; }
bool     hvMagValid()   { return hvMagPresentV && hvMagValidV; }
float    hvMagHeadingDeg() { return hvMagHeadV; }
uint32_t hvMagSamples() { return hvMagNSamples; }
bool     hvMagCalibrated() { return hvMagCalOK; }
uint8_t  hvMagChipType() { return (uint8_t)hvMagChipV; }
uint8_t  hvMagI2cAddr()  { return hvMagAddrV; }

void hvMagRaw(int16_t *mx, int16_t *my, int16_t *mz) {
  if (!mx || !my || !mz) return;
  *mx = hvMagRawV[0]; *my = hvMagRawV[1]; *mz = hvMagRawV[2];
}

float hvMagFieldUt() {
  const float fx = (float)hvMagRawV[0];
  const float fy = (float)hvMagRawV[1];
  const float fz = (float)hvMagRawV[2];
  return sqrtf(fx * fx + fy * fy + fz * fz);
}

// ============================================================================
// 轴向映射（倒装）
// ============================================================================
static void hvMagSaveMapping() {
  Preferences p;
  if (p.begin("hv2", false)) {
    p.putBool("mag_swap", hvMagSw);
    p.putBool("mag_fx", hvMagFx);
    p.putBool("mag_fy", hvMagFy);
    p.putBool("mag_fz", hvMagFz);
    p.putFloat("mag_dir", hvMagDir);
    p.end();
  }
}

static void hvMagLoadMapping() {
  Preferences p;
  if (!p.begin("hv2", true)) return;
  hvMagSw = p.getBool("mag_swap", kHvMagSwapXY);
  hvMagFx  = p.getBool("mag_fx", kHvMagFlipX);
  hvMagFy  = p.getBool("mag_fy", kHvMagFlipY);
  hvMagFz  = p.getBool("mag_fz", kHvMagFlipZ);
  hvMagDir = p.getFloat("mag_dir", kHvMagDir);
  p.end();
}

bool hvMagSetMapping(bool swapXY, bool flipX, bool flipY, bool flipZ) {
  hvMagSw = swapXY;
  hvMagFx = flipX;
  hvMagFy = flipY;
  hvMagFz = flipZ;
  hvMagSaveMapping();
  Serial.printf("MAG map sw=%d fx=%d fy=%d fz=%d\n", hvMagSw, hvMagFx, hvMagFy, hvMagFz);
  return true;
}

bool hvMagSetDirection(float dir) {
  hvMagDir = (dir < 0.0f) ? -1.0f : 1.0f;
  hvMagSaveMapping();
  Serial.printf("MAG dir=%.0f\n", hvMagDir);
  return true;
}

void hvMagGetMapping(bool *swapXY, bool *flipX, bool *flipY, bool *flipZ) {
  if (swapXY) *swapXY = hvMagSw;
  if (flipX) *flipX = hvMagFx;
  if (flipY) *flipY = hvMagFy;
  if (flipZ) *flipZ = hvMagFz;
}

// ============================================================================
// 校准
// ============================================================================
void hvMagCalStart(uint32_t duration_ms) {
  hvMagCalRun = true;
  hvMagCalT0 = millis();
  hvMagCalDurV = (duration_ms < 5000) ? 5000 : duration_ms;
  for (uint8_t i = 0; i < 3; ++i) {
    hvMagCalMinV[i] = 32767;
    hvMagCalMaxV[i] = -32768;
  }
  Serial.println("MAG: cal start, rotate slowly 2 turns");
}

bool hvMagCalActive() { return hvMagCalRun; }

uint8_t hvMagCalProgress() {
  if (!hvMagCalRun) return 100;
  const uint32_t e = millis() - hvMagCalT0;
  return (uint8_t)clampu32(e * 100u / hvMagCalDurV, 0, 100);
}

bool hvMagCalApply() {
  if (hvMagCalRun) return false;
  for (uint8_t i = 0; i < 3; ++i) {
    if ((int32_t)hvMagCalMaxV[i] - (int32_t)hvMagCalMinV[i] < 200) return false;
  }
  float span[3];
  for (uint8_t i = 0; i < 3; ++i) {
    hvMagOffV[i] = 0.5f * ((float)hvMagCalMinV[i] + (float)hvMagCalMaxV[i]);
    span[i]  = 0.5f * ((float)hvMagCalMaxV[i] - (float)hvMagCalMinV[i]);
  }
  const float avg = (span[0] + span[1] + span[2]) / 3.0f;
  if (avg < 1.0f) return false;
  for (uint8_t i = 0; i < 3; ++i) hvMagScaleV[i] = avg / span[i];

  hvMagCalOK = true;

  Preferences p;
  if (p.begin("hv2", false)) {
    p.putBytes("mag_off", hvMagOffV, sizeof(hvMagOffV));
    p.putBytes("mag_scale", hvMagScaleV, sizeof(hvMagScaleV));
    p.putBool("mag_ok", true);
    p.end();
  }
  Serial.printf("MAG: cal off=%.0f/%.0f/%.0f scale=%.2f/%.2f/%.2f\n",
                hvMagOffV[0], hvMagOffV[1], hvMagOffV[2], hvMagScaleV[0], hvMagScaleV[1], hvMagScaleV[2]);
  return true;
}

bool hvMagCalLoad() {
  Preferences p;
  if (!p.begin("hv2", true)) return false;
  const bool ok = p.getBool("mag_ok", false);
  if (ok) {
    p.getBytes("mag_off", hvMagOffV, sizeof(hvMagOffV));
    p.getBytes("mag_scale", hvMagScaleV, sizeof(hvMagScaleV));
  }
  p.end();
  hvMagCalOK = ok;
  return ok;
}

void hvMagCalReset() {
  hvMagCalOK = false;
  for (uint8_t i = 0; i < 3; ++i) { hvMagOffV[i] = 0.0f; hvMagScaleV[i] = 1.0f; }
  Preferences p;
  if (p.begin("hv2", false)) {
    p.putBool("mag_ok", false);
    p.end();
  }
}

float hvMagCalQuality() {
  if (hvMagCalRun) return 0.0f;
  float min_span = 1e9f;
  for (uint8_t i = 0; i < 3; ++i) {
    const float sp = (float)hvMagCalMaxV[i] - (float)hvMagCalMinV[i];
    if (sp < min_span) min_span = sp;
  }
  return clampf(min_span / 800.0f, 0.0f, 1.0f);
}
