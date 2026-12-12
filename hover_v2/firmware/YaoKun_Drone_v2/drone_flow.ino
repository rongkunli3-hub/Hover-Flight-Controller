/**
 * @file drone_flow.ino
 * @brief PMW3901 光流只读驱动 —— 2026-12-06
 *
 * 寄存器初值序列来自 PixArt PMW3901 数据手册（公开资料），自行实现。
 * 只读：输出 dx/dy/squal，不做速度换算，不接控制。
 */

#include "drone_flow.h"
#include "config.h"
#include <SPI.h>

// ---------- 硬件 ----------
static const uint8_t  kFlowCs     = 17;          // 板载光流片选
static const uint32_t kFlowSpiHz  = 2000000;     // PMW3901 上限 2MHz
static const uint8_t  kFlowSpiMode = SPI_MODE3;
static const uint32_t kPollMs     = 10;
static const float kFlowMinZ  = 0.10f;   // 光流最低有效高度（PMW3901 约 8cm 起）
static const float kMaxDzJump = 0.12f;   // 50ms 内高度跳变上限，超过则丢弃该帧
static const float kMaxVel    = 1.20f;   // 水平速度合理上限，超过视为异常          // 100Hz 轮询

// ---------- 状态 ----------
static bool     fl_present  = false;
static bool     fl_ok       = false;
static int16_t  fl_dx       = 0;
static int16_t  fl_dy       = 0;
static uint8_t  fl_squal    = 0;
static uint32_t fl_samples  = 0;
static uint32_t fl_last_ms  = 0;
static uint32_t fl_badReads = 0;
// ---- 速度换算 ----
// 来自 Crazyflie kalman_core：每个像素 4.2 度、Npix=30
// v[m/s] = dpixel * z[m] * (4.2deg/Npix) / dt[s]
static const float kRadPerPixel = 0.0620f;   // 实测校准：原 4.2 度(0.0733) 读数偏大 17%，按 20cm/1s 标定
static const float kNpix        = 30.0f;
static const float kVelLpf      = 0.35f;     // 速度低通
static float   fl_accx = 0.0f, fl_accy = 0.0f;
static float   fl_vx   = 0.0f, fl_vy   = 0.0f;
static bool    fl_vok  = false;
static uint32_t fl_vel_ms = 0;
static float    fl_lastZ = 0.0f;
static float    fl_prevZ = 0.0f;
static bool     fl_zInit = false;
static uint32_t fl_lastZms = 0;

// ---- v2 定点模块用的累加器（与上面的 50ms 速度换算互不影响）----
static int32_t  fl_acc_dx   = 0;
static int32_t  fl_acc_dy   = 0;
static uint8_t  fl_acc_q    = 0;
static bool     fl_acc_new  = false;
static uint32_t fl_acc_t0   = 0;

// ---------- 底层读写 ----------
static void flowWrite(uint8_t reg, uint8_t val) {
  SPI.beginTransaction(SPISettings(kFlowSpiHz, MSBFIRST, kFlowSpiMode));
  digitalWrite(kFlowCs, LOW);
  delayMicroseconds(50);
  SPI.transfer((uint8_t)(reg | 0x80));
  delayMicroseconds(50);
  SPI.transfer(val);
  delayMicroseconds(50);
  digitalWrite(kFlowCs, HIGH);
  SPI.endTransaction();
  delayMicroseconds(200);
}

static uint8_t flowRead(uint8_t reg) {
  uint8_t v = 0;
  SPI.beginTransaction(SPISettings(kFlowSpiHz, MSBFIRST, kFlowSpiMode));
  digitalWrite(kFlowCs, LOW);
  delayMicroseconds(50);
  SPI.transfer((uint8_t)(reg & 0x7F));
  delayMicroseconds(500);
  v = SPI.transfer(0x00);
  delayMicroseconds(50);
  digitalWrite(kFlowCs, HIGH);
  SPI.endTransaction();
  delayMicroseconds(200);
  return v;
}

// ---------- 初始化序列（数据手册） ----------
static const uint8_t kInitA[][2] = {
  {0x7F,0x00},{0x61,0xAD},{0x7F,0x03},{0x40,0x00},{0x7F,0x05},{0x41,0xB3},
  {0x43,0xF1},{0x45,0x14},{0x5B,0x32},{0x5F,0x34},{0x7B,0x08},{0x7F,0x06},
  {0x44,0x1B},{0x40,0xBF},{0x4E,0x3F},{0x7F,0x08},{0x65,0x20},{0x6A,0x18},
  {0x7F,0x09},{0x4F,0xAF},{0x5F,0x40},{0x48,0x80},{0x49,0x80},{0x57,0x77},
  {0x60,0x78},{0x61,0x78},{0x62,0x08},{0x63,0x50},{0x7F,0x0A},{0x45,0x60},
  {0x7F,0x00},{0x4D,0x11},{0x55,0x80},{0x74,0x1F},{0x75,0x1F},{0x4A,0x78},
  {0x4B,0x78},{0x44,0x08},{0x45,0x50},{0x64,0xFF},{0x65,0x1F},{0x7F,0x14},
  {0x65,0x67},{0x66,0x08},{0x63,0x70},{0x7F,0x15},{0x48,0x48},{0x7F,0x07},
  {0x41,0x0D},{0x43,0x14},{0x4B,0x0E},{0x45,0x0F},{0x44,0x42},{0x4C,0x80},
  {0x7F,0x10},{0x5B,0x02},{0x7F,0x07},{0x40,0x41},{0x70,0x00}
};

static const uint8_t kInitB[][2] = {
  {0x32,0x44},{0x7F,0x07},{0x40,0x40},{0x7F,0x06},{0x62,0xF0},{0x63,0x00},
  {0x7F,0x0D},{0x48,0xC0},{0x6F,0xD5},{0x7F,0x00},{0x5B,0xA0},{0x4E,0xA8},
  {0x5A,0x50},{0x40,0x80},{0x7F,0x00},{0x5A,0x10},{0x54,0x00}
};

bool flowBegin() {
  pinMode(kFlowCs, OUTPUT);
  digitalWrite(kFlowCs, HIGH);

  SPI.begin(kSpiClk, kSpiMiso, kSpiMosi, kFlowCs);
  delay(40);

  // CS 上电脉冲
  digitalWrite(kFlowCs, HIGH); delay(2);
  digitalWrite(kFlowCs, LOW);  delay(2);
  digitalWrite(kFlowCs, HIGH); delay(2);

  const uint8_t id  = flowRead(0x00);
  const uint8_t inv = flowRead(0x5F);
  Serial.printf("FLOW: id=0x%02X inv=0x%02X\n", id, inv);

  if (id != 0x49 && inv != 0xB6) {
    Serial.println("FLOW: not detected (skip, optional sensor)");
    fl_present = false;
    return false;
  }

  flowWrite(0x3A, 0x5A);      // 软复位
  delay(5);

  // 读一次运动寄存器，清空残留
  flowRead(0x02); flowRead(0x03); flowRead(0x04); flowRead(0x05); flowRead(0x06);
  delay(1);

  for (uint16_t i = 0; i < sizeof(kInitA) / 2; ++i) flowWrite(kInitA[i][0], kInitA[i][1]);
  delay(10);
  for (uint16_t i = 0; i < sizeof(kInitB) / 2; ++i) flowWrite(kInitB[i][0], kInitB[i][1]);

  fl_present  = true;
  fl_ok       = false;
  fl_dx = fl_dy = 0;
  fl_squal    = 0;
  fl_samples  = 0;
  fl_badReads = 0;
  fl_last_ms  = millis();
  fl_vel_ms   = millis();
  fl_acc_dx = fl_acc_dy = 0;
  fl_acc_q = 0;
  fl_acc_new = false;
  fl_acc_t0 = millis();
  fl_accx = fl_accy = 0.0f;
  fl_vx = fl_vy = 0.0f;
  fl_vok = false;
  Serial.println("FLOW: PMW3901 ready (2MHz, mode3, CS=17)");
  return true;
}

void flowUpdate() {
  if (!fl_present) return;

  const uint32_t now = millis();
  if ((now - fl_last_ms) < kPollMs) return;
  fl_last_ms = now;

  uint8_t buf[12];
  SPI.beginTransaction(SPISettings(kFlowSpiHz, MSBFIRST, kFlowSpiMode));
  digitalWrite(kFlowCs, LOW);
  delayMicroseconds(50);
  SPI.transfer(0x16);
  delayMicroseconds(50);
  for (uint8_t i = 0; i < 12; ++i) buf[i] = SPI.transfer(0x00);
  delayMicroseconds(50);
  digitalWrite(kFlowCs, HIGH);
  SPI.endTransaction();

  const uint8_t motion = buf[0];
  const uint8_t obs    = buf[1];
  const int16_t dx = (int16_t)((uint16_t)buf[2] | ((uint16_t)buf[3] << 8));
  const int16_t dy = (int16_t)((uint16_t)buf[4] | ((uint16_t)buf[5] << 8));
  const uint8_t squal = buf[6];

  // 全 0xFF 或全 0x00 说明 SPI 没通
  if (motion == 0xFF && obs == 0xFF && dx == -1 && dy == -1) {
    if (++fl_badReads > 20) { fl_ok = false; }
    return;
  }
  fl_badReads = 0;

  fl_squal = squal;
  if (motion & 0x80) {          // bit7 = 有新的运动数据
    fl_dx = dx;
    fl_dy = dy;
    fl_accx += (float)dx;
    fl_accy += (float)dy;
    fl_acc_dx += dx;
    fl_acc_dy += dy;
    if (squal > fl_acc_q) fl_acc_q = squal;
    fl_acc_new = true;
    ++fl_samples;
  }
  fl_ok = true;

  // ---- 每 50ms 换算一次速度 ----
  if ((now - fl_vel_ms) >= 50) {
    const float dtv = (float)(now - fl_vel_ms) * 0.001f;
    fl_vel_ms = now;
    if (altValid()) { fl_lastZ = altPosM(); fl_lastZms = now; }

    // 三重门限：高度可用 / 高度不低于光流下限 / 高度不跳变 / 速度不异常
    const bool zOk = (altValid() || ((now - fl_lastZms) < 1000)) && (fl_lastZ >= kFlowMinZ);
    bool good = false;
    if (zOk && dtv > 0.005f) {
      const float z = fl_lastZ;
      const bool jump = fl_zInit && (fabsf(z - fl_prevZ) > kMaxDzJump);
      if (!jump) {
        const float k = z * (kRadPerPixel / kNpix) / dtv;
        const float rawx = fl_accx * k;
        const float rawy = fl_accy * k;
        if (fabsf(rawx) <= kMaxVel && fabsf(rawy) <= kMaxVel) {
          fl_vx += kVelLpf * (rawx - fl_vx);
          fl_vy += kVelLpf * (rawy - fl_vy);
          good = true;
        }
      }
      fl_prevZ = z;
      fl_zInit = true;
    }
    if (!good) {
      fl_vok = false;
      fl_vx = 0.0f;
      fl_vy = 0.0f;
    } else {
      fl_vok = true;
    }
    fl_accx = 0.0f;
    fl_accy = 0.0f;
  }

#if 1
  static uint32_t last_dbg = 0;
  if ((now - last_dbg) >= 1000) {
    last_dbg = now;
    Serial.printf("FLOW,dx=%d,dy=%d,q=%u,vx=%.3f,vy=%.3f,vok=%d,n=%lu\n",
                  fl_dx, fl_dy, fl_squal, fl_vx, fl_vy, fl_vok ? 1 : 0,
                  (unsigned long)fl_samples);
  }
#endif
}

bool flowPresent()  { return fl_present; }
bool flowOk()       { return fl_present && fl_ok; }
int16_t flowDx()    { return fl_dx; }
int16_t flowDy()    { return fl_dy; }
uint8_t flowSqual() { return fl_squal; }
uint32_t flowSamples() { return fl_samples; }
bool  flowVelValid() { return fl_present && fl_vok; }

bool flowTakeAccum(int32_t *dx, int32_t *dy, uint16_t *dt_ms, uint8_t *squal) {
  if (!fl_present || !fl_acc_new || dx == nullptr || dy == nullptr || dt_ms == nullptr) return false;

  const uint32_t now = millis();
  const uint32_t dt  = now - fl_acc_t0;

  // 太久没有新帧（悬停时地面纹理差、squal=0、或 SPI 掉了）：丢弃，避免 dt 巨大
  if (dt > 150) {
    fl_acc_dx = fl_acc_dy = 0;
    fl_acc_q = 0;
    fl_acc_new = false;
    fl_acc_t0 = now;
    return false;
  }
  if (dt < 8) return false;   // 太密，等下一次

  *dx = fl_acc_dx;
  *dy = fl_acc_dy;
  *dt_ms = (uint16_t)dt;
  if (squal) *squal = fl_acc_q;

  fl_acc_dx = fl_acc_dy = 0;
  fl_acc_q = 0;
  fl_acc_new = false;
  fl_acc_t0 = now;
  return true;
}
float flowVxMps()   { return fl_vx; }
float flowVyMps()   { return fl_vy; }