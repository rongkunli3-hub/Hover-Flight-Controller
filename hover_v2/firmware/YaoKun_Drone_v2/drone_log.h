#pragma once
#include <Arduino.h>

// ============================================================================
// 内存环形日志 —— 2026-12-07
// 最多保存最近 150 行，通过 http://<IP>/log 查看（不需要 USB）
// ============================================================================

void dlogf(const char *fmt, ...);
uint16_t dlogCount();
void dlogGetLine(uint16_t index, char *out, size_t outLen);   // index 0 = 最旧
void dlogClear();