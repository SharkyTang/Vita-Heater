#pragma once

#include <Arduino.h>
#include <esp_system.h>
#include <esp_idf_version.h>
#include <esp_rom_sys.h>

// Read-only boot evidence. The caller initializes Serial and calls print once.
// No PWM, motion, flash writes, reset requests, or persistent state changes.
namespace bootdiag {
struct Info { int reason, cpu0, cpu1; };

inline Info read() {
  // ESP-IDF has already merged the raw ROM reason with any retained hint.
  // esp_reset_reason() is cached; do not inspect/clear private hint registers.
  return {static_cast<int>(esp_reset_reason()),
          static_cast<int>(esp_rom_get_reset_reason(0)),
          static_cast<int>(esp_rom_get_reset_reason(1))};
}

inline const char* label(int reason) {
  switch (reason) {
    case ESP_RST_UNKNOWN: return "复位原因未确定";
    case ESP_RST_POWERON: return "上电类复位";
    case ESP_RST_EXT: return "外部复位引脚";
    case ESP_RST_SW: return "软件复位，触发原因待查";
    case ESP_RST_PANIC: return "异常或崩溃复位";
    case ESP_RST_INT_WDT: return "中断看门狗复位";
    case ESP_RST_TASK_WDT: return "任务看门狗复位";
    case ESP_RST_WDT: return "其他看门狗复位";
    case ESP_RST_DEEPSLEEP: return "深度睡眠唤醒";
    case ESP_RST_BROWNOUT: return "系统记录为欠压复位";
    case ESP_RST_SDIO: return "SDIO复位";
    case ESP_RST_USB: return "USB外设复位";
    case ESP_RST_JTAG: return "JTAG复位";
    case ESP_RST_EFUSE: return "eFuse错误复位";
    case ESP_RST_PWR_GLITCH: return "系统记录为电源毛刺复位";
    case ESP_RST_CPU_LOCKUP: return "CPU锁死或双重异常复位";
    default: return "未识别的复位类型";
  }
}

inline void print(const Info& info, const char* version) {
  Serial.printf("BOOT_DIAG version=%s idf=%s reset_reason=%d reset_label=%s "
                "rom_cpu0=0x%X rom_cpu1=0x%X uptime_ms=%lu\n",
                version ? version : "unknown", esp_get_idf_version(),
                info.reason, label(info.reason),
                static_cast<unsigned>(info.cpu0),
                static_cast<unsigned>(info.cpu1),
                static_cast<unsigned long>(millis()));
}
}  // namespace bootdiag
