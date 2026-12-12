/**
 * @file YaoKun_Drone_v2.ino
 * @brief 耀坤飞控主程序 -主入口
 * @version 1.0 (20260613)
 * @brief 淘宝店: 耀坤智联 https://shop35432590.taobao.com/
 * @brief 提供本项目所需电子元器件套件，基础元件仅需9.9元 ； 
 * @brief 哔哩哔哩B站：耀坤智联 ； 
 * @brief 嘉立创开源硬件平台：耀坤无人机（星火计划2026开源项目）
 *        开源工程页：https://oshwhub.com/lindahe/project_sulkgarf
 *
 * 本文件包含：系统初始化、主循环、WiFi/Web服务器启动、姿态控制循环(controlStep)、
 * 电压监测与告警、校准辅助函数（状态管理）、电池电压读取等。
 * 其他功能（遥控指令、WebSocket命令、PID参数存储、故障保护、遥测发送等）已拆分至独立模块。
 * 
 * 编译前请确保以下文件存在且正确：
 *   - drone_types.h     (类型、枚举、跨模块声明)
 *   - config.h          (硬件引脚和系统常量)
 *   - drone_led.h       (LED 驱动头文件)
 *   - drone_buzzer.h    (蜂鸣器驱动头文件)
 *   - drone_imu.h       (IMU 驱动类声明)
 *   - drone_pid.h       (PID 类)
 *   - hardware.ino      (硬件实现)
 *   - storage.ino       (参数存储模块)
 *   - control.ino       (飞控控制算法)
 *   - failsafe.ino      (故障保护与解锁状态机)
 *   - telemetry.ino     (遥测数据发送模块)
 *   - rc.ino            (遥控指令存储与WebSocket 命令处理)  
 *   - drone_web_ui.h    (网页界面)
 */

#include <Arduino.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Preferences.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <Wire.h>

// 可选的本地STA配置：wifi_secrets.h已被.gitignore排除，WiFi密码不进入Git。
// 没有该文件或SSID为空时，仅启用原有AP热点，不影响原来的使用方式。
#if __has_include("wifi_secrets.h")
#include "wifi_secrets.h"
#endif
#ifndef WIFI_STA_SSID
#define WIFI_STA_SSID ""
#define WIFI_STA_PASSWORD ""
#endif
#include <math.h>
#include <string.h>

// 【欠压复位(brownout)禁用】—— 参考耀坤整理版 flix 的 power.ino 同款机制：
//   1S 锂电 + LDO 的压差余量很小，"即将离地"时四颗电机同时满载，浪涌电流会把
//   3.3V 轨拉塌；ESP32-S3 内部欠压检测（阈值约 2.43V，寄存器硬件层）一旦触发
//   就强制芯片复位 = 飞机在空中重启 = 必炸机。固件软件层拦不住它，只能在上电
//   早期把 RTC 控制器里的 brownout 使能位清掉。
//   ⚠️ 副作用：真欠压时芯片不再复位，可能跑到电压低于电池安全线——
//   三级蜂鸣告警（updateVoltageAlert）仍在，落不落地由飞手判断。
//   踩坑记录（2026-10-23）：地面推油即将离地必重启、手上推大油门不重启，
//   即此 brownout 触发的典型症状；关掉后复测通过。
#include <soc/soc.h>             // ESP32-S3 寄存器底层定义
#include <soc/rtc_cntl_reg.h>    // RTC 控制器寄存器（brownout 使能位在这里）
#include <esp32-hal-ledc.h>
#include "drone_types.h"
#include "config.h"

// ============================================================================
// 包含其他模块头文件
// ============================================================================
#include "drone_led.h"       // LED 驱动（红绿蓝）
#include "drone_buzzer.h"    // 蜂鸣器驱动
#include "drone_pid.h"       // PID 控制器类
#include "drone_imu.h"       // IMU 驱动类声明
#include "drone_tof.h"       // VL53L1X 激光测距（只读）
#include "drone_alt.h"       // 高度估计（只读，不接油门）
#include "drone_althold.h"   // 定高速度环（PI + 保护）
#include "drone_flow.h"       // PMW3901 光流（只读）
#include "drone_flowstab.h"   // 光流增稳（默认只计算）
#include "drone_poshold.h"    // 光流定点保持（定高/一键起飞时接管）
#include "drone_log.h"       // 内存日志（/log）
#include "drone_takeoff.h"   // 一键起飞
#include "drone_web_ui.h"    // 静态网页

// ============================================================================
// 悬停定高 v2 模块（见 hover_v2/docs/02_悬停定高开发计划.md）
//   hv_sensors : TOF 倾斜补偿 + 地面零点 + 加速度投影
//   hv_est_alt : 高度/垂直速度卡尔曼
//   hv_ctrl_alt: 定高状态机与串级控制
//   hv_bmp280  : 气压计（只做慢参考/记录）
//   hv_qmc5883l: 磁罗盘（航向修正，默认关闭）
//   hv_log     : 50Hz 环形日志（/log.csv）
//   hv_web_app : /fly 键盘控制台
// ============================================================================
#include "hv_config.h"
#include "hv_est_alt.h"
#include "hv_ctrl_alt.h"
#include "hv_sensors.h"
#include "hv_bmp280.h"
#include "hv_log.h"
#include "hv_yawhold.h"
#include "hv_poshold.h"
#include "hv_lowalt.h"
#include "hv_diag.h"     // I2C 扫描（诊断用）
#include "hv_web_app.h"

// 双路日志：定义在文件后部，但 wifiBegin() 等靠前函数也要用，
// 所以声明与宏都提到这里（宏必须先于使用点定义）。
void hvLogBoth(const char *fmt, ...);
#define SLOG(...) hvLogBoth(__VA_ARGS__)   // 必须早于所有使用点

// ============================================================================
// RC 遥控指令存储（临界区保护）
// ============================================================================
bool g_websocket_connected = false;   // WebSocket 连接标志（控制蓝色LED）
volatile uint16_t g_ws_client_count = 0;  // 当前 WebSocket 客户端数量

// ============================================================================
// 全局变量（飞控状态、PID 对象、传感器数据等）
// ============================================================================
static AsyncWebServer g_server(80);            // HTTP 服务器
AsyncWebSocket g_ws("/ws");             // WebSocket 对象
static ImuDriver g_imu;                        // IMU 驱动（自动检测 MPU6050/6500）
static MadgwickImu g_ahrs_madgwick;            // Madgwick 姿态解算器
static MahonyImu g_ahrs_mahony;                // Mahony 姿态解算器
static uint32_t g_stationary_start_ms = 0;     // 静止开始时间（用于自动水平校准）

float g_roll_deg = 0.0f, g_pitch_deg = 0.0f, g_yaw_deg = 0.0f;  // 当前姿态（度）
static bool g_comp_init = false;       // 互补滤波是否已初始化
static float g_comp_roll_deg=0, g_comp_pitch_deg=0, g_comp_yaw_deg=0; // 互补滤波姿态
bool g_takeoff_sounded = false;  // 是否已播放起飞音效
bool g_verbose = false;          // 串口 1Hz 状态行开关（VERBOSE,1 打开）
// 电压告警相关
static uint8_t g_voltage_alert_level = 0;   // 0=正常,1=低,2=严重,3=危急
static uint32_t g_last_voltage_check_ms = 0;

static volatile uint8_t g_cal_request = CAL_REQ_NONE;       // 校准请求
static portMUX_TYPE g_calMux = portMUX_INITIALIZER_UNLOCKED;
uint8_t g_cal_state = CAL_STATE_IDLE;               // 校准状态
static uint32_t g_cal_state_until_ms = 0;                  // 校准状态结束时间
char g_status_msg[96] = "";                         // 状态消息
void setStatusMsg(const char *msg);
void setStatusMsgFs(uint8_t reason);

// ============================================================================
// 辅助函数声明（实现见本文件末尾）
// ============================================================================
static void wifiStartAp();
static void webServerStart();
static void updateVoltageAlert();
static void applyVoltageLed();
static void controlStep(float dt);


// ============================================================================
// 电池电压读取
// ============================================================================
float readVbatt() {
  if (kVbattAdcPin < 0) return NAN;
#if defined(ARDUINO_ARCH_ESP32)
  const uint32_t mv = analogReadMilliVolts(kVbattAdcPin);
  return ((float)mv / 1000.0f) * kVbattDividerRatio;
#else
  return NAN;
#endif
}

// ============================================================================
// 校准相关函数
// ============================================================================
void requestCalibration(uint8_t req) {
  portENTER_CRITICAL(&g_calMux);
  if (g_cal_request == CAL_REQ_NONE) g_cal_request = req;
  portEXIT_CRITICAL(&g_calMux);
}

static uint8_t takeCalibrationRequest() {
  uint8_t req = CAL_REQ_NONE;
  portENTER_CRITICAL(&g_calMux);
  req = g_cal_request;
  g_cal_request = CAL_REQ_NONE;
  portEXIT_CRITICAL(&g_calMux);
  return req;
}

static void setCalState(uint8_t state, uint32_t hold_ms) {
  g_cal_state = state;
  if (hold_ms > 0) g_cal_state_until_ms = millis() + hold_ms;
  else g_cal_state_until_ms = 0;
}

static void updateCalState(uint32_t now_ms) {
  if (g_cal_state_until_ms == 0) return;
  if ((int32_t)(now_ms - g_cal_state_until_ms) >= 0) {
    g_cal_state = CAL_STATE_IDLE;
    g_cal_state_until_ms = 0;
  }
}

void setStatusMsg(const char *msg) {
  if (msg == nullptr) g_status_msg[0] = '\0';
  else { strncpy(g_status_msg, msg, sizeof(g_status_msg)-1); g_status_msg[sizeof(g_status_msg)-1] = '\0'; }
}

void setStatusMsgFs(uint8_t reason) {
  if (reason == FS_NONE) setStatusMsg("DISARMED");
  else { char buf[64]; snprintf(buf, sizeof(buf), "FAILSAFE: %s", failSafeLabel(reason)); setStatusMsg(buf); }
}

// ============================================================================
// WiFi 与 Web 服务器
// ============================================================================
static bool g_sta_was_connected = false;
static uint32_t g_sta_last_retry_ms = 0;

static bool wifiStaConfigured() {
  return WIFI_STA_SSID[0] != '\0';
}

static void wifiStaBegin() {
  g_sta_last_retry_ms = millis();
  Serial.print("STA connecting to SSID: "); Serial.println(WIFI_STA_SSID);
  // 不在setup()中等待连接结果，避免路由器离线时阻塞飞控初始化。
  if (WIFI_STA_PASSWORD[0] != '\0') WiFi.begin(WIFI_STA_SSID, WIFI_STA_PASSWORD);
  else WiFi.begin(WIFI_STA_SSID);  // 支持开放网络；是否可用仍取决于2.4GHz和认证方式。
}

static void wifiStartAp() {
  // AP+STA：家里/热点调试走STA，原YaoKun_Drone热点始终作为备用入口。
  WiFi.persistent(false);          // 不把每次运行时连接状态写入Flash。
  // 没有配置STA时只用AP，避免AP_STA模式下无意义的射频切换。
  if (wifiStaConfigured()) WiFi.mode(WIFI_AP_STA);
  else WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);            // 降低遥控链路的省电延迟。
  WiFi.setHostname("YaoKun-Drone");
  WiFi.softAP(kApSsid, kApPass);
  delay(100);
  SLOG("AP IP: %s\n", WiFi.softAPIP().toString().c_str());
  SLOG("AP channel: %u\n", (unsigned)WiFi.channel());

  // mDNS：STA 模式下 DHCP 每次给的 IP 都可能变，用固定名字访问更省事。
  // 访问 http://yaokun.local/fly （Windows 需 Bonjour，macOS/iOS/安卓原生支持）
  if (MDNS.begin("yaokun")) {
    MDNS.addService("http", "tcp", 80);
    SLOG("mDNS: http://yaokun.local/fly\n");
  } else {
    SLOG("mDNS: start failed (用 IP 访问)\n");
  }

  if (wifiStaConfigured()) {
    WiFi.setAutoReconnect(true);
    wifiStaBegin();
  } else {
    Serial.println("STA disabled: set WIFI_STA_SSID in wifi_secrets.h to enable");
  }
}

static void wifiStaUpdate() {
  if (!wifiStaConfigured()) return;
  const uint32_t now_ms = millis();
  static uint32_t last_poll_ms = 0;
  if (now_ms - last_poll_ms < 500) return;
  last_poll_ms = now_ms;

  const bool connected = (WiFi.status() == WL_CONNECTED);
  if (connected && !g_sta_was_connected) {
    Serial.print("STA connected. IP: "); Serial.println(WiFi.localIP());
    Serial.printf("AP channel now: %u\n", (unsigned)WiFi.channel());
    Serial.print("Ready. Open http://"); Serial.print(WiFi.localIP()); Serial.println('/');
  } else if (!connected && g_sta_was_connected) {
    Serial.println("STA disconnected; AP remains available at 192.168.4.1");
  }
  g_sta_was_connected = connected;

  // 自动重连之外再做低频兜底；断线时不阻塞loop()，也不影响AP。
  if (!connected && now_ms - g_sta_last_retry_ms >= 30000) {
    // 重试会触发一次射频扫描，AP 客户端可能瞬间抖动；30秒足够慢，
    // 也能避免热点不在线时每15秒干扰一次AP。
    Serial.printf("STA retry... status=%d\n", (int)WiFi.status());
    WiFi.disconnect(false, false);
    wifiStaBegin();
  }
}

static void webServerStart() {
  g_ws.onEvent(onWsEvent);
  g_server.addHandler(&g_ws);
  // 根路径直接进飞行控制台：手机/电脑只需输入 IP，不用记 /fly。
  // 旧调试首页挪到 /index，功能不变。
  g_server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncWebServerResponse *response = request->beginResponse(302, "text/plain", "");
    response->addHeader("Location", "/fly");
    response->addHeader("Cache-Control", "no-store");
    request->send(response);
  });
  g_server.on("/index", HTTP_GET, [](AsyncWebServerRequest *request) {
    // 禁止浏览器缓存旧网页：固件更新后必须能立刻看到新的设置项。
    AsyncWebServerResponse *response = request->beginResponse_P(200, "text/html", kIndexHtml);
    response->addHeader("Cache-Control", "no-store, no-cache, must-revalidate");
    response->addHeader("Pragma", "no-cache");
    response->addHeader("Expires", "0");
    request->send(response);
  });
  g_server.on("/version", HTTP_GET, [](AsyncWebServerRequest *request) {
    // 用于确认设备上跑的是不是包含“蜂鸣器音量 + VL53L1X 测距”的新固件。
    // 带编译时间：刷完固件访问 /version 就能确认"到底是不是刚烧的这一版"。
    static char ver[96];
    snprintf(ver, sizeof(ver), "YaoKun_Drone_v2 v2.0 built %s %s", __DATE__, __TIME__);
    AsyncWebServerResponse *response = request->beginResponse(200, "text/plain", ver);
    response->addHeader("Cache-Control", "no-store");
    request->send(response);
  });
  g_server.on("/log", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncResponseStream *resp = request->beginResponseStream("text/plain; charset=utf-8");
    resp->addHeader("Cache-Control", "no-store");
    const uint16_t n = dlogCount();
    resp->printf("# YaoKun_Drone log, %u lines\n", (unsigned)n);
    char line[144];
    for (uint16_t i = 0; i < n; ++i) {
      dlogGetLine(i, line, sizeof(line));
      resp->println(line);
    }
    request->send(resp);
  });  g_server.on("/health", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/plain", "OK");
  });

  // ------------------------------------------------------------------------
  // 地址速查页：手机浏览器打开 http://<IP>/info 就能看到当前所有入口。
  // 用途：STA 模式下 DHCP 地址会变，这里直接给出可点击的完整地址。
  // ------------------------------------------------------------------------
  g_server.on("/info", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncResponseStream *resp = request->beginResponseStream("text/plain; charset=utf-8");
    resp->addHeader("Cache-Control", "no-store");
    const String apIp  = WiFi.softAPIP().toString();
    const String staIp = (WiFi.status() == WL_CONNECTED)
                           ? WiFi.localIP().toString() : String("(未连接)");
    resp->printf("host    : YaoKun-Drone\n");
    resp->printf("AP SSID : %s\n", kApSsid);
    resp->printf("AP IP   : %s\n", apIp.c_str());
    resp->printf("STA IP  : %s\n", staIp.c_str());
    resp->printf("RSSI    : %d dBm\n", (int)WiFi.RSSI());
    resp->printf("AP 入口 : http://%s/   (自动进 /fly)\n", apIp.c_str());
    if (WiFi.status() == WL_CONNECTED) {
      resp->printf("STA 入口: http://%s/\n", staIp.c_str());
    }
    resp->printf("mDNS    : http://yaokun.local/fly  (安卓浏览器多数不解析)\n");
    resp->printf("版本    : %s %s\n", __DATE__, __TIME__);
    request->send(resp);
  });

  // ------------------------------------------------------------------------
  // 悬停控制台（键盘/触屏）。与首页分离，避免影响原有调试页面。
  // 源文件：hover_v2/web/controller.html（tools/embed_web.py 生成头文件）
  // ------------------------------------------------------------------------
  g_server.on("/fly", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncWebServerResponse *response = request->beginResponse_P(200, "text/html", kHvAppHtml);
    response->addHeader("Cache-Control", "no-store, no-cache, must-revalidate");
    response->addHeader("Pragma", "no-cache");
    request->send(response);
  });

  // ------------------------------------------------------------------------
  // 50Hz 日志 CSV：调参/复盘用，直接下载到电脑画图
  // ------------------------------------------------------------------------
  g_server.on("/log.csv", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncResponseStream *resp = request->beginResponseStream("text/csv; charset=utf-8");
    resp->addHeader("Cache-Control", "no-store");
    resp->print(
      "t_s,mode,state,flags,z_mm,vz_mm,zsp_mm,vzsp_mm,thr,hover,corr,"
      "roll,pitch,yaw,tof_mm,acc_cms2,vx_mm,vy_mm\n");
    const uint16_t n = hvLogCount();
    const uint32_t t0 = (n > 0) ? hvLogAt(0)->t10ms : 0;
    for (uint16_t i = 0; i < n; ++i) {
      const HvLogRec *r = hvLogAt(i);
      if (!r) continue;
      // t10ms 会回绕（655s），这里按 16 位差值展开成秒，够一次飞行用
      const uint16_t dt10 = (uint16_t)(r->t10ms - (uint16_t)t0);
      resp->printf("%.2f,%u,%u,%u,%d,%d,%d,%d,%.3f,%.3f,%.3f,%.1f,%.1f,%.1f,%u,%d,%d,%d\n",
                   (double)(dt10 * 0.01f),
                   (unsigned)r->mode, (unsigned)r->state, (unsigned)r->flags,
                   (int)r->z_mm, (int)r->vz_mm, (int)r->zsp_mm, (int)r->vzsp_mm,
                   r->thr_pm / 1000.0f, r->hover_pm / 1000.0f, r->corr_pm / 1000.0f,
                   r->roll_d10 / 10.0f, r->pitch_d10 / 10.0f, r->yaw_d10 / 10.0f,
                   (unsigned)r->tof_mm, (int)r->acc_cms2, (int)r->vx_mm, (int)r->vy_mm);
    }
    request->send(resp);
  });
  g_server.begin();
}

// ============================================================================
// 电压告警更新函数（根据电压等级控制蜂鸣器）
// ============================================================================
static void updateVoltageAlert() {
  float vbatt = readVbatt();
  if (!isFinitef(vbatt)) {
    if (g_voltage_alert_level != 0) {
      g_voltage_alert_level = 0;
      buzzerStopLoop();
    }
    return;
  }
  uint8_t new_level = 0;
  // 1S 电池阈值（满电4.2V）
  if (vbatt < 3.3f) new_level = 3;
  else if (vbatt < 3.5f) new_level = 2;
  else if (vbatt < 3.7f) new_level = 1;
  else new_level = 0;
  if (new_level != g_voltage_alert_level) {
    g_voltage_alert_level = new_level;
    buzzerStopLoop();
    if (new_level > 0) {
      switch (new_level) {
        case 1: buzzerPlay(BUZ_VOLT_ALERT_SLOW); break;
        case 2: buzzerPlay(BUZ_VOLT_ALERT_MED); break;
        case 3: buzzerPlay(BUZ_VOLT_ALERT_FAST); break;
      }
    }
  }
}

// ============================================================================
// 电压告警 LED 覆盖函数（覆盖原有红绿蓝LED显示）
// ============================================================================
static void applyVoltageLed() {
  if (g_voltage_alert_level == 0) return;
  uint32_t now_ms = millis();
  bool red_on = false, green_on = false, blue_on = false;
#if kLedSingle
  // ---------- 单灯板型（火龙果 2.0）----------
  // 只有一颗灯，颜色语义已经丢失（红/绿/蓝都合成同一种亮度），所以三级告警
  // 改用"闪频"区分：1 级最慢、2 级中等、3 级最快。现场配合蜂鸣器音调
  // （慢/中/急三档，见 drone_buzzer.h）双通道判断电量等级。
  switch (g_voltage_alert_level) {
    case 1: red_on = (now_ms % 1600) < 800; break;   // 1 级：慢闪 0.8s 亮 / 0.8s 灭
    case 2: red_on = (now_ms % 800)  < 400; break;   // 2 级：中闪 0.4s 亮 / 0.4s 灭
    case 3: red_on = (now_ms % 300)  < 150; break;   // 3 级：快闪 0.15s 亮 / 0.15s 灭
  }
#else
  // ---------- 三灯板型（S3 / mini 系列）：保留原有颜色语义 ----------
  switch (g_voltage_alert_level) {
    case 1:  // 蓝色慢闪
      blue_on = (now_ms % 1000) < 500;
      break;
    case 2:  // 绿色慢闪
      green_on = (now_ms % 1000) < 500;
      break;
    case 3:  // 红绿蓝快闪
      red_on = green_on = blue_on = (now_ms % 500) < 250;
      break;
  }
#endif
  // 统一走 ledOutput()：三灯 / 单灯的全部差异收敛在 drone_led.h 里，
  // 这里只表达"哪一路要亮"，不再直接 ledcWrite 引脚（-1 负引脚保护由下层负责）。
  ledOutput(red_on ? 1.0f : 0.0f, green_on ? 1.0f : 0.0f, blue_on);
}

// ============================================================================
// 核心控制循环（姿态解算、PID、混控）
// ============================================================================
static void controlStep(float dt) {
  applyTuningsIfDirty();
  RuntimeConfig cfg;
  FilterMode imu_mode = kFilterMode;
  portENTER_CRITICAL(&g_cfgMux);
  cfg = g_config;
  imu_mode = g_filter_mode;
  portEXIT_CRITICAL(&g_cfgMux);
  RcCommand rc = getRcCommand();
  const uint32_t now_ms = millis();
  updateCalState(now_ms);
  const uint32_t cmd_age_ms = (rc.last_ms == 0) ? 0xFFFFFFFFUL : (now_ms - rc.last_ms);

  // 处理紧急停止请求
  bool kill = false; uint8_t kill_reason = FS_KILL;
  portENTER_CRITICAL(&g_killMux);
  if (g_kill_pending) { kill = true; kill_reason = g_kill_reason; g_kill_pending = false; }
  portEXIT_CRITICAL(&g_killMux);
  if (kill) {
    buzzerPlay(BUZ_KILL);   //蜂鸣器报警：紧急停止 (KILL)	收到 kill 请求，BUZ_KILL（专用）
    disarmNow(kill_reason);
    g_led_mode = LED_FAILSAFE;
    sendTelemetry(dt, rc, cmd_age_ms, cfg);
    return;
  }

  // 电机测试模式优先
  MotorTestState mt;
  if (getMotorTestState(&mt)) {
    if (mt.until_ms != 0 && (int32_t)(now_ms - mt.until_ms) >= 0) { stopMotorTest(); motorsWriteAll(0,0,0,0); }
    else {
      float m0=0,m1=0,m2=0,m3=0;
      switch(mt.index) {
        case 0: m0=mt.throttle; break;
        case 1: m1=mt.throttle; break;
        case 2: m2=mt.throttle; break;
        case 3: m3=mt.throttle; break;
      }
      motorsWriteAll(m0,m1,m2,m3);
      g_led_mode = LED_DISARMED;
      char msg[48]; snprintf(msg, sizeof(msg), "MOTOR TEST: %s", motorIndexLabel(mt.index));
      setStatusMsg(msg);
      sendTelemetry(dt, rc, cmd_age_ms, cfg);
    }
    return;
  }

  // 时间有效性检查
  if (dt <= 0.0f || dt > kDtMaxSec) {
    disarmNow(FS_DT_LIMIT);  
    g_led_mode = LED_FAILSAFE;
    buzzerPlay(BUZ_FAST_ALARM);    //故障报警① dt 超限 
    sendTelemetry(dt, rc, cmd_age_ms, cfg);
    return;
  }

  // 读取 IMU 数据
  ImuSample s;
  if (!g_imu.read(&s)) {
    disarmNow(FS_IMU_FAIL);
    g_led_mode = LED_FAILSAFE;
    buzzerPlay(BUZ_FAST_ALARM);   //故障报警② IMU 读取失败
    sendTelemetry(dt, rc, cmd_age_ms, cfg);
    return;
  }

  const float gx_rads = s.gx_dps * (float)M_PI / 180.0f;
  const float gy_rads = s.gy_dps * (float)M_PI / 180.0f;
  const float gz_rads = s.gz_dps * (float)M_PI / 180.0f;

  // 计算加速度计信任度（用于自适应滤波器）
  float acc_trust = 0.0f;
  const float acc_norm = sqrtf(s.ax_g*s.ax_g + s.ay_g*s.ay_g + s.az_g*s.az_g);
  if (isFinitef(acc_norm)) {
    const float dev = fabsf(acc_norm - 1.0f);
    if (kAccTrustLo > kAccTrustHi) acc_trust = (kAccTrustLo - dev) / (kAccTrustLo - kAccTrustHi);
    else acc_trust = (dev <= kAccTrustHi) ? 1.0f : 0.0f;
    acc_trust = clampf(acc_trust, 0.0f, 1.0f);
  }

  // 滤波器模式切换（保持姿态连续）
  static FilterMode active_mode = kFilterMode;
  if (imu_mode != active_mode) {
    float r0=0,p0=0,y0=0;
    if (active_mode == FILTER_MADGWICK) g_ahrs_madgwick.getEulerDeg(&r0,&p0,&y0);
    else if (active_mode == FILTER_MAHONY) g_ahrs_mahony.getEulerDeg(&r0,&p0,&y0);
    else { r0=g_comp_roll_deg; p0=g_comp_pitch_deg; y0=g_comp_yaw_deg; }
    g_ahrs_madgwick.setEulerDeg(r0,p0,y0);
    g_ahrs_mahony.reset(); g_ahrs_mahony.setEulerDeg(r0,p0,y0);
    g_comp_init=true; g_comp_roll_deg=r0; g_comp_pitch_deg=p0; g_comp_yaw_deg=y0;
    active_mode = imu_mode;
  }

  // 姿态解算
  float roll_raw=0, pitch_raw=0, yaw_raw=0;
  if (active_mode == FILTER_MADGWICK) {
    float beta_use = kMadgwickBetaMin + acc_trust * (kMadgwickBetaMax - kMadgwickBetaMin);
    beta_use = clampf(beta_use, kMadgwickBetaMin, kMadgwickBetaMax);
    g_ahrs_madgwick.setBeta(beta_use);
    g_ahrs_madgwick.update(gx_rads, gy_rads, gz_rads, s.ax_g, s.ay_g, s.az_g, dt);
    g_ahrs_madgwick.getEulerDeg(&roll_raw, &pitch_raw, &yaw_raw);
  } else if (active_mode == FILTER_MAHONY) {
    g_ahrs_mahony.update(gx_rads, gy_rads, gz_rads, s.ax_g, s.ay_g, s.az_g, dt, acc_trust);
    g_ahrs_mahony.getEulerDeg(&roll_raw, &pitch_raw, &yaw_raw);
  } else {
    float acc_roll=0, acc_pitch=0;
    accelToRollPitchDeg(s, &acc_roll, &acc_pitch);
    if (!g_comp_init || !isFinitef(g_comp_roll_deg)) {
      g_comp_roll_deg=acc_roll; g_comp_pitch_deg=acc_pitch; g_comp_yaw_deg=0; g_comp_init=true;
    } else {
      g_comp_roll_deg += s.gx_dps * dt;
      g_comp_pitch_deg += s.gy_dps * dt;
      g_comp_yaw_deg += s.gz_dps * dt;
      const float alpha_use = clampf(1.0f - (1.0f - kCompAlpha) * acc_trust, kCompAlpha, 1.0f);
      g_comp_roll_deg = alpha_use * g_comp_roll_deg + (1.0f - alpha_use) * acc_roll;
      g_comp_pitch_deg = alpha_use * g_comp_pitch_deg + (1.0f - alpha_use) * acc_pitch;
    }
    roll_raw = g_comp_roll_deg; pitch_raw = g_comp_pitch_deg; yaw_raw = g_comp_yaw_deg;
  }

  if (!isFinitef(roll_raw) || !isFinitef(pitch_raw) || !isFinitef(yaw_raw)) {
    disarmNow(FS_IMU_FAIL);
    g_led_mode = LED_FAILSAFE;
    buzzerPlay(BUZ_FAST_ALARM);   //故障报警③	姿态解算无效	roll_raw/pitch_raw/yaw_raw 非有限值
    sendTelemetry(dt, rc, cmd_age_ms, cfg);
    return;
  }

  // 静态状态检测（用于自动水平校准）
  const bool stationary_now = isImuStationary(s);
  if (!g_armed && stationary_now) { if (g_stationary_start_ms == 0) g_stationary_start_ms = now_ms; } else g_stationary_start_ms = 0;
  float use_roll = roll_raw, use_pitch = pitch_raw;
  if (!g_armed && g_stationary_start_ms != 0 && (now_ms - g_stationary_start_ms) >= kRelevelHoldMs) {
    float acc_roll=0, acc_pitch=0; accelToRollPitchDeg(s, &acc_roll, &acc_pitch);
    if (isFinitef(acc_roll) && isFinitef(acc_pitch)) {
      use_roll = acc_roll; use_pitch = acc_pitch;
      g_ahrs_madgwick.setEulerDeg(use_roll, use_pitch, yaw_raw);
      g_ahrs_mahony.reset(); g_ahrs_mahony.setEulerDeg(use_roll, use_pitch, yaw_raw);
      g_comp_init=true; g_comp_roll_deg=use_roll; g_comp_pitch_deg=use_pitch; g_comp_yaw_deg=yaw_raw;
    }
  }

  // 处理校准请求
  const uint8_t cal_req = takeCalibrationRequest();
  if (cal_req != CAL_REQ_NONE) {
    if (g_armed) {
      setCalState(CAL_STATE_FAIL, 1500);
    }
    else if (cal_req == CAL_REQ_LEVEL) {
      g_level_roll_offset_deg = use_roll;
      g_level_pitch_offset_deg = use_pitch;
      saveTunings();
      setCalState(CAL_STATE_LEVEL, 1500);
      buzzerPlay(BUZ_TRIPLE_BEEP);
    }
    else if (cal_req == CAL_REQ_GYRO) {
      motorsWriteAll(0, 0, 0, 0);
      g_imu.calibrateGyro(500, 2);
      resetAllPid();   // 清掉校准前累积的积分（尤其偏航环），避免校准后残留导致持续修正
      setCalState(CAL_STATE_GYRO, 1500);
      buzzerPlay(BUZ_DOUBLE_BEEP);
    }
  }

  // 应用水平校准偏置
  g_roll_deg = use_roll - g_level_roll_offset_deg;
  g_pitch_deg = use_pitch - g_level_pitch_offset_deg;
  g_yaw_deg = yaw_raw - g_level_yaw_offset_deg;

  // ---- 悬停 v2：高度估计器预测（500Hz）----
  // 加速度投影用"已应用校准偏置"的 roll/pitch，和姿态显示完全一致；
  // TOF 的观测更新在 loop() 里由 hvSensorsUpdate() 完成（有新帧才更新）。
#if HV2_EST_ENABLE
  {
    const float acc_up = hvAccUpMps2(s.ax_g, s.ay_g, s.az_g, g_roll_deg, g_pitch_deg);
    hvAltPredict(acc_up, dt);
    // 未解锁且静止：把高度锁在 0，防止积分漂移把"地面"算成 -0.3m。
    // 🔴 2026-12-09 修正：必须同时确认"真的在地面"。
    //    原来只看"IMU 静止"就锁 0 —— 台架上把飞机垫高 20cm 放着不动时，
    //    会表现为"TOF 显示 220mm，离地高度却掉回 0.03m"，而且高度一低，
    //    光流速度估计也被门限挡掉（pvx/pvy 恒 0）。
    bool tof_near_ground = true;                 // TOF 没数据时保守锁 0（与旧行为一致）
    if (tofNearSaturated()) {
      tof_near_ground = true;                    // 近端饱和 = 贴地
    } else if (tofValid()) {
      const float goff_mm = hvGroundOffsetM() * 1000.0f;
      tof_near_ground = (tofFilteredMm() <= (uint32_t)(goff_mm + 80.0f));
    }
    if (!g_armed && stationary_now && tof_near_ground) hvAltGroundLock();
  }

#endif

  // 调试输出（每秒 100 次姿态）
  if (kEnableSerialAttDebug) {
    static uint32_t last_serial_ms=0;
    if ((now_ms - last_serial_ms) >= 10) { last_serial_ms=now_ms; Serial.printf("ATT,%.2f,%.2f,%.2f\n", g_roll_deg, g_pitch_deg, g_yaw_deg); }
  }

  // 倾斜保护
  if (fabsf(g_roll_deg) > cfg.tilt_disarm_deg || fabsf(g_pitch_deg) > cfg.tilt_disarm_deg) {
    disarmNow(FS_TILT_LIMIT);
    g_led_mode = LED_FAILSAFE;
    buzzerPlay(BUZ_FAST_ALARM);   //故障报警④ 倾斜保护：横滚/俯仰超过 tilt_disarm_deg
    sendTelemetry(dt, rc, cmd_age_ms, cfg);
    return;
  }

  // 遥控超时保护
  if (rc.last_ms != 0 && cmd_age_ms > cfg.cmd_timeout_ms) {
    disarmNow(FS_CMD_TIMEOUT);
    g_led_mode = LED_FAILSAFE;
    buzzerPlay(BUZ_FAST_ALARM);   //故障报警⑤ 遥控超时：cmd_age_ms > cfg.cmd_timeout_ms 成立
    sendTelemetry(dt, rc, cmd_age_ms, cfg);
    return;
  }

  // 更新解锁状态
  updateArmingState(rc, now_ms);

  // 解锁边沿：记录气压基准（相对起飞点的高度）、关闭地面零点标定
  {
    static bool s_prev_armed = false;
    if (g_armed != s_prev_armed) {
      hvSensorsSetArmed(g_armed);
      if (g_armed) hvBaroSetReference();
      s_prev_armed = g_armed;
    }
  }

  // ---- 光流速度估计：**解锁与否都跑** ----
  // 台架拆桨时看 pvx/pvy 判断光流轴向，未解锁只估计、不接管、不输出修正。
  // 🔴 必须放在下面 `if (!g_armed) ... return;` **之前**，
  //    否则未解锁时整个控制段被跳过，估计器永远不执行（pvx/pvy 恒 0）。
  float pos_roll_corr = 0.0f, pos_pitch_corr = 0.0f;
#if HV2_POS_ENABLE
  hvPosStep(dt, g_armed, (hvCtrlMode() != HV_MODE_MANUAL), hvAltZ(),
            s.ax_g, s.ay_g, s.az_g, s.gx_dps, s.gy_dps,
            rc.roll, rc.pitch, &pos_roll_corr, &pos_pitch_corr);
#endif

  if (!g_armed) {
    posholdSetEnabled(false);
    g_led_mode = (rc.arm_request && !g_arm_inhibit) ? LED_ARMING : LED_DISARMED;
    sendTelemetry(dt, rc, cmd_age_ms, cfg);
    return;
  }
  g_led_mode = LED_ARMED;

  // 链路失效看门狗：转定高失败（例如高度不可用/还没离地）就在 1.5s 后停桨，
  // 绝不允许"网页断了但飞机还在按最后的油门一直飞"。
#if HV2_LINK_FAILSAFE_DESCEND && HV2_ALT_ACTUATE
  {
    static uint32_t s_link_lost_ms = 0;
    if (hvCtrlLinkIsLost()) {
      if (s_link_lost_ms == 0) s_link_lost_ms = now_ms;
      if (hvCtrlMode() == HV_MODE_MANUAL && (now_ms - s_link_lost_ms) > 1500) {
        s_link_lost_ms = 0;
        requestKill(FS_WS_DISCONNECT);
      }
    } else {
      s_link_lost_ms = 0;
    }
  }
#endif

  // 光流增稳：解锁后每周期都算（不需要推油门），默认不叠加
  // 定高/一键起飞期间暂停自动配平学习，避免和定点积分互相打架
  flowstabPauseTrim(altholdEnabled() || takeoffActive() || hvCtrlMode() != HV_MODE_MANUAL);
  flowstabUpdate(rc.roll, rc.pitch, dt);

  float thr_cmd = clampf(rc.throttle, 0.0f, 1.0f);

  // ==========================================================================
  // 悬停 v2：定高 / 一键起飞
  //   · HV2_ALT_ACTUATE=0 时只跑状态机（界面能看到状态），不接管油门；
  //   · =1 时 owns_thr 为真即由 hvCtrl 输出油门，旧版定高/起飞全部旁路。
  // ==========================================================================
  bool hv_owns_thr = false;
  uint8_t hv_state = HV_ST_OFF;
#if HV2_EST_ENABLE
  {
    // 自动定高：解锁后升到门限以上且高度可用 → 自动进入定高（W/S 控制升降）。
    // 用户手动发 HVMODE,0 退回手动后，hvCtrlAutoSuppressed() 为真，本次飞行不再自动进入。
    bool hv_auto_engage = false;
#if HV2_ALT_AUTO
    // 防误触发（2026-12-12 事故后修正）：判据不是"vz 小"——正常起飞 vz 本来就会超过 0.1，
    // 那样会挡住正常起飞。真正能区分的是"有没有推力"：
    //   · 正常起飞：油门必然 > 0.15，高度过 90mm 持续 0.5s → 进定高；
    //   · 桌面拿起飞机：通常没油门，thr_cmd 很小 → 不进（有油门时靠 BENCH 挡）。
    static uint32_t alt_auto_ok_ms = 0;
    if (!g_bench_mode && g_armed && hvCtrlMode() == HV_MODE_MANUAL && !hvCtrlAutoSuppressed() &&
        hvAltValid() && hvAltZ() > kHvAltAutoEnterZ && thr_cmd > 0.15f) {
      if (alt_auto_ok_ms == 0) alt_auto_ok_ms = millis();
      if (millis() - alt_auto_ok_ms >= 500) {
        hvCtrlRequestMode(HV_MODE_ALT);
        hv_auto_engage = true;
      }
    } else {
      alt_auto_ok_ms = 0;
    }
#endif
    HvCtrlIn hin;
    hin.dt         = dt;
    hin.manual_thr = thr_cmd;
    hin.auto_engage= hv_auto_engage;
    hin.vz_stick   = hvGetVzStick();
    hin.z          = hvAltZ();
    hin.vz         = hvAltVz();
    hin.alt_ok     = hvAltValid();
    hin.armed      = g_armed;
    hin.tilt_deg   = fmaxf(fabsf(g_roll_deg), fabsf(g_pitch_deg));
    hin.vbatt      = readVbatt();
    const HvCtrlOut hout = hvCtrlStep(hin);
    hv_state = hout.state;
  #if HV2_ALT_ACTUATE
    hv_owns_thr = hout.owns_thr;
    if (hv_owns_thr) thr_cmd = hout.throttle;
  #endif
  }
#endif

  // 旧版一键起飞：v2 接管时不执行，避免两套状态机抢油门
  bool tk_active = takeoffActive();
#if !HV2_ALT_ACTUATE
  takeoffUpdate(dt, &thr_cmd);
  tk_active = takeoffActive();
#endif

  // 油门极低时强制停转（一键起飞 / v2 定高接管期间例外）
  if (!tk_active && !hv_owns_thr && thr_cmd <= kArmThrottleMax) {
    altholdSetEnabled(false);          // 油门归零 = 自动退出定高
    posholdSetEnabled(false);          // 油门归零 = 退出定点
    hvCtrlForceManual();               // v2 状态机同步退出
    altholdUpdate(thr_cmd, dt);
    motorsWriteAll(0.0f, 0.0f, 0.0f, 0.0f);
    resetAllPid();
    sendTelemetry(dt, rc, cmd_age_ms, cfg);
    return;
  }

  // 落地检测：先收桨再上锁（否则地面 0.5 油门会烧电机/烧驱动）
#if HV2_EST_ENABLE
  if (hv_state == HV_ST_LANDED) {
    motorsWriteAll(0.0f, 0.0f, 0.0f, 0.0f);
    disarmNow(FS_NONE);
    setStatusMsg("LANDED");
    sendTelemetry(dt, rc, cmd_age_ms, cfg);
    return;
  }
#endif

#if HV2_ALT_ACTUATE
  const float throttle = thr_cmd;
#else
  // 定高速度环（旧版）
  altholdUpdate(thr_cmd, dt);

  // 定点保持：一键起飞或定高期间自动启用；光流无效时它自己输出 0
  posholdSetEnabled((tk_active || altholdEnabled()) && flowstabEnabled());
  posholdUpdate(rc.roll, rc.pitch, dt);

  const float throttle = altholdApplyThrottle(thr_cmd);
#endif

  // 起飞音效触发（首次推油门）
  if (!g_takeoff_sounded && throttle > kArmThrottleMax) {
    g_takeoff_sounded = true;
    buzzerPlay(BUZ_TAKEOFF);
  }

  // ---- 低空漂移抑制：<150mm、光流未接管时用 IMU 阻尼 ----
  float la_roll_corr = 0.0f, la_pitch_corr = 0.0f;
#if HV2_LOWALT_DAMP
  // 定点一旦接管就交给它，避免两套修正叠加
  hvLowAltStep(dt, g_armed, (hvCtrlMode() != HV_MODE_MANUAL) && !hvPosActive(),
               hvAltZ(), s.ax_g, s.ay_g, s.az_g, rc.roll, rc.pitch,
               &la_roll_corr, &la_pitch_corr);
#endif

  // 光流定点修正量（pos_roll_corr / pos_pitch_corr）在上面的估计里已经算好，
  // 这里只做叠加；低于 90mm 时模块内部是 WAIT，修正恒为 0。

  // 计算控制量：定点优先；没有定点时走原来的光流增稳
  float roll_sp_deg  = rc.roll * cfg.max_angle_deg + cfg.trim_roll_deg;
  float pitch_sp_deg = rc.pitch * cfg.max_angle_deg + cfg.trim_pitch_deg;
  if (posholdActive()) {
    roll_sp_deg  += posholdRollDeg();
    pitch_sp_deg += posholdPitchDeg();
  } else if (!hvPosActive()) {
    // 定点接管时不要再叠加光流增稳，两个积分器会互相打架
    roll_sp_deg  = flowstabApplyRoll(roll_sp_deg);
    pitch_sp_deg = flowstabApplyPitch(pitch_sp_deg);
  }
  roll_sp_deg  += pos_roll_corr + la_roll_corr;
  pitch_sp_deg += pos_pitch_corr + la_pitch_corr;
  // 航向保持：无光流阶段减少“转着飘”（打杆时完全让位）
  const float yaw_rate_sp_dps = hvYawHoldUpdate(rc.yaw, cfg.max_yaw_rate_dps, dt, g_armed);

  // 角度环（外环）输出期望角速度
  const float roll_rate_sp_dps = g_roll_angle_pid.update(roll_sp_deg - g_roll_deg, dt);
  const float pitch_rate_sp_dps = g_pitch_angle_pid.update(pitch_sp_deg - g_pitch_deg, dt);

  // 扭矩缩放（低油门时保持操控性）
  const float torque_scale = clampf(cfg.torque_scale_min + throttle * cfg.torque_scale_slope, 0.0f, 1.0f);

  // 角速度环（内环）输出归一化扭矩
  float roll_torque = g_roll_rate_pid.update(roll_rate_sp_dps - s.gx_dps, dt) * torque_scale;
  float pitch_torque = g_pitch_rate_pid.update(pitch_rate_sp_dps - s.gy_dps, dt) * torque_scale;
  float yaw_torque = g_yaw_rate_pid.update(yaw_rate_sp_dps - s.gz_dps, dt) * torque_scale;

  if (!isFinitef(roll_torque) || !isFinitef(pitch_torque) || !isFinitef(yaw_torque)) {
    disarmNow(FS_IMU_FAIL);
    g_led_mode = LED_FAILSAFE;
    buzzerPlay(BUZ_FAST_ALARM);   //故障报警⑥ PID 计算异常：roll_torque/pitch_torque/yaw_torque 非有限值
    sendTelemetry(dt, rc, cmd_age_ms, cfg);
    return;
  }

  // X 型混控（油门 + 横滚 + 俯仰 + 偏航）
  // ⚠️ 偏航项必须先乘 kYawTorqueSign 再进混控（详见 config.h 该常量处的说明）：
  //    本机电机实测布局（左前CW/右前CCW/左后CCW/右后CW）与混控默认约定
  //    （左前CCW/右前CW/右后CCW/左后CW）整体相反，不翻转符号 yaw 环即正反馈，
  //    表现为"起飞后加速自旋 → 螺旋升天"（2026-10-23 实测踩坑）。
  //    翻转点选在 PID 输出之后：杆向语义不变，网页摇杆/SBUS/gz 反馈零改动。
  float yaw_t = yaw_torque * kYawTorqueSign;

  // --------------------------------------------------------------------------
  // 混控归一化（HV2_MIX_NORMALIZE）
  // 旧行为是直接 clamp 到 [0,1]：当油门 0.5、修正量 0.55 时，四个电机里会有
  // 两个被削到 1.0、两个保持 0.0 —— 总推力比期望少了将近三成，高度瞬间掉，
  // 定高环于是猛补油门，反过来又让修正量更大，形成"掉高—补油—更掉高"的振荡。
  // 这里先把差动量整体缩放，保证 sum(m_i) 不变（集体推力守恒），再做 clamp。
  // --------------------------------------------------------------------------
#if HV2_MIX_NORMALIZE
  {
    const float D = fabsf(roll_torque) + fabsf(pitch_torque) + fabsf(yaw_t);
    if (D > 1e-4f) {
      float s = 1.0f;
      if (throttle + D > 1.0f) s = (1.0f - throttle) / D;
      if (throttle - D < 0.0f) s = fminf(s, throttle / D);
      s = clampf(s, 0.0f, 1.0f);
      roll_torque  *= s;
      pitch_torque *= s;
      yaw_t        *= s;
    }
  }
#endif

  float m0 = throttle + roll_torque + pitch_torque - yaw_t;   // 左前
  float m1 = throttle - roll_torque + pitch_torque + yaw_t;   // 右前
  float m2 = throttle - roll_torque - pitch_torque - yaw_t;   // 右后
  float m3 = throttle + roll_torque - pitch_torque + yaw_t;   // 左后

  // 限幅并输出
  m0 = clampf(m0,0,1); m1 = clampf(m1,0,1); m2 = clampf(m2,0,1); m3 = clampf(m3,0,1);
  motorsWriteAll(m0,m1,m2,m3);

  // ---- v2 高频日志（50Hz，供 /log.csv 下载与离线分析）----
#if HV2_EST_ENABLE
  hvLogStep(hvAltZ(), hvAltVz(), hvCtrlTargetZ(), hvCtrlVzSp(),
            throttle, hvCtrlHover(), hvCtrlCorr(),
            g_roll_deg, g_pitch_deg, g_yaw_deg,
            tofFilteredMm(), hvAltAccUp(),
            flowVxMps(), flowVyMps(),
            (uint8_t)hvCtrlMode(), (uint8_t)hvCtrlState(),
            tofValid(), hvAltValid(), hvCtrlLandDetected(), g_armed);
#endif

  // 发送遥测
  sendTelemetry(dt, rc, cmd_age_ms, cfg);
}

// ============================================================================
// 系统初始化与主循环
// ============================================================================

/**
 * @brief 打印固件身份横幅（开机 IDENTITY）
 *
 * 用途：
 *   1) 用户接上串口（115200，原生 USB-CDC）一眼确认烧的是哪个版本；
 *   2) 作为发布固件的"指纹"之一 —— 版本/编译时间都打印在串口里，
 *      配合发布包《指纹与烧录说明》可唯一确定固件来源。
 *
 * 参数：无。返回：无。
 * 调用时机：setup() 最开头（Serial.begin 之后），保证横幅是开机第一屏，
 *           不会被后续校准日志冲掉。
 *
 * 为什么用 FK_ID_* 宏而不是把字符串写死在这里：
 *   版本号等数据源统一收敛在 config.h 第零部分，发新版只改那一处，
 *   横幅和文档自动同步，避免"代码是 v1.1、横幅还打 v1.0"的漂移。
 */
// ============================================================================
// 双路串口输出
// ----------------------------------------------------------------------------
// ESP32-S3 的 "Serial" 取决于编译选项 CDCOnBoot：
//   · CDCOnBoot=cdc  → Serial 走**原生 USB**（GPIO19/20）
//   · 若板子通过 CH340/CP2102 之类的 **UART 桥**连接，监视器接的是 GPIO43/44，
//     这时 Serial 的启动日志一个字节都收不到 —— 表现为"能烧录但串口空白"。
// 因此开机日志同时写 UART0，两种接线都能看到。
// 运行期（VERBOSE）也双写，但字符量很小（1Hz）。
// ============================================================================
#ifndef HV2_UART_MIRROR
#define HV2_UART_MIRROR 1
#endif

// ESP32 core 2.x/3.x 的差异：有的版本提供全局 `Serial0`，有的只有 `Serial1/2`
// （用户 IDE 里就报过 "Serial0 was not declared"）。所以这里显式构造 UART0，
// 避开对全局别名的依赖；GPIO43/44 是 S3 的 U0TXD/U0RXD。
static HardwareSerial hvUart0(0);

void hvLogBoth(const char *fmt, ...) {
  char buf[192];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  Serial.print(buf);
#if HV2_UART_MIRROR
  hvUart0.print(buf);
#endif
}


static void printIdentity() {
  // 拼接写在 F() 括号里面：相邻字符串字面量在预处理期合并成一条，
  // 整条仍放进 flash（PROGMEM），不占 RAM。F() 展开后是指针，不能与字面量相加，
  // 所以绝不能写成 F("...") FK_ID_NAME 的形式。
  SLOG("%s\n", F("IDENTITY: ============================================"));
  SLOG("%s\n", F("IDENTITY:   " FK_ID_NAME));
  SLOG("%s\n", F("IDENTITY:   Version : " FK_ID_VERSION));
  // 板型行（v1.3 新增）：同一版本号可能同时存在 S3 版与火龙果版两套固件，
  // 现场接串口时靠这一行区分，避免"以为烧的是 A 板固件"。
  SLOG("%s\n", F("IDENTITY:   " FK_ID_BOARD));
  SLOG("%s\n", F("IDENTITY:   " FK_ID_SOURCE));
  SLOG("%s\n", F("IDENTITY:   Built   : " __DATE__ " " __TIME__));
  SLOG("%s\n", F("IDENTITY:   " FK_ID_AUTHOR));
  SLOG("%s\n", F("IDENTITY:   " FK_ID_BILI));
  SLOG("%s\n", F("IDENTITY:   " FK_ID_OSH));
  SLOG("%s\n", F("IDENTITY:   " FK_ID_TAOBAO));
  SLOG("%s\n", F("IDENTITY:   " FK_ID_GITHUB));
  SLOG("%s\n", F("IDENTITY: ============================================"));
}

void setup() {
  // 第一件事先关 brownout（参考 flix power.ino）：必须在 WiFi/电机等大电流
  // 外设启动之前生效，晚了就可能错过浪涌窗口。寄存器写不依赖串口，放最前面。
  REG_CLR_BIT(RTC_CNTL_BROWN_OUT_REG, RTC_CNTL_BROWN_OUT_ENA);

  Serial.begin(115200);
#if HV2_UART_MIRROR
  hvUart0.begin(115200, SERIAL_8N1, 43, 44);   // UART0：接 USB-UART 桥的板子靠它
#endif
  delay(200);
  SLOG("Boot...\n");
  printIdentity();   // 开机第一屏：版本与品牌横幅（指纹校验用）
  // 这套固件运行期**不打印任何东西**（遥测走 WiFi，避免串口拖慢 500Hz 循环）。
  // 台架想看状态就发 VERBOSE,1，每秒一行；看完发 VERBOSE,0 关掉。
  SLOG("%s\n", "Tip: serial is silent while running. Send VERBOSE,1 for a 1Hz status line.");

  // LED 初始化（三灯板型：红绿蓝；单灯板型：合成到唯一板载灯）
  // ledInit() 内部已按板型完成引脚模式配置，这里不再重复 pinMode。
  g_led_mode = LED_BOOT;
  ledInit();

  // 蜂鸣器初始化。先恢复NVS里的静音/音量设置，再决定是否播放上电提示音。
  buzzerInit();
  loadTunings();
  SLOG("Buzzer cfg: mute=%d volume=%u\n", (int)isBuzzerMuted(), (unsigned)getBuzzerVolume());
  SLOG("%s\n", "Buzzer UI: 2026-12-02 volume-control");
  buzzerPlay(BUZ_POWER_ON);

  // 电机初始化（硬件层）
  const bool motor_ok = motorInit();
  motorsWriteAll(0,0,0,0);
  if (!motor_ok) {
    SLOG("%s\n", "LEDC motor init FAILED");
    g_motor_fault = true;
    disarmNow(FS_MOTOR_FAIL);
    g_led_mode = LED_FAILSAFE;
    setStatusMsg("FAILSAFE: MOTOR_FAIL (LEDC init)");
  }

  // IMU 自动检测与初始化。上电后给模块一点稳定时间，并允许两次重试，
  // 避免个别模块/长排线在第一次探测时返回 WHO=0x00。
  delay(200);
  bool imu_ok = false;
  for (uint8_t attempt = 0; attempt < 3 && !imu_ok; ++attempt) {
    imu_ok = g_imu.begin();
    if (!imu_ok) {
      SLOG("IMU init retry %u/3\n", (unsigned)(attempt + 1));
      delay(250);
    }
  }
  if (!imu_ok) {
    SLOG("%s\n", "IMU init FAILED (no sensor detected)");
    while (true) delay(1000);
  }
  SLOG("%s\n", "Calibrating gyro... keep still");
  g_imu.calibrateGyro(500, 2);
  SLOG("%s\n", "Gyro calibration done");

  // VL53L1X 激光测距：只读采集，失败不影响起飞（可选外设）
  tofBegin();
  altBegin();
  // ---------------------------------------------------------------------
  // v1 链路（althold / flowstab / poshold）已被 v2 的 hvCtrl + hvPos 取代。
  // 代码保留（便于对照/回退），但这里强制关掉：
  //   否则从旧调试页 `/` 点一次"定高"，v1 会和新控制器同时改油门，互相打架。
  // ---------------------------------------------------------------------
  altholdBegin();
  altholdSetEnabled(false);
  flowstabSetEnabled(false);
  posholdSetEnabled(false);
  SLOG("%s\n", "V1 chain: althold/flowstab/poshold disabled (v2 takes over)");
  flowBegin();
  flowstabBegin();
  posholdBegin();
  takeoffBegin();

  // ---- 悬停定高 v2 ----
  // 顺序：先估计器/控制器清零，再接传感器（传感器会立刻开始喂观测）
  hvAltBegin();
  hvCtrlBegin();
  hvYawHoldBegin();
  hvPosBegin();
  hvLowAltBegin();
  hvLogBegin();
  hvSensorsBegin();      // 读取上次的地面零点
  hvBaroBegin();         // BMP280（可选）
  // 磁力计已移除（QMC5883P 排针焊错，待重装）：源码见 hover_v2/removed/mag_qmc5883l/
  SLOG("HoverV2: est=%d actuate=%d mixnorm=%d baro=%d pos=%d mag=removed\n",
                HV2_EST_ENABLE, HV2_ALT_ACTUATE, HV2_MIX_NORMALIZE,
                HV2_USE_BARO, HV2_POS_ENABLE);


  // 姿态滤波器初始化
  g_ahrs_madgwick.begin(kMadgwickBeta);
  g_ahrs_mahony.begin(kMahonyKp, kMahonyKi);
  g_ahrs_mahony.setIntegralLimitRads(kMahonyIntegralLimitRads);
  g_ahrs_mahony.setSpinRateLimitDps(kMahonySpinLimitDps);

  // 应用已加载的 PID 参数（loadTunings() 已在蜂鸣器初始化后提前调用）
  applyTunings(g_tunings);
  resetAllPid();

  // 配置电池电压 ADC
  if (kVbattAdcPin >= 0) {
#if defined(ARDUINO_ARCH_ESP32)
    analogReadResolution(12);
    analogSetPinAttenuation(kVbattAdcPin, ADC_11db);
#endif
  }

  // 初始状态为上锁（无故障）
  disarmNow(FS_NONE);

  // 启动AP+STA双模式WiFi和Web服务器；STA连接结果由wifiStaUpdate()异步报告。
  wifiStartAp();
  webServerStart();

  // 系统就绪提示音
  buzzerPlay(BUZ_READY);
  g_led_mode = LED_DISARMED;
  SLOG("%s\n", "Ready. AP backup: http://192.168.4.1/");
}

void loop() {
  static uint32_t last_us = 0, next_us = 0;

  // 更新 LED 状态（红绿灯）
  ledUpdate();

  // 更新蜂鸣器状态机
  buzzerUpdate();

  // VL53L1X 测距（非阻塞，内部 100Hz 轮询上限；未安装时立即返回）
  tofUpdate();
  altUpdate();
  flowUpdate();

  // 悬停 v2：TOF 补偿/零点 → 卡尔曼观测；气压计与磁罗盘低频更新
  hvSensorsUpdate();
  hvBaroUpdate();

  // 非阻塞维护STA连接并报告局域网IP；不触碰RC和电机状态。
  wifiStaUpdate();

  // WebSocket 维护：清理已断开的客户端，并定期 ping 保活。
  // 不做这两步时，异常断线的客户端可能占着连接名额，表现为“时连时断”。
  static uint32_t last_ws_maint_ms = 0;
  static uint32_t last_ws_ping_ms = 0;
  const uint32_t ws_now_ms = millis();
  if (ws_now_ms - last_ws_maint_ms >= 1000) {
    last_ws_maint_ms = ws_now_ms;
    g_ws.cleanupClients();
  }
  if (g_websocket_connected && (ws_now_ms - last_ws_ping_ms >= 5000)) {
    last_ws_ping_ms = ws_now_ms;
    g_ws.pingAll();
  }

  const uint32_t now_us = micros();
  if (last_us == 0) { last_us = now_us; next_us = now_us + kLoopPeriodUs; return; }
  if ((int32_t)(now_us - next_us) >= 0) {
    while ((int32_t)(now_us - next_us) >= 0) next_us += kLoopPeriodUs;
    const float dt = (now_us - last_us) * 1e-6f;
    last_us = now_us;

    // 核心控制循环
    controlStep(dt);

    // 电压告警检查（每200ms）
    static uint32_t last_voltage_check_ms = 0;
    uint32_t now_ms = millis();
    if (now_ms - last_voltage_check_ms >= 200) {
      last_voltage_check_ms = now_ms;
      updateVoltageAlert();
    }

    // 蓝色 LED 状态更新（慢闪/常亮/快闪）
    static uint32_t last_blue_update = 0;
    if (now_ms - last_blue_update >= 50) {
      last_blue_update = now_ms;
      RcCommand rc = getRcCommand();
      bool flying = g_armed && (rc.throttle > 0.05f);
      bool led_on = false;
      if (flying) {
        led_on = (now_ms % 200) < 100;          // 快闪（周期200ms）
      } else if (g_websocket_connected) {
        led_on = true;                          // 常亮（网页连接）
      } else {
        led_on = (now_ms % 1000) < 500;         // 慢闪（待机）
      }
      // 统一走 setBlueLed()：三灯板型直接写 led3；单灯板型则把"蓝灯状态"
      // 叠加到唯一那颗灯上（蓝灯亮 = 最亮，灭后自动回落红绿亮度）。
      // 🔴 不要在这里直接 digitalWrite(led3, ...) —— 火龙果板 led3 = -1，
      //    直接写会拿 -1 去操作 GPIO（未定义行为）。
      setBlueLed(led_on);
    }

    // 电压告警 LED 覆盖（优先级高于飞控状态）
    applyVoltageLed();

  } else {
    delayMicroseconds(50);
  }
}
