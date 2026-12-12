#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
耀坤 YaoKun_Drone · 游戏手柄上位机（PC 版）

原理：电脑连上飞机 WiFi 热点后，复用飞控自带的 WebSocket 接口发遥控指令，
      不修改固件、不刷机。

协议（取自固件源码 rc.ino / drone_web_ui.h，已核对）：
  ws://192.168.4.1/ws
  遥控：C,<throttle 0~1>,<roll -1~1>,<pitch -1~1>,<yaw -1~1>,<arm 0/1>
  急停：K
  其它：GET / SAVE / PID,... / CFG,... / CAL,LEVEL / MTEST,...

  注意：arm 是"持续使能"，不是"扳机"。飞行全程必须一直发 arm=1，
        发 arm=0 飞控会立即 disarm（FS_MANUAL）。

遥测（20Hz）：
  {"type":"tel","t":..,"armed":0/1,"roll":..,"pitch":..,"yaw":..,"dt_ms":..,
   "loop_hz":..,"cmd_age":..,"m0":..,"m1":..,"m2":..,"m3":..,"vbatt":..,
   "fs":..,"cal":"..","msg":".."}

用法：
  pip install pygame websockets
  python gamepad_bridge.py                 # 正常连接
  python gamepad_bridge.py --dry-run       # 不连飞机，只打印报文
  python gamepad_bridge.py --list          # 列出已识别的手柄与轴
"""

import argparse
import asyncio
import csv
import json
import math
import sys
import time

try:
    import pygame
except ImportError:
    pygame = None

try:
    import websockets
except ImportError:
    websockets = None


# ============================ 可调参数 ============================
WS_URL          = "ws://192.168.4.1/ws"   # 飞控热点固定 IP
SEND_HZ         = 50                      # 发指令频率（飞控超时 300ms，20ms 一帧很安全）
DEADZONE        = 0.06                    # 摇杆死区
EXPO            = 0.35                    # 指数曲线（0=线性，越大中心越柔）
THROTTLE_RATE   = 0.60                    # 油门变化速度（1.0/秒 表示 1 秒推满）
AXIS_INVERT     = {"yaw": False, "thr": False, "roll": False, "pitch": False}

# Xbox / SDL 标准映射（不同手柄可能不同，用 --list 核对）
AX_LX, AX_LY, AX_RX, AX_RY = 0, 1, 2, 3
BTN_A, BTN_B, BTN_X, BTN_Y = 0, 1, 2, 3
BTN_START = 7
# ================================================================


def clamp(v, lo, hi):
    return lo if v < lo else (hi if v > hi else v)


def deadzone(v, dz=DEADZONE):
    """死区 + 重新映射到 0~1，避免跳变"""
    if abs(v) <= dz:
        return 0.0
    return math.copysign((abs(v) - dz) / (1.0 - dz), v)


def expo(v, k=EXPO):
    """指数曲线：中心更细腻，边缘保留行程"""
    return v * (1.0 - k) + (v ** 3) * k


class Bridge:
    def __init__(self, cfg):
        self.cfg = cfg
        self.ws = None
        self.thr = 0.0          # 0~1，积分式油门
        self.armed = False      # 本地解锁状态（与飞控遥测同步）
        self.rearm_lock = False # 飞控意外上锁后，必须先松开再按 A 才能重新解锁
        self.tel = {}
        self.pad = None
        self.running = True
        self.log_fp = None
        self.writer = None
        self.last_tel_render = 0.0
        self.frames = 0

    # ---------------- 手柄 ----------------
    def init_pad(self):
        if pygame is None:
            return
        if pygame.joystick.get_count() == 0:
            self.pad = None
            return
        pygame.joystick.init()
        self.pad = pygame.joystick.Joystick(0)
        self.pad.init()
        print(f"[手柄] 已识别: {self.pad.get_name()}  轴={self.pad.get_numaxes()} 键={self.pad.get_numbuttons()}")

    def read_pad(self):
        """返回 (thr_delta, roll, pitch, yaw, btn_a, btn_b, btn_x)"""
        if pygame is None:
            return 0.0, 0.0, 0.0, 0.0, False, False, False
        pygame.event.pump()
        if self.pad is None:
            if pygame.joystick.get_count() > 0:
                self.init_pad()
            return 0.0, 0.0, 0.0, 0.0, False, False, False

        ly = self.pad.get_axis(AX_LY)
        lx = self.pad.get_axis(AX_LX)
        rx = self.pad.get_axis(AX_RX)
        ry = self.pad.get_axis(AX_RY)

        thr_delta = deadzone(-ly if not AXIS_INVERT["thr"] else ly)
        yaw = expo(deadzone(lx if not AXIS_INVERT["yaw"] else -lx))
        roll = expo(deadzone(rx if not AXIS_INVERT["roll"] else -rx))
        pitch = expo(deadzone(-ry if not AXIS_INVERT["pitch"] else ry))

        def btn(i):
            try:
                return self.pad.get_button(i) == 1
            except Exception:
                return False

        return thr_delta, roll, pitch, yaw, btn(BTN_A), btn(BTN_B), btn(BTN_X)

    # ---------------- 遥测 ----------------
    async def reader(self):
        try:
            async for raw in self.ws:
                try:
                    msg = json.loads(raw)
                except Exception:
                    continue
                if msg.get("type") != "tel":
                    continue
                self.tel = msg
                # 飞控确认解锁 → 同步到本地（arm 是持续使能，松开按键后仍要保持 1）
                if msg.get("armed"):
                    self.armed = True
                    self.rearm_lock = False
                # 飞控意外上锁（超时/故障/手动）→ 本地同步，并要求重新按键解锁
                if self.armed and not msg.get("armed"):
                    self.armed = False
                    self.thr = 0.0
                    self.rearm_lock = True
        except Exception as e:
            if self.running:
                print(f"\n[遥测] 连接断开: {e}")
            self.armed = False
            self.thr = 0.0

    # ---------------- 主循环 ----------------
    async def loop(self):
        period = 1.0 / SEND_HZ
        next_t = time.monotonic()
        a_prev = False
        last_status = time.monotonic()

        while self.running:
            dt = max(0.0, min(time.monotonic() - next_t + period, 0.1))

            if pygame is not None:
                for ev in pygame.event.get():
                    if ev.type == pygame.QUIT:
                        self.running = False
                    elif ev.type == pygame.JOYDEVICEADDED:
                        self.init_pad()
                    elif ev.type == pygame.JOYDEVICEREMOVED:
                        self.pad = None
                        self.armed = False
                        self.thr = 0.0
                        print("\n[安全] 手柄断开 → 已上锁")

            d_thr, roll, pitch, yaw, a, b, x = self.read_pad()

            # 按 A：按住即"请求解锁"，期间油门强制 0、摇杆强制回中（满足飞控解锁条件）
            arming = a and not self.rearm_lock
            if a and not a_prev:
                self.rearm_lock = False
                arming = True

            if arming:
                self.thr = 0.0
                roll = pitch = yaw = 0.0
                arm_flag = 1
            else:
                arm_flag = 1 if self.armed else 0

            # 油门积分（解决手柄自回中问题）
            if not arming:
                self.thr = clamp(self.thr + d_thr * THROTTLE_RATE * dt, 0.0, 1.0)

            # 按 X：油门清零
            if x:
                self.thr = 0.0

            # 按 B：立即上锁（飞控收到 arm=0 会 disarm）
            if b:
                self.armed = False
                self.thr = 0.0
                arm_flag = 0

            packet = f"C,{self.thr:.3f},{roll:.3f},{pitch:.3f},{yaw:.3f},{arm_flag}"
            await self.send(packet)
            self.log_row(packet)

            a_prev = a
            self.frames += 1

            if self.cfg.dry_run and self.frames >= self.cfg.dry_frames:
                self.running = False

            now = time.monotonic()
            if now - last_status > 0.2:
                self.render_status(packet)
                last_status = now

            next_t += period
            sleep = next_t - time.monotonic()
            if sleep > 0:
                await asyncio.sleep(sleep)
            else:
                next_t = time.monotonic()

            # 未连接手柄时给个提示
            if self.pad is None and self.frames % 100 == 0:
                print("\n[提示] 未检测到手柄（插好 USB 后会自动识别，或运行 --list 查看）", end="")

    async def send(self, packet):
        if self.cfg.dry_run:
            print(packet)
            return
        if self.ws is None:
            return
        try:
            await self.ws.send(packet)
        except Exception as e:
            print(f"\n[发送失败] {e}")
            self.armed = False
            self.thr = 0.0
            self.running = False

    def render_status(self, packet):
        t = self.tel
        battery = t.get("vbatt")
        batt_s = f"{battery:.2f}V" if isinstance(battery, (int, float)) else "--"
        age = t.get("cmd_age", "--")
        hz = t.get("loop_hz", "--")
        fs = t.get("fs", "--")
        msg = (t.get("msg") or "")[:14]
        line = (f"\r油门 {self.thr*100:5.1f}%  "
                f"{'已解锁' if t.get('armed') else '已上锁'}  "
                f"电池 {batt_s}  延迟 {age}ms  环 {hz}Hz  FS:{fs}  {msg}")
        sys.stdout.write(line + " " * 8)
        sys.stdout.flush()

    def log_row(self, packet):
        if self.writer is None:
            return
        t = self.tel
        self.writer.writerow([
            f"{time.time():.3f}", packet,
            t.get("armed"), t.get("roll"), t.get("pitch"), t.get("yaw"),
            t.get("vbatt"), t.get("cmd_age"), t.get("loop_hz"), t.get("fs"), t.get("msg"),
        ])

    async def run(self):
        if self.cfg.log:
            self.log_fp = open(self.cfg.log, "w", newline="", encoding="utf-8-sig")
            self.writer = csv.writer(self.log_fp)
            self.writer.writerow(["t_local", "packet", "armed", "roll", "pitch", "yaw",
                                  "vbatt", "cmd_age_ms", "loop_hz", "fs", "msg"])

        print("=" * 62)
        print(" 耀坤 YaoKun_Drone 游戏手柄上位机")
        print(" 左摇杆: 上下=油门(积分式) 左右=偏航")
        print(" 右摇杆: 上下=俯仰        左右=横滚")
        print(" 按住 A = 解锁(约0.8秒)   B = 上锁   X = 油门清零   Ctrl+C = 退出")
        print("=" * 62)

        if pygame is not None:
            self.init_pad()
        else:
            print("[警告] 未安装 pygame，只能 --dry-run。请运行: pip install pygame")

        if self.cfg.dry_run:
            print("[模式] dry-run：只打印报文，不连接飞机")
            await self.loop()
        else:
            if websockets is None:
                print("[错误] 未安装 websockets：pip install websockets")
                return
            print(f"[连接] {self.cfg.url} ...")
            async with websockets.connect(self.cfg.url, ping_interval=10, ping_timeout=5,
                                          max_queue=4) as ws:
                self.ws = ws
                print("[连接] 成功，等待遥测…（若一直无数据，检查是否连上了 YaoKun_Drone 热点）")
                rt = asyncio.create_task(self.reader())
                try:
                    await self.loop()
                finally:
                    self.running = False
                    # 退出前务必停桨
                    try:
                        await ws.send("C,0.000,0.000,0.000,0.000,0")
                        await ws.send("K")
                    except Exception:
                        pass
                    rt.cancel()

        if self.log_fp:
            self.log_fp.close()
        print("\n[退出] 已发送停桨指令")


def list_devices():
    if pygame is None:
        print("请先安装 pygame: pip install pygame")
        return
    pygame.init()
    pygame.joystick.init()
    n = pygame.joystick.get_count()
    print(f"检测到 {n} 个手柄")
    for i in range(n):
        j = pygame.joystick.Joystick(i)
        j.init()
        print(f"\n[{i}] {j.get_name()}  轴={j.get_numaxes()} 键={j.get_numbuttons()}")
        print("  轻轻推动摇杆，观察下面数值变化，把对应轴号填到脚本顶部 AX_* :")
        t_end = time.time() + 15
        while time.time() < t_end:
            pygame.event.pump()
            vals = " ".join(f"a{k}={j.get_axis(k):+.2f}" for k in range(j.get_numaxes()))
            print("\r" + vals.ljust(120), end="")
            time.sleep(0.1)
        print()


def main():
    ap = argparse.ArgumentParser(description="YaoKun_Drone 游戏手柄上位机")
    ap.add_argument("--url", default=WS_URL)
    ap.add_argument("--log", default=None, help="把遥控与遥测记录成 CSV")
    ap.add_argument("--dry-run", action="store_true", help="不连飞机，只打印报文")
    ap.add_argument("--dry-frames", type=int, default=50)
    ap.add_argument("--list", action="store_true", help="列出手柄与轴")
    args = ap.parse_args()

    if args.list:
        list_devices()
        return

    if pygame is not None:
        pygame.init()

    bridge = Bridge(args)
    try:
        asyncio.run(bridge.run())
    except KeyboardInterrupt:
        print("\n[退出] 用户中断")
    finally:
        if pygame is not None:
            pygame.quit()


if __name__ == "__main__":
    main()
