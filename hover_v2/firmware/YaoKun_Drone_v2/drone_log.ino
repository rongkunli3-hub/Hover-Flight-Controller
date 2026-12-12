/**
 * @file drone_log.ino
 * @brief 内存环形日志 —— 2026-12-07
 *
 * 目的：飞行时没有 USB，把关键诊断留在内存里，
 *       落地后浏览器打开 http://<IP>/log 一次性导出。
 */

#include "drone_log.h"
#include <stdarg.h>

static const uint16_t kLogLines = 150;    // 约 2~3 分钟（1Hz）
static const uint16_t kLogLen   = 128;

static char          s_buf[kLogLines][kLogLen];
static uint16_t      s_head  = 0;         // 下一个写入位置
static uint16_t      s_count = 0;         // 已用行数
static portMUX_TYPE  s_mux   = portMUX_INITIALIZER_UNLOCKED;

void dlogf(const char *fmt, ...) {
  char tmp[kLogLen];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(tmp, sizeof(tmp), fmt, ap);
  va_end(ap);

  portENTER_CRITICAL(&s_mux);
  snprintf(s_buf[s_head], kLogLen, "[%lu] %s", (unsigned long)millis(), tmp);
  s_head = (uint16_t)((s_head + 1) % kLogLines);
  if (s_count < kLogLines) ++s_count;
  portEXIT_CRITICAL(&s_mux);
}

uint16_t dlogCount() {
  portENTER_CRITICAL(&s_mux);
  const uint16_t n = s_count;
  portEXIT_CRITICAL(&s_mux);
  return n;
}

void dlogGetLine(uint16_t index, char *out, size_t outLen) {
  if (out == nullptr || outLen == 0) return;
  out[0] = '\0';
  portENTER_CRITICAL(&s_mux);
  if (index < s_count) {
    const uint16_t oldest = (uint16_t)((s_head + kLogLines - s_count) % kLogLines);
    const uint16_t slot = (uint16_t)((oldest + index) % kLogLines);
    strncpy(out, s_buf[slot], outLen - 1);
    out[outLen - 1] = '\0';
  }
  portEXIT_CRITICAL(&s_mux);
}

void dlogClear() {
  portENTER_CRITICAL(&s_mux);
  s_head = 0;
  s_count = 0;
  portEXIT_CRITICAL(&s_mux);
}