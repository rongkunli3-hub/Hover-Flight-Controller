/**
 * @file telemetry.ino
 * @brief 遥测数据发送模块（WebSocket JSON），20260612
 * 本文件包含发送飞控状态数据到 Web 界面的功能。
 * @brief 淘宝店: 耀坤智联 https://shop35432590.taobao.com/
 * @brief 提供本项目所需电子元器件套件，基础元件仅需9.9元 ；  
 * @brief 哔哩哔哩B站：耀坤智联 ； 
 * @brief 嘉立创开源硬件平台：耀坤无人机（星火计划2026开源项目）
 *        开源工程页：https://oshwhub.com/lindahe/project_sulkgarf
 */

#include "drone_types.h"
#include "config.h"
#include "drone_imu.h"       // 需要 ImuSample 等定义
#include "drone_tof.h"       // VL53L1X 只读测距（tofMm / tofValid / tofStatus）
#include "drone_alt.h"       // 高度估计（altPosM / altVelMps）
#include "drone_althold.h"   // 定高速度环（只计算）
#include "drone_flow.h"       // PMW3901 光流（只读）
#include "drone_flowstab.h"   // 光流增稳（只计算）
#include "drone_takeoff.h"   // 一键起飞
#include "hv_est_alt.h"      // 悬停 v2 高度估计
#include "hv_ctrl_alt.h"     // 悬停 v2 控制器状态
#include "hv_sensors.h"      // 地面零点 / TOF 质量
#include "hv_bmp280.h"       // 气压计
#include "hv_yawhold.h"      // 航向保持
#include "hv_poshold.h"      // 光流定点
#include "hv_lowalt.h"       // 低空漂移抑制
#include <ESPAsyncWebServer.h>   // 新增：提供 AsyncWebSocket 完整定义


// ============================================================
// 遥测相关全局变量
// ============================================================
uint32_t g_last_telem_ms = 0;   // 上次发送遥测时间（毫秒）

// ============================================================
// 辅助函数（被遥测模块自身及其他模块调用，故保留外部链接）
// ============================================================

/**
 * @brief 获取校准状态标签字符串
 */
const char* calStateLabel(uint8_t state) {
  switch (state) {
    case CAL_STATE_LEVEL: return "LEVEL";
    case CAL_STATE_GYRO:  return "GYRO";
    case CAL_STATE_FAIL:  return "FAIL";
    default: return "IDLE";
  }
}

/**
 * @brief 获取故障原因标签字符串
 */
const char* failSafeLabel(uint8_t reason) {
  switch (reason) {
    case FS_CMD_TIMEOUT:   return "CMD_TIMEOUT";
    case FS_WS_DISCONNECT: return "WS_DISCONNECT";
    case FS_IMU_FAIL:      return "IMU_FAIL";
    case FS_TILT_LIMIT:    return "TILT_LIMIT";
    case FS_DT_LIMIT:      return "DT_LIMIT";
    case FS_KILL:          return "KILL";
    case FS_MANUAL:        return "MANUAL";
    case FS_MOTOR_FAIL:    return "MOTOR_FAIL";
    default: return "NONE";
  }
}

/**
 * @brief 获取电机索引标签字符串（用于调试）
 */
const char* motorIndexLabel(uint8_t index) {
  switch (index) {
    case 0: return "M0 FL";
    case 1: return "M1 FR";
    case 2: return "M2 RR";
    case 3: return "M3 RL";
    default: return "M?";
  }
}

// ============================================================
// 遥测发送主函数
// ============================================================

/**
 * @brief 发送遥测数据到 WebSocket 客户端
 * @param dt          控制循环间隔时间（秒）
 * @param rc          当前遥控指令
 * @param cmd_age_ms  遥控指令年龄（毫秒）
 * @param cfg         运行时配置
 * 
 * 注意：此函数依赖外部全局变量：g_last_telem_ms, g_armed, g_roll_deg,
 *       g_pitch_deg, g_yaw_deg, g_motor_last, g_last_fs, g_cal_state,
 *       g_status_msg, g_ws, g_websocket_connected（但此处仅使用 g_ws）
 */
// ============================================================================
// 发送遥测数据（WebSocket JSON）
// ============================================================================
extern bool g_verbose;
extern void hvLogBoth(const char *fmt, ...);   // 串口 1Hz 状态行（默认关，VERBOSE,1 打开）

void sendTelemetry(float dt, const RcCommand &rc, uint32_t cmd_age_ms, const RuntimeConfig &cfg) {
  // ---------------------------------------------------------------------
  // 串口状态行：这套固件正常运行时是静默的（遥测走 WiFi，避免串口拖慢 500Hz），
  // 台架阶段想看"板子还活着吗"就发 VERBOSE,1，每秒一行。
  // ---------------------------------------------------------------------
  if (g_verbose) {
    static uint32_t last_v = 0;
    const uint32_t now_v = millis();
    if (now_v - last_v >= 1000) {
      last_v = now_v;
      hvLogBoth("ST arm=%d r=%.1f p=%.1f y=%.0f z=%.3f vz=%.2f thr=%.2f "
                    "mode=%u st=%u tof=%umm/%d fl=%uq pv=%.2f/%.2f pos=%u goff=%.0f cal=%s\n",
                    g_armed ? 1 : 0, g_roll_deg, g_pitch_deg, g_yaw_deg,
                    hvAltZ(), hvAltVz(), hvCtrlThrottle(),
                    (unsigned)hvCtrlMode(), (unsigned)hvCtrlState(),
                    (unsigned)tofFilteredMm(), tofValid() ? 1 : 0,
                    (unsigned)flowSqual(), hvPosVx(), hvPosVy(),
                    (unsigned)hvPosState(), hvGroundOffsetM() * 1000.0f,
                    calStateLabel(g_cal_state));
    }
  }

  const uint32_t now_ms = millis();
  if ((now_ms - g_last_telem_ms) < cfg.telem_period_ms) return;
  g_last_telem_ms = now_ms;
  
  const float loop_hz = (dt > 1e-6f) ? (1.0f / dt) : 0.0f;
  const float vbatt = readVbatt();  // 需要外部函数 readVbatt()
  
  char vbatt_buf[16];
  if (isFinitef(vbatt)) snprintf(vbatt_buf, sizeof(vbatt_buf), "%.3f", vbatt);
  else snprintf(vbatt_buf, sizeof(vbatt_buf), "null");
  
  const char *cal = calStateLabel(g_cal_state);

  
  char msg_buf[96];
  strncpy(msg_buf, g_status_msg, sizeof(msg_buf)-1);
  msg_buf[sizeof(msg_buf)-1] = '\0';
  
  char buf[2048];
  snprintf(buf, sizeof(buf),
    "{\"type\":\"tel\",\"t\":%lu,\"armed\":%d,\"roll\":%.2f,\"pitch\":%.2f,\"yaw\":%.2f,"
    "\"dt_ms\":%.2f,\"loop_hz\":%.1f,\"cmd_age\":%lu,\"m0\":%.3f,\"m1\":%.3f,\"m2\":%.3f,\"m3\":%.3f,"
    "\"vbatt\":%s,\"tof_p\":%d,\"tof_ok\":%d,\"tof_mm\":%u,\"tof_f\":%u,\"tof_st\":%u,\"alt_ok\":%d,\"alt_m\":%.3f,\"vz\":%.3f,\"ah_on\":%d,\"ah_thr\":%.3f,\"ah_corr\":%.3f,\"ah_base\":%.3f,\"ah_st\":%u,\"fl_p\":%d,\"fl_ok\":%d,\"fl_dx\":%d,\"fl_dy\":%d,\"fl_q\":%u,\"fl_vx\":%.3f,\"fl_vy\":%.3f,\"fl_vok\":%d,\"fst_on\":%d,\"fst_roll\":%.2f,\"fst_pitch\":%.2f,\"fst_st\":%u,\"fst_tr\":%.2f,\"fst_tp\":%.2f,\"tk\":%u,"
    "\"hvmode\":%u,\"hvstate\":%u,\"hvz\":%.3f,\"hvvz\":%.3f,\"hvzsp\":%.3f,\"hvthr\":%.3f,\"hvhover\":%.3f,\"hvcorr\":%.3f,\"hvast\":%u,\"hvgoff\":%.1f,\"hvtofq\":%u,\"tof_sat\":%d,\"hvbaro\":%.2f,\"hvbarook\":%d,\"yh\":%d,\"yherr\":%.1f,\"posst\":%u,\"posx\":%.2f,\"posy\":%.2f,\"pvx\":%.2f,\"pvy\":%.2f,\"pvn\":%lu,\"laon\":%d,\"lavx\":%.2f,\"lavy\":%.2f,\"hvlink\":%d,"
    "\"fs\":%u,\"cal\":\"%s\",\"msg\":\"%s\"}",
    (unsigned long)now_ms, g_armed ? 1 : 0, g_roll_deg, g_pitch_deg, g_yaw_deg,
    dt * 1000.0f, loop_hz, (unsigned long)cmd_age_ms,
    g_motor_last[0], g_motor_last[1], g_motor_last[2], g_motor_last[3],
    vbatt_buf, (int)(tofPresent() ? 1 : 0), (int)(tofValid() ? 1 : 0),
    (unsigned int)tofMm(), (unsigned int)tofFilteredMm(), (unsigned int)tofStatus(),
    (int)(altValid() ? 1 : 0), (double)altPosM(), (double)altVelMps(),
    (int)(altholdEnabled() ? 1 : 0), (double)altholdThrottle(), (double)altholdCorrection(),
    (double)altholdBase(), (unsigned int)altholdState(),
    (int)(flowPresent() ? 1 : 0), (int)(flowOk() ? 1 : 0),
    (int)flowDx(), (int)flowDy(), (unsigned int)flowSqual(),
    (double)flowVxMps(), (double)flowVyMps(), (int)(flowVelValid() ? 1 : 0),
    (int)(flowstabEnabled() ? 1 : 0), (double)flowstabRollDeg(), (double)flowstabPitchDeg(),
    (unsigned int)flowstabState(),
    (double)flowstabTrimRoll(), (double)flowstabTrimPitch(),
    (unsigned int)takeoffState(),
    (unsigned int)hvCtrlMode(), (unsigned int)hvCtrlState(),
    (double)hvAltZ(), (double)hvAltVz(), (double)hvCtrlTargetZ(),
    (double)hvCtrlThrottle(), (double)hvCtrlHover(), (double)hvCtrlCorr(),
    (unsigned int)hvAltStatus(),
    (double)(hvGroundOffsetM() * 1000.0f),
    (unsigned int)hvTofQuality(),
    (int)(tofNearSaturated() ? 1 : 0),
    (double)(hvBaroValid() ? hvBaroAltM() : -999.0),
    (int)(hvBaroValid() ? 1 : 0),
    (int)(hvYawHoldActive() ? 1 : 0), (double)hvYawHoldErrorDeg(),
    (unsigned int)hvPosState(), (double)hvPosX(), (double)hvPosY(),
    (double)hvPosVx(), (double)hvPosVy(), (unsigned long)hvPosSamples(),
    (int)(hvLowAltActive() ? 1 : 0), (double)hvLowAltVx(), (double)hvLowAltVy(),
    (int)(hvCtrlLinkIsLost() ? 1 : 0),
    (unsigned int)g_last_fs, cal, msg_buf);
    
  g_ws.textAll(buf);   // g_ws 需要声明为 extern
}