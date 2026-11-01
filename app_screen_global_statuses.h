/*
File: app_screen_global_statuses.h
Project: Fallout Central Terminal
Layer: Application / UI Monitoring Screens
Application UI Version: v0.4.9-stage6-6g-rx-age-last-seen-fix1
Hardware Baseline: Hardware Initialization v0.0.1-pdu-fix1-hotfix1
Status: Monitoring screens use real RX timestamps and explicit LAST SEEN semantics

Stage 6.6F scope:
- Keep demo power telemetry as-is: NO DATA is allowed and useful in demo.
- Do not add DEMO prefixes to percentage values; RUN MODE already shows DEMO/HYBRID/LIVE.
- RADIO VOLUME is shown only from confirmed radio state data; otherwise NO DATA.
- Door state/progress/pressure are shown only when door data is known and online; otherwise NO DATA.
- All monitoring age fields are displayed in seconds, not milliseconds.
- Preserve final manually accepted Serial Monitoring layout:
  APP_MONITORING_SERIAL_NAME_W  = 250
  APP_MONITORING_SERIAL_VALUE_X = 265
  APP_MONITORING_SERIAL_VALUE_W = 155
- No ESP-NOW protocol, TX path, settings/NVS or demo generator behavior changed.

Change Log:
  v0.4.9-stage6-6g-rx-age-last-seen-fix1 - 2026-10-26
    - Renamed module AGE rows to RX AGE.
    - Module online state no longer depends on stale power telemetry.
    - RX AGE is read from the decoded ESP-NOW cache written only by real accepted packets.
    - Offline modules display LAST SEEN instead of a synthetic reset age.
    - Preserved accepted Serial Monitoring column geometry and page layout.
  v-next-stage9-monitoring-router - 2026-10-01
    - Extracted app_monitoring_route_direction() from app_monitoring_touch_cb; page logic unchanged.
    - Added app_monitoring_route_input(): UP/DOWN scroll the panel by 60 px, ENTER next page,
      BACK previous page or MAIN MENU on the first page.
    - Touch swipe behavior unchanged.
v0.4.8-stage6-6f-data-guards-seconds-fix1-doc-header - 2026-06-23
- Added formal English-only file header and local Change Log for non-Git Arduino IDE workflow.
- Preserved Stage 6.6F guarded monitoring behavior and accepted Serial Monitoring layout constants.
- No runtime logic, page count, row count, protocol, settings, demo mode or UI navigation behavior changed.
v0.4.8-stage6-6f-data-guards-seconds-fix1 - 2026-06-22
- Added guarded data source logic for radio volume and door values.
- Converted monitoring age display to seconds.
- Preserved accepted Serial Monitoring layout constants.
*/


#ifndef APP_SCREEN_GLOBAL_STATUSES_H
#define APP_SCREEN_GLOBAL_STATUSES_H

#include <Arduino.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <lvgl.h>

#define APP_MONITORING_REFRESH_MS 500UL
#define APP_MONITORING_SWIPE_THRESHOLD_PX 35

#define APP_MONITORING_PANEL_X 18
#define APP_MONITORING_PANEL_Y 124
#define APP_MONITORING_PANEL_W 406
#define APP_MONITORING_PANEL_H 195
#define APP_MONITORING_ROW_X 4
#define APP_MONITORING_ROW_Y 6
#define APP_MONITORING_ROW_H 20
#define APP_MONITORING_NAME_X 0

#define APP_MONITORING_GLOBAL_PAGE1_NAME_W 156
#define APP_MONITORING_GLOBAL_PAGE1_VALUE_X 172
#define APP_MONITORING_GLOBAL_PAGE1_VALUE_W 232

#define APP_MONITORING_SERIAL_NAME_W 250
#define APP_MONITORING_SERIAL_VALUE_X 265
#define APP_MONITORING_SERIAL_VALUE_W 155

#define APP_MONITORING_GLOBAL_PAGE2_NAME_W 244
#define APP_MONITORING_GLOBAL_PAGE2_VALUE_X 254
#define APP_MONITORING_GLOBAL_PAGE2_VALUE_W 140

#define APP_MONITORING_COLOR_NAME  APP_UI_COLOR_GREEN
#define APP_MONITORING_COLOR_VALUE APP_UI_COLOR_DIM_GREEN
#define APP_MONITORING_COLOR_WARN  app_ui_color_error()
#define APP_MONITORING_COLOR_FAIL  app_ui_color_error()
#define APP_MONITORING_COLOR_MISSING APP_MONITORING_COLOR_VALUE

#define APP_GLOBAL_MONITORING_PAGE_COUNT 2U
#define APP_SERIAL_MONITORING_PAGE_COUNT 3U
#define APP_MONITORING_MAX_ROWS 30U

static lv_obj_t *g_monitoring_panel = nullptr;
static lv_obj_t *g_monitoring_name_labels[APP_MONITORING_MAX_ROWS] = { nullptr };
static lv_obj_t *g_monitoring_value_labels[APP_MONITORING_MAX_ROWS] = { nullptr };
static uint8_t g_monitoring_row_count = 0;
static uint32_t g_monitoring_last_refresh_ms = 0;
static uint8_t g_global_monitoring_page = 0;
static uint8_t g_serial_monitoring_page = 0;
static lv_point_t g_monitoring_touch_start_point;
static bool g_monitoring_touch_tracking = false;

static void app_screen_global_statuses_create();
static void app_screen_serial_monitoring_create();
static void app_monitoring_touch_cb(lv_event_t *event);

static const char *APP_GLOBAL_MONITORING_PAGE1_NAMES[] = {
  "PDU MODE", "EXT POWER", "CHARGING", "VBUS", "VSYS", "VBAT", "CHARGER", "PMU ADC",
  "HARDWARE", "DISPLAY", "TOUCH", "RTC", "IMU", "SD CARD", "I2S BUS", "ES8311 CODEC", "AUDIO MODE",
  "ESP-NOW MAC", "RESOLUTION", "DISPLAY CHIP", "TOUCH CHIP", "PMU CHIP", "RTC CHIP", "IMU CHIP", "AUDIO CODEC", "GPIO EXPANDER"
};

static const char *APP_GLOBAL_MONITORING_PAGE2_NAMES[] = {
  "RUN MODE", "ESP-NOW RUNTIME", "EXT. MODULES", "LAMPS/DOORS MODULE", "LAMPS/DOORS RX AGE",
  "LAMPS/DOORS BATTERY", "LAMPS/DOORS VOLTAGE", "LAMPS/DOORS CURRENT", "WALL LAMP MODE",
  "MAIN LIGHT", "DESK LAMP", "TRIPOD LIGHT", "ALARM MODE", "DOOR MODULE", "DOOR STATE",
  "DOOR PROGRESS", "DOOR PRESSURE", "AUDIO SERVER", "AUDIO SERVER RX AGE", "AUDIO SERVER BATTERY",
  "AUDIO SERVER VOLTAGE", "AUDIO SERVER CURRENT", "RADIO STATE", "RADIO TRACK", "RADIO VOLUME",
  "SFX DATA", "SFX WALL LAMPS", "SFX TRIPOD", "SFX ALARM", "SFX DOOR"
};

static const char *APP_SERIAL_MONITORING_PAGE1_NAMES[] = {
  "RUN MODE", "ESP-NOW SETTING", "ESP-NOW RUNTIME", "WATCHDOG", "BROADCAST PEER OK", "FREE HEAP",
  "LAMPS/DOORS RX AGE", "RADIO RX AGE", "SFX AGE", "SFX DATA"
};

static const char *APP_SERIAL_MONITORING_PAGE2_NAMES[] = {
  "RX RECEIVED", "RX QUEUED", "RX PROCESSED", "RX DROP BAD LENGTH", "RX DROP OVERFLOW",
  "TX PEER ADD OK", "TX PEER ADD FAILED", "TX SEND ATTEMPTS", "TX SEND ACCEPTED", "TX SEND FAILED",
  "TX COMPLETE OK", "TX COMPLETE FAILED", "TX SKIPPED NOT READY", "TX BAD TARGET"
};

static const char *APP_SERIAL_MONITORING_PAGE3_NAMES[] = {
  "PROTO LEGACY ACCEPTED", "PROTO LAMPS/DOORS", "PROTO RADIO", "PROTO COMMAND", "PROTO BAD LENGTH",
  "PROTO BAD VERSION", "PROTO BAD TYPE", "PROTO UNKNOWN", "COMMAND PENDING", "COMMAND TARGET",
  "COMMAND ID", "COMMAND ARG0", "COMMAND ARG1", "COMMAND AGE"
};

static const char *app_monitoring_yes_no(bool value) { return value ? "YES" : "NO"; }
static const char *app_monitoring_online_label(bool online) { return online ? "ONLINE" : "NO SIGNAL"; }
static const char *app_monitoring_on_off_known(bool known, bool on) { if (!known) return "NO DATA"; return on ? "ON" : "OFF"; }

static const char *app_monitoring_lamp_mode_label(uint8_t lampMode) {
  switch (lampMode) {
    case APP_WIRE_LAMP_MODE_WARM: return "WARM";
    case APP_WIRE_LAMP_MODE_ALARM: return "ALARM";
    case APP_WIRE_LAMP_MODE_OFF: return "OFF";
    default: return "NO DATA";
  }
}

static const char *app_monitoring_command_target_label(uint8_t targetModule) {
  switch (targetModule) {
    case APP_COMMAND_TARGET_LIGHTS: return "LIGHTS";
    case APP_COMMAND_TARGET_DOOR: return "DOOR";
    case APP_COMMAND_TARGET_RADIO: return "RADIO";
    default: return "NONE";
  }
}

static bool app_monitoring_radio_status_available(const AppState &state) {
  return state.radio.online && state.radio.known && state.radio.lastPacketMs != 0U && state.radio.radioState != APP_RADIO_STATE_UNKNOWN && state.radio.radioState != APP_RADIO_STATE_NO_SIGNAL;
}

static bool app_monitoring_door_status_available(const AppState &state) {
  return state.door.online && state.door.known && state.door.lastPacketMs != 0U && state.door.doorState != APP_DOOR_STATE_UNKNOWN && state.door.doorState != APP_DOOR_STATE_NO_SIGNAL;
}

static void app_monitoring_format_mac(uint64_t mac, char *buffer, size_t bufferSize) {
  if (buffer == nullptr || bufferSize == 0) return;
  uint8_t macBytes[6];
  for (uint8_t i = 0; i < 6; ++i) macBytes[i] = (uint8_t)((mac >> (8 * i)) & 0xFF);
  snprintf(buffer, bufferSize, "%02X:%02X:%02X:%02X:%02X:%02X", macBytes[0], macBytes[1], macBytes[2], macBytes[3], macBytes[4], macBytes[5]);
}

static void app_monitoring_format_age(char *buffer, size_t bufferSize, uint32_t packetMs) {
  if (buffer == nullptr || bufferSize == 0) return;
  if (packetMs == 0U) { snprintf(buffer, bufferSize, "NO DATA"); return; }
  uint32_t ageSec = (millis() - packetMs) / 1000UL;
  snprintf(buffer, bufferSize, "%lus", (unsigned long)ageSec);
}

static void app_monitoring_format_rx_age(
  char *buffer,
  size_t bufferSize,
  uint32_t packetMs,
  bool online
) {
  if (buffer == nullptr || bufferSize == 0U) return;

  if (packetMs == 0U) {
    snprintf(buffer, bufferSize, "NO DATA");
    return;
  }

  uint32_t ageSec = (millis() - packetMs) / 1000UL;

  if (online) {
    snprintf(buffer, bufferSize, "%lus", (unsigned long)ageSec);
  } else {
    snprintf(
      buffer,
      bufferSize,
      "LAST %lus",
      (unsigned long)ageSec
    );
  }
}

static void app_monitoring_format_battery(char *buffer, size_t bufferSize, const AppRemoteIna219Telemetry &power) {
  if (buffer == nullptr || bufferSize == 0) return;
  if (!power.known || !power.batteryKnown || power.batteryPercent > 100U) { snprintf(buffer, bufferSize, "NO DATA"); return; }
  snprintf(buffer, bufferSize, "%u%%", (unsigned int)power.batteryPercent);
}

static void app_monitoring_format_voltage(char *buffer, size_t bufferSize, const AppRemoteIna219Telemetry &power) {
  if (buffer == nullptr || bufferSize == 0) return;
  if (!power.known) { snprintf(buffer, bufferSize, "NO DATA"); return; }
  snprintf(buffer, bufferSize, "%u mV", (unsigned int)power.busVoltageMv);
}

static void app_monitoring_format_current(char *buffer, size_t bufferSize, const AppRemoteIna219Telemetry &power) {
  if (buffer == nullptr || bufferSize == 0) return;
  if (!power.known) { snprintf(buffer, bufferSize, "NO DATA"); return; }
  snprintf(buffer, bufferSize, "%d mA", (int)power.currentMa);
}

static void app_monitoring_set_row_color(uint8_t row, lv_color_t nameColor, lv_color_t valueColor) {
  if (row >= g_monitoring_row_count || row >= APP_MONITORING_MAX_ROWS) return;
  if (g_monitoring_name_labels[row] != nullptr) lv_obj_set_style_text_color(g_monitoring_name_labels[row], nameColor, 0);
  if (g_monitoring_value_labels[row] != nullptr) lv_obj_set_style_text_color(g_monitoring_value_labels[row], valueColor, 0);
}

static void app_monitoring_set_value_colored(uint8_t row, const char *value, lv_color_t valueColor) {
  if (row >= g_monitoring_row_count || row >= APP_MONITORING_MAX_ROWS) return;
  if (g_monitoring_value_labels[row] == nullptr) return;
  lv_label_set_text(g_monitoring_value_labels[row], value != nullptr ? value : "--");
  app_monitoring_set_row_color(row, APP_MONITORING_COLOR_NAME, valueColor);
}

static void app_monitoring_set_value(uint8_t row, const char *value) { app_monitoring_set_value_colored(row, value, APP_MONITORING_COLOR_VALUE); }
static void app_monitoring_set_uint(uint8_t row, uint32_t value) { char buffer[24]; snprintf(buffer, sizeof(buffer), "%lu", (unsigned long)value); app_monitoring_set_value(row, buffer); }

static lv_obj_t *app_monitoring_create_scroll_panel(lv_obj_t *root) {
  lv_obj_t *panel = lv_obj_create(root);
  lv_obj_add_style(panel, &g_style_panel, 0);
  lv_obj_set_pos(panel, APP_MONITORING_PANEL_X, APP_MONITORING_PANEL_Y);
  lv_obj_set_size(panel, APP_MONITORING_PANEL_W, APP_MONITORING_PANEL_H);
  lv_obj_set_scroll_dir(panel, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(panel, LV_SCROLLBAR_MODE_AUTO);
  lv_obj_add_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_event_cb(panel, app_monitoring_touch_cb, LV_EVENT_PRESSED, nullptr);
  lv_obj_add_event_cb(panel, app_monitoring_touch_cb, LV_EVENT_RELEASED, nullptr);
  return panel;
}

static void app_monitoring_reset_rows() {
  g_monitoring_panel = nullptr;
  g_monitoring_row_count = 0;
  g_monitoring_touch_tracking = false;
  for (uint8_t i = 0; i < APP_MONITORING_MAX_ROWS; ++i) {
    g_monitoring_name_labels[i] = nullptr;
    g_monitoring_value_labels[i] = nullptr;
  }
}

static void app_monitoring_create_rows(lv_obj_t *panel, const char **names, uint8_t rowCount, int16_t nameW, int16_t valueX, int16_t valueW) {
  if (panel == nullptr || names == nullptr) return;
  if (rowCount > APP_MONITORING_MAX_ROWS) rowCount = APP_MONITORING_MAX_ROWS;
  g_monitoring_row_count = rowCount;
  for (uint8_t i = 0; i < rowCount; ++i) {
    int16_t y = APP_MONITORING_ROW_Y + (i * APP_MONITORING_ROW_H);
    g_monitoring_name_labels[i] = app_ui_create_label(panel, names[i], APP_MONITORING_ROW_X + APP_MONITORING_NAME_X, y, nameW, &g_style_dim_label);
    g_monitoring_value_labels[i] = app_ui_create_label(panel, "--", APP_MONITORING_ROW_X + valueX, y, valueW, &g_style_body_label);
    app_monitoring_set_row_color(i, APP_MONITORING_COLOR_NAME, APP_MONITORING_COLOR_VALUE);
  }
}

static bool app_monitoring_get_active_touch_point(lv_point_t *point) {
  lv_indev_t *indev = lv_indev_get_act();
  if (indev == nullptr || point == nullptr) return false;
  lv_indev_get_point(indev, point);
  return true;
}

static bool app_monitoring_decode_swipe(const lv_point_t &startPoint, const lv_point_t &endPoint, lv_dir_t *direction) {
  if (direction == nullptr) return false;
  int16_t dx = endPoint.x - startPoint.x;
  int16_t dy = endPoint.y - startPoint.y;
  int16_t absDx = abs(dx);
  int16_t absDy = abs(dy);
  if (absDx < APP_MONITORING_SWIPE_THRESHOLD_PX && absDy < APP_MONITORING_SWIPE_THRESHOLD_PX) return false;
  if (absDx > absDy) *direction = (dx > 0) ? LV_DIR_RIGHT : LV_DIR_LEFT;
  else *direction = (dy > 0) ? LV_DIR_BOTTOM : LV_DIR_TOP;
  return true;
}

#define APP_MONITORING_BUTTON_SCROLL_PX 60

static void app_monitoring_route_direction(lv_dir_t direction) {
  AppScreenId activeScreen = app_state_get().ui.currentScreen;
  if (activeScreen == APP_SCREEN_GLOBAL_STATUSES) {
    if (direction == LV_DIR_RIGHT && g_global_monitoring_page + 1U < APP_GLOBAL_MONITORING_PAGE_COUNT) { g_global_monitoring_page++; app_screen_global_statuses_create(); }
    else if (direction == LV_DIR_LEFT) { if (g_global_monitoring_page > 0U) { g_global_monitoring_page--; app_screen_global_statuses_create(); } else app_ui_show_screen(APP_SCREEN_MAIN_MENU); }
    return;
  }
  if (activeScreen == APP_SCREEN_SERIAL_MONITORING) {
    if (direction == LV_DIR_RIGHT && g_serial_monitoring_page + 1U < APP_SERIAL_MONITORING_PAGE_COUNT) { g_serial_monitoring_page++; app_screen_serial_monitoring_create(); }
    else if (direction == LV_DIR_LEFT) { if (g_serial_monitoring_page > 0U) { g_serial_monitoring_page--; app_screen_serial_monitoring_create(); } else app_ui_show_screen(APP_SCREEN_MAIN_MENU); }
  }
}

// Stage 9: physical buttons. UP/DOWN scroll the panel, ENTER = next page, BACK = previous page / MAIN MENU.
static void app_monitoring_route_input(AppInputEvent input) {
  if (input == APP_INPUT_UP || input == APP_INPUT_DOWN) {
    if (g_monitoring_panel == nullptr) return;
    lv_coord_t current = lv_obj_get_scroll_y(g_monitoring_panel);
    lv_coord_t target = current;
    if (input == APP_INPUT_DOWN) {
      lv_coord_t maxDown = lv_obj_get_scroll_bottom(g_monitoring_panel);
      target = current + (maxDown < APP_MONITORING_BUTTON_SCROLL_PX ? maxDown : APP_MONITORING_BUTTON_SCROLL_PX);
    } else {
      target = current > APP_MONITORING_BUTTON_SCROLL_PX ? current - APP_MONITORING_BUTTON_SCROLL_PX : 0;
    }
    lv_obj_scroll_to_y(g_monitoring_panel, target, LV_ANIM_ON);
    return;
  }
  if (input == APP_INPUT_ENTER) app_monitoring_route_direction(LV_DIR_RIGHT);
  else if (input == APP_INPUT_BACK) app_monitoring_route_direction(LV_DIR_LEFT);
}

static void app_monitoring_touch_cb(lv_event_t *event) {
  lv_event_code_t code = lv_event_get_code(event);
  if (code == LV_EVENT_PRESSED) {
    g_monitoring_touch_tracking = app_monitoring_get_active_touch_point(&g_monitoring_touch_start_point);
    return;
  }
  if (code != LV_EVENT_RELEASED || !g_monitoring_touch_tracking) return;
  g_monitoring_touch_tracking = false;
  lv_point_t endPoint;
  if (!app_monitoring_get_active_touch_point(&endPoint)) return;
  lv_dir_t direction;
  if (!app_monitoring_decode_swipe(g_monitoring_touch_start_point, endPoint, &direction)) return;
  app_monitoring_route_direction(direction);
}

static void app_screen_global_statuses_update() {
  if (app_state_get().ui.currentScreen != APP_SCREEN_GLOBAL_STATUSES) return;
  if (g_monitoring_panel == nullptr) return;
  uint32_t nowMs = millis();
  if (g_monitoring_last_refresh_ms != 0U && nowMs - g_monitoring_last_refresh_ms < APP_MONITORING_REFRESH_MS) return;
  g_monitoring_last_refresh_ms = nowMs;

  const RobcoHardwareStatus &hw = robco_hardware_status();
  const RobcoPduState &pdu = robco_pdu_state();
  const AppState &state = app_state_get();
  char buffer[64];

  if (g_global_monitoring_page == 0U) {
    if (pdu.externalPowerPresent) app_monitoring_set_value(0, pdu.chargingActive ? "EXT / CHARGE" : "EXT POWER"); else app_monitoring_set_value(0, "BATTERY");
    app_monitoring_set_value(1, app_monitoring_yes_no(pdu.externalPowerPresent));
    app_monitoring_set_value(2, app_monitoring_yes_no(pdu.chargingActive));
    snprintf(buffer, sizeof(buffer), "%lu mV", (unsigned long)pdu.vbusMv); app_monitoring_set_value(3, buffer);
    snprintf(buffer, sizeof(buffer), "%lu mV", (unsigned long)pdu.systemMv); app_monitoring_set_value(4, buffer);
    snprintf(buffer, sizeof(buffer), "%lu mV", (unsigned long)pdu.batteryMv); app_monitoring_set_value(5, buffer);
    snprintf(buffer, sizeof(buffer), "%s", pdu.chargerStatusText != nullptr ? pdu.chargerStatusText : "unknown"); app_monitoring_set_value(6, buffer);
    if (pdu.adcEnabled) app_monitoring_set_value(7, "ENABLED"); else app_monitoring_set_value_colored(7, "DISABLED", APP_MONITORING_COLOR_FAIL);
    if (hw.hardwareReady) app_monitoring_set_value(8, "READY"); else app_monitoring_set_value_colored(8, "NOT READY", APP_MONITORING_COLOR_FAIL);
    if (hw.displayOk) app_monitoring_set_value(9, "OK"); else app_monitoring_set_value_colored(9, "FAIL", APP_MONITORING_COLOR_FAIL);
    if (hw.touchOk) app_monitoring_set_value(10, "OK"); else app_monitoring_set_value_colored(10, "FAIL", APP_MONITORING_COLOR_FAIL);
    if (hw.rtcOk) app_monitoring_set_value(11, "OK"); else app_monitoring_set_value_colored(11, "FAIL", APP_MONITORING_COLOR_FAIL);
    if (hw.imuOk) app_monitoring_set_value(12, "OK"); else app_monitoring_set_value_colored(12, "FAIL", APP_MONITORING_COLOR_FAIL);
    if (hw.sdSkipped) app_monitoring_set_value(13, "SKIPPED"); else if (hw.sdOk) app_monitoring_set_value(13, "OK"); else app_monitoring_set_value_colored(13, "FAIL", APP_MONITORING_COLOR_FAIL);
    if (hw.i2sOk) app_monitoring_set_value(14, "OK"); else app_monitoring_set_value_colored(14, "FAIL", APP_MONITORING_COLOR_FAIL);
    if (hw.es8311Ok) app_monitoring_set_value(15, "OK"); else app_monitoring_set_value_colored(15, "FAIL", APP_MONITORING_COLOR_FAIL);
    if (hw.i2sOk && hw.es8311Ok) app_monitoring_set_value(16, "INIT ONLY"); else if (hw.i2sOk || hw.es8311Ok) app_monitoring_set_value_colored(16, "PARTIAL", APP_MONITORING_COLOR_WARN); else app_monitoring_set_value_colored(16, "FAIL", APP_MONITORING_COLOR_FAIL);
    app_monitoring_format_mac(ESP.getEfuseMac(), buffer, sizeof(buffer)); app_monitoring_set_value(17, buffer);
    snprintf(buffer, sizeof(buffer), "%dx%d", APP_UI_WIDTH, APP_UI_HEIGHT); app_monitoring_set_value(18, buffer);
    app_monitoring_set_value(19, "SH8601"); app_monitoring_set_value(20, "FT3168"); app_monitoring_set_value(21, "AXP2101"); app_monitoring_set_value(22, "PCF85063"); app_monitoring_set_value(23, "QMI8658"); app_monitoring_set_value(24, "ES8311"); app_monitoring_set_value(25, "XCA9554");
    return;
  }

  // Module ONLINE state must come only from the current status state.
  // Stale power or SFX telemetry must never keep a module online.
  bool lampsDoorsOnline =
    state.lights.remoteOnline || state.door.online;

  bool audioServerOnline =
    state.radio.online && state.radio.known;

bool audioPowerAvailable = audioServerOnline &&
                           state.remoteTelemetry.audioServerPower.known;

  bool lampsDoorsDemo = state.settings.demoDoorEnabled || state.settings.demoMainLightEnabled || state.settings.demoDeskLampEnabled || state.settings.demoAlarmModeEnabled || state.settings.demoTripodLightEnabled;
  bool radioDemo = state.settings.demoRadioEnabled;
  bool anyDemo = lampsDoorsDemo || radioDemo;
  bool doorAvailable = app_monitoring_door_status_available(state);
  bool radioAvailable = app_monitoring_radio_status_available(state);

  app_monitoring_set_value(0, app_demo_current_run_mode_label());
  app_monitoring_set_value_colored(1, app_espnow_runtime_is_ready() ? "READY" : "OFF", app_espnow_runtime_is_ready() ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_FAIL);
  if (anyDemo) app_monitoring_set_value(2, "DEMO"); else if (lampsDoorsOnline && audioServerOnline) app_monitoring_set_value(2, "ONLINE"); else if (lampsDoorsOnline || audioServerOnline) app_monitoring_set_value_colored(2, "PARTIAL", APP_MONITORING_COLOR_WARN); else app_monitoring_set_value_colored(2, "NO SIGNAL", APP_MONITORING_COLOR_FAIL);
  if (lampsDoorsDemo) app_monitoring_set_value(3, "DEMO"); else app_monitoring_set_value_colored(3, app_monitoring_online_label(lampsDoorsOnline), lampsDoorsOnline ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_FAIL);

  uint32_t lampsDoorsLastMs =
    app_espnow_decoded_lamps_doors().lastPacketMs;

  app_monitoring_format_rx_age(
    buffer,
    sizeof(buffer),
    lampsDoorsLastMs,
    lampsDoorsOnline
  );

  app_monitoring_set_value_colored(
    4,
    buffer,
    (lampsDoorsOnline || lampsDoorsDemo)
      ? APP_MONITORING_COLOR_VALUE
      : APP_MONITORING_COLOR_WARN
  );

  app_monitoring_format_battery(buffer, sizeof(buffer), state.remoteTelemetry.lampsDoorsPower); app_monitoring_set_value_colored(5, buffer, state.remoteTelemetry.lampsDoorsPower.batteryKnown ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_WARN);
  app_monitoring_format_voltage(buffer, sizeof(buffer), state.remoteTelemetry.lampsDoorsPower); app_monitoring_set_value_colored(6, buffer, state.remoteTelemetry.lampsDoorsPower.known ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_WARN);
  app_monitoring_format_current(buffer, sizeof(buffer), state.remoteTelemetry.lampsDoorsPower); app_monitoring_set_value_colored(7, buffer, state.remoteTelemetry.lampsDoorsPower.known ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_WARN);
  app_monitoring_set_value(8, app_monitoring_lamp_mode_label(state.lights.remoteLightMode));
  app_monitoring_set_value(9, app_monitoring_on_off_known(state.lights.mainLightKnown, state.lights.mainLightOn));
  app_monitoring_set_value(10, app_monitoring_on_off_known(state.lights.deskLampKnown, state.lights.deskLampOn));
  app_monitoring_set_value(11, app_monitoring_on_off_known(state.lights.tripodLightKnown, state.lights.tripodLightOn));
  app_monitoring_set_value(12, app_monitoring_on_off_known(state.lights.alarmModeKnown, state.lights.alarmModeOn));

  app_monitoring_set_value_colored(13, doorAvailable ? "ONLINE" : (state.settings.demoDoorEnabled ? "DEMO" : "NO SIGNAL"), (doorAvailable || state.settings.demoDoorEnabled) ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_FAIL);
  app_monitoring_set_value_colored(14, doorAvailable ? app_state_door_state_label(state.door.doorState) : "NO DATA", doorAvailable ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_WARN);
  if (doorAvailable) snprintf(buffer, sizeof(buffer), "%u%%", (unsigned int)state.door.progressPercent); else snprintf(buffer, sizeof(buffer), "NO DATA"); app_monitoring_set_value_colored(15, buffer, doorAvailable ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_WARN);
  if (doorAvailable) snprintf(buffer, sizeof(buffer), "%u PSI", (unsigned int)state.door.pressurePsi); else snprintf(buffer, sizeof(buffer), "NO DATA"); app_monitoring_set_value_colored(16, buffer, doorAvailable ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_WARN);

  if (radioDemo) app_monitoring_set_value(17, "DEMO"); else app_monitoring_set_value_colored(17, app_monitoring_online_label(audioServerOnline), audioServerOnline ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_FAIL);

  uint32_t radioLastMs =
    app_espnow_decoded_radio().lastPacketMs;

  app_monitoring_format_rx_age(
    buffer,
    sizeof(buffer),
    radioLastMs,
    audioServerOnline
  );

  app_monitoring_set_value_colored(
    18,
    buffer,
    (audioServerOnline || radioDemo)
      ? APP_MONITORING_COLOR_VALUE
      : APP_MONITORING_COLOR_WARN
  );
 
if (audioPowerAvailable) app_monitoring_format_battery(buffer, sizeof(buffer), state.remoteTelemetry.audioServerPower);
else snprintf(buffer, sizeof(buffer), "NO DATA");
app_monitoring_set_value_colored(
  19,
  buffer,
  (audioPowerAvailable && state.remoteTelemetry.audioServerPower.batteryKnown) ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_MISSING
);

if (audioPowerAvailable) app_monitoring_format_voltage(buffer, sizeof(buffer), state.remoteTelemetry.audioServerPower);
else snprintf(buffer, sizeof(buffer), "NO DATA");
app_monitoring_set_value_colored(
  20,
  buffer,
  audioPowerAvailable ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_MISSING
);

if (audioPowerAvailable) app_monitoring_format_current(buffer, sizeof(buffer), state.remoteTelemetry.audioServerPower);
else snprintf(buffer, sizeof(buffer), "NO DATA");
app_monitoring_set_value_colored(
  21,
  buffer,
  audioPowerAvailable ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_MISSING
);

  app_monitoring_set_value_colored(22, radioAvailable ? app_state_radio_state_label(state.radio.radioState) : "NO DATA", radioAvailable ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_WARN);
  if (radioAvailable && state.radio.trackIndex > 0U) snprintf(buffer, sizeof(buffer), "%u", (unsigned int)state.radio.trackIndex); else snprintf(buffer, sizeof(buffer), "NO DATA"); app_monitoring_set_value_colored(23, buffer, radioAvailable ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_WARN);
  if (radioAvailable) snprintf(buffer, sizeof(buffer), "%u%%", (unsigned int)state.radio.radioVolume); else snprintf(buffer, sizeof(buffer), "NO DATA"); app_monitoring_set_value_colored(24, buffer, radioAvailable ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_WARN);

  app_monitoring_format_age(buffer, sizeof(buffer), state.remoteTelemetry.lastSfxTelemetryMs); app_monitoring_set_value_colored(25, state.remoteTelemetry.lastSfxTelemetryMs != 0U ? buffer : "NO DATA", state.remoteTelemetry.lastSfxTelemetryMs != 0U ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_WARN);
  if (state.remoteTelemetry.lastSfxTelemetryMs != 0U) snprintf(buffer, sizeof(buffer), "%u%%", (unsigned int)state.remoteTelemetry.confirmedSfxVolume[APP_REMOTE_SFX_SLOT_WALL_LAMP]); else snprintf(buffer, sizeof(buffer), "NO DATA"); app_monitoring_set_value_colored(26, buffer, state.remoteTelemetry.lastSfxTelemetryMs != 0U ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_WARN);
  if (state.remoteTelemetry.lastSfxTelemetryMs != 0U) snprintf(buffer, sizeof(buffer), "%u%%", (unsigned int)state.remoteTelemetry.confirmedSfxVolume[APP_REMOTE_SFX_SLOT_TRIPOD]); else snprintf(buffer, sizeof(buffer), "NO DATA"); app_monitoring_set_value_colored(27, buffer, state.remoteTelemetry.lastSfxTelemetryMs != 0U ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_WARN);
  if (state.remoteTelemetry.lastSfxTelemetryMs != 0U) snprintf(buffer, sizeof(buffer), "%u%%", (unsigned int)state.remoteTelemetry.confirmedSfxVolume[APP_REMOTE_SFX_SLOT_ALARM]); else snprintf(buffer, sizeof(buffer), "NO DATA"); app_monitoring_set_value_colored(28, buffer, state.remoteTelemetry.lastSfxTelemetryMs != 0U ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_WARN);
  if (state.remoteTelemetry.lastSfxTelemetryMs != 0U) snprintf(buffer, sizeof(buffer), "%u%%", (unsigned int)state.remoteTelemetry.confirmedSfxVolume[APP_REMOTE_SFX_SLOT_DOOR]); else snprintf(buffer, sizeof(buffer), "NO DATA"); app_monitoring_set_value_colored(29, buffer, state.remoteTelemetry.lastSfxTelemetryMs != 0U ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_WARN);
}

static void app_screen_global_statuses_create() {
  lv_obj_t *root = app_ui_create_root();
  app_ui_create_header(root, false);
  app_monitoring_reset_rows();
  lv_obj_add_flag(root, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(root, app_monitoring_touch_cb, LV_EVENT_PRESSED, nullptr);
  lv_obj_add_event_cb(root, app_monitoring_touch_cb, LV_EVENT_RELEASED, nullptr);
  char title[48];
  snprintf(title, sizeof(title), "GLOBAL STATUSES %u/%u", (unsigned int)(g_global_monitoring_page + 1U), (unsigned int)APP_GLOBAL_MONITORING_PAGE_COUNT);
  lv_obj_t *titleLabel = app_ui_create_label(root, title, 0, 86, APP_UI_WIDTH, &g_style_title_label);
  lv_obj_set_style_text_align(titleLabel, LV_TEXT_ALIGN_CENTER, 0);
  g_monitoring_panel = app_monitoring_create_scroll_panel(root);
  if (g_global_monitoring_page == 0U) app_monitoring_create_rows(g_monitoring_panel, APP_GLOBAL_MONITORING_PAGE1_NAMES, sizeof(APP_GLOBAL_MONITORING_PAGE1_NAMES) / sizeof(APP_GLOBAL_MONITORING_PAGE1_NAMES[0]), APP_MONITORING_GLOBAL_PAGE1_NAME_W, APP_MONITORING_GLOBAL_PAGE1_VALUE_X, APP_MONITORING_GLOBAL_PAGE1_VALUE_W);
  else app_monitoring_create_rows(g_monitoring_panel, APP_GLOBAL_MONITORING_PAGE2_NAMES, sizeof(APP_GLOBAL_MONITORING_PAGE2_NAMES) / sizeof(APP_GLOBAL_MONITORING_PAGE2_NAMES[0]), APP_MONITORING_GLOBAL_PAGE2_NAME_W, APP_MONITORING_GLOBAL_PAGE2_VALUE_X, APP_MONITORING_GLOBAL_PAGE2_VALUE_W);
  g_monitoring_last_refresh_ms = 0;
  app_ui_create_footer(root);
  app_screen_global_statuses_update();
}

static void app_screen_serial_monitoring_update() {
  if (app_state_get().ui.currentScreen != APP_SCREEN_SERIAL_MONITORING) return;
  if (g_monitoring_panel == nullptr) return;
  uint32_t nowMs = millis();
  if (g_monitoring_last_refresh_ms != 0U && nowMs - g_monitoring_last_refresh_ms < APP_MONITORING_REFRESH_MS) return;
  g_monitoring_last_refresh_ms = nowMs;

  const AppState &state = app_state_get();
  const AppEspNowRxStats &rx = app_espnow_rx_stats();
  const AppEspNowProtocolStats &proto = app_espnow_protocol_stats();
  const AppEspNowTxStats &tx = app_espnow_tx_stats();
  const AppCommandState &cmd = state.command;
  char buffer[64];

  if (g_serial_monitoring_page == 0U) {
    app_monitoring_set_value(0, app_demo_current_run_mode_label());
    app_monitoring_set_value(1, app_monitoring_yes_no(state.settings.espNowEnabled));
    app_monitoring_set_value_colored(2, app_espnow_runtime_status_label(app_espnow_runtime_status()), app_espnow_runtime_is_ready() ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_FAIL);
#if APP_ESPNOW_WATCHDOG_ENABLED
    app_monitoring_set_value(3, "ENABLED");
#else
    app_monitoring_set_value_colored(3, "DISABLED", APP_MONITORING_COLOR_WARN);
#endif
    app_monitoring_set_value_colored(4, tx.peerAddOk > 0U ? "YES" : "NO", tx.peerAddOk > 0U ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_WARN);
    snprintf(buffer, sizeof(buffer), "%lu", (unsigned long)ESP.getFreeHeap()); app_monitoring_set_value(5, buffer);

    uint32_t lampsDoorsLastMs =
      app_espnow_decoded_lamps_doors().lastPacketMs;

    app_monitoring_format_rx_age(
      buffer,
      sizeof(buffer),
      lampsDoorsLastMs,
      state.lights.remoteOnline || state.door.online
    );
    app_monitoring_set_value(6, buffer);

    uint32_t radioLastMs =
      app_espnow_decoded_radio().lastPacketMs;

    app_monitoring_format_rx_age(
      buffer,
      sizeof(buffer),
      radioLastMs,
      state.radio.online && state.radio.known
    );
    app_monitoring_set_value(7, buffer);

    app_monitoring_format_age(buffer, sizeof(buffer), state.remoteTelemetry.lastSfxTelemetryMs); app_monitoring_set_value(8, buffer);
    app_monitoring_set_value_colored(9, state.remoteTelemetry.lastSfxTelemetryMs != 0U ? "LIVE" : "NO DATA", state.remoteTelemetry.lastSfxTelemetryMs != 0U ? APP_MONITORING_COLOR_VALUE : APP_MONITORING_COLOR_WARN);
    return;
  }

  if (g_serial_monitoring_page == 1U) {
    app_monitoring_set_uint(0, rx.received); app_monitoring_set_uint(1, rx.queued); app_monitoring_set_uint(2, rx.processed); app_monitoring_set_uint(3, rx.droppedBadLength); app_monitoring_set_uint(4, rx.droppedOverflow);
    app_monitoring_set_uint(5, tx.peerAddOk); app_monitoring_set_uint(6, tx.peerAddFailed); app_monitoring_set_uint(7, tx.sendAttempts); app_monitoring_set_uint(8, tx.sendAccepted); app_monitoring_set_uint(9, tx.sendFailed);
    app_monitoring_set_uint(10, tx.sendCompletedOk); app_monitoring_set_uint(11, tx.sendCompletedFail); app_monitoring_set_uint(12, tx.skippedNotReady); app_monitoring_set_uint(13, tx.unsupportedTarget);
    return;
  }

  app_monitoring_set_uint(0, proto.legacyEventAccepted); app_monitoring_set_uint(1, proto.lampsDoorsStatusAccepted); app_monitoring_set_uint(2, proto.radioStatusAccepted); app_monitoring_set_uint(3, proto.commandAccepted);
  app_monitoring_set_uint(4, proto.rejectedBadLength); app_monitoring_set_uint(5, proto.rejectedBadVersion); app_monitoring_set_uint(6, proto.rejectedBadType); app_monitoring_set_uint(7, proto.rejectedUnknown);
  app_monitoring_set_value(8, cmd.pending ? "YES" : "NO");
  app_monitoring_set_value(9, app_monitoring_command_target_label(cmd.targetModule));
  snprintf(buffer, sizeof(buffer), "%u", (unsigned int)cmd.commandId); app_monitoring_set_value(10, cmd.pending ? buffer : "--");
  snprintf(buffer, sizeof(buffer), "%u", (unsigned int)(cmd.payloadSize > 0U ? cmd.payload[0] : 0U)); app_monitoring_set_value(11, cmd.pending ? buffer : "--");
  snprintf(buffer, sizeof(buffer), "%u", (unsigned int)(cmd.payloadSize > 1U ? cmd.payload[1] : 0U)); app_monitoring_set_value(12, cmd.pending ? buffer : "--");
  if (cmd.pending && cmd.createdMs != 0U) { snprintf(buffer, sizeof(buffer), "%lus", (unsigned long)((millis() - cmd.createdMs) / 1000UL)); app_monitoring_set_value(13, buffer); } else app_monitoring_set_value(13, "--");
}

static void app_screen_serial_monitoring_create() {
  lv_obj_t *root = app_ui_create_root();
  app_ui_create_header(root, false);
  app_monitoring_reset_rows();
  lv_obj_add_flag(root, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(root, app_monitoring_touch_cb, LV_EVENT_PRESSED, nullptr);
  lv_obj_add_event_cb(root, app_monitoring_touch_cb, LV_EVENT_RELEASED, nullptr);
  char title[40];
  snprintf(title, sizeof(title), "SERIAL MONITORING %u/%u", (unsigned int)(g_serial_monitoring_page + 1U), (unsigned int)APP_SERIAL_MONITORING_PAGE_COUNT);
  lv_obj_t *titleLabel = app_ui_create_label(root, title, 0, 86, APP_UI_WIDTH, &g_style_title_label);
  lv_obj_set_style_text_align(titleLabel, LV_TEXT_ALIGN_CENTER, 0);
  g_monitoring_panel = app_monitoring_create_scroll_panel(root);
  if (g_serial_monitoring_page == 0U) app_monitoring_create_rows(g_monitoring_panel, APP_SERIAL_MONITORING_PAGE1_NAMES, sizeof(APP_SERIAL_MONITORING_PAGE1_NAMES) / sizeof(APP_SERIAL_MONITORING_PAGE1_NAMES[0]), APP_MONITORING_SERIAL_NAME_W, APP_MONITORING_SERIAL_VALUE_X, APP_MONITORING_SERIAL_VALUE_W);
  else if (g_serial_monitoring_page == 1U) app_monitoring_create_rows(g_monitoring_panel, APP_SERIAL_MONITORING_PAGE2_NAMES, sizeof(APP_SERIAL_MONITORING_PAGE2_NAMES) / sizeof(APP_SERIAL_MONITORING_PAGE2_NAMES[0]), APP_MONITORING_SERIAL_NAME_W, APP_MONITORING_SERIAL_VALUE_X, APP_MONITORING_SERIAL_VALUE_W);
  else app_monitoring_create_rows(g_monitoring_panel, APP_SERIAL_MONITORING_PAGE3_NAMES, sizeof(APP_SERIAL_MONITORING_PAGE3_NAMES) / sizeof(APP_SERIAL_MONITORING_PAGE3_NAMES[0]), APP_MONITORING_SERIAL_NAME_W, APP_MONITORING_SERIAL_VALUE_X, APP_MONITORING_SERIAL_VALUE_W);
  g_monitoring_last_refresh_ms = 0;
  app_ui_create_footer(root);
  app_screen_serial_monitoring_update();
}

#endif // APP_SCREEN_GLOBAL_STATUSES_H
