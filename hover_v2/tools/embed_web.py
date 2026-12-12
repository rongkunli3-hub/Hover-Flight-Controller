#!/usr/bin/env python3
"""
把 web/controller.html 打包成固件可编译的头文件。

为什么用脚本而不是手写一份 C 字符串：
  手写两份一定会漂移 —— 改了网页忘了同步固件，或者反过来。
  这里以 HTML 为唯一源，每次改完网页执行：

      python tools/embed_web.py

  生成 firmware/YaoKun_Drone_v2/hv_web_app.h（覆盖）。
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = ROOT / "web" / "controller.html"
OUT = ROOT / "firmware" / "YaoKun_Drone_v2" / "hv_web_app.h"

# 用自定义原始字符串分隔符，避免 HTML/JS 里的 )" 提前结束
DELIM = "HVAPPHTML"


def main() -> int:
    if not SRC.exists():
        print(f"[embed] 找不到源文件: {SRC}", file=sys.stderr)
        return 1
    html = SRC.read_text(encoding="utf-8")
    if f'){DELIM}"' in html:
        print(f"[embed] HTML 里出现了分隔符 ){DELIM}\" ，请换一个 DELIM", file=sys.stderr)
        return 1

    header = f"""/**
 * @file hv_web_app.h
 * @brief 悬停控制台网页（由 tools/embed_web.py 自动生成，请勿手改）
 *
 * 源文件：web/controller.html
 * 修改流程：改 HTML -> 运行 python tools/embed_web.py -> 重新编译
 */
#ifndef HV_WEB_APP_H_
#define HV_WEB_APP_H_

#include <Arduino.h>

static const char kHvAppHtml[] PROGMEM = R"{DELIM}(
{html}
){DELIM}";

#endif // HV_WEB_APP_H_
"""
    OUT.write_text(header, encoding="utf-8")
    print(f"[embed] {SRC.name} -> {OUT.name}  ({len(html)} bytes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
