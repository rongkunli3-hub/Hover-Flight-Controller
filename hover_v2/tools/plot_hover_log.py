#!/usr/bin/env python3
"""
把飞控导出的 /log.csv 画成调参曲线。

用法：
    python tools/plot_hover_log.py log.csv
    python tools/plot_hover_log.py log.csv -o hover_1220.png

输出四联图：
    1) 高度：估计 vs 目标
    2) 垂直速度：估计 vs 目标
    3) 油门：输出 vs 悬停基准
    4) 姿态 + TOF 原始距离

同时在终端打印定高段的统计量（均值/标准差/最大偏差），
直接对应 docs/02 §1.1 的验收判据。
"""
from __future__ import annotations

import argparse
import csv
import pathlib
import sys

try:
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    from matplotlib import font_manager
except ImportError:
    print("需要 matplotlib：pip install matplotlib", file=sys.stderr)
    raise SystemExit(1)


def setup_font() -> None:
    """Windows 下优先中文字体，避免方块乱码。"""
    for name in ("Microsoft YaHei", "SimHei", "Noto Sans CJK SC", "WenQuanYi Zen Hei"):
        if any(name.lower() in f.name.lower() for f in font_manager.fontManager.ttflist):
            plt.rcParams["font.sans-serif"] = [name]
            break
    plt.rcParams["axes.unicode_minus"] = False


def load(path: pathlib.Path) -> dict[str, list[float]]:
    cols: dict[str, list[float]] = {}
    with path.open("r", encoding="utf-8-sig", newline="") as f:
        reader = csv.DictReader(f)
        if reader.fieldnames is None:
            raise SystemExit("CSV 没有表头，确认是从 /log.csv 下载的原始文件")
        for name in reader.fieldnames:
            cols[name.strip()] = []
        for row in reader:
            for k in cols:
                raw = row.get(k, "")
                try:
                    cols[k].append(float(raw))
                except (TypeError, ValueError):
                    cols[k].append(float("nan"))
    if not cols.get("t_s"):
        raise SystemExit("CSV 里没有数据行")
    return cols


def stats(c: dict[str, list[float]]) -> None:
    t = c["t_s"]
    z = [v / 1000.0 for v in c.get("z_mm", [])]
    zsp = [v / 1000.0 for v in c.get("zsp_mm", [])]
    mode = c.get("mode", [0] * len(t))

    idx = [i for i, m in enumerate(mode) if int(m) == 1]
    if len(idx) < 20:
        print("⚠️  日志里没有足够的定高段（mode=1），跳过统计")
        return

    # 取定高段的后 50% 作为稳态（避开进入时的过渡）
    tail = idx[len(idx) // 2:]
    zs = [z[i] for i in tail if z[i] == z[i]]
    if not zs:
        return
    mean = sum(zs) / len(zs)
    var = sum((v - mean) ** 2 for v in zs) / len(zs)
    sd = var ** 0.5
    target = zsp[tail[-1]] if zsp else 0.0
    maxdev = max(abs(v - target) for v in zs)

    print("── 定高段统计（后 50%） ─────────────")
    print(f"  样本数      : {len(zs)}")
    print(f"  目标高度    : {target*100:.1f} cm")
    print(f"  平均高度    : {mean*100:.1f} cm")
    print(f"  高度标准差  : {sd*100:.1f} cm   （判据 ≤4cm）")
    print(f"  最大偏差    : {maxdev*100:.1f} cm   （判据 ≤8cm）")
    print("─────────────────────────────────────")


def plot(c: dict[str, list[float]], out: pathlib.Path) -> None:
    t = c["t_s"]
    sec = lambda k, s=1.0: [v * s for v in c.get(k, [])]

    fig, ax = plt.subplots(4, 1, figsize=(11, 10), sharex=True)
    fig.patch.set_facecolor("#0f151d")
    for a in ax:
        a.set_facecolor("#0b1119")
        a.grid(True, color="#1e2836", linewidth=0.8)
        a.tick_params(colors="#9fb0c6", labelsize=9)
        for s in a.spines.values():
            s.set_color("#243247")
        a.yaxis.label.set_color("#c9d6e6")

    # 1) 高度
    ax[0].plot(t, sec("z_mm", 1e-3), color="#38bdf8", lw=1.8, label="估计高度")
    ax[0].plot(t, sec("zsp_mm", 1e-3), color="#fbbf24", lw=1.0, ls="--", label="目标高度")
    ax[0].set_ylabel("高度 (m)")
    ax[0].legend(loc="upper right", facecolor="#121820", edgecolor="#243247", labelcolor="#c9d6e6", fontsize=9)

    # 2) 垂直速度
    ax[1].plot(t, sec("vz_mm", 1e-3), color="#22d3ee", lw=1.6, label="估计 vz")
    ax[1].plot(t, sec("vzsp_mm", 1e-3), color="#f472b6", lw=1.0, ls="--", label="目标 vz")
    ax[1].axhline(0, color="#3b4a60", lw=0.8)
    ax[1].set_ylabel("垂直速度 (m/s)")
    ax[1].legend(loc="upper right", facecolor="#121820", edgecolor="#243247", labelcolor="#c9d6e6", fontsize=9)

    # 3) 油门
    ax[2].plot(t, c.get("thr", []), color="#34d399", lw=1.8, label="输出油门")
    ax[2].plot(t, c.get("hover", []), color="#a78bfa", lw=1.2, label="悬停基准")
    ax[2].set_ylabel("油门")
    ax[2].set_ylim(0, 1)
    ax[2].legend(loc="upper right", facecolor="#121820", edgecolor="#243247", labelcolor="#c9d6e6", fontsize=9)

    # 4) 姿态 + TOF
    ax[3].plot(t, c.get("roll", []), color="#f87171", lw=1.2, label="roll")
    ax[3].plot(t, c.get("pitch", []), color="#60a5fa", lw=1.2, label="pitch")
    ax[3].plot(t, sec("tof_mm", 1e-3), color="#94a3b8", lw=1.0, alpha=0.8, label="TOF (m)")
    ax[3].set_ylabel("度 / m")
    ax[3].set_xlabel("时间 (s)")
    ax[3].legend(loc="upper right", facecolor="#121820", edgecolor="#243247", labelcolor="#c9d6e6", fontsize=9)

    # 定高段着色
    mode = c.get("mode", [])
    if mode:
        in_seg = False
        start = 0.0
        for i, m in enumerate(mode):
            if int(m) == 1 and not in_seg:
                in_seg, start = True, t[i]
            elif int(m) != 1 and in_seg:
                in_seg = False
                for a in ax:
                    a.axvspan(start, t[i], color="#38bdf8", alpha=0.05)

    fig.suptitle("Hover V2 flight log", color="#e6edf6", fontsize=13)
    fig.tight_layout(rect=(0, 0, 1, 0.97))
    fig.savefig(out, dpi=140, facecolor=fig.get_facecolor())
    print(f"已保存：{out}")


def main() -> int:
    ap = argparse.ArgumentParser(description="绘制 /log.csv")
    ap.add_argument("csv", type=pathlib.Path)
    ap.add_argument("-o", "--out", type=pathlib.Path, default=None)
    args = ap.parse_args()

    if not args.csv.exists():
        print(f"找不到文件：{args.csv}", file=sys.stderr)
        return 1

    setup_font()
    cols = load(args.csv)
    stats(cols)
    out = args.out or args.csv.with_suffix(".png")
    plot(cols, out)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
