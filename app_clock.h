/*
  File: app_clock.h
  Project: Fallout Central Terminal
  Layer: Clock Service
  Clock Version: v0.1.0-rtc-app-state-clock
  Status: PCF85063 RTC is the persistent time source; system clock ticks; app_state.clock is the UI source
  Ownership:
  - Restore the ESP32 system clock from the PCF85063 RTC at boot.
  - Apply manual/NVS time to the system clock and write it to the RTC.
  - Publish the current date/time into app_state.clock (and terminal.timeText) once per call.
  - Does not call LVGL and does not own NVS. NVS date/time staging stays in the .ino integration layer.
  Time source priority at boot:
  1. RTC (valid year 2024..2099, survives main battery loss thanks to the backup cell).
  2. NVS last saved date/time (old behavior) -> also written back into the RTC.
  Integration rules:
  - Include after robco_hardware_init.h and app_state.h.
  - robco_hardware_init.h must provide robco_rtc_read() and robco_rtc_write().
  Change Log:
  v0.1.0-rtc-app-state-clock - 2026-10-01
    - Added RTC restore, RTC write-back and app_state.clock publishing.
*/
#ifndef APP_CLOCK_H
#define APP_CLOCK_H

#include <Arduino.h>
#include <time.h>
#include <sys/time.h>
#include <string.h>
#include "app_state.h"

#define APP_CLOCK_VALID_YEAR_MIN 2024

static AppClockSource g_app_clock_source = APP_CLOCK_SOURCE_NONE;

static const char *app_clock_source_label(AppClockSource source) {
  switch (source) {
    case APP_CLOCK_SOURCE_RTC: return "RTC";
    case APP_CLOCK_SOURCE_NVS: return "NVS";
    case APP_CLOCK_SOURCE_MANUAL: return "MANUAL";
    default: return "NONE";
  }
}

// Reads the system clock and publishes it into app_state.clock + terminal.timeText.
static void app_clock_publish_from_system() {
  time_t nowTime = time(nullptr);
  struct tm t;
  if (nowTime <= 0 || localtime_r(&nowTime, &t) == nullptr || (t.tm_year + 1900) < APP_CLOCK_VALID_YEAR_MIN) {
    app_state_set_clock_invalid();
    return;
  }
  app_state_set_clock(
    g_app_clock_source,
    (uint16_t)(t.tm_year + 1900), (uint8_t)(t.tm_mon + 1), (uint8_t)t.tm_mday,
    (uint8_t)t.tm_hour, (uint8_t)t.tm_min, (uint8_t)t.tm_sec
  );
}

static bool app_clock_set_system_epoch(struct tm &t) {
  t.tm_isdst = -1;
  time_t epoch = mktime(&t);  // Normalizes t (for example day 31 in a 30-day month).
  if (epoch <= 0) return false;
  struct timeval tv;
  tv.tv_sec = epoch;
  tv.tv_usec = 0;
  settimeofday(&tv, nullptr);
  return true;
}

// Boot path: RTC -> system clock -> app_state. Returns false if RTC time is not valid.
static bool app_clock_restore_from_rtc() {
  struct tm t;
  if (!robco_rtc_read(&t)) {
    USBSerial.println("[CLOCK] RTC time not valid, using NVS fallback");
    return false;
  }
  if (!app_clock_set_system_epoch(t)) return false;
  g_app_clock_source = APP_CLOCK_SOURCE_RTC;
  app_clock_publish_from_system();
  USBSerial.printf("[CLOCK] Time restored from RTC: %04d-%02d-%02d %02d:%02d:%02d\n",
                   t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);
  return true;
}

// Manual / NVS path: tm -> system clock -> RTC -> app_state.
static void app_clock_set_time(const struct tm &input, AppClockSource source) {
  struct tm t = input;
  if (!app_clock_set_system_epoch(t)) return;
  bool rtcWritten = robco_rtc_write(t);
  g_app_clock_source = source;
  app_clock_publish_from_system();
  USBSerial.printf("[CLOCK] Time set (%s): %04d-%02d-%02d %02d:%02d, RTC write %s\n",
                   app_clock_source_label(source), t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
                   t.tm_hour, t.tm_min, rtcWritten ? "OK" : "SKIPPED");
}

#endif // APP_CLOCK_H
