/**
 * @file hv_bmp280.h
 * @brief BMP280 气压计驱动（I2C0，与 IMU/磁罗盘共用总线）
 *
 * 定位：只做"相对高度变化"的慢参考，不参与主高度环。
 *   理由：8520 空心杯 + 65mm 桨的气流会直接吹到 PCB 中央的气压孔，
 *   螺旋桨一转，气压读数就会抖 0.3~1m；只用它做慢修正或无 TOF 时的兜底。
 *
 * 地址：模块常见 0x76 / 0x77，begin() 会两个都试。
 * 接线：与 MPU6050 同一组 I2C0（SDA=GPIO9, SCL=GPIO8）。
 */
#ifndef HV_BMP280_H_
#define HV_BMP280_H_

#include <Arduino.h>

bool  hvBaroBegin();
void  hvBaroUpdate();              // 10Hz 限速，内部非阻塞
bool  hvBaroPresent();
bool  hvBaroValid();
float hvBaroPressurePa();
float hvBaroTempC();
float hvBaroAltM();                // 相对基准点的海拔差（m），未标定时为 0
void  hvBaroSetReference();        // 把当前气压设为 0 高度
uint32_t hvBaroSamples();
uint8_t hvBaroAddr();

#endif // HV_BMP280_H_
