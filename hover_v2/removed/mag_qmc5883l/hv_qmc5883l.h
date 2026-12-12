/**
 * @file hv_qmc5883l.h
 * @brief 磁罗盘驱动：兼容 QMC5883P（0x2C）与 QMC5883L（0x0D），含倒装轴向映射
 *
 * 为什么改名/改实现：
 *   本机实际装的是 **QMC5883P**（整体倒装、针脚电气正常），不是文档里写的
 *   QMC5883L。两者寄存器完全不同：
 *
 *     | 项目      | QMC5883L        | QMC5883P          |
 *     |-----------|-----------------|-------------------|
 *     | I2C 地址  | 0x0D            | 0x2C              |
 *     | 芯片 ID   | 无              | 0x00 = 0x80       |
 *     | 数据起址  | 0x00            | 0x01              |
 *     | 状态      | 0x06 bit0 DRDY  | 0x09 bit0 DRDY    |
 *     | 控制1     | 0x09            | 0x0A              |
 *     | 控制2     | 0x0A            | 0x0B              |
 *
 *   倒装（绕水平轴 180°）会让 Z 轴反号，另一个水平轴也反号。哪一根反，
 *   光看照片判断不了，必须用 `docs/05` 的"三姿态验证法"实测，
 *   然后发 `MAGMAP,<swap>,<fx>,<fy>,<fz>` 改过来（存 NVS，不用重编译）。
 *
 * 用途：只给偏航做**慢修正**，默认关闭（HV2_USE_MAG=0）。
 */
#ifndef HV_QMC5883L_H_
#define HV_QMC5883L_H_

#include <Arduino.h>

bool  hvMagBegin();
void  hvI2cScan();                   // 扫描 I2C 总线（诊断用，也用于 I2CSCAN 命令）
void  hvMagUpdate();                 // 50Hz 限速
// 重力方向（机体坐标）：由主循环用 IMU 加速度低通得到。
// 航向的倾斜补偿必须用"和磁罗盘同一坐标系"的重力方向，不能靠欧拉角反推，
// 否则 IMU 轴映射/符号一变，航向就会随俯仰跳。
void  hvMagAccelUpdate(float ax_g, float ay_g, float az_g, float dt);
bool  hvMagPresent();
bool  hvMagValid();
float hvMagHeadingDeg();             // 倾斜补偿后的航向（0~360，顺时针为正）
void  hvMagRaw(int16_t *mx, int16_t *my, int16_t *mz);   // 已做轴向映射的原始值
float hvMagFieldUt();                // 磁场强度（判断干扰/校准质量）
uint32_t hvMagSamples();

uint8_t hvMagChipType();             // 0=未检测到 1=QMC5883L 2=QMC5883P
uint8_t hvMagI2cAddr();              // 实际探测到的地址

// 轴向映射：倒装/换向时改这里，立即生效并写 NVS
bool  hvMagSetMapping(bool swapXY, bool flipX, bool flipY, bool flipZ);
void  hvMagGetMapping(bool *swapXY, bool *flipX, bool *flipY, bool *flipZ);
bool  hvMagSetDirection(float dir);  // +1 顺时针增大 / -1 反向（存 NVS）

// 校准：水平缓慢转两圈（约 15s），记录各轴 min/max
void  hvMagCalStart(uint32_t duration_ms);
bool  hvMagCalActive();
uint8_t hvMagCalProgress();          // 0~100
bool  hvMagCalApply();               // 用本次采集结果生成偏移/比例并保存
bool  hvMagCalLoad();                // 从 NVS 读取上次校准
void  hvMagCalReset();
bool  hvMagCalibrated();
float hvMagCalQuality();             // 0~1，越接近 1 说明三轴覆盖越均匀

#endif // HV_QMC5883L_H_
