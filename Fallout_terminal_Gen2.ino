/*
 =============================================================
  Fallout_terminal_Gen2.ino
  Fallout Central Terminal Generation 2 (AMOLED 1,8')
  Firmware v0.4.9-lvgl-memory-diagnostic

  Unified baseline release:
    - Integrity Check screen.
    - Dynamic boot splash screen: Vault-Tec / RobCo / Red Rocket.
    - Main Menu screen.
    - PDU charge-status footer animation.
    - MAIN TERMINAL STATUS screen.
    - SETTINGS edit-mode proof for boot settings, system control, date/time, font color and brightness.
    - Demo signal emulation service integration for Light Modes, Door Control and Radio Control.
    - Local peripherals: two physical buttons, DESK LAMP LED, AHT21 + ENS160 local telemetry.
    - PCF85063 RTC as persistent time source with CR2032 backup.

  Architecture:
    - robco_hardware_init.h owns hardware initialization, PDU readings and RTC access.
    - app_state.h owns the central runtime state and settings model.
    - app_demo_mode.h owns demo signal emulation and writes fake received statuses into app_state.
    - app_local_hw.h owns local peripherals and writes their values into app_state.
    - app_clock.h owns RTC <-> system clock <-> app_state.clock synchronization.
    - app_ui_theme.h owns visual theme and footer objects.
    - app_ui_screens.h owns screen flow, user interaction and the physical button input service.
    - This .ino file is the integration layer only.
    - Temporary NVS adapter lives here, not in app_state.h and not in SETTINGS screen.

  Data flow:
    - Hardware -> service -> app_state setters -> screens read app_state only.
    - Accepted exception: raw PDU values (VBUS, VSYS, VBAT, charger) are read directly via robco_pdu_state().

  Change Log:
      v0.4.9-lvgl-memory-diagnostic - 2026-10-27
    - Added diagnostic-only LVGL heap, active object-count and ESP32 heap logging.
    - Logs after screen changes and every 10 seconds while stable.
    - Includes delta from the first sample to expose cumulative navigation leaks.
    - No UI rendering, NVS, ESP-NOW, input, audio, power or device-control behavior changed.
  v0.4.8-stage9-local-hw-rtc - 2026-10-01
    - Added includes app_clock.h and app_local_hw.h after app_demo_mode.h.
    - Footer time is published through app_clock_publish_from_system() into app_state.clock and terminal.timeText.
    - app_datetime_apply_to_system_clock(source) now sets the system clock AND writes the RTC via app_clock_set_time().
    - Added app_datetime_restore_or_apply_nvs(): boot priority RTC -> NVS fallback; NVS fallback seeds the RTC.
    - app_settings_nvs_load_into_state() uses app_datetime_restore_or_apply_nvs() in both load paths.
    - setup(): added app_local_hw_begin() before the BOOT LOADING screen.
    - loop(): added app_local_hw_update() and app_ui_input_service() after app_espnow_link_update().
    - Hardware status label updated to "LVGL native 270" (display rotated by 180 deg).
    - Validated on hardware: boot 13/13 OK, rotation 270, touch OK, "[CLOCK] Time set (NVS) ... RTC write OK".
    - Preserved NVS schema 3, settings keys, demo service, ESP-NOW runtime binding, audio, PDU footer animation and UI.

  Unified baseline release:
    - Integrity Check screen.
    - Dynamic boot splash screen: Vault-Tec / RobCo / Red Rocket.
    - Main Menu screen.
    - PDU charge-status footer animation.
    - MAIN TERMINAL STATUS screen.
    - SETTINGS edit-mode proof for boot settings, system control, date/time, font color and brightness.
    - Demo signal emulation service integration for Light Modes, Door Control and Radio Control.

  Architecture:
    - robco_hardware_init.h owns hardware initialization and PDU readings.
    - app_state.h owns the central runtime state and settings model.
    - app_demo_mode.h owns demo signal emulation and writes fake received statuses into app_state.
    - app_ui_theme.h owns visual theme and footer objects.
    - app_ui_screens.h owns screen flow and user interaction.
    - This .ino file is the integration layer only.
    - Temporary NVS adapter lives here, not in app_state.h and not in SETTINGS screen.

  Change Log:
  v0.4.7-screensaver-controller-cleanup1 - 2026-06-25
    - Removed the temporary visual screensaver controller from this integration layer.
    - Removed unused screensaver controller globals and helper functions after Stage 8.2C-HOTFIX validation.
    - Preserved the tested idle brightness service: normal brightness, dim brightness and screen-off brightness.
    - Preserved NVS delta-save logging for SCREEN SAVER fields: enabled, mode, wake, dimAfter and offAfter.
    - Preserved NVS delta-save logging for TERMINAL SFX toggles, terminal volume and boot beep.
    - Documented that visual screensaver rendering requires a future dedicated APP_SCREEN_SCREENSAVER architecture.
    - Preserved stable navigation after regression where APP_SCREEN_MODE side effects routed swipes to SYSTEM UTILITIES.
    - Preserved NVS schema 3, load/save keys, app_state model, ESP-NOW runtime binding, demo service and UI routing.

  v0.4.6-nvs-screensaver-dim-off-fix1 - 2026-06-25
    - Added NVS delta-save log fragments for SCREEN SAVER fields: enabled, mode, wake, dimAfter and offAfter.
    - Added NVS delta-save log fragments for TERMINAL SFX toggles, terminal volume and boot beep.
    - Prevents misleading "NVS SAVE OK: no changed fields" when only these persisted fields changed.
    - Added idle display brightness service using LVGL inactivity time.
    - Display now applies normal brightness, dim brightness or off brightness without changing persisted brightness.
    - Preserved NVS schema 3, settings keys, app_state model, ESP-NOW runtime binding, demo service and UI routing.

  v0.4.5-nvs-sfx-delta-log-fix1 - 2026-06-22
    - Added NVS delta-save log fragments for SFX volume settings.
    - Logs sfxWall, sfxTripod, sfxAlarm and sfxDoor changes instead of reporting no changed fields.
    - Increased NVS delta message buffer from 520 to 640 bytes.
    - Preserved NVS schema 3, load/save keys, app_state settings model, ESP-NOW runtime binding and UI behavior.

  v0.4.4-espnow-settings-runtime-binding - 2026-06-22
    - Moved NVS settings load before ESP-NOW runtime start.
    - Replaced direct app_espnow_link_begin() call with app_espnow_link_set_enabled(settings.espNowEnabled).
    - SETTINGS WIRELESS switch now controls ESP-NOW runtime immediately.
    - Preserved demo update service, NVS schema 3, UI, PDU, audio and footer behavior.

  v0.4.3-demo-mode-nvs-fix1 - 2026-06-20
    - Added app_demo_mode.h integration after app_state.h.
    - Added app_demo_update() call in the main loop.
    - Updated NVS schema from 2 to 3 for persisted demo settings flags.
    - Added NVS load/save support for demoRadioEnabled, demoDoorEnabled, demoMainLightEnabled,
      demoDeskLampEnabled, demoTripodLightEnabled and demoAlarmModeEnabled.
    - Added delta-save log output for all demo settings flags.
    - Increased NVS delta message buffer from 360 to 520 bytes to avoid truncation after new fields.
    - Fixed local indentation around audio UI setup and service calls only.
    - Preserved existing hardware, PDU, footer, clock, audio, UI and settings persistence behavior.

  v0.4.1-fix6 - 2026-06-17
    - Restored live footer time ticking from the system clock.
    - Added runtime font color application from app_state_settings().fontR/G/B.
    - Added GREEN / AMBER / WHITE preset support through existing settings fields.
    - Added CUSTOM RGB support through existing settings fields.
    - Preserved delta-only NVS save log.
    - Application save logs use USBSerial only to avoid duplicate lines on USB CDC boards.
    - Date/time remains app/system-clock + NVS only in this stage; RTC write is intentionally not enabled yet.

  Notes:
    - English-only comments and technical documentation.
    - robco_loop() owns the LVGL timer pump.
    - setup() must run robco_setup(), then app_sync_hardware_status_from_robco(), then show the UI.
    - Visual screensaver rendering is intentionally not active in this file.
    - Future visual screensaver work must use a dedicated screen state, not APP_SCREEN_MODE reuse.
 =============================================================
*/

#include <Preferences.h>
#include <time.h>
#include <sys/time.h>
#include "robco_hardware_init.h"
#include "app_state.h"
#include "app_espnow_protocol.h"
#include "app_espnow_link.h"
#include "app_demo_mode.h"
#include "app_clock.h"
#include "app_local_hw.h"
#include "app_ui_theme.h"
#include "app_audio_ui.h"
#include "app_ui_screens.h"
#include "ui_beep_pcm.h"

#define APP_PDU_FOOTER_CHARGE_STEP_MS   260UL
#define APP_LOOP_PDU_REFRESH_MS         500UL
#define APP_LOOP_FOOTER_REFRESH_MS      1000UL
#define APP_LOOP_CHARGE_ANIM_MS         40UL
#define APP_LOOP_STATUS_REFRESH_MS      500UL
#define APP_LOOP_CLOCK_REFRESH_MS       1000UL

// Temporary LVGL/heap diagnostic. Set to 0 after the navigation test is complete.
#ifndef APP_LVGL_MEMORY_DIAG_ENABLED
#define APP_LVGL_MEMORY_DIAG_ENABLED 0
#endif
#define APP_LVGL_MEMORY_DIAG_PERIOD_MS       10000UL
#define APP_LVGL_MEMORY_DIAG_SCREEN_SETTLE_MS 750UL
#define APP_DISPLAY_DIM_DIVISOR         4U
#define APP_DISPLAY_DIM_MIN_BRIGHTNESS  8U
#define APP_SETTINGS_NVS_NAMESPACE      "robco"
#define APP_SETTINGS_NVS_SCHEMA         3UL

static uint32_t g_last_pdu_refresh_ms = 0;
static uint32_t g_last_footer_refresh_ms = 0;
static uint32_t g_last_charge_anim_ms = 0;
static uint32_t g_last_status_refresh_ms = 0;
static uint32_t g_last_clock_refresh_ms = 0;
#if APP_LVGL_MEMORY_DIAG_ENABLED
static uint32_t g_lvgl_diag_last_log_ms = 0;
static uint32_t g_lvgl_diag_screen_changed_ms = 0;
static AppScreenId g_lvgl_diag_last_screen = APP_SCREEN_BOOT_LOADING;
static bool g_lvgl_diag_screen_pending = true;
static bool g_lvgl_diag_baseline_valid = false;
static uint32_t g_lvgl_diag_baseline_lv_used = 0;
static uint32_t g_lvgl_diag_baseline_esp_free = 0;
#endif
static uint8_t g_last_applied_brightness = 255;
static uint8_t g_last_applied_font_r = 255;
static uint8_t g_last_applied_font_g = 255;
static uint8_t g_last_applied_font_b = 255;
static Preferences g_settings_prefs;

static uint16_t g_app_dt_year = 2026;
static uint8_t g_app_dt_month = 6;
static uint8_t g_app_dt_day = 17;
static uint8_t g_app_dt_hour = 21;
static uint8_t g_app_dt_minute = 0;

static AppSettingsState g_last_saved_settings_snapshot;
static uint16_t g_last_saved_dt_year = 2026;
static uint8_t g_last_saved_dt_month = 6;
static uint8_t g_last_saved_dt_day = 17;
static uint8_t g_last_saved_dt_hour = 21;
static uint8_t g_last_saved_dt_minute = 0;
static bool g_last_saved_snapshot_valid = false;
static bool g_app_datetime_dirty = false;

static AppHardwareStatus app_hw_status_from_bool(bool ok) {
  return ok ? APP_HW_STATUS_OK : APP_HW_STATUS_FAIL;
}

static const char *app_log_on_off(bool value) {
  return value ? "ON" : "OFF";
}

static const char *app_log_boot_logo_name(AppSettingsBootLogo logo) {
  switch (logo) {
    case APP_SETTINGS_BOOT_LOGO_VAULT_TEC: return "VAULT-TEC";
    case APP_SETTINGS_BOOT_LOGO_ROBCO: return "ROBCO";
    case APP_SETTINGS_BOOT_LOGO_RED_ROCKET: return "RED ROCKET";
    default: return "UNKNOWN";
  }
}

static const char *app_log_screensaver_mode_name(AppSettingsScreensaverMode mode) {
  switch (mode) {
    case APP_SETTINGS_SCREENSAVER_STATUS: return "BOOT LOGO";
    case APP_SETTINGS_SCREENSAVER_VAULT_TEC: return "LOCAL TELEMETRY";
    case APP_SETTINGS_SCREENSAVER_ROBCO: return "LOCK TERMINAL";
    case APP_SETTINGS_SCREENSAVER_RED_ROCKET: return "RESERVED";
    case APP_SETTINGS_SCREENSAVER_BLACK: return "RESERVED";
    default: return "UNKNOWN";
  }
}

static const char *app_log_wake_mode_name(AppSettingsWakeMode mode) {
  switch (mode) {
    case APP_SETTINGS_WAKE_ANY_INPUT: return "ANY INPUT";
    case APP_SETTINGS_WAKE_TOUCH: return "TOUCH";
    case APP_SETTINGS_WAKE_BUTTON: return "BUTTON";
    case APP_SETTINGS_WAKE_DOUBLE_TOUCH: return "DOUBLE TOUCH";
    default: return "UNKNOWN";
  }
}

static const char *app_log_duration_name(uint16_t seconds) {
  static char buffer[16];
  if (seconds == 0U) return "OFF";
  if ((seconds % 60U) == 0U) {
    snprintf(buffer, sizeof(buffer), "%u min", (unsigned int)(seconds / 60U));
    return buffer;
  }
  snprintf(buffer, sizeof(buffer), "%u sec", (unsigned int)seconds);
  return buffer;
}

static const char *app_log_font_color_name(uint8_t r, uint8_t g, uint8_t b) {
  (void)r;
  (void)g;
  (void)b;
  return app_state_terminal_color_label();
}

static void app_log_line(const char *message) {
  if (message == nullptr) return;
  USBSerial.println(message);
}

static void app_datetime_format_date(char *buffer, size_t bufferSize) {
  if (buffer == nullptr || bufferSize == 0) return;
  snprintf(buffer, bufferSize, "%04u-%02u-%02u", (unsigned int)g_app_dt_year, (unsigned int)g_app_dt_month, (unsigned int)g_app_dt_day);
}

static void app_datetime_format_time(char *buffer, size_t bufferSize) {
  if (buffer == nullptr || bufferSize == 0) return;
  snprintf(buffer, bufferSize, "%02u:%02u", (unsigned int)g_app_dt_hour, (unsigned int)g_app_dt_minute);
}

static void app_datetime_format_year(char *buffer, size_t bufferSize) {
  if (buffer == nullptr || bufferSize == 0) return;
  snprintf(buffer, bufferSize, "%04u", (unsigned int)g_app_dt_year);
}

static void app_datetime_format_month(char *buffer, size_t bufferSize) {
  if (buffer == nullptr || bufferSize == 0) return;
  snprintf(buffer, bufferSize, "%02u", (unsigned int)g_app_dt_month);
}

static void app_datetime_format_day(char *buffer, size_t bufferSize) {
  if (buffer == nullptr || bufferSize == 0) return;
  snprintf(buffer, bufferSize, "%02u", (unsigned int)g_app_dt_day);
}

static void app_datetime_format_hour(char *buffer, size_t bufferSize) {
  if (buffer == nullptr || bufferSize == 0) return;
  snprintf(buffer, bufferSize, "%02u", (unsigned int)g_app_dt_hour);
}

static void app_datetime_format_minute(char *buffer, size_t bufferSize) {
  if (buffer == nullptr || bufferSize == 0) return;
  snprintf(buffer, bufferSize, "%02u", (unsigned int)g_app_dt_minute);
}

static void app_datetime_sync_staged_from_system_clock() {
  time_t nowTime = time(nullptr);
  if (nowTime <= 0) return;

  struct tm t;
  localtime_r(&nowTime, &t);

  g_app_dt_year = (uint16_t)(t.tm_year + 1900);
  g_app_dt_month = (uint8_t)(t.tm_mon + 1);
  g_app_dt_day = (uint8_t)t.tm_mday;
  g_app_dt_hour = (uint8_t)t.tm_hour;
  g_app_dt_minute = (uint8_t)t.tm_min;
}

static void app_datetime_refresh_footer_from_system_clock() {
  app_clock_publish_from_system();
}

static void app_datetime_apply_to_system_clock(AppClockSource source = APP_CLOCK_SOURCE_MANUAL) {
  struct tm t;
  memset(&t, 0, sizeof(t));
  t.tm_year = (int)g_app_dt_year - 1900;
  t.tm_mon = (int)g_app_dt_month - 1;
  t.tm_mday = (int)g_app_dt_day;
  t.tm_hour = (int)g_app_dt_hour;
  t.tm_min = (int)g_app_dt_minute;
  t.tm_sec = 0;
  app_clock_set_time(t, source);
}
// Stage 9: boot priority RTC -> NVS. NVS fallback also seeds the RTC.
static void app_datetime_restore_or_apply_nvs() {
  if (app_clock_restore_from_rtc()) {
    app_datetime_sync_staged_from_system_clock();
    return;
  }
  app_datetime_apply_to_system_clock(APP_CLOCK_SOURCE_NVS);
}

static void app_datetime_cycle_year() {
  g_app_datetime_dirty = true;
  g_app_dt_year++;
  if (g_app_dt_year > 2099) g_app_dt_year = 2024;
  app_datetime_apply_to_system_clock();
}

static void app_datetime_cycle_month() {
  g_app_datetime_dirty = true;
  g_app_dt_month++;
  if (g_app_dt_month > 12) g_app_dt_month = 1;
  app_datetime_apply_to_system_clock();
}

static void app_datetime_cycle_day() {
  g_app_datetime_dirty = true;
  g_app_dt_day++;
  if (g_app_dt_day > 31) g_app_dt_day = 1;
  app_datetime_apply_to_system_clock();
}

static void app_datetime_cycle_hour() {
  g_app_datetime_dirty = true;
  g_app_dt_hour++;
  if (g_app_dt_hour > 23) g_app_dt_hour = 0;
  app_datetime_apply_to_system_clock();
}

static void app_datetime_cycle_minute() {
  g_app_datetime_dirty = true;
  g_app_dt_minute++;
  if (g_app_dt_minute > 59) g_app_dt_minute = 0;
  app_datetime_apply_to_system_clock();
}

static bool app_check_time_is_allowed(uint8_t value) {
  return value == 3 || value == 5 || value == 7 || value == 10 || value == 15;
}

static void app_normalize_stage4a_settings() {
  AppSettingsState &settings = app_state_settings_mutable();

  if (!app_check_time_is_allowed(settings.bootCheckTimeSec)) settings.bootCheckTimeSec = 10;
  if (settings.logoHoldSec < 1 || settings.logoHoldSec > 10) settings.logoHoldSec = 4;

  if (g_app_dt_year < 2024 || g_app_dt_year > 2099) g_app_dt_year = 2026;
  if (g_app_dt_month < 1 || g_app_dt_month > 12) g_app_dt_month = 1;
  if (g_app_dt_day < 1 || g_app_dt_day > 31) g_app_dt_day = 1;
  if (g_app_dt_hour > 23) g_app_dt_hour = 0;
  if (g_app_dt_minute > 59) g_app_dt_minute = 0;
}

static void app_capture_saved_snapshot() {
  g_last_saved_settings_snapshot = app_state_settings();
  g_last_saved_dt_year = g_app_dt_year;
  g_last_saved_dt_month = g_app_dt_month;
  g_last_saved_dt_day = g_app_dt_day;
  g_last_saved_dt_hour = g_app_dt_hour;
  g_last_saved_dt_minute = g_app_dt_minute;
  g_last_saved_snapshot_valid = true;
  g_app_datetime_dirty = false;
}

static void app_append_delta(char *buffer, size_t bufferSize, bool *hasDelta, const char *fragment) {
  if (buffer == nullptr || bufferSize == 0 || hasDelta == nullptr || fragment == nullptr) return;

  size_t used = strlen(buffer);
  if (used >= bufferSize - 1) return;

  snprintf(buffer + used, bufferSize - used, "%s%s", *hasDelta ? "; " : "", fragment);
  *hasDelta = true;
}

static void app_log_nvs_saved_delta() {
  const AppSettingsState &settings = app_state_settings();
  char message[640];
  char fragment[96];
  bool hasDelta = false;

  snprintf(message, sizeof(message), "NVS SAVE OK: ");

  if (!g_last_saved_snapshot_valid || settings.brightness != g_last_saved_settings_snapshot.brightness) {
    snprintf(fragment, sizeof(fragment), "brightness=%u", (unsigned int)settings.brightness);
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.fontR != g_last_saved_settings_snapshot.fontR || settings.fontG != g_last_saved_settings_snapshot.fontG || settings.fontB != g_last_saved_settings_snapshot.fontB) {
    snprintf(fragment, sizeof(fragment), "fontColor=%s(%03u/%03u/%03u)", app_log_font_color_name(settings.fontR, settings.fontG, settings.fontB), (unsigned int)settings.fontR, (unsigned int)settings.fontG, (unsigned int)settings.fontB);
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.screensaverEnabled != g_last_saved_settings_snapshot.screensaverEnabled) {
    snprintf(fragment, sizeof(fragment), "screensaver=%s", app_log_on_off(settings.screensaverEnabled));
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.screensaverTimeoutSec != g_last_saved_settings_snapshot.screensaverTimeoutSec) {
    snprintf(fragment, sizeof(fragment), "screensaverTimeout=%s", app_log_duration_name(settings.screensaverTimeoutSec));
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.screensaverMode != g_last_saved_settings_snapshot.screensaverMode) {
    snprintf(fragment, sizeof(fragment), "screensaverMode=%s", app_log_screensaver_mode_name(settings.screensaverMode));
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.wakeMode != g_last_saved_settings_snapshot.wakeMode) {
    snprintf(fragment, sizeof(fragment), "wake=%s", app_log_wake_mode_name(settings.wakeMode));
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.dimAfterSec != g_last_saved_settings_snapshot.dimAfterSec) {
    snprintf(fragment, sizeof(fragment), "dimAfter=%s", app_log_duration_name(settings.dimAfterSec));
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.offAfterSec != g_last_saved_settings_snapshot.offAfterSec) {
    snprintf(fragment, sizeof(fragment), "offAfter=%s", app_log_duration_name(settings.offAfterSec));
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.bootCheckEnabled != g_last_saved_settings_snapshot.bootCheckEnabled) {
    snprintf(fragment, sizeof(fragment), "bootCheck=%s", app_log_on_off(settings.bootCheckEnabled));
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.bootCheckTimeSec != g_last_saved_settings_snapshot.bootCheckTimeSec) {
    snprintf(fragment, sizeof(fragment), "checkTime=%u sec", (unsigned int)settings.bootCheckTimeSec);
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.bootLogo != g_last_saved_settings_snapshot.bootLogo) {
    snprintf(fragment, sizeof(fragment), "bootLogo=%s", app_log_boot_logo_name(settings.bootLogo));
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.logoHoldSec != g_last_saved_settings_snapshot.logoHoldSec) {
    snprintf(fragment, sizeof(fragment), "logoHold=%u sec", (unsigned int)settings.logoHoldSec);
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.bootBeepEnabled != g_last_saved_settings_snapshot.bootBeepEnabled) {
    snprintf(fragment, sizeof(fragment), "bootBeep=%s", app_log_on_off(settings.bootBeepEnabled));
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.uiClicksEnabled != g_last_saved_settings_snapshot.uiClicksEnabled) {
    snprintf(fragment, sizeof(fragment), "uiClicks=%s", app_log_on_off(settings.uiClicksEnabled));
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.terminalVolume != g_last_saved_settings_snapshot.terminalVolume) {
    snprintf(fragment, sizeof(fragment), "terminalVolume=%u", (unsigned int)settings.terminalVolume);
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.menuBeepEnabled != g_last_saved_settings_snapshot.menuBeepEnabled) {
    snprintf(fragment, sizeof(fragment), "menuBeep=%s", app_log_on_off(settings.menuBeepEnabled));
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.espNowEnabled != g_last_saved_settings_snapshot.espNowEnabled) {
    snprintf(fragment, sizeof(fragment), "espNow=%s", app_log_on_off(settings.espNowEnabled));
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.demoRadioEnabled != g_last_saved_settings_snapshot.demoRadioEnabled) {
    snprintf(fragment, sizeof(fragment), "demoRadio=%s", app_log_on_off(settings.demoRadioEnabled));
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.demoDoorEnabled != g_last_saved_settings_snapshot.demoDoorEnabled) {
    snprintf(fragment, sizeof(fragment), "demoDoor=%s", app_log_on_off(settings.demoDoorEnabled));
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.demoMainLightEnabled != g_last_saved_settings_snapshot.demoMainLightEnabled) {
    snprintf(fragment, sizeof(fragment), "demoMainLight=%s", app_log_on_off(settings.demoMainLightEnabled));
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.demoDeskLampEnabled != g_last_saved_settings_snapshot.demoDeskLampEnabled) {
    snprintf(fragment, sizeof(fragment), "demoDeskLamp=%s", app_log_on_off(settings.demoDeskLampEnabled));
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.demoTripodLightEnabled != g_last_saved_settings_snapshot.demoTripodLightEnabled) {
    snprintf(fragment, sizeof(fragment), "demoTripod=%s", app_log_on_off(settings.demoTripodLightEnabled));
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.demoAlarmModeEnabled != g_last_saved_settings_snapshot.demoAlarmModeEnabled) {
    snprintf(fragment, sizeof(fragment), "demoAlarm=%s", app_log_on_off(settings.demoAlarmModeEnabled));
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.sfxWallLampsVolume != g_last_saved_settings_snapshot.sfxWallLampsVolume) {
    snprintf(fragment, sizeof(fragment), "sfxWall=%u%%", (unsigned int)settings.sfxWallLampsVolume);
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.sfxTripodLightVolume != g_last_saved_settings_snapshot.sfxTripodLightVolume) {
    snprintf(fragment, sizeof(fragment), "sfxTripod=%u%%", (unsigned int)settings.sfxTripodLightVolume);
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.sfxAlarmVolume != g_last_saved_settings_snapshot.sfxAlarmVolume) {
    snprintf(fragment, sizeof(fragment), "sfxAlarm=%u%%", (unsigned int)settings.sfxAlarmVolume);
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || settings.sfxDoorVolume != g_last_saved_settings_snapshot.sfxDoorVolume) {
    snprintf(fragment, sizeof(fragment), "sfxDoor=%u%%", (unsigned int)settings.sfxDoorVolume);
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || (g_app_datetime_dirty && (g_app_dt_year != g_last_saved_dt_year || g_app_dt_month != g_last_saved_dt_month || g_app_dt_day != g_last_saved_dt_day))) {
    snprintf(fragment, sizeof(fragment), "date=%04u-%02u-%02u", (unsigned int)g_app_dt_year, (unsigned int)g_app_dt_month, (unsigned int)g_app_dt_day);
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!g_last_saved_snapshot_valid || (g_app_datetime_dirty && (g_app_dt_hour != g_last_saved_dt_hour || g_app_dt_minute != g_last_saved_dt_minute))) {
    snprintf(fragment, sizeof(fragment), "time=%02u:%02u", (unsigned int)g_app_dt_hour, (unsigned int)g_app_dt_minute);
    app_append_delta(message, sizeof(message), &hasDelta, fragment);
  }

  if (!hasDelta) app_append_delta(message, sizeof(message), &hasDelta, "no changed fields");
  app_log_line(message);
}

static uint32_t app_display_inactive_ms() {
  return lv_disp_get_inactive_time(nullptr);
}

static uint8_t app_display_dim_brightness(uint8_t configuredBrightness) {
  uint16_t dim = (uint16_t)configuredBrightness / APP_DISPLAY_DIM_DIVISOR;
  if (dim < APP_DISPLAY_DIM_MIN_BRIGHTNESS) dim = APP_DISPLAY_DIM_MIN_BRIGHTNESS;
  if (dim > configuredBrightness) dim = configuredBrightness;
  return (uint8_t)dim;
}

static uint8_t app_display_target_brightness() {
  const AppSettingsState &settings = app_state_settings();

  if (!settings.screensaverEnabled) return settings.brightness;

  uint32_t inactiveSec = app_display_inactive_ms() / 1000UL;

  if (settings.offAfterSec > 0U && inactiveSec >= settings.offAfterSec) return 0U;
  if (settings.dimAfterSec > 0U && inactiveSec >= settings.dimAfterSec) return app_display_dim_brightness(settings.brightness);

  return settings.brightness;
}

static void app_apply_settings_to_local_hardware() {
  const AppSettingsState &settings = app_state_settings();

  uint8_t targetBrightness = app_display_target_brightness();
  if (g_last_applied_brightness != targetBrightness) {
    g_last_applied_brightness = targetBrightness;
    if (robco_hardware_status().displayOk && gfx != nullptr) gfx->setBrightness(targetBrightness);
  }

  if (g_theme_ready && (g_last_applied_font_r != settings.fontR || g_last_applied_font_g != settings.fontG || g_last_applied_font_b != settings.fontB)) {
    g_last_applied_font_r = settings.fontR;
    g_last_applied_font_g = settings.fontG;
    g_last_applied_font_b = settings.fontB;
    app_ui_theme_apply_runtime_palette();
  }
}

static void app_settings_nvs_load_into_state() {
  AppSettingsState &settings = app_state_settings_mutable();

  if (!g_settings_prefs.begin(APP_SETTINGS_NVS_NAMESPACE, true)) {
    app_state_sanitize_settings();
    app_normalize_stage4a_settings();
    app_state_clear_settings_dirty();
    app_datetime_restore_or_apply_nvs();
    app_capture_saved_snapshot();
    return;
  }

  settings.brightness = g_settings_prefs.getUChar("bright", settings.brightness);
  settings.fontR = g_settings_prefs.getUChar("fontR", settings.fontR);
  settings.fontG = g_settings_prefs.getUChar("fontG", settings.fontG);
  settings.fontB = g_settings_prefs.getUChar("fontB", settings.fontB);
  settings.screensaverEnabled = g_settings_prefs.getBool("ssEn", settings.screensaverEnabled);
  settings.screensaverTimeoutSec = g_settings_prefs.getUShort("ssTout", settings.screensaverTimeoutSec);
  settings.screensaverMode = (AppSettingsScreensaverMode)g_settings_prefs.getUChar("ssMode", (uint8_t)settings.screensaverMode);
  settings.wakeMode = (AppSettingsWakeMode)g_settings_prefs.getUChar("wake", (uint8_t)settings.wakeMode);
  settings.dimAfterSec = g_settings_prefs.getUShort("dimSec", settings.dimAfterSec);
  settings.offAfterSec = g_settings_prefs.getUShort("offSec", settings.offAfterSec);
  settings.uiClicksEnabled = g_settings_prefs.getBool("clicks", settings.uiClicksEnabled);
  settings.terminalVolume = g_settings_prefs.getUChar("vol", settings.terminalVolume);
  settings.menuBeepEnabled = g_settings_prefs.getBool("beep", settings.menuBeepEnabled);
  settings.bootCheckEnabled = g_settings_prefs.getBool("bootChk", settings.bootCheckEnabled);
  settings.bootCheckTimeSec = g_settings_prefs.getUChar("chkSec", settings.bootCheckTimeSec);
  settings.bootLogo = (AppSettingsBootLogo)g_settings_prefs.getUChar("logo", (uint8_t)settings.bootLogo);
  settings.logoHoldSec = g_settings_prefs.getUChar("logoHold", settings.logoHoldSec);
  settings.bootBeepEnabled = g_settings_prefs.getBool("bootBeep", settings.bootBeepEnabled);
  settings.espNowEnabled = g_settings_prefs.getBool("espnow", settings.espNowEnabled);
  settings.demoRadioEnabled = g_settings_prefs.getBool("demoRadio", settings.demoRadioEnabled);
  settings.demoDoorEnabled = g_settings_prefs.getBool("demoDoor", settings.demoDoorEnabled);
  settings.demoMainLightEnabled = g_settings_prefs.getBool("demoMain", settings.demoMainLightEnabled);
  settings.demoDeskLampEnabled = g_settings_prefs.getBool("demoDesk", settings.demoDeskLampEnabled);
  settings.demoTripodLightEnabled = g_settings_prefs.getBool("demoTrip", settings.demoTripodLightEnabled);
  settings.demoAlarmModeEnabled = g_settings_prefs.getBool("demoAlarm", settings.demoAlarmModeEnabled);
  settings.sfxWallLampsVolume = g_settings_prefs.getUChar("sfxWall", settings.sfxWallLampsVolume);
  settings.sfxTripodLightVolume = g_settings_prefs.getUChar("sfxTrip", settings.sfxTripodLightVolume);
  settings.sfxAlarmVolume = g_settings_prefs.getUChar("sfxAlarm", settings.sfxAlarmVolume);
  settings.sfxDoorVolume = g_settings_prefs.getUChar("sfxDoor", settings.sfxDoorVolume);
  g_app_dt_year = g_settings_prefs.getUShort("dtY", g_app_dt_year);
  g_app_dt_month = g_settings_prefs.getUChar("dtM", g_app_dt_month);
  g_app_dt_day = g_settings_prefs.getUChar("dtD", g_app_dt_day);
  g_app_dt_hour = g_settings_prefs.getUChar("dtH", g_app_dt_hour);
  g_app_dt_minute = g_settings_prefs.getUChar("dtMin", g_app_dt_minute);
  g_settings_prefs.end();

  app_state_sanitize_settings();
  app_normalize_stage4a_settings();
  app_state_clear_settings_dirty();
  app_datetime_restore_or_apply_nvs();
  app_capture_saved_snapshot();
}

static bool app_settings_nvs_save_from_state() {
  app_state_sanitize_settings();
  app_normalize_stage4a_settings();

  const AppSettingsState &settings = app_state_settings();
  if (!g_settings_prefs.begin(APP_SETTINGS_NVS_NAMESPACE, false)) {
    app_log_line("NVS SAVE FAILED: preferences begin returned false");
    return false;
  }

  g_settings_prefs.putUInt("schema", APP_SETTINGS_NVS_SCHEMA);
  g_settings_prefs.putUChar("bright", settings.brightness);
  g_settings_prefs.putUChar("fontR", settings.fontR);
  g_settings_prefs.putUChar("fontG", settings.fontG);
  g_settings_prefs.putUChar("fontB", settings.fontB);
  g_settings_prefs.putBool("ssEn", settings.screensaverEnabled);
  g_settings_prefs.putUShort("ssTout", settings.screensaverTimeoutSec);
  g_settings_prefs.putUChar("ssMode", (uint8_t)settings.screensaverMode);
  g_settings_prefs.putUChar("wake", (uint8_t)settings.wakeMode);
  g_settings_prefs.putUShort("dimSec", settings.dimAfterSec);
  g_settings_prefs.putUShort("offSec", settings.offAfterSec);
  g_settings_prefs.putBool("clicks", settings.uiClicksEnabled);
  g_settings_prefs.putUChar("vol", settings.terminalVolume);
  g_settings_prefs.putBool("beep", settings.menuBeepEnabled);
  g_settings_prefs.putBool("bootChk", settings.bootCheckEnabled);
  g_settings_prefs.putUChar("chkSec", settings.bootCheckTimeSec);
  g_settings_prefs.putUChar("logo", (uint8_t)settings.bootLogo);
  g_settings_prefs.putUChar("logoHold", settings.logoHoldSec);
  g_settings_prefs.putBool("bootBeep", settings.bootBeepEnabled);
  g_settings_prefs.putBool("espnow", settings.espNowEnabled);
  g_settings_prefs.putBool("demoRadio", settings.demoRadioEnabled);
  g_settings_prefs.putBool("demoDoor", settings.demoDoorEnabled);
  g_settings_prefs.putBool("demoMain", settings.demoMainLightEnabled);
  g_settings_prefs.putBool("demoDesk", settings.demoDeskLampEnabled);
  g_settings_prefs.putBool("demoTrip", settings.demoTripodLightEnabled);
  g_settings_prefs.putBool("demoAlarm", settings.demoAlarmModeEnabled);
  g_settings_prefs.putUChar("sfxWall", settings.sfxWallLampsVolume);
  g_settings_prefs.putUChar("sfxTrip", settings.sfxTripodLightVolume);
  g_settings_prefs.putUChar("sfxAlarm", settings.sfxAlarmVolume);
  g_settings_prefs.putUChar("sfxDoor", settings.sfxDoorVolume);
  g_settings_prefs.putUShort("dtY", g_app_dt_year);
  g_settings_prefs.putUChar("dtM", g_app_dt_month);
  g_settings_prefs.putUChar("dtD", g_app_dt_day);
  g_settings_prefs.putUChar("dtH", g_app_dt_hour);
  g_settings_prefs.putUChar("dtMin", g_app_dt_minute);
  g_settings_prefs.end();

  app_state_clear_settings_dirty();
  app_log_nvs_saved_delta();
  app_capture_saved_snapshot();
  return true;
}

static void app_settings_nvs_service() {
  if (!app_state_settings_should_save_now()) return;
  app_settings_nvs_save_from_state();
}

static void app_sync_hardware_status_from_robco() {
  const RobcoHardwareStatus &hw = robco_hardware_status();

  app_state_set_hardware_status(APP_HW_USB_TERMINAL_PORT, app_hw_status_from_bool(hw.serialOk), "USB CDC Serial");
  app_state_set_hardware_status(APP_HW_I2C_SYSTEM_BUS, app_hw_status_from_bool(hw.i2cOk), "I2C system bus");
  app_state_set_hardware_status(APP_HW_AXP2101_POWER_MANAGEMENT_UNIT, app_hw_status_from_bool(hw.pmuOk), "AXP2101 PMU");
  app_state_set_hardware_status(APP_HW_XCA9554_GPIO_EXPANDER, app_hw_status_from_bool(hw.expanderOk && hw.expanderReleaseOk), "XCA9554 detect and release path");
  app_state_set_hardware_status(APP_HW_PCF85063_REAL_TIME_CLOCK, app_hw_status_from_bool(hw.rtcOk), "PCF85063 RTC");
  app_state_set_hardware_status(APP_HW_QMI8658_INERTIAL_MEASUREMENT_UNIT, app_hw_status_from_bool(hw.imuOk), "QMI8658 IMU");
  app_state_set_hardware_status(APP_HW_FT3168_TOUCH_SENSOR_ARRAY, app_hw_status_from_bool(hw.touchOk), hw.touchIdReliable ? "FT3168 touch controller" : "FT3168 touch controller, ID unreliable");

  if (hw.sdSkipped) app_state_set_hardware_status(APP_HW_SD_MMC_STORAGE_READER, APP_HW_STATUS_SKIP, "SD card not detected");
  else app_state_set_hardware_status(APP_HW_SD_MMC_STORAGE_READER, app_hw_status_from_bool(hw.sdOk), "SD_MMC storage reader");

  app_state_set_hardware_status(APP_HW_I2S_AUDIO_DATA_BUS, app_hw_status_from_bool(hw.i2sOk), "I2S audio data bus");
  app_state_set_hardware_status(APP_HW_ES8311_AUDIO_CODEC, app_hw_status_from_bool(hw.es8311Ok), "ES8311 audio codec");
  app_state_set_hardware_status(APP_HW_ES8311_MICROPHONE_INPUT, app_hw_status_from_bool(hw.es8311Ok), "ES8311 microphone input path");
  app_state_set_hardware_status(APP_HW_SH8601_DISPLAY_PANEL, app_hw_status_from_bool(hw.displayOk), "SH8601 display panel");
  app_state_set_hardware_status(APP_HW_LVGL_VIDEO_INTERFACE, app_hw_status_from_bool(hw.lvglOk && hw.displayOk), "LVGL native 270, logical UI 448x368");
}
#if APP_LVGL_MEMORY_DIAG_ENABLED
static uint32_t app_lvgl_diag_count_objects_recursive(lv_obj_t *parent) {
  if (parent == nullptr) return 0U;
  uint32_t count = 1U;
  const uint32_t childCount = lv_obj_get_child_cnt(parent);
  for (uint32_t i = 0; i < childCount; ++i) {
    count += app_lvgl_diag_count_objects_recursive(lv_obj_get_child(parent, i));
  }
  return count;
}

static void app_lvgl_memory_diag_log(const char *reason) {
  const AppScreenId screen = app_state_get().ui.currentScreen;
  const char *screenName = app_state_screen_label(screen);
  if (screenName == nullptr) screenName = "UNKNOWN";

  const uint32_t espFree = ESP.getFreeHeap();
  const uint32_t espMinFree = ESP.getMinFreeHeap();
  const uint32_t espLargest = ESP.getMaxAllocHeap();
  const uint32_t objectCount = app_lvgl_diag_count_objects_recursive(lv_scr_act());

#if defined(LV_MEM_CUSTOM) && (LV_MEM_CUSTOM == 0)
  lv_mem_monitor_t mon;
  memset(&mon, 0, sizeof(mon));
  lv_mem_monitor(&mon);

  const uint32_t lvTotal = mon.total_size;
  const uint32_t lvFree = mon.free_size;
  const uint32_t lvUsed = (lvTotal >= lvFree) ? (lvTotal - lvFree) : 0U;
  const uint32_t lvLargest = mon.free_biggest_size;

  if (!g_lvgl_diag_baseline_valid) {
    g_lvgl_diag_baseline_valid = true;
    g_lvgl_diag_baseline_lv_used = lvUsed;
    g_lvgl_diag_baseline_esp_free = espFree;
  }

  const int32_t lvUsedDelta = (int32_t)lvUsed - (int32_t)g_lvgl_diag_baseline_lv_used;
  const int32_t espFreeDelta = (int32_t)espFree - (int32_t)g_lvgl_diag_baseline_esp_free;

  USBSerial.printf(
    "[LVGLMEM] reason=%s screen=%s id=%u obj=%lu "
    "lvTotal=%lu lvUsed=%lu lvFree=%lu lvLargest=%lu lvFrag=%u%% lvUsedPct=%u%% "
    "dLvUsed=%ld espFree=%lu espMin=%lu espLargest=%lu dEspFree=%ld\n",
    reason != nullptr ? reason : "PERIODIC",
    screenName,
    (unsigned int)screen,
    (unsigned long)objectCount,
    (unsigned long)lvTotal,
    (unsigned long)lvUsed,
    (unsigned long)lvFree,
    (unsigned long)lvLargest,
    (unsigned int)mon.frag_pct,
    (unsigned int)mon.used_pct,
    (long)lvUsedDelta,
    (unsigned long)espFree,
    (unsigned long)espMinFree,
    (unsigned long)espLargest,
    (long)espFreeDelta
  );
#else
  if (!g_lvgl_diag_baseline_valid) {
    g_lvgl_diag_baseline_valid = true;
    g_lvgl_diag_baseline_lv_used = 0U;
    g_lvgl_diag_baseline_esp_free = espFree;
  }
  const int32_t espFreeDelta = (int32_t)espFree - (int32_t)g_lvgl_diag_baseline_esp_free;
  USBSerial.printf(
    "[LVGLMEM] reason=%s screen=%s id=%u obj=%lu "
    "lvHeap=UNAVAILABLE(LV_MEM_CUSTOM=%d) espFree=%lu espMin=%lu espLargest=%lu dEspFree=%ld\n",
    reason != nullptr ? reason : "PERIODIC",
    screenName,
    (unsigned int)screen,
    (unsigned long)objectCount,
    (int)LV_MEM_CUSTOM,
    (unsigned long)espFree,
    (unsigned long)espMinFree,
    (unsigned long)espLargest,
    (long)espFreeDelta
  );
#endif
}

static void app_lvgl_memory_diag_service(uint32_t now) {
  const AppScreenId currentScreen = app_state_get().ui.currentScreen;
  if (currentScreen != g_lvgl_diag_last_screen) {
    g_lvgl_diag_last_screen = currentScreen;
    g_lvgl_diag_screen_changed_ms = now;
    g_lvgl_diag_screen_pending = true;
  }

  if (g_lvgl_diag_screen_pending &&
      (now - g_lvgl_diag_screen_changed_ms) >= APP_LVGL_MEMORY_DIAG_SCREEN_SETTLE_MS) {
    g_lvgl_diag_screen_pending = false;
    g_lvgl_diag_last_log_ms = now;
    app_lvgl_memory_diag_log("SCREEN");
    return;
  }

  if (!g_lvgl_diag_screen_pending &&
      (g_lvgl_diag_last_log_ms == 0U ||
       (now - g_lvgl_diag_last_log_ms) >= APP_LVGL_MEMORY_DIAG_PERIOD_MS)) {
    g_lvgl_diag_last_log_ms = now;
    app_lvgl_memory_diag_log("PERIODIC");
  }
}
#endif

static bool app_pdu_footer_charge_active() {
  const RobcoPduState &pdu = robco_pdu_state();
  return pdu.externalPowerPresent || pdu.chargingActive;
}

static void app_pdu_apply_footer_charge_animation(bool forceRefresh = false) {
  static uint8_t lastActiveBlocks = 255;
  static bool lastChargeActive = false;

  bool active = app_pdu_footer_charge_active();
  if (!active) {
    if (lastChargeActive && !forceRefresh) app_ui_update_footer();
    lastActiveBlocks = 255;
    lastChargeActive = false;
    return;
  }

  uint8_t activeBlocks = (uint8_t)((millis() / APP_PDU_FOOTER_CHARGE_STEP_MS) % APP_UI_POWER_BAR_SEGMENTS) + 1U;
  if (!forceRefresh && lastChargeActive && activeBlocks == lastActiveBlocks) return;

  lastChargeActive = true;
  lastActiveBlocks = activeBlocks;

  for (uint8_t i = 0; i < APP_UI_POWER_BAR_SEGMENTS; ++i) {
    if (g_footer_power_blocks[i] == nullptr) continue;

    if (i < activeBlocks) {
      lv_obj_set_style_bg_color(g_footer_power_blocks[i], app_ui_color_primary(), 0);
      lv_obj_set_style_bg_opa(g_footer_power_blocks[i], LV_OPA_COVER, 0);
    } else {
      lv_obj_set_style_bg_color(g_footer_power_blocks[i], app_ui_color_secondary(), 0);
      lv_obj_set_style_bg_opa(g_footer_power_blocks[i], LV_OPA_40, 0);
    }
  }
}

void setup() {
  robco_setup();
  randomSeed((uint32_t)esp_random());

  app_sync_hardware_status_from_robco();
  app_settings_nvs_load_into_state();
  app_espnow_link_set_enabled(app_state_settings().espNowEnabled, &Serial);

  app_audio_ui_begin(i2s);
  app_audio_ui_set_codec(es8311_handle);

  app_apply_settings_to_local_hardware();

  robco_pdu_refresh();
  robco_pdu_log_snapshot("[PDU APP]");

  uint32_t now = millis();
  g_last_pdu_refresh_ms = now;
  g_last_footer_refresh_ms = now;
  g_last_charge_anim_ms = now;
  g_last_status_refresh_ms = now;
  g_last_clock_refresh_ms = now;

  app_local_hw_begin();
  app_ui_show_screen(APP_SCREEN_BOOT_LOADING);
#if APP_LVGL_MEMORY_DIAG_ENABLED
  g_lvgl_diag_last_screen = app_state_get().ui.currentScreen;
  g_lvgl_diag_screen_changed_ms = millis();
  g_lvgl_diag_screen_pending = true;
#endif
  app_apply_settings_to_local_hardware();
}

void loop() {
  uint32_t now = millis();

  robco_loop();
  app_demo_update();
  app_espnow_link_update();
  app_local_hw_update();
  app_ui_input_service();

  app_screen_boot_loading_update();
  app_screen_main_menu_update();
  app_screen_settings_update();

  app_audio_ui_update_boot_beep(
    app_state_get().ui.currentScreen == APP_SCREEN_BOOT_SPLASH,
    app_state_settings().bootBeepEnabled
  );

  app_audio_ui_service();
  app_apply_settings_to_local_hardware();
  app_settings_nvs_service();

  if (now - g_last_clock_refresh_ms >= APP_LOOP_CLOCK_REFRESH_MS) {
    g_last_clock_refresh_ms = now;
    app_datetime_refresh_footer_from_system_clock();
    app_datetime_sync_staged_from_system_clock();
  }

  if (now - g_last_pdu_refresh_ms >= APP_LOOP_PDU_REFRESH_MS) {
    g_last_pdu_refresh_ms = now;
    robco_pdu_refresh();
  }

  if (now - g_last_status_refresh_ms >= APP_LOOP_STATUS_REFRESH_MS) {
    g_last_status_refresh_ms = now;
    app_screen_global_statuses_update();
    app_screen_serial_monitoring_update();
  }

  bool footerRefreshed = false;
  if (now - g_last_footer_refresh_ms >= APP_LOOP_FOOTER_REFRESH_MS) {
    g_last_footer_refresh_ms = now;
    app_ui_update_footer();
    footerRefreshed = true;
  }

  if (footerRefreshed || (now - g_last_charge_anim_ms >= APP_LOOP_CHARGE_ANIM_MS)) {
    g_last_charge_anim_ms = now;
    app_pdu_apply_footer_charge_animation(footerRefreshed);
  }
#if APP_LVGL_MEMORY_DIAG_ENABLED
  app_lvgl_memory_diag_service(now);
#endif
  yield();
}
