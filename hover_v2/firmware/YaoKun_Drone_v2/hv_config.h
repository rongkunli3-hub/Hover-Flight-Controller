/**
 * @file hv_config.h
 * @brief 悬停定高 v2 —— 全部可调参数与功能开关的唯一来源
 *
 * 为什么单独开一个文件：
 *   旧版把参数散落在 drone_althold.ino / drone_alt.ino / drone_takeoff.ino 里，
 *   调一个增益要翻三个文件，而且没有"这是第几版、为什么是这个值"的记录。
 *   v2 的所有数字集中在这里，注释写清物理意义与调整方向，调参只改这一处。
 *
 * 使用约定：
 *   · 带 [TUNE] 的是台架/实飞要调的；
 *   · 带 [SAFE] 的是保护阈值，除非明确知道后果，不要放宽；
 *   · 带 [TEST] 的是实验开关，默认值是"最保守"。
 *
 * 本文件不包含任何硬件引脚定义 —— 引脚仍以 config.h 为唯一来源。
 */
#ifndef HV_CONFIG_H_
#define HV_CONFIG_H_

#include <Arduino.h>

// ============================================================================
// 0. 总开关（分阶段上线，任何一步出问题都能一键退回旧行为）
// ============================================================================
// 1 = 新高度估计器参与计算并输出到遥测（只读，不影响飞行）
//     第一版固件默认 1：可以先看数据，确认估计器对了再往上走。
#ifndef HV2_EST_ENABLE
#define HV2_EST_ENABLE 1
#endif

// 1 = 新定高控制器真正接管油门
//     ⚠️ 首次烧录请先拆桨做台架验证（docs/03_测试与验收清单.md 步骤 B1~B3）：
//        确认 TOF 零点标定、估计器曲线、状态机跳转都正常，再装桨起飞。
//     若想先只看数据不接管：把它改成 0 重新编译，界面仍会显示全部状态，
//     但按"定高"不会动油门（严格保持旧版手动飞行行为）。
#ifndef HV2_ALT_ACTUATE
#define HV2_ALT_ACTUATE 1
#endif

// 1 = 混控归一化（保持总推力，防止修正量削掉集体油门）
//     这一条与定高强相关：偏航/姿态修正一旦削掉总推力，高度就会掉，
//     高度环再补油门 → 形成"越修越低、越低越修"的耦合振荡。
#ifndef HV2_MIX_NORMALIZE
#define HV2_MIX_NORMALIZE 1
#endif

// HV2_POS_ENABLE 的定义移到第 3 节（光流定点），避免重复定义导致开关失效

// 1 = 气压计参与高度融合（默认 0：螺旋桨气流会让 BMP280 噪声到 0.5m 量级）
#ifndef HV2_USE_BARO
#define HV2_USE_BARO 0
#endif

// 磁罗盘已移除（2026-12-08，见第 5 节），不再有 HV2_USE_MAG

// 1 = 高频日志（50Hz，环形缓冲），通过 /log.csv 下载
#ifndef HV2_LOG_ENABLE
#define HV2_LOG_ENABLE 1
#endif

// ============================================================================
// 1. 高度估计器（1 维卡尔曼：z / vz / 加速度零偏）
// ============================================================================
// 过程噪声：数值越大越信任"加速度积分"，越小越信任"TOF 测距"。
// 空心杯 + 8520 电机振动大，加速度计短期可信度低，所以 q_v 取小一点，
// 主要靠 TOF 定位、加速度只补高频（这是与旧版"位置差分求速度"的本质区别）。
static const float kHvQPos      = 2.0e-5f;   // [TUNE] m²/s
static const float kHvQVel      = 8.0e-3f;   // [TUNE] (m/s)²/s
static const float kHvQBias     = 2.0e-6f;   // [TUNE] (m/s²)²/s

// TOF 观测噪声（标准差，米）。VL53L1X Medium/33ms 在 0.3~1.5m 的实测抖动
// 约 ±8mm，取 0.02m 留一点余量；地面纹理差/倾斜时通过 R 放大自动降权。
static const float kHvTofSigma  = 0.020f;    // [TUNE] m
static const float kHvBaroSigma = 0.35f;     // [TUNE] m（气压计只做慢修正）

// 新息门限：单帧偏差超过这个值就丢弃，连续丢 3 帧判 TOF 故障
static const float kHvTofGateM  = 0.40f;     // [SAFE] m
static const uint8_t kHvTofGateN = 3;

// TOF 数据过期判定：超过这个时间没有有效帧，估计器进入"惯性保持"状态
static const uint32_t kHvTofStaleMs = 250;   // [SAFE]

// 离地零点：TOF 装在机体下侧，测的是"镜头到地面"。
// 本机实测结构高度只有约 10mm（见 docs/05_安装朝向与传感器约束.md 照片）：
//   · 落地时读数 0~10mm，落在 VL53L1X 的 40mm 盲区里 → 驱动判"近端饱和"，
//     不是故障；定高模块把它当高度 0。
//   · 真正能测到数字是从约 40mm（离地 30mm）开始，所以 5~30cm 段精度最好。
// 自动标定只在"落地且能读到有效帧"时才有意义；本机大概率读不到，
// 因此必须有一个可靠的手工默认值，并允许用 HVGOFF,SET,<mm> 现场校准。
static const float kHvGroundOffDefaultM = 0.010f; // [TUNE] 默认 10mm（用尺量实际值）
static const float kHvGroundOffMinM = 0.004f;     // [SAFE] 4mm（再小就是安装贴地）
static const float kHvGroundOffMaxM = 0.200f;     // [SAFE] 200mm（大机架也够）
static const uint16_t kHvGroundCalN = 40;

// [TUNE] 上电强制使用默认零点（忽略 NVS 里上次保存的 goff）。
//   true  = 每次上电都是 kHvGroundOffDefaultM（10mm），不用进网页点"应用"；
//           仍可在本次运行中用 HVGOFF,SET 临时改，但重启后回到默认值。
//   false = 沿用旧行为：读 NVS 的 goff，点"应用"后断电保持。
// 本机镜头离地固定约 10mm，固定值最省事，故默认 true。
static const bool kHvGroundOffForceDefault = true;

// 倾斜补偿：TOF 光轴随机身倾斜，读数 = 真实高度 / cos(tilt)。
// 超过这个倾角不做补偿（数据已不可信），直接判无效。
static const float kHvTiltCompMaxDeg = 35.0f; // [SAFE]

// ============================================================================
// 2. 定高控制器（串级：高度 P → 速度 PID → 油门）
// ============================================================================
// 外环：高度误差 → 目标垂直速度。1.2 (m/s)/m 意味着差 10cm 就想爬 0.12m/s，
// 对 30cm 的悬停高度是"温和但不迟钝"的起点。
static const float kHvKpZ         = 1.20f;   // [TUNE] (m/s)/m
static const float kHvVzCmdMax    = 0.35f;   // [SAFE] m/s，爬升/下降速度上限

// 内环：速度误差 → 油门修正。0.55 油门/(m/s) 的物理含义：
// 差 0.1m/s 给 5.5% 油门，对 60g 机型是明显的修正量。
static const float kHvKpV         = 0.55f;   // [TUNE] 油门/(m/s)
static const float kHvKiV         = 0.45f;   // [TUNE] 油门/(m/s·s)
static const float kHvIMax        = 0.18f;   // [SAFE] 积分限幅（油门单位）
static const float kHvVzDeadMps   = 0.02f;   // [TUNE] 速度死区

// 悬停油门基准：进入定高时用当时的手动油门初始化；电池掉压由前馈补偿。
static const float kHvHoverMin    = 0.22f;   // [SAFE]
static const float kHvHoverMax    = 0.72f;   // [SAFE]
static const float kHvHoverInit   = 0.50f;   // 无手动油门可用时的兜底

// 电池前馈：空心杯电机转速 ∝ 电压，推力 ∝ 转速² ⇒ 同样占空比下，
// 电压从 4.1V 掉到 3.7V，推力只剩 (3.7/4.1)² ≈ 81%，不补就会缓慢掉高。
// 补偿系数 = (V_ref / V_batt)^k，k 默认 1.0（保守），可试 1.5~2.0。
static const float kHvBattRefV    = 4.00f;   // [TUNE] V
static const float kHvBattExp     = 1.00f;   // [TUNE]
static const float kHvBattCompMin = 0.85f;   // [SAFE]
static const float kHvBattCompMax = 1.25f;   // [SAFE]

// 输出限幅与速率限制
static const float kHvThrMin      = 0.18f;   // [SAFE]
static const float kHvThrMax      = 0.82f;   // [SAFE]
static const float kHvThrSlewPerS = 6.0f;    // [SAFE] 油门/秒，防止阶跃

// 进入/退出条件
static const float kHvEngageMinThr   = 0.28f; // [SAFE] 低于此油门不允许进入
static const float kHvEngageMaxTilt  = 12.0f; // [SAFE] 度
static const float kHvExitMaxTilt    = 30.0f; // [SAFE] 度
static const float kHvExitMinZ       = 0.05f; // [SAFE] 低于此高度认为已落地
static const float kHvMaxZ          = 2.00f;  // [SAFE] 超过此高度强制限速下降

// 起飞目标高度（一键起飞与"进入定高"共用）
static const float kHvHoldZDefault   = 0.35f; // [TUNE] m

// 自动定高（2026-12-11 新增）
//   1 = 解锁后升到 kHvAltAutoEnterZ 以上自动进入定高，无需手动切 HVMODE；
//       进入后 W/S（或左摇杆纵轴）直接控制升降，松手锁定当前高度。
//   0 = 保持旧行为，必须手动发 HVMODE,1 才进定高。
//   用户手动发 HVMODE,0 切回手动后，本次飞行不再自动进入（落地/上锁后恢复）。
#ifndef HV2_ALT_AUTO
#define HV2_ALT_AUTO 1
#endif
static const float kHvAltAutoEnterZ = 0.09f;  // [SAFE] m，自动进入定高门限（与定点 90mm 对齐）

// 落地检测：低于 minZ 且速度很小持续 holdMs → 直接收油门
static const float kHvLandZ          = 0.06f; // [TUNE] m
static const float kHvLandVz         = 0.06f; // [TUNE] m/s
static const uint32_t kHvLandHoldMs  = 800;   // [SAFE]

// 失联保护：WebSocket 断开时不再立刻停桨，而是转定高缓降（有估计器时）
#ifndef HV2_LINK_FAILSAFE_DESCEND
#define HV2_LINK_FAILSAFE_DESCEND 1
#endif
static const float kHvLinkFailVz     = -0.15f; // [SAFE] m/s 缓降速度

// ============================================================================
// 3. 光流定点（起飞后升到 80mm 以上才启用）
// ============================================================================
// 事实修正（2026-12-08）：
//   镜头"离地 5~10mm"只是**落地状态**。飞起来以后，镜头到地面的距离 = 高度 + 10mm，
//   所以只要离地 ≥70mm，镜头距离就 ≥80mm，PMW3901 正常结焦、squal 正常。
//   正确做法不是"抬机架"，而是**分高度启用**：
//     · 低于 80mm：不采信光流（落地/起飞瞬间图像是糊的），只做定高；
//     · 高于 80mm：光流有效，启用定点。
//   旧文档"必须把机架抬到 85mm"的说法作废。
#ifndef HV2_POS_ENABLE
#define HV2_POS_ENABLE 1
#endif

// 高度门限（带回差，避免在门限附近来回切）
static const float kHvPosEnterZ  = 0.09f;   // [SAFE] 高于此高度才允许定点
static const float kHvPosExitZ   = 0.07f;   // [SAFE] 低于此高度退出定点
static const float kHvPosMaxZ    = 2.50f;   // [SAFE] 超过此高度光流不再可靠

// 光流有效性
static const float kHvFlowMinZ       = 0.07f;  // 接管控制的最低高度（镜头≈80mm）
// 只做"速度估计"（不看是否接管）的最低高度：台架拆桨时高度只有几厘米，
// 用 0.07 会永远不出数，标定 FLOWAXIS 时看不到 pvx/pvy。
static const float kHvFlowEstMinZ     = 0.03f;  // 估计门限
static const float kHvFlowVzMax      = 2.50f;
static const uint8_t kHvFlowMinSqual = 25;     // 低于此值判纹理不足/失焦
static const float kHvFlowVelMax     = 1.20f;  // 单帧速度合理上限，超过丢弃

// 定点控制（位置 P → 速度 P → 倾角）
static const float kHvPosKp      = 0.80f;   // [TUNE] (m/s)/m
static const float kHvPosKv      = 2.00f;   // [TUNE] 倾角/(m/s)，内部按 atan 换算
static const float kHvPosAngMax  = 8.0f;    // [SAFE] 定点修正倾角上限（度）
static const float kHvPosVmax    = 0.30f;   // [SAFE] 位置环输出的速度上限
static const float kHvPosDead    = 0.02f;   // 位置死区（m）
static const float kHvStickDead  = 0.12f;   // 打杆判定（打杆即让位）

// 位置环积分（2026-12-13 新增）：消除恒定扰动下的稳态误差（慢飘）。
// ⚠️ 光流速度噪声大，积分会把噪声也积进去，所以增益取得很小、限幅收紧。
//   作用量单位是"速度指令"(m/s)：积分项最多把位置环输出抬高 kHvPosIMax。
static const float kHvPosKi      = 0.55f;   // [TUNE] (m/s)/(m·s)，很小
static const float kHvPosIMax    = 0.08f;   // [SAFE] 积分限幅（m/s），≤ 速度上限的 27%
static const float kHvPosIZone   = 0.35f;   // [TUNE] 积分分离：|位置误差|>此值(m)时停止积分

// 输出倾角一阶低通（2026-12-13 新增）：压掉"每帧光流更新→期望角跳变"的高频抖动。
// tau 越大越平滑，但相位滞后越重、修正越迟钝。0.05s 对 500Hz 控制环是温和值。
static const float kHvPosCorrTau = 0.05f;   // [TUNE] s（倾角修正低通时间常数）

// 像素比例：PMW3901 标称 4.2°/px、30px 视野 ⇒ 0.00207 rad/px。
// 只是起点，必须按"已知位移 20cm"实测（docs/04 §4）。
static const float kHvFlowRadPerPix = 0.0620f / 30.0f;

// 轴向与符号（实测确定；改了立即影响 vx/vy 方向）
static const bool  kHvFlowSwapXY = false;   // [TUNE] 交换 X/Y
static const bool  kHvFlowInvX   = false;   // [TUNE] 横向取反
static const bool  kHvFlowInvY   = false;   // [TUNE] 纵向取反
static const float kHvFlowFwdSign = -1.0f;  // [TUNE] dy → 前后速度的符号

// 陀螺补偿：机体转动也会产生像移，不补会被当成平移。
// 若"轻点横滚/俯仰时速度读数明显跳变"，先把 sign 改 -1，仍不对就关掉。
static const bool  kHvFlowGyroComp = true;  // [TUNE]
static const float kHvFlowGyroSign = 1.0f;  // [TUNE]

// 速度卡尔曼（每轴 [v, 加速度零偏]）
static const float kHvFlowQv    = 0.08f;    // 速度过程噪声
static const float kHvFlowQb    = 1.0e-4f;  // 零偏随机游走
static const float kHvFlowSigma = 0.18f;    // 光流速度观测标准差 m/s

// ============================================================================
// 4.4 低空起飞漂移抑制（IMU-only，光流还没生效的那几秒）
// ============================================================================
// 90mm 以下光流不参与，水平没有绝对参考。但起飞过程只有 1~2 秒，
// 可以用"加速度积分出的横向速度"做阻尼：速度大了就往反方向压一点，
// 把漂移距离压到几厘米级，而不是放任它积累。
//
// 局限（必须清楚）：加速度积分会漂，所以只做短时阻尼、带泄漏、限幅 4°；
// 它不能把位置锁死，只是让上升过程更接近垂直。
#ifndef HV2_LOWALT_DAMP
#define HV2_LOWALT_DAMP 1
#endif
static const float kHvLaMaxZ     = 0.15f;  // [SAFE] 只在这个高度以下工作
static const float kHvLaGain     = 8.0f;   // [TUNE] 度/(m/s)
static const float kHvLaAngMax   = 4.0f;   // [SAFE] 最大修正角
static const float kHvLaLeakS    = 1.2f;   // [TUNE] 速度估计泄漏时间常数
static const float kHvLaVelMax   = 0.60f;  // [SAFE] 速度估计限幅

// 一键起飞斜坡：越大越快离开"低空易漂"区间；太大易过冲
static const float kHvTakeoffRampUp = 0.40f; // [TUNE] 油门/秒

// ============================================================================
// 4.5 航向保持（无光流阶段减少"转着飘"）
// ============================================================================
// 光流不可用时，水平位置没有绝对参考，锁不住；但航向可以锁。
// 航向锁住后漂移方向固定，飞手只需往一个方向修正，明显好飞。
#ifndef HV2_YAW_HOLD
#define HV2_YAW_HOLD 1
#endif
static const float kHvYawHoldSign    = 1.0f;  // [TUNE] 方向反了就改 -1（见 docs/03 B4.5）
static const float kHvYawHoldKp      = 1.0f;  // (度/秒)/度
static const float kHvYawHoldMaxDps  = 20.0f; // [SAFE] 最大修正角速度
static const float kHvYawReanchorDeg = 40.0f; // [SAFE] 误差超此值重新锚定，不硬顶
static const float kHvYawStickDead   = 0.08f; // 打杆判定

// ============================================================================
// 5. 磁罗盘：已移除（2026-12-08）
// ============================================================================
// 原因：QMC5883P 排针焊错，模块要拆下重装，暂时没有工具。
// 处理：驱动 + 命令（MAGMAP / MAGDIR / MAGCAL）全部移除；源码备份在
//       hover_v2/removed/mag_qmc5883l/，重装后拷回即可恢复。
// 影响：航向只靠陀螺积分（hv_yawhold 不受影响），久悬停会缓慢漂；
//       遥测里不再有 mag* 字段，网页也不再显示"罗盘"。

// ============================================================================
// 4. 日志
// ============================================================================
static const uint16_t kHvLogCapacity  = 2000;   // 50Hz × 40s（约 68KB RAM）
static const uint8_t  kHvLogPeriodMs  = 20;     // 50Hz

#endif // HV_CONFIG_H_
