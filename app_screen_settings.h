/*
  File: app_screen_settings.h
  Project: Fallout Central Terminal
  Layer: Application/UI Subscreen
  Application UI Version: v0.5.2-settings-screensaver-production-timing
  Status: SETTINGS SCREEN SAVER timing cycles use production values with OFF support
  Hardware Baseline: Hardware Initialization v0.0.1-pdu-fix1-hotfix1

  Purpose:
  - Render SETTINGS from the central AppSettingsState in app_state.h.
  - Keep DISPLAY limited to BRIGHTNESS, FONT COLOR and read-only RGB value.
  - Keep FONT COLOR cycling through GREEN, AMBER, BLUE and WHITE presets only.
  - Keep TERMINAL SFX rows editable: UI CLICKS, VOLUME and MENU BEEP.
  - Keep BOOT SETTINGS editable, including BOOT BEEP.
  - Keep ESP-NOW submenu as the place for wireless and demo signal emulation settings.
  - Keep reset and reboot behind explicit confirmation flows.
  - Provide DATE/TIME field submenu.

  SFX source-of-truth rule:
  - SETTINGS SFX VOLUME rows display and edit desired persisted values from app_state.settings.
  - SETTINGS must not display remoteTelemetry.confirmedSfxVolume[] as the editable value.
  - Confirmed/live SFX telemetry belongs to GLOBAL STATUSES / SERIAL MONITORING, not to SETTINGS editing.
  - Editing a row updates the desired settings value, marks settings dirty and sends a set-volume command intent.

  Change Log:
    v0.5.2-settings-screensaver-production-timing - 2026-06-25
    - Added production timing cycles for SCREEN SAVER / TIMEOUT: 1, 3, 5, 7 minutes and OFF.
    - Added production timing cycles for DIM AFTER: 1, 3, 5, 7 minutes and OFF.
    - Added production timing cycles for OFF AFTER: 5, 10, 15, 30 minutes and OFF.
    - Added duration formatter so 0 seconds displays as OFF and minute values display as MIN.
    - Added edit handling for SCREEN SAVER / TIMEOUT, WAKE, DIM AFTER and OFF AFTER.
    - Preserved existing SCREEN SAVER / MODE slots: BOOT LOGO, LOCAL TELEMETRY, LOCK TERMINAL and RESERVED.
    - Preserved app_state enum, NVS schema, Settings structure, SFX, ESP-NOW, BOOT SETTINGS, DATE/TIME and SYSTEM CONTROL behavior.
  v0.5.1-settings-screensaver-mode-slots - 2026-06-25
    - Reinterpreted existing SCREEN SAVER MODE enum slots without changing app_state.h.
    - SCREEN SAVER MODE now displays four user-facing modes: BOOT LOGO, LOCAL TELEMETRY, LOCK TERMINAL and RESERVED.
    - BOOT LOGO is intended to use the existing BOOT LOGO selection: VAULT-TEC / ROBCO / RED ROCKET.
    - Added edit handling for SCREEN SAVER / MODE row.
    - Preserved Settings structure, NVS model, app_state enum, SFX, ESP-NOW, BOOT SETTINGS, DATE/TIME and SYSTEM CONTROL behavior.
  v0.5.0-settings-sfx-desired-source-fix1 - 2026-06-22
    - Restored SETTINGS SFX VOLUME rows to display desired persisted settings values as SET xx%.
    - Removed live confirmed SFX telemetry as the editable display source in SETTINGS.
    - Fixes mismatch where screen could show a live value while NVS saved a different desired value.
    - Keeps SFX edit behavior: cycle desired value and send APP_RADIO_COMMAND_ID_SET_SFX_VOLUME to Audio Server.
    - Preserved ESP-NOW run modes, DISPLAY, BOOT SETTINGS, DATE/TIME and SYSTEM CONTROL behavior.

  v0.4.9-sfx-volume-live-command-fix1 - 2026-06-22
    - SFX VOLUME rows showed confirmed live Audio Server values only when available.
    - If no confirmed SFX telemetry existed, rows showed NO DATA in terminal error color.
    - Editing a SFX VOLUME row updated desired settings value and sent APP_RADIO_COMMAND_ID_SET_SFX_VOLUME to Audio Server.
    - Superseded by v0.5.0 because SETTINGS must show the desired persisted value, not live telemetry.

  v0.4.8-sfx-volume-confirmed-values-fix1 - 2026-06-22
    - SFX VOLUME rows displayed confirmed Audio Server SFX values from app_state.remoteTelemetry.confirmedSfxVolume[] when telemetry was available.
    - Added fallback display as SET xx% when confirmed SFX telemetry had not been received yet.
    - Preserved SFX settings fields as local desired/default values.

  v0.4.7-espnow-run-mode-settings-fix1 - 2026-06-22
    - Replaced individual ESP-NOW demo rows with RUN MODE, WIRELESS, DEMO PACK and TRIPOD rows.
    - RUN MODE cycles LIVE -> PRESENT -> HYBRID -> LIVE/CUSTOM reset to LIVE using app_demo_cycle_run_mode_settings().
    - PRESENT and HYBRID keep TRIPOD demo OFF intentionally to show ERROR / NO SIGNAL behavior.
    - DEMO PACK toggles RADIO, DOOR, MAIN, DESK and ALARM demo together without enabling TRIPOD.
    - WIRELESS still immediately applies app_espnow_link_set_enabled().
    - Preserved DISPLAY, SCREEN SAVER, TERMINAL SFX, BOOT SETTINGS, SFX VOLUME and SYSTEM CONTROL behavior.

  v0.4.6-esp-now-runtime-toggle-binding - 2026-06-22
    - WIRELESS row now immediately enables/disables ESP-NOW runtime through app_espnow_link_set_enabled().
    - Reset-to-defaults now also applies ESP-NOW runtime OFF after clearing settings.espNowEnabled.
    - Preserved demo switches and DEMO MAIN/ALARM collapse behavior.

  v0.4.5-esp-now-demo-main-alarm-collapse-fix1 - 2026-06-20
    - Collapsed DEMO MAIN LIGHT and DEMO ALARM into one ESP-NOW submenu row: DEMO MAIN/ALARM.
    - DEMO MAIN/ALARM toggles demoMainLightEnabled and demoAlarmModeEnabled together.
    - DEMO MAIN/ALARM displays ON when both flags are ON, OFF when both are OFF, and MIX if they diverge.
    - Kept app_state.h and app_demo_mode.h unchanged; this is a Settings UI-only consolidation.
    - Preserved all existing SETTINGS categories and behavior.

  v0.4.4-esp-now-demo-settings-fix1 - 2026-06-20
    - Expanded ESP-NOW submenu from WIRELESS only to WIRELESS plus six demo signal emulation toggles.
    - Added DEMO RADIO, DEMO DOOR, DEMO MAIN LIGHT, DEMO DESK LAMP, DEMO TRIPOD and DEMO ALARM rows.
    - Each demo row toggles the corresponding app_state.settings demo flag and marks settings dirty.
    - ESP-NOW main menu value now shows ON, DEMO or OFF depending on wireless/demo state.
    - Reset-to-defaults now also clears all demo flags.
    - Preserved DISPLAY, SCREEN SAVER, TERMINAL SFX, BOOT SETTINGS, SFX VOLUME and SYSTEM CONTROL behavior.

  v0.4.3-sfx-stage2-settings-fix1 - 2026-06-19
    - Added executable edit handling for TERMINAL SFX settings.
    - UI CLICKS now toggles app_state_settings().uiClicksEnabled.
    - MENU BEEP now toggles app_state_settings().menuBeepEnabled.
    - VOLUME now cycles 0..10 in the persisted settings model.
    - Kept physical ES8311 output volume outside this screen.
    - Preserved DISPLAY as BRIGHTNESS / FONT COLOR / RGB read-only.
    - Preserved four font presets: GREEN, AMBER, BLUE and WHITE.

  Notes:
  - English-only comments and technical documentation.
  - Screens render central state; they do not own persistent storage.
  - Theme application and NVS persistence are integration-layer responsibilities.
*/
#ifndef APP_SCREEN_SETTINGS_H
#define APP_SCREEN_SETTINGS_H

#include <Arduino.h>
#include <lvgl.h>

#ifndef APP_FW_VERSION
#define APP_FW_VERSION "0.4.5"
#endif
#ifndef APP_SETTINGS_FW_VERSION
#define APP_SETTINGS_FW_VERSION APP_FW_VERSION
#endif

#define APP_SETTINGS_ITEM_COUNT 7
#define APP_SETTINGS_OPTION_COUNT 7
#define APP_SETTINGS_DATETIME_ITEM_COUNT 5
#define APP_SETTINGS_ROW_X 42
#define APP_SETTINGS_ROW_Y 128
#define APP_SETTINGS_ROW_W 370
#define APP_SETTINGS_ROW_H 24
#define APP_SETTINGS_ROW_GAP 2
#define APP_SETTINGS_LABEL_X 12
#define APP_SETTINGS_VALUE_X 244
#define APP_SETTINGS_VALUE_W 110
#define APP_SETTINGS_CURSOR_X (APP_SETTINGS_ROW_X + APP_UI_MENU_CURSOR_X_OFFSET)
#define APP_SETTINGS_CURSOR_W 18
#define APP_SETTINGS_CURSOR_Y_OFFSET 2
#define APP_SETTINGS_BLINK_MS 900UL
#define APP_SETTINGS_DETAIL_TITLE_Y 116
#define APP_SETTINGS_DETAIL_ROW_X 42
#define APP_SETTINGS_DETAIL_ROW_Y 150
#define APP_SETTINGS_DETAIL_ROW_W 370
#define APP_SETTINGS_DETAIL_ROW_H 24
#define APP_SETTINGS_DETAIL_ROW_GAP 3
#define APP_SETTINGS_DETAIL_LABEL_X 12
#define APP_SETTINGS_DETAIL_VALUE_X 205
#define APP_SETTINGS_DETAIL_VALUE_W 150
#define APP_SETTINGS_DETAIL_CURSOR_X (APP_SETTINGS_DETAIL_ROW_X + APP_UI_MENU_CURSOR_X_OFFSET)
#define APP_SETTINGS_BRIGHTNESS_MIN 20U
#define APP_SETTINGS_BRIGHTNESS_MAX 250U
#define APP_SETTINGS_BRIGHTNESS_STEP 10U
#define APP_SETTINGS_TERMINAL_VOLUME_MIN 0U
#define APP_SETTINGS_TERMINAL_VOLUME_MAX 10U
#define APP_SETTINGS_SFX_VOLUME_STEP 5U
#define APP_SETTINGS_GREEN_R 0U
#define APP_SETTINGS_GREEN_G 255U
#define APP_SETTINGS_GREEN_B 0U
#define APP_SETTINGS_AMBER_R 255U
#define APP_SETTINGS_AMBER_G 176U
#define APP_SETTINGS_AMBER_B 0U
#define APP_SETTINGS_BLUE_R 0U
#define APP_SETTINGS_BLUE_G 170U
#define APP_SETTINGS_BLUE_B 255U
#define APP_SETTINGS_WHITE_R 255U
#define APP_SETTINGS_WHITE_G 255U
#define APP_SETTINGS_WHITE_B 255U

static void app_datetime_format_date(char *buffer, size_t bufferSize);
static void app_datetime_format_time(char *buffer, size_t bufferSize);
static void app_datetime_format_year(char *buffer, size_t bufferSize);
static void app_datetime_format_month(char *buffer, size_t bufferSize);
static void app_datetime_format_day(char *buffer, size_t bufferSize);
static void app_datetime_format_hour(char *buffer, size_t bufferSize);
static void app_datetime_format_minute(char *buffer, size_t bufferSize);
static void app_datetime_cycle_year();
static void app_datetime_cycle_month();
static void app_datetime_cycle_day();
static void app_datetime_cycle_hour();
static void app_datetime_cycle_minute();
static void app_ui_main_menu_touch_cb(lv_event_t *event);
static void app_ui_show_screen(AppScreenId screenId);

static lv_obj_t *g_settings_rows[APP_SETTINGS_ITEM_COUNT] = { nullptr };
static lv_obj_t *g_settings_name_labels[APP_SETTINGS_ITEM_COUNT] = { nullptr };
static lv_obj_t *g_settings_value_labels[APP_SETTINGS_ITEM_COUNT] = { nullptr };
static lv_obj_t *g_settings_cursor_label = nullptr;
static lv_obj_t *g_settings_detail_cursor_label = nullptr;
static lv_obj_t *g_settings_detail_title_label = nullptr;
static lv_obj_t *g_settings_detail_rows[APP_SETTINGS_OPTION_COUNT] = { nullptr };
static lv_obj_t *g_settings_detail_name_labels[APP_SETTINGS_OPTION_COUNT] = { nullptr };
static lv_obj_t *g_settings_detail_value_labels[APP_SETTINGS_OPTION_COUNT] = { nullptr };
static uint8_t g_settings_selected_index = 0;
static uint8_t g_settings_detail_selected_index = 0;
static bool g_settings_detail_active = false;
static bool g_settings_datetime_active = false;
static bool g_settings_cursor_visible = true;
static bool g_settings_reset_armed = false;
static bool g_settings_reboot_armed = false;
static uint32_t g_settings_last_blink_ms = 0;

static const uint8_t APP_SETTINGS_CHECK_TIME_VALUES[] = { 3, 5, 7, 10, 15 };
static const uint8_t APP_SETTINGS_CHECK_TIME_COUNT = sizeof(APP_SETTINGS_CHECK_TIME_VALUES) / sizeof(APP_SETTINGS_CHECK_TIME_VALUES[0]);
static const uint16_t APP_SETTINGS_SCREENSAVER_TIMEOUT_VALUES[] = { 60, 180, 300, 420, 0 };
static const uint8_t APP_SETTINGS_SCREENSAVER_TIMEOUT_COUNT = sizeof(APP_SETTINGS_SCREENSAVER_TIMEOUT_VALUES) / sizeof(APP_SETTINGS_SCREENSAVER_TIMEOUT_VALUES[0]);

static const uint16_t APP_SETTINGS_DIM_AFTER_VALUES[] = { 60, 180, 300, 420, 0 };
static const uint8_t APP_SETTINGS_DIM_AFTER_COUNT = sizeof(APP_SETTINGS_DIM_AFTER_VALUES) / sizeof(APP_SETTINGS_DIM_AFTER_VALUES[0]);

static const uint16_t APP_SETTINGS_OFF_AFTER_VALUES[] = { 300, 600, 900, 1800, 0 };
static const uint8_t APP_SETTINGS_OFF_AFTER_COUNT = sizeof(APP_SETTINGS_OFF_AFTER_VALUES) / sizeof(APP_SETTINGS_OFF_AFTER_VALUES[0]);
static const char *APP_SETTINGS_NAMES[APP_SETTINGS_ITEM_COUNT] = { "1. DISPLAY", "2. SCREEN SAVER", "3. TERMINAL SFX", "4. BOOT SETTINGS", "5. ESP-NOW", "6. SFX VOLUME", "7. SYSTEM CONTROL" };
static const char *APP_SETTINGS_DETAIL_TITLE[APP_SETTINGS_ITEM_COUNT] = { "DISPLAY", "SCREEN SAVER", "TERMINAL SFX", "BOOT SETTINGS", "ESP-NOW", "SFX VOLUME", "SYSTEM CONTROL" };
static const char *APP_SETTINGS_DETAIL_NAMES[APP_SETTINGS_ITEM_COUNT][APP_SETTINGS_OPTION_COUNT] = {
  { "BRIGHTNESS", "FONT COLOR", "RGB", "", "", "", "" },
  { "TIMEOUT", "MODE", "WAKE", "DIM AFTER", "OFF AFTER", "", "" },
  { "UI CLICKS", "VOLUME", "MENU BEEP", "", "", "", "" },
  { "INTEGRITY CHECK", "CHECK TIME", "BOOT LOGO", "LOGO HOLD", "BOOT BEEP", "", "" },
  { "RUN MODE", "WIRELESS", "DEMO PACK", "TRIPOD", "", "", "" },
  { "WALL LAMPS", "TRIPOD LIGHT", "ALARM", "DOOR OPEN/CLOSE", "", "", "" },
  { "FW VERSION", "DATE/TIME", "RESET CONFIG", "CONFIRM RESET", "REBOOT DEVICE", "CONFIRM REBOOT", "" }
};
static const char *APP_SETTINGS_DATETIME_NAMES[APP_SETTINGS_DATETIME_ITEM_COUNT] = { "YEAR", "MONTH", "DAY", "HOUR", "MINUTE" };

static const char *app_settings_on_off(bool value) { return value ? "ON" : "OFF"; }

static bool app_settings_any_demo_enabled() {
  const AppSettingsState &settings = app_state_settings();
  return settings.demoRadioEnabled || settings.demoDoorEnabled || settings.demoMainLightEnabled || settings.demoDeskLampEnabled || settings.demoTripodLightEnabled || settings.demoAlarmModeEnabled;
}

static bool app_settings_demo_pack_enabled() {
  const AppSettingsState &settings = app_state_settings();
  return settings.demoRadioEnabled &&
         settings.demoDoorEnabled &&
         settings.demoMainLightEnabled &&
         settings.demoDeskLampEnabled &&
         !settings.demoTripodLightEnabled &&
         settings.demoAlarmModeEnabled;
}

static bool app_settings_demo_pack_all_off() {
  const AppSettingsState &settings = app_state_settings();
  return !settings.demoRadioEnabled &&
         !settings.demoDoorEnabled &&
         !settings.demoMainLightEnabled &&
         !settings.demoDeskLampEnabled &&
         !settings.demoTripodLightEnabled &&
         !settings.demoAlarmModeEnabled;
}

static const char *app_settings_demo_pack_text() {
  if (app_settings_demo_pack_enabled()) return "ON";
  if (app_settings_demo_pack_all_off()) return "OFF";
  return "MIX";
}

static void app_settings_set_demo_pack(bool enabled) {
  AppSettingsState &settings = app_state_settings_mutable();
  settings.demoRadioEnabled = enabled;
  settings.demoDoorEnabled = enabled;
  settings.demoMainLightEnabled = enabled;
  settings.demoDeskLampEnabled = enabled;
  settings.demoTripodLightEnabled = false;
  settings.demoAlarmModeEnabled = enabled;
}

static bool app_settings_color_matches(uint8_t r, uint8_t g, uint8_t b, uint8_t targetR, uint8_t targetG, uint8_t targetB) { return r == targetR && g == targetG && b == targetB; }
static const char *app_settings_font_color_name() {
  const AppSettingsState &settings = app_state_settings();
  if (app_settings_color_matches(settings.fontR, settings.fontG, settings.fontB, APP_SETTINGS_GREEN_R, APP_SETTINGS_GREEN_G, APP_SETTINGS_GREEN_B)) return "GREEN";
  if (app_settings_color_matches(settings.fontR, settings.fontG, settings.fontB, APP_SETTINGS_AMBER_R, APP_SETTINGS_AMBER_G, APP_SETTINGS_AMBER_B)) return "AMBER";
  if (app_settings_color_matches(settings.fontR, settings.fontG, settings.fontB, APP_SETTINGS_BLUE_R, APP_SETTINGS_BLUE_G, APP_SETTINGS_BLUE_B)) return "BLUE";
  if (app_settings_color_matches(settings.fontR, settings.fontG, settings.fontB, APP_SETTINGS_WHITE_R, APP_SETTINGS_WHITE_G, APP_SETTINGS_WHITE_B)) return "WHITE";
  return "CUSTOM";
}
static void app_settings_set_font_rgb(uint8_t r, uint8_t g, uint8_t b) { AppSettingsState &settings = app_state_settings_mutable(); settings.fontR = r; settings.fontG = g; settings.fontB = b; }
static void app_settings_cycle_font_preset() {
  const AppSettingsState &settings = app_state_settings();
  if (app_settings_color_matches(settings.fontR, settings.fontG, settings.fontB, APP_SETTINGS_GREEN_R, APP_SETTINGS_GREEN_G, APP_SETTINGS_GREEN_B)) app_settings_set_font_rgb(APP_SETTINGS_AMBER_R, APP_SETTINGS_AMBER_G, APP_SETTINGS_AMBER_B);
  else if (app_settings_color_matches(settings.fontR, settings.fontG, settings.fontB, APP_SETTINGS_AMBER_R, APP_SETTINGS_AMBER_G, APP_SETTINGS_AMBER_B)) app_settings_set_font_rgb(APP_SETTINGS_BLUE_R, APP_SETTINGS_BLUE_G, APP_SETTINGS_BLUE_B);
  else if (app_settings_color_matches(settings.fontR, settings.fontG, settings.fontB, APP_SETTINGS_BLUE_R, APP_SETTINGS_BLUE_G, APP_SETTINGS_BLUE_B)) app_settings_set_font_rgb(APP_SETTINGS_WHITE_R, APP_SETTINGS_WHITE_G, APP_SETTINGS_WHITE_B);
  else app_settings_set_font_rgb(APP_SETTINGS_GREEN_R, APP_SETTINGS_GREEN_G, APP_SETTINGS_GREEN_B);
}
static const char *app_settings_boot_logo_text(AppSettingsBootLogo logo) {
  switch (logo) { case APP_SETTINGS_BOOT_LOGO_VAULT_TEC: return "VAULT-TEC"; case APP_SETTINGS_BOOT_LOGO_ROBCO: return "ROBCO"; case APP_SETTINGS_BOOT_LOGO_RED_ROCKET: return "RED ROCKET"; default: return "UNKNOWN"; }
}
static const char *app_settings_screensaver_mode_text(AppSettingsScreensaverMode mode) {
  switch (mode) {
    case APP_SETTINGS_SCREENSAVER_STATUS:
      return "BOOT LOGO";
    case APP_SETTINGS_SCREENSAVER_VAULT_TEC:
      return "LOCAL TELEMETRY";
    case APP_SETTINGS_SCREENSAVER_ROBCO:
      return "LOCK TERMINAL";
    case APP_SETTINGS_SCREENSAVER_RED_ROCKET:
      return "RESERVED";
    case APP_SETTINGS_SCREENSAVER_BLACK:
      return "RESERVED";
    default:
      return "UNKNOWN";
  }
}
static const char *app_settings_wake_mode_text(AppSettingsWakeMode mode) {
  switch (mode) { case APP_SETTINGS_WAKE_ANY_INPUT: return "ANY INPUT"; case APP_SETTINGS_WAKE_TOUCH: return "TOUCH"; case APP_SETTINGS_WAKE_BUTTON: return "BUTTON"; case APP_SETTINGS_WAKE_DOUBLE_TOUCH: return "DOUBLE TOUCH"; default: return "UNKNOWN"; }
}

static void app_settings_format_duration_sec(char *buffer, size_t bufferSize, uint16_t seconds) {
  if (buffer == nullptr || bufferSize == 0) return;

  if (seconds == 0U) {
    snprintf(buffer, bufferSize, "OFF");
    return;
  }

  if (seconds < 60U) {
    snprintf(buffer, bufferSize, "%u SEC", (unsigned int)seconds);
    return;
  }

  if ((seconds % 60U) == 0U) {
    snprintf(buffer, bufferSize, "%u MIN", (unsigned int)(seconds / 60U));
    return;
  }

  snprintf(buffer, bufferSize, "%u SEC", (unsigned int)seconds);
}

static uint8_t app_settings_desired_sfx_value(uint8_t optionIndex) {
  const AppSettingsState &settings = app_state_settings();
  switch (optionIndex) {
    case 0: return settings.sfxWallLampsVolume;
    case 1: return settings.sfxTripodLightVolume;
    case 2: return settings.sfxAlarmVolume;
    case 3: return settings.sfxDoorVolume;
    default: return 0U;
  }
}

static void app_settings_format_sfx_desired_value(char *buffer, size_t bufferSize, uint8_t optionIndex) {
  if (buffer == nullptr || bufferSize == 0) return;
  snprintf(buffer, bufferSize, "SET %u%%", (unsigned int)app_settings_desired_sfx_value(optionIndex));
}

static bool app_settings_detail_row_is_used(uint8_t selectedIndex, uint8_t optionIndex) {
  if (g_settings_datetime_active) return optionIndex < APP_SETTINGS_DATETIME_ITEM_COUNT;
  if (selectedIndex >= APP_SETTINGS_ITEM_COUNT || optionIndex >= APP_SETTINGS_OPTION_COUNT) return false;
  const char *name = APP_SETTINGS_DETAIL_NAMES[selectedIndex][optionIndex];
  return name != nullptr && name[0] != '\0';
}
static uint8_t app_settings_detail_used_count(uint8_t selectedIndex) {
  if (g_settings_datetime_active) return APP_SETTINGS_DATETIME_ITEM_COUNT;
  uint8_t count = 0;
  for (uint8_t i = 0; i < APP_SETTINGS_OPTION_COUNT; ++i) if (app_settings_detail_row_is_used(selectedIndex, i)) count++;
  return count;
}

static void app_settings_format_main_value(uint8_t index, char *buffer, size_t bufferSize) {
  if (buffer == nullptr || bufferSize == 0) return;
  const AppSettingsState &settings = app_state_settings();
  switch (index) {
    case 0: snprintf(buffer, bufferSize, "%s", app_settings_font_color_name()); break;
    case 1: app_settings_format_duration_sec(buffer, bufferSize, settings.screensaverTimeoutSec); break;
    case 2: snprintf(buffer, bufferSize, "%s", app_settings_on_off(settings.uiClicksEnabled || settings.menuBeepEnabled)); break;
    case 3: snprintf(buffer, bufferSize, "%s", app_settings_on_off(settings.bootCheckEnabled)); break;
    case 4: snprintf(buffer, bufferSize, "%s", app_demo_current_run_mode_label()); break;
    case 5: snprintf(buffer, bufferSize, "SET"); break;
    case 6:
      if (g_settings_reset_armed) snprintf(buffer, bufferSize, "RST ARM");
      else if (g_settings_reboot_armed) snprintf(buffer, bufferSize, "RBT ARM");
      else snprintf(buffer, bufferSize, "READY");
      break;
    default: snprintf(buffer, bufferSize, "--"); break;
  }
}
static void app_settings_format_datetime_value(uint8_t optionIndex, char *buffer, size_t bufferSize) {
  if (buffer == nullptr || bufferSize == 0) return;
  if (optionIndex == 0) app_datetime_format_year(buffer, bufferSize);
  else if (optionIndex == 1) app_datetime_format_month(buffer, bufferSize);
  else if (optionIndex == 2) app_datetime_format_day(buffer, bufferSize);
  else if (optionIndex == 3) app_datetime_format_hour(buffer, bufferSize);
  else if (optionIndex == 4) app_datetime_format_minute(buffer, bufferSize);
  else snprintf(buffer, bufferSize, "");
}
static void app_settings_format_detail_value(uint8_t selectedIndex, uint8_t optionIndex, char *buffer, size_t bufferSize) {
  if (buffer == nullptr || bufferSize == 0) return;
  if (g_settings_datetime_active) { app_settings_format_datetime_value(optionIndex, buffer, bufferSize); return; }
  const AppSettingsState &settings = app_state_settings();
  switch (selectedIndex) {
    case 0:
      if (optionIndex == 0) snprintf(buffer, bufferSize, "%u", (unsigned int)settings.brightness);
      else if (optionIndex == 1) snprintf(buffer, bufferSize, "%s", app_settings_font_color_name());
      else if (optionIndex == 2) snprintf(buffer, bufferSize, "%03u/%03u/%03u", (unsigned int)settings.fontR, (unsigned int)settings.fontG, (unsigned int)settings.fontB);
      else snprintf(buffer, bufferSize, "");
      break;
    case 1:
     if (optionIndex == 0) app_settings_format_duration_sec(buffer, bufferSize, settings.screensaverTimeoutSec);
     else if (optionIndex == 1) snprintf(buffer, bufferSize, "%s", app_settings_screensaver_mode_text(settings.screensaverMode));
     else if (optionIndex == 2) snprintf(buffer, bufferSize, "%s", app_settings_wake_mode_text(settings.wakeMode));
     else if (optionIndex == 3) app_settings_format_duration_sec(buffer, bufferSize, settings.dimAfterSec);
     else if (optionIndex == 4) app_settings_format_duration_sec(buffer, bufferSize, settings.offAfterSec);
     else snprintf(buffer, bufferSize, "");
     break;
    case 2:
      if (optionIndex == 0) snprintf(buffer, bufferSize, "%s", app_settings_on_off(settings.uiClicksEnabled));
      else if (optionIndex == 1) snprintf(buffer, bufferSize, "%u", (unsigned int)settings.terminalVolume);
      else if (optionIndex == 2) snprintf(buffer, bufferSize, "%s", app_settings_on_off(settings.menuBeepEnabled));
      else snprintf(buffer, bufferSize, "");
      break;
    case 3:
      if (optionIndex == 0) snprintf(buffer, bufferSize, "%s", app_settings_on_off(settings.bootCheckEnabled));
      else if (optionIndex == 1) snprintf(buffer, bufferSize, "%u SEC", (unsigned int)settings.bootCheckTimeSec);
      else if (optionIndex == 2) snprintf(buffer, bufferSize, "%s", app_settings_boot_logo_text(settings.bootLogo));
      else if (optionIndex == 3) snprintf(buffer, bufferSize, "%u SEC", (unsigned int)settings.logoHoldSec);
      else if (optionIndex == 4) snprintf(buffer, bufferSize, "%s", app_settings_on_off(settings.bootBeepEnabled));
      else snprintf(buffer, bufferSize, "");
      break;
    case 4:
      if (optionIndex == 0) snprintf(buffer, bufferSize, "%s", app_demo_current_run_mode_label());
      else if (optionIndex == 1) snprintf(buffer, bufferSize, "%s", app_settings_on_off(settings.espNowEnabled));
      else if (optionIndex == 2) snprintf(buffer, bufferSize, "%s", app_settings_demo_pack_text());
      else if (optionIndex == 3) snprintf(buffer, bufferSize, "%s", app_settings_on_off(settings.demoTripodLightEnabled));
      else snprintf(buffer, bufferSize, "");
      break;
    case 5:
      if (optionIndex <= 3) app_settings_format_sfx_desired_value(buffer, bufferSize, optionIndex);
      else snprintf(buffer, bufferSize, "");
      break;
    case 6:
      if (optionIndex == 0) snprintf(buffer, bufferSize, "%s", APP_SETTINGS_FW_VERSION);
      else if (optionIndex == 1) { char d[16]; char t[8]; app_datetime_format_date(d, sizeof(d)); app_datetime_format_time(t, sizeof(t)); snprintf(buffer, bufferSize, "%s %s", d, t); }
      else if (optionIndex == 2) snprintf(buffer, bufferSize, "%s", g_settings_reset_armed ? "ARMED" : "LOCKED");
      else if (optionIndex == 3) snprintf(buffer, bufferSize, "%s", g_settings_reset_armed ? "APPLY" : "NO");
      else if (optionIndex == 4) snprintf(buffer, bufferSize, "%s", g_settings_reboot_armed ? "ARMED" : "LOCKED");
      else if (optionIndex == 5) snprintf(buffer, bufferSize, "%s", g_settings_reboot_armed ? "RESTART" : "NO");
      else snprintf(buffer, bufferSize, "");
      break;
    default: snprintf(buffer, bufferSize, "--"); break;
  }
}

static void app_settings_refresh_main_values() { char valueText[32]; for (uint8_t i = 0; i < APP_SETTINGS_ITEM_COUNT; ++i) { if (g_settings_value_labels[i] == nullptr) continue; app_settings_format_main_value(i, valueText, sizeof(valueText)); lv_label_set_text(g_settings_value_labels[i], valueText); } }
static void app_settings_refresh_detail_values() {
  char valueText[40];
  for (uint8_t i = 0; i < APP_SETTINGS_OPTION_COUNT; ++i) {
    if (!app_settings_detail_row_is_used(g_settings_selected_index, i)) continue;
    if (g_settings_detail_value_labels[i] == nullptr) continue;
    app_settings_format_detail_value(g_settings_selected_index, i, valueText, sizeof(valueText));
    lv_label_set_text(g_settings_detail_value_labels[i], valueText);
    lv_obj_set_style_text_color(g_settings_detail_value_labels[i], APP_UI_COLOR_DIM_GREEN, 0);
  }
}
static lv_obj_t *app_settings_create_row(lv_obj_t *parent, uint8_t index) {
  int16_t y = APP_SETTINGS_ROW_Y + ((APP_SETTINGS_ROW_H + APP_SETTINGS_ROW_GAP) * index);
  lv_obj_t *row = lv_obj_create(parent); lv_obj_remove_style_all(row); lv_obj_add_style(row, &g_style_menu_button, 0); lv_obj_set_pos(row, APP_SETTINGS_ROW_X, y); lv_obj_set_size(row, APP_SETTINGS_ROW_W, APP_SETTINGS_ROW_H); lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE); lv_obj_clear_flag(row, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_t *name = lv_label_create(row); lv_obj_add_style(name, &g_style_menu_label, 0); lv_obj_set_pos(name, APP_SETTINGS_LABEL_X, 2); lv_obj_set_width(name, APP_SETTINGS_VALUE_X - APP_SETTINGS_LABEL_X - 8); lv_label_set_long_mode(name, LV_LABEL_LONG_CLIP); lv_label_set_text(name, APP_SETTINGS_NAMES[index]);
  lv_obj_t *value = lv_label_create(row); lv_obj_add_style(value, &g_style_menu_label, 0); lv_obj_set_style_text_color(value, APP_UI_COLOR_DIM_GREEN, 0); lv_obj_set_pos(value, APP_SETTINGS_VALUE_X, 2); lv_obj_set_width(value, APP_SETTINGS_VALUE_W); lv_obj_set_style_text_align(value, LV_TEXT_ALIGN_RIGHT, 0); lv_label_set_long_mode(value, LV_LABEL_LONG_CLIP); lv_label_set_text(value, "--");
  g_settings_rows[index] = row; g_settings_name_labels[index] = name; g_settings_value_labels[index] = value; return row;
}
static void app_settings_update_cursor_position() { if (g_settings_cursor_label == nullptr) return; int16_t y = APP_SETTINGS_ROW_Y + ((APP_SETTINGS_ROW_H + APP_SETTINGS_ROW_GAP) * g_settings_selected_index) + APP_SETTINGS_CURSOR_Y_OFFSET; lv_obj_set_y(g_settings_cursor_label, y); lv_label_set_text(g_settings_cursor_label, (!g_settings_detail_active && !g_settings_datetime_active && g_settings_cursor_visible) ? ">" : ""); }
static void app_settings_update_detail_cursor_position() { if (g_settings_detail_cursor_label == nullptr) return; if (!g_settings_detail_active || !app_settings_detail_row_is_used(g_settings_selected_index, g_settings_detail_selected_index)) { lv_label_set_text(g_settings_detail_cursor_label, ""); return; } int16_t y = APP_SETTINGS_DETAIL_ROW_Y + ((APP_SETTINGS_DETAIL_ROW_H + APP_SETTINGS_DETAIL_ROW_GAP) * g_settings_detail_selected_index) + APP_SETTINGS_CURSOR_Y_OFFSET; lv_obj_set_y(g_settings_detail_cursor_label, y); lv_label_set_text(g_settings_detail_cursor_label, g_settings_cursor_visible ? ">" : ""); }
static void app_settings_set_main_rows_hidden(bool hidden) { for (uint8_t i = 0; i < APP_SETTINGS_ITEM_COUNT; ++i) { if (g_settings_rows[i] == nullptr) continue; if (hidden) lv_obj_add_flag(g_settings_rows[i], LV_OBJ_FLAG_HIDDEN); else lv_obj_clear_flag(g_settings_rows[i], LV_OBJ_FLAG_HIDDEN); } if (g_settings_cursor_label != nullptr) { if (hidden) lv_obj_add_flag(g_settings_cursor_label, LV_OBJ_FLAG_HIDDEN); else lv_obj_clear_flag(g_settings_cursor_label, LV_OBJ_FLAG_HIDDEN); } }

static void app_settings_create_detail_rows(lv_obj_t *root) {
  g_settings_detail_title_label = app_ui_create_label(root, "", 0, APP_SETTINGS_DETAIL_TITLE_Y, APP_UI_WIDTH, &g_style_body_label); lv_obj_set_style_text_align(g_settings_detail_title_label, LV_TEXT_ALIGN_CENTER, 0); lv_obj_add_flag(g_settings_detail_title_label, LV_OBJ_FLAG_HIDDEN);
  g_settings_detail_cursor_label = app_ui_create_label(root, "", APP_SETTINGS_DETAIL_CURSOR_X, APP_SETTINGS_DETAIL_ROW_Y + 2, 18, &g_style_menu_label); lv_obj_add_flag(g_settings_detail_cursor_label, LV_OBJ_FLAG_HIDDEN);
  for (uint8_t i = 0; i < APP_SETTINGS_OPTION_COUNT; ++i) {
    int16_t y = APP_SETTINGS_DETAIL_ROW_Y + ((APP_SETTINGS_DETAIL_ROW_H + APP_SETTINGS_DETAIL_ROW_GAP) * i);
    lv_obj_t *row = lv_obj_create(root); lv_obj_remove_style_all(row); lv_obj_add_style(row, &g_style_menu_button, 0); lv_obj_set_pos(row, APP_SETTINGS_DETAIL_ROW_X, y); lv_obj_set_size(row, APP_SETTINGS_DETAIL_ROW_W, APP_SETTINGS_DETAIL_ROW_H); lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE); lv_obj_clear_flag(row, LV_OBJ_FLAG_CLICKABLE); lv_obj_add_flag(row, LV_OBJ_FLAG_HIDDEN);
    lv_obj_t *name = lv_label_create(row); lv_obj_add_style(name, &g_style_menu_label, 0); lv_obj_set_pos(name, APP_SETTINGS_DETAIL_LABEL_X, 2); lv_obj_set_width(name, APP_SETTINGS_DETAIL_VALUE_X - APP_SETTINGS_DETAIL_LABEL_X - 8); lv_label_set_long_mode(name, LV_LABEL_LONG_CLIP); lv_label_set_text(name, "");
    lv_obj_t *value = lv_label_create(row); lv_obj_add_style(value, &g_style_menu_label, 0); lv_obj_set_style_text_color(value, APP_UI_COLOR_DIM_GREEN, 0); lv_obj_set_pos(value, APP_SETTINGS_DETAIL_VALUE_X, 2); lv_obj_set_width(value, APP_SETTINGS_DETAIL_VALUE_W); lv_obj_set_style_text_align(value, LV_TEXT_ALIGN_RIGHT, 0); lv_label_set_long_mode(value, LV_LABEL_LONG_CLIP); lv_label_set_text(value, "");
    g_settings_detail_rows[i] = row; g_settings_detail_name_labels[i] = name; g_settings_detail_value_labels[i] = value;
  }
}
static void app_settings_mark_changed_and_refresh() { app_state_sanitize_settings(); app_state_mark_settings_dirty(); app_settings_refresh_main_values(); app_settings_refresh_detail_values(); app_settings_update_detail_cursor_position(); }
static void app_settings_reset_to_defaults() {
  AppSettingsState &settings = app_state_settings_mutable();
  settings.brightness = 220; settings.fontR = APP_SETTINGS_GREEN_R; settings.fontG = APP_SETTINGS_GREEN_G; settings.fontB = APP_SETTINGS_GREEN_B; settings.screensaverEnabled = true; settings.screensaverTimeoutSec = 180; settings.screensaverMode = APP_SETTINGS_SCREENSAVER_STATUS; settings.wakeMode = APP_SETTINGS_WAKE_ANY_INPUT; settings.dimAfterSec = 300; settings.offAfterSec = 900; settings.uiClicksEnabled = false; settings.terminalVolume = 1; settings.menuBeepEnabled = false; settings.bootCheckEnabled = true; settings.bootCheckTimeSec = 10; settings.bootLogo = APP_SETTINGS_BOOT_LOGO_VAULT_TEC; settings.logoHoldSec = 4; settings.bootBeepEnabled = false; settings.espNowEnabled = false; settings.demoRadioEnabled = false; settings.demoDoorEnabled = false; settings.demoMainLightEnabled = false; settings.demoDeskLampEnabled = false; settings.demoTripodLightEnabled = false; settings.demoAlarmModeEnabled = false; settings.sfxWallLampsVolume = 50; settings.sfxTripodLightVolume = 50; settings.sfxAlarmVolume = 50; settings.sfxDoorVolume = 50;
  g_settings_reset_armed = false;
  g_settings_reboot_armed = false;
  app_espnow_link_set_enabled(settings.espNowEnabled, &Serial);
  app_settings_mark_changed_and_refresh();
}
static void app_settings_cycle_brightness() { AppSettingsState &settings = app_state_settings_mutable(); uint16_t next = (uint16_t)settings.brightness + APP_SETTINGS_BRIGHTNESS_STEP; if (next > APP_SETTINGS_BRIGHTNESS_MAX) next = APP_SETTINGS_BRIGHTNESS_MIN; settings.brightness = (uint8_t)next; app_settings_mark_changed_and_refresh(); }
static void app_settings_cycle_terminal_volume() { AppSettingsState &settings = app_state_settings_mutable(); uint16_t next = (uint16_t)settings.terminalVolume + 1U; if (next > APP_SETTINGS_TERMINAL_VOLUME_MAX) next = APP_SETTINGS_TERMINAL_VOLUME_MIN; settings.terminalVolume = (uint8_t)next; app_settings_mark_changed_and_refresh(); }
static uint16_t app_settings_cycle_u16_from_list(uint16_t currentValue, const uint16_t *values, uint8_t count) {
  if (values == nullptr || count == 0) return currentValue;

  for (uint8_t i = 0; i < count; ++i) {
    if (currentValue == values[i]) return values[(i + 1U) % count];
  }

  return values[0];
}

static uint8_t app_settings_cycle_sfx_value(uint8_t currentValue) {
  uint16_t next = (uint16_t)currentValue + APP_SETTINGS_SFX_VOLUME_STEP;
  if (next > 100U) next = 0U;
  return (uint8_t)next;
}

static uint8_t app_settings_sfx_slot_for_option(uint8_t optionIndex) {
  switch (optionIndex) {
    case 0: return APP_REMOTE_SFX_SLOT_WALL_LAMP;
    case 1: return APP_REMOTE_SFX_SLOT_TRIPOD;
    case 2: return APP_REMOTE_SFX_SLOT_ALARM;
    case 3: return APP_REMOTE_SFX_SLOT_DOOR;
    default: return 255U;
  }
}

static uint8_t app_settings_update_desired_sfx_value(uint8_t optionIndex) {
  AppSettingsState &settings = app_state_settings_mutable();
  switch (optionIndex) {
    case 0:
      settings.sfxWallLampsVolume = app_settings_cycle_sfx_value(settings.sfxWallLampsVolume);
      return settings.sfxWallLampsVolume;
    case 1:
      settings.sfxTripodLightVolume = app_settings_cycle_sfx_value(settings.sfxTripodLightVolume);
      return settings.sfxTripodLightVolume;
    case 2:
      settings.sfxAlarmVolume = app_settings_cycle_sfx_value(settings.sfxAlarmVolume);
      return settings.sfxAlarmVolume;
    case 3:
      settings.sfxDoorVolume = app_settings_cycle_sfx_value(settings.sfxDoorVolume);
      return settings.sfxDoorVolume;
    default:
      return 0U;
  }
}

static void app_settings_edit_sfx_volume(uint8_t optionIndex) {
  uint8_t slotIndex = app_settings_sfx_slot_for_option(optionIndex);
  if (slotIndex >= APP_REMOTE_SFX_SLOT_COUNT) return;
  uint8_t desiredVolume = app_settings_update_desired_sfx_value(optionIndex);
  app_state_request_radio_sfx_volume_command(slotIndex, desiredVolume);
  app_settings_mark_changed_and_refresh();
}

static void app_settings_cycle_check_time() { AppSettingsState &settings = app_state_settings_mutable(); uint8_t nextIndex = 0; for (uint8_t i = 0; i < APP_SETTINGS_CHECK_TIME_COUNT; ++i) { if (settings.bootCheckTimeSec == APP_SETTINGS_CHECK_TIME_VALUES[i]) { nextIndex = (uint8_t)((i + 1) % APP_SETTINGS_CHECK_TIME_COUNT); break; } } settings.bootCheckTimeSec = APP_SETTINGS_CHECK_TIME_VALUES[nextIndex]; app_settings_mark_changed_and_refresh(); }
static void app_settings_cycle_logo_hold() { AppSettingsState &settings = app_state_settings_mutable(); uint16_t next = (uint16_t)settings.logoHoldSec + 1U; if (next > 10U) next = 1U; settings.logoHoldSec = (uint8_t)next; app_settings_mark_changed_and_refresh(); }
static void app_settings_cycle_boot_logo() { AppSettingsState &settings = app_state_settings_mutable(); switch (settings.bootLogo) { case APP_SETTINGS_BOOT_LOGO_VAULT_TEC: settings.bootLogo = APP_SETTINGS_BOOT_LOGO_ROBCO; break; case APP_SETTINGS_BOOT_LOGO_ROBCO: settings.bootLogo = APP_SETTINGS_BOOT_LOGO_RED_ROCKET; break; case APP_SETTINGS_BOOT_LOGO_RED_ROCKET: default: settings.bootLogo = APP_SETTINGS_BOOT_LOGO_VAULT_TEC; break; } app_settings_mark_changed_and_refresh(); }
static void app_settings_cycle_screensaver_mode() {
  AppSettingsState &settings = app_state_settings_mutable();

  switch (settings.screensaverMode) {
    case APP_SETTINGS_SCREENSAVER_STATUS:
      settings.screensaverMode = APP_SETTINGS_SCREENSAVER_VAULT_TEC;
      break;

    case APP_SETTINGS_SCREENSAVER_VAULT_TEC:
      settings.screensaverMode = APP_SETTINGS_SCREENSAVER_ROBCO;
      break;

    case APP_SETTINGS_SCREENSAVER_ROBCO:
      settings.screensaverMode = APP_SETTINGS_SCREENSAVER_RED_ROCKET;
      break;

    case APP_SETTINGS_SCREENSAVER_RED_ROCKET:
    case APP_SETTINGS_SCREENSAVER_BLACK:
    default:
      settings.screensaverMode = APP_SETTINGS_SCREENSAVER_STATUS;
      break;
  }

  app_settings_mark_changed_and_refresh();
}

static void app_settings_cycle_screensaver_timeout() {
  AppSettingsState &settings = app_state_settings_mutable();
  settings.screensaverTimeoutSec = app_settings_cycle_u16_from_list(
    settings.screensaverTimeoutSec,
    APP_SETTINGS_SCREENSAVER_TIMEOUT_VALUES,
    APP_SETTINGS_SCREENSAVER_TIMEOUT_COUNT
  );
  app_settings_mark_changed_and_refresh();
}

static void app_settings_cycle_dim_after() {
  AppSettingsState &settings = app_state_settings_mutable();
  settings.dimAfterSec = app_settings_cycle_u16_from_list(
    settings.dimAfterSec,
    APP_SETTINGS_DIM_AFTER_VALUES,
    APP_SETTINGS_DIM_AFTER_COUNT
  );

  // If DIM is OFF, leave OFF AFTER untouched.
  if (settings.dimAfterSec == 0U) {
    app_settings_mark_changed_and_refresh();
    return;
  }

  // If OFF is enabled but is not later than DIM, move OFF to the first later value.
  if (settings.offAfterSec > 0U && settings.offAfterSec <= settings.dimAfterSec) {
    for (uint8_t i = 0; i < APP_SETTINGS_OFF_AFTER_COUNT; ++i) {
      if (APP_SETTINGS_OFF_AFTER_VALUES[i] > settings.dimAfterSec) {
        settings.offAfterSec = APP_SETTINGS_OFF_AFTER_VALUES[i];
        break;
      }
    }
  }

  app_settings_mark_changed_and_refresh();
}

static void app_settings_cycle_off_after() {
  AppSettingsState &settings = app_state_settings_mutable();
  settings.offAfterSec = app_settings_cycle_u16_from_list(
    settings.offAfterSec,
    APP_SETTINGS_OFF_AFTER_VALUES,
    APP_SETTINGS_OFF_AFTER_COUNT
  );

  // OFF means disabled, so it is always valid.
  if (settings.offAfterSec == 0U) {
    app_settings_mark_changed_and_refresh();
    return;
  }

  // If DIM is enabled, OFF should happen later than DIM.
  if (settings.dimAfterSec > 0U && settings.offAfterSec <= settings.dimAfterSec) {
    for (uint8_t i = 0; i < APP_SETTINGS_OFF_AFTER_COUNT; ++i) {
      if (APP_SETTINGS_OFF_AFTER_VALUES[i] > settings.dimAfterSec) {
        settings.offAfterSec = APP_SETTINGS_OFF_AFTER_VALUES[i];
        break;
      }
    }
  }

  app_settings_mark_changed_and_refresh();
}

static void app_settings_cycle_wake_mode() {
  AppSettingsState &settings = app_state_settings_mutable();

  switch (settings.wakeMode) {
    case APP_SETTINGS_WAKE_ANY_INPUT:
      settings.wakeMode = APP_SETTINGS_WAKE_TOUCH;
      break;
    case APP_SETTINGS_WAKE_TOUCH:
      settings.wakeMode = APP_SETTINGS_WAKE_BUTTON;
      break;
    case APP_SETTINGS_WAKE_BUTTON:
      settings.wakeMode = APP_SETTINGS_WAKE_DOUBLE_TOUCH;
      break;
    case APP_SETTINGS_WAKE_DOUBLE_TOUCH:
    default:
      settings.wakeMode = APP_SETTINGS_WAKE_ANY_INPUT;
      break;
  }

  app_settings_mark_changed_and_refresh();
}

static void app_screen_settings_show_current_detail_rows() {
  const char *titleText = g_settings_datetime_active ? "DATE / TIME" : APP_SETTINGS_DETAIL_TITLE[g_settings_selected_index];
  if (g_settings_detail_title_label != nullptr) { lv_label_set_text(g_settings_detail_title_label, titleText); lv_obj_clear_flag(g_settings_detail_title_label, LV_OBJ_FLAG_HIDDEN); }
  if (g_settings_detail_cursor_label != nullptr) lv_obj_clear_flag(g_settings_detail_cursor_label, LV_OBJ_FLAG_HIDDEN);
  for (uint8_t i = 0; i < APP_SETTINGS_OPTION_COUNT; ++i) {
    bool used = app_settings_detail_row_is_used(g_settings_selected_index, i);
    if (g_settings_detail_rows[i] != nullptr) { if (used) lv_obj_clear_flag(g_settings_detail_rows[i], LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(g_settings_detail_rows[i], LV_OBJ_FLAG_HIDDEN); }
    if (!used) continue;
    if (g_settings_detail_name_labels[i] != nullptr) { const char *name = g_settings_datetime_active ? APP_SETTINGS_DATETIME_NAMES[i] : APP_SETTINGS_DETAIL_NAMES[g_settings_selected_index][i]; lv_label_set_text(g_settings_detail_name_labels[i], name); }
  }
  app_settings_refresh_detail_values(); app_settings_update_detail_cursor_position();
}
static void app_screen_settings_show_datetime_submenu() { g_settings_datetime_active = true; g_settings_detail_selected_index = 0; g_settings_cursor_visible = true; g_settings_last_blink_ms = millis(); app_screen_settings_show_current_detail_rows(); }
static void app_screen_settings_hide_nested_submenu() { g_settings_datetime_active = false; g_settings_detail_selected_index = 1; g_settings_cursor_visible = true; g_settings_last_blink_ms = millis(); app_screen_settings_show_current_detail_rows(); }

static void app_settings_toggle_esp_now_demo_option(uint8_t optionIndex) {
  AppSettingsState &settings = app_state_settings_mutable();

  switch (optionIndex) {
    case 0:
      app_demo_cycle_run_mode_settings();
      app_espnow_link_set_enabled(app_state_settings().espNowEnabled, &Serial);
      break;

    case 1:
      settings.espNowEnabled = !settings.espNowEnabled;
      app_espnow_link_set_enabled(settings.espNowEnabled, &Serial);
      break;

    case 2:
      app_settings_set_demo_pack(!app_settings_demo_pack_enabled());
      break;

    case 3:
      settings.demoTripodLightEnabled = !settings.demoTripodLightEnabled;
      break;

    default:
      return;
  }

  app_settings_mark_changed_and_refresh();
}

static void app_settings_edit_selected_detail() {
  if (!g_settings_detail_active) return;
  if (g_settings_datetime_active) { if (g_settings_detail_selected_index == 0) app_datetime_cycle_year(); else if (g_settings_detail_selected_index == 1) app_datetime_cycle_month(); else if (g_settings_detail_selected_index == 2) app_datetime_cycle_day(); else if (g_settings_detail_selected_index == 3) app_datetime_cycle_hour(); else if (g_settings_detail_selected_index == 4) app_datetime_cycle_minute(); app_settings_mark_changed_and_refresh(); return; }
  AppSettingsState &settings = app_state_settings_mutable();
  if (g_settings_selected_index == 0) { if (g_settings_detail_selected_index == 0) app_settings_cycle_brightness(); else if (g_settings_detail_selected_index == 1) { app_settings_cycle_font_preset(); app_settings_mark_changed_and_refresh(); } return; }
  if (g_settings_selected_index == 1) {
    switch (g_settings_detail_selected_index) {
      case 0:
        app_settings_cycle_screensaver_timeout();
        break;

      case 1:
        app_settings_cycle_screensaver_mode();
        break;

      case 2:
        app_settings_cycle_wake_mode();
        break;

      case 3:
        app_settings_cycle_dim_after();
        break;

      case 4:
        app_settings_cycle_off_after();
        break;

      default:
        break;
    }
    return;
  }

  if (g_settings_selected_index == 2) { switch (g_settings_detail_selected_index) { case 0: settings.uiClicksEnabled = !settings.uiClicksEnabled; app_settings_mark_changed_and_refresh(); break; case 1: app_settings_cycle_terminal_volume(); break; case 2: settings.menuBeepEnabled = !settings.menuBeepEnabled; app_settings_mark_changed_and_refresh(); break; default: break; } return; }
  if (g_settings_selected_index == 3) { switch (g_settings_detail_selected_index) { case 0: settings.bootCheckEnabled = !settings.bootCheckEnabled; app_settings_mark_changed_and_refresh(); break; case 1: app_settings_cycle_check_time(); break; case 2: app_settings_cycle_boot_logo(); break; case 3: app_settings_cycle_logo_hold(); break; case 4: settings.bootBeepEnabled = !settings.bootBeepEnabled; app_settings_mark_changed_and_refresh(); break; default: break; } return; }
  if (g_settings_selected_index == 4) { app_settings_toggle_esp_now_demo_option(g_settings_detail_selected_index); return; }
  if (g_settings_selected_index == 5) { app_settings_edit_sfx_volume(g_settings_detail_selected_index); return; }
  if (g_settings_selected_index == 6) {
    if (g_settings_detail_selected_index == 1) { app_screen_settings_show_datetime_submenu(); return; }
    if (g_settings_detail_selected_index == 2) { g_settings_reset_armed = !g_settings_reset_armed; app_settings_refresh_main_values(); app_settings_refresh_detail_values(); return; }
    if (g_settings_detail_selected_index == 3 && g_settings_reset_armed) { app_settings_reset_to_defaults(); return; }
    if (g_settings_detail_selected_index == 4) { g_settings_reboot_armed = !g_settings_reboot_armed; app_settings_refresh_main_values(); app_settings_refresh_detail_values(); return; }
    if (g_settings_detail_selected_index == 5 && g_settings_reboot_armed) ESP.restart();
  }
}

static void app_screen_settings_move_selection(int8_t delta) {
  if (g_settings_detail_active) { uint8_t usedCount = app_settings_detail_used_count(g_settings_selected_index); if (usedCount == 0) return; int16_t next = (int16_t)g_settings_detail_selected_index + (int16_t)delta; if (next < 0) next = usedCount - 1; if (next >= usedCount) next = 0; g_settings_detail_selected_index = (uint8_t)next; g_settings_cursor_visible = true; g_settings_last_blink_ms = millis(); app_settings_update_detail_cursor_position(); return; }
  int16_t next = (int16_t)g_settings_selected_index + (int16_t)delta; if (next < 0) next = APP_SETTINGS_ITEM_COUNT - 1; if (next >= APP_SETTINGS_ITEM_COUNT) next = 0; g_settings_selected_index = (uint8_t)next; g_settings_cursor_visible = true; g_settings_last_blink_ms = millis(); app_settings_update_cursor_position();
}
static void app_screen_settings_show_detail(uint8_t selectedIndex) { if (selectedIndex >= APP_SETTINGS_ITEM_COUNT) selectedIndex = 0; g_settings_detail_active = true; g_settings_datetime_active = false; g_settings_detail_selected_index = 0; g_settings_cursor_visible = true; g_settings_last_blink_ms = millis(); app_settings_set_main_rows_hidden(true); app_screen_settings_show_current_detail_rows(); }
static void app_screen_settings_hide_detail() { g_settings_detail_active = false; g_settings_datetime_active = false; if (g_settings_detail_title_label != nullptr) lv_obj_add_flag(g_settings_detail_title_label, LV_OBJ_FLAG_HIDDEN); if (g_settings_detail_cursor_label != nullptr) lv_obj_add_flag(g_settings_detail_cursor_label, LV_OBJ_FLAG_HIDDEN); for (uint8_t i = 0; i < APP_SETTINGS_OPTION_COUNT; ++i) if (g_settings_detail_rows[i] != nullptr) lv_obj_add_flag(g_settings_detail_rows[i], LV_OBJ_FLAG_HIDDEN); app_settings_set_main_rows_hidden(false); app_settings_refresh_main_values(); g_settings_cursor_visible = true; g_settings_last_blink_ms = millis(); app_settings_update_cursor_position(); }
static void app_screen_settings_enter_selected() { if (g_settings_detail_active) { app_settings_edit_selected_detail(); return; } app_screen_settings_show_detail(g_settings_selected_index); }
static void app_screen_settings_back() { if (g_settings_datetime_active) { app_screen_settings_hide_nested_submenu(); return; } if (g_settings_detail_active) { app_screen_settings_hide_detail(); return; } app_ui_show_screen(APP_SCREEN_MAIN_MENU); }
static void app_screen_settings_update() { if (app_state_get().ui.currentScreen != APP_SCREEN_SETTINGS) return; uint32_t now = millis(); if (now - g_settings_last_blink_ms >= APP_SETTINGS_BLINK_MS) { g_settings_last_blink_ms = now; g_settings_cursor_visible = !g_settings_cursor_visible; if (g_settings_detail_active) app_settings_update_detail_cursor_position(); else app_settings_update_cursor_position(); } }
static void app_screen_settings_create() {
  lv_obj_t *root = app_ui_create_root(); app_ui_create_header(root, false); lv_obj_add_flag(root, LV_OBJ_FLAG_CLICKABLE); lv_obj_add_event_cb(root, app_ui_main_menu_touch_cb, LV_EVENT_PRESSED, nullptr); lv_obj_add_event_cb(root, app_ui_main_menu_touch_cb, LV_EVENT_RELEASED, nullptr);
  lv_obj_t *title = app_ui_create_label(root, "SETTINGS", 0, 86, APP_UI_WIDTH, &g_style_title_label); lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
  g_settings_selected_index = 0; g_settings_detail_selected_index = 0; g_settings_detail_active = false; g_settings_datetime_active = false; g_settings_cursor_visible = true; g_settings_last_blink_ms = millis();
  for (uint8_t i = 0; i < APP_SETTINGS_ITEM_COUNT; ++i) app_settings_create_row(root, i); app_settings_refresh_main_values();
  g_settings_cursor_label = app_ui_create_label(root, ">", APP_SETTINGS_CURSOR_X, APP_SETTINGS_ROW_Y + APP_SETTINGS_CURSOR_Y_OFFSET, APP_SETTINGS_CURSOR_W, &g_style_menu_label); app_settings_update_cursor_position();
  app_settings_create_detail_rows(root); app_ui_create_footer(root); app_screen_settings_update();
}

#endif // APP_SCREEN_SETTINGS_H
