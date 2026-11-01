/*
  File: app_screen_local_telemetry.h
  Project: Fallout Central Terminal
  Layer: Application/UI Local Telemetry Screen
  Application UI Version: v0.2.2-scd41-true-co2-fix1
  Status: LOCAL TELEMETRY dashboard reads app_state.localTelemetry and applies screen-local stale-sample watchdog

  Ownership:
  - Own LOCAL TELEMETRY screen layout, labels, status/lore typewriter rendering and visual formatting.
  - Read Local Telemetry values from app_state_local_telemetry().
  - Apply a screen-local stale-sample watchdog while LOCAL TELEMETRY is active.
  - Do not read physical ENS160/AHT21 sensors here.
  - Do not simulate telemetry values here.
  - Do not own persistent settings storage.
  - Do not add Demo mode, ESP-NOW or Global Statuses integration in this screen.

  Dashboard rule:
  - Clock is always visible and never replaced by status messages.
  - Clock colon blinks once per second using a separate centered colon label.
  - Status and lore messages render only inside the fixed lower message area.
  - Status text is rendered with a fast non-blocking typewriter effect.
  - Climate and air-quality values are treated as one dashboard data block.
  - Layout geometry stays stable across all runtime states.

  Data source rule:
  - Temperature, humidity, TVOC, warmup, online/known and runtime state come from app_state.localTelemetry.
  - CARBON DIOXIDE comes from fresh SCD41 true CO2 in app_state.localEnv.
  - ENS160 eco2Ppm remains equivalent CO2 and is not displayed as direct CO2.
  - BARO PRESSURE remains in app_state.localEnv for later screen work.


  Watchdog rule:
  - This screen applies a stale-sample guard only while LOCAL TELEMETRY is active.
  - If app_state.localTelemetry is online/known but lastSampleMs is stale, the screen calls app_state_apply_local_telemetry_no_signal().
  - Demo updates normally keep lastSampleMs fresh.
  - Future real AHT21/ENS160 service must keep lastSampleMs fresh by calling app_state_apply_local_telemetry_sample().

  Font usage:
  - Clock: g_style_giant_label / ShareTech_42.
  - Climate values: g_style_huge_label / ShareTech_32.
  - Climate descriptors under values: g_style_tiny_label / ShareTech_14, dim color.
  - Gas values: g_style_title_label / ShareTech_26.
  - Gas descriptors under values: g_style_tiny_label / ShareTech_14, dim color.
  - Status messages: g_style_body_label / ShareTech_20.

  Change Log:
      v0.2.2-scd41-true-co2-fix1 - 2026-10-27
    - CARBON DIOXIDE now displays fresh SCD41 true CO2 from app_state.localEnv.
    - ENS160 eCO2 remains internal/diagnostic and is not mislabeled as direct CO2.
    - Preserved temperature, humidity, TVOC, layout, colors, messages and existing Local Telemetry watchdog.
    - Split SCD41 true CO2 and ENS160 TVOC value colors.
    - TVOC danger no longer paints a normal true CO2 value red.
    - Preserved existing TVOC/air-quality state messages and thresholds.

    v0.2.1.b-stage9-clock-app-state - 2026-10-01
    - Dashboard clock reads app_state.clock instead of time()/localtime_r().
    - Layout unchanged. Telemetry model unchanged; real AHT21/ENS160 data now arrives from app_local_hw.h.
    
  v0.2.1-local-telemetry-screen-watchdog - 2026-06-24
    - Added screen-local stale-sample watchdog for app_state.localTelemetry.
    - Watchdog converts stale online/known Local Telemetry data to NO SIGNAL using app_state_apply_local_telemetry_no_signal().
    - Added APP_LOCAL_TELEMETRY_TIMEOUT_MS, default 7000 ms.
    - Preserved app_state data source, approved dashboard layout, data-block spacing, status typewriter and blinking clock colon.
    - Preserved screen-local LVGL timer used for dynamic clock/typewriter refresh.
    - No app_demo_mode.h, app_ui_screens.h, app_ui_theme.h, Settings, ESP-NOW, hardware driver or sensor read behavior changed.

  v0.2.0-local-telemetry-app-state-source - 2026-06-24
    - Replaced screen-local mock telemetry values with app_state_local_telemetry() reads.
    - Added formatting helpers for temperatureCx10, humidityRhX10, eco2Ppm and tvocPpb.
    - Mapped AppLocalTelemetryRuntimeState to dashboard status/typewriter messages.
    - Preserved approved dashboard layout, data-block spacing, status typewriter and blinking clock colon.
    - Preserved screen-local LVGL timer used for dynamic clock/typewriter refresh.
    - app_screen_local_telemetry_move_visual_state() is retained as a compatibility no-op; state source is now app_state.
    - No app_ui_screens.h, app_ui_theme.h, Settings, Demo mode, ESP-NOW, hardware driver or sensor read behavior changed.
*/
#ifndef APP_SCREEN_LOCAL_TELEMETRY_H
#define APP_SCREEN_LOCAL_TELEMETRY_H

#include <Arduino.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <lvgl.h>

#define APP_LOCAL_TELEMETRY_TITLE_Y 74
#define APP_LOCAL_TELEMETRY_CLOCK_Y 112

#define APP_LOCAL_TELEMETRY_CLIMATE_VALUE_Y 166
#define APP_LOCAL_TELEMETRY_CLIMATE_LABEL_Y 198
#define APP_LOCAL_TELEMETRY_TEMP_X 44
#define APP_LOCAL_TELEMETRY_HUM_X 246
#define APP_LOCAL_TELEMETRY_CLIMATE_W 158

#define APP_LOCAL_TELEMETRY_GAS_VALUE_Y 220
#define APP_LOCAL_TELEMETRY_GAS_LABEL_Y 248
#define APP_LOCAL_TELEMETRY_CO2_X 42
#define APP_LOCAL_TELEMETRY_TOXINS_X 246
#define APP_LOCAL_TELEMETRY_GAS_W 160

#define APP_LOCAL_TELEMETRY_MESSAGE_X 34
#define APP_LOCAL_TELEMETRY_MESSAGE_Y 278
#define APP_LOCAL_TELEMETRY_MESSAGE_W 380
#define APP_LOCAL_TELEMETRY_MESSAGE_ROW_H 22

#define APP_LOCAL_TELEMETRY_LINE_X 28
#define APP_LOCAL_TELEMETRY_LINE_W 392
#define APP_LOCAL_TELEMETRY_CLOCK_SEPARATOR_Y 158
#define APP_LOCAL_TELEMETRY_CLIMATE_SEPARATOR_Y 214
#define APP_LOCAL_TELEMETRY_GAS_SEPARATOR_Y 270
#define APP_LOCAL_TELEMETRY_STATUS_SEPARATOR_Y 328

#define APP_LOCAL_TELEMETRY_TIMER_MS 50UL
#define APP_LOCAL_TELEMETRY_CLOCK_UPDATE_MS 250UL
#define APP_LOCAL_TELEMETRY_STATUS_TYPE_MS 50UL
#define APP_LOCAL_TELEMETRY_STATUS_HOLD_MS 59000UL
#define APP_LOCAL_TELEMETRY_LORE_EVENT_CHANCE 20U
#define APP_LOCAL_TELEMETRY_STATUS_BUFFER_SIZE 96
#define APP_LOCAL_TELEMETRY_TIMEOUT_MS 7000UL
#define APP_LOCAL_TELEMETRY_SCD41_TIMEOUT_MS 15000UL

enum AppLocalTelemetryScreenMessageKind : uint8_t {
  APP_LOCAL_TELEMETRY_SCREEN_MESSAGE_NORMAL = 0,
  APP_LOCAL_TELEMETRY_SCREEN_MESSAGE_LORE,
  APP_LOCAL_TELEMETRY_SCREEN_MESSAGE_FIXED
};

struct AppLocalTelemetryMessagePair {
  const char *line1;
  const char *line2;
};

static bool app_screen_local_telemetry_is_active();
static void app_screen_local_telemetry_mark_inactive();
static void app_screen_local_telemetry_create();
static void app_screen_local_telemetry_update();
static void app_screen_local_telemetry_back();
static void app_screen_local_telemetry_move_visual_state(int8_t delta);
static void app_screen_local_telemetry_timer_cb(lv_timer_t *timer);

static const AppLocalTelemetryMessagePair APP_LOCAL_TELEMETRY_NOMINAL_MESSAGES[] = {
  { "STATUS: ALL SYSTEMS GREEN", "HAVE A WONDERFUL DAY!" },
  { "STATUS: PREPARED FOR THE FUTURE!", "ALL LIFE SUPPORT IS NOMINAL" },
  { "STATUS: SECURE ENVIRONMENT", "NO OUTSIDE CONTAMINATION" },
  { "STATUS: VAULT COMFORT OPTIMAL", "SYSTEM MONITORING ACTIVE…" }
};

static const AppLocalTelemetryMessagePair APP_LOCAL_TELEMETRY_LORE_MESSAGES[] = {
  { "WARNING: RADIATION DETECTED", "TAKE RAD-X OR RADAWAY NOW!" },
  { "HAZARD: RAD OUTBREAK SEC-7", "HAZMAT SUIT HIGHLY RECOMMENDED" },
  { "ALERT: RADROACH INFESTATION", "IN VENTILATION SHAFT 4-B" },
  { "ERROR: WATER CHIP MALFUNCTION", "REPLACEMENT REQUIRED: 150 DAYS" },
  { "NOTICE: SCHEDULED DRILL ACTIVE", "DO NOT PANIC. STAY AT WORKPLACE" }
};

static bool g_local_telemetry_active = false;
static lv_timer_t *g_local_telemetry_update_timer = nullptr;
static uint32_t g_local_telemetry_last_clock_ms = 0;
static bool g_local_telemetry_clock_colon_visible = true;
static uint8_t g_local_telemetry_nominal_message_index = 0;
static uint8_t g_local_telemetry_lore_message_index = 0;
static bool g_local_telemetry_show_lore_message = false;
static AppLocalTelemetryRuntimeState g_local_telemetry_last_state = APP_LOCAL_TELEMETRY_STATE_UNKNOWN;
static AppLocalTelemetryScreenMessageKind g_local_telemetry_message_kind = APP_LOCAL_TELEMETRY_SCREEN_MESSAGE_FIXED;

static char g_local_telemetry_status_target_1[APP_LOCAL_TELEMETRY_STATUS_BUFFER_SIZE] = "";
static char g_local_telemetry_status_target_2[APP_LOCAL_TELEMETRY_STATUS_BUFFER_SIZE] = "";
static uint32_t g_local_telemetry_status_type_started_ms = 0;
static uint32_t g_local_telemetry_status_complete_ms = 0;
static bool g_local_telemetry_status_type_complete = false;

static lv_point_t g_local_telemetry_touch_start_point;
static bool g_local_telemetry_touch_tracking = false;
static bool g_local_telemetry_touch_swipe_detected = false;

static lv_obj_t *g_local_telemetry_title_label = nullptr;
static lv_obj_t *g_local_telemetry_clock_base_label = nullptr;
static lv_obj_t *g_local_telemetry_clock_colon_label = nullptr;
static lv_obj_t *g_local_telemetry_temp_label = nullptr;
static lv_obj_t *g_local_telemetry_humidity_label = nullptr;
static lv_obj_t *g_local_telemetry_temp_value_label = nullptr;
static lv_obj_t *g_local_telemetry_humidity_value_label = nullptr;
static lv_obj_t *g_local_telemetry_co2_label = nullptr;
static lv_obj_t *g_local_telemetry_toxins_label = nullptr;
static lv_obj_t *g_local_telemetry_co2_value_label = nullptr;
static lv_obj_t *g_local_telemetry_toxins_value_label = nullptr;
static lv_obj_t *g_local_telemetry_message_1_label = nullptr;
static lv_obj_t *g_local_telemetry_message_2_label = nullptr;

static bool app_screen_local_telemetry_is_active() {
  return g_local_telemetry_active;
}

static void app_screen_local_telemetry_mark_inactive() {
  g_local_telemetry_active = false;
  if (g_local_telemetry_update_timer != nullptr) {
    lv_timer_del(g_local_telemetry_update_timer);
    g_local_telemetry_update_timer = nullptr;
  }
}

static lv_color_t app_local_telemetry_normal_color() { return app_ui_color_primary(); }
static lv_color_t app_local_telemetry_dim_color() { return app_ui_color_secondary(); }
static lv_color_t app_local_telemetry_alarm_color() { return app_ui_color_error(); }

static void app_local_telemetry_set_label_color(lv_obj_t *label, lv_color_t color) {
  if (label != nullptr) lv_obj_set_style_text_color(label, color, 0);
}

static lv_obj_t *app_local_telemetry_create_label(lv_obj_t *root, const char *text, int16_t x, int16_t y, int16_t w, lv_style_t *style) {
  lv_obj_t *label = app_ui_create_label(root, text, x, y, w, style);
  lv_label_set_long_mode(label, LV_LABEL_LONG_CLIP);
  return label;
}

static void app_local_telemetry_create_separator(lv_obj_t *root, int16_t y) {
  lv_obj_t *line = lv_obj_create(root);
  lv_obj_remove_style_all(line);
  lv_obj_set_pos(line, APP_LOCAL_TELEMETRY_LINE_X, y);
  lv_obj_set_size(line, APP_LOCAL_TELEMETRY_LINE_W, 1);
  lv_obj_set_style_bg_color(line, app_local_telemetry_dim_color(), 0);
  lv_obj_set_style_bg_opa(line, LV_OPA_70, 0);
  lv_obj_clear_flag(line, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_clear_flag(line, LV_OBJ_FLAG_SCROLLABLE);
}

static void app_local_telemetry_apply_watchdog() {
  AppLocalTelemetryState &lt = app_state_local_telemetry_mutable();

  if (!lt.online && !lt.known) return;

  if (lt.lastSampleMs == 0U) {
    app_state_apply_local_telemetry_no_signal();
    return;
  }

  if (millis() - lt.lastSampleMs >= APP_LOCAL_TELEMETRY_TIMEOUT_MS) {
    app_state_apply_local_telemetry_no_signal();
  }
}

static void app_local_telemetry_copy_prefix(char *dst, size_t dstSize, const char *src, uint16_t count) {
  if (dst == nullptr || dstSize == 0) return;
  if (src == nullptr) src = "";
  size_t srcLen = strlen(src);
  size_t copyLen = count;
  if (copyLen > srcLen) copyLen = srcLen;
  if (copyLen >= dstSize) copyLen = dstSize - 1;
  memcpy(dst, src, copyLen);
  dst[copyLen] = '\0';
}

static void app_local_telemetry_format_cx10(char *buffer, size_t bufferSize, bool known, int16_t valueCx10, const char *suffix) {
  if (buffer == nullptr || bufferSize == 0) return;
  if (!known) {
    snprintf(buffer, bufferSize, "--.-%s", suffix != nullptr ? suffix : "");
    return;
  }

  bool negative = valueCx10 < 0;
  int16_t absValue = negative ? (int16_t)(-valueCx10) : valueCx10;
  snprintf(buffer, bufferSize, "%s%d.%d%s", negative ? "-" : "", (int)(absValue / 10), (int)(absValue % 10), suffix != nullptr ? suffix : "");
}

static void app_local_telemetry_format_u16(char *buffer, size_t bufferSize, bool known, uint16_t value, const char *suffix) {
  if (buffer == nullptr || bufferSize == 0) return;
  if (!known) {
    snprintf(buffer, bufferSize, "NO DATA");
    return;
  }
  snprintf(buffer, bufferSize, "%u%s", (unsigned int)value, suffix != nullptr ? suffix : "");
}

static void app_local_telemetry_update_typewriter() {
  if (g_local_telemetry_message_1_label == nullptr || g_local_telemetry_message_2_label == nullptr) return;

  uint16_t len1 = (uint16_t)strlen(g_local_telemetry_status_target_1);
  uint16_t len2 = (uint16_t)strlen(g_local_telemetry_status_target_2);
  uint16_t totalLen = len1 + len2;

  if (totalLen == 0) {
    lv_label_set_text(g_local_telemetry_message_1_label, "");
    lv_label_set_text(g_local_telemetry_message_2_label, "");
    g_local_telemetry_status_type_complete = true;
    return;
  }

  uint32_t now = millis();
  uint16_t visible = (uint16_t)((now - g_local_telemetry_status_type_started_ms) / APP_LOCAL_TELEMETRY_STATUS_TYPE_MS);
  if (visible > totalLen) visible = totalLen;

  char line1[APP_LOCAL_TELEMETRY_STATUS_BUFFER_SIZE];
  char line2[APP_LOCAL_TELEMETRY_STATUS_BUFFER_SIZE];

  if (visible <= len1) {
    app_local_telemetry_copy_prefix(line1, sizeof(line1), g_local_telemetry_status_target_1, visible);
    line2[0] = '\0';
  } else {
    app_local_telemetry_copy_prefix(line1, sizeof(line1), g_local_telemetry_status_target_1, len1);
    app_local_telemetry_copy_prefix(line2, sizeof(line2), g_local_telemetry_status_target_2, visible - len1);
  }

  lv_label_set_text(g_local_telemetry_message_1_label, line1);
  lv_label_set_text(g_local_telemetry_message_2_label, line2);

  if (visible >= totalLen && !g_local_telemetry_status_type_complete) {
    g_local_telemetry_status_type_complete = true;
    g_local_telemetry_status_complete_ms = now;
  }
}

static void app_local_telemetry_set_message(const char *line1, const char *line2, lv_color_t color, AppLocalTelemetryScreenMessageKind kind) {
  if (line1 == nullptr) line1 = "";
  if (line2 == nullptr) line2 = "";

  bool changed = (strncmp(g_local_telemetry_status_target_1, line1, APP_LOCAL_TELEMETRY_STATUS_BUFFER_SIZE) != 0) ||
                 (strncmp(g_local_telemetry_status_target_2, line2, APP_LOCAL_TELEMETRY_STATUS_BUFFER_SIZE) != 0) ||
                 (g_local_telemetry_message_kind != kind);

  if (changed) {
    strncpy(g_local_telemetry_status_target_1, line1, APP_LOCAL_TELEMETRY_STATUS_BUFFER_SIZE - 1);
    g_local_telemetry_status_target_1[APP_LOCAL_TELEMETRY_STATUS_BUFFER_SIZE - 1] = '\0';
    strncpy(g_local_telemetry_status_target_2, line2, APP_LOCAL_TELEMETRY_STATUS_BUFFER_SIZE - 1);
    g_local_telemetry_status_target_2[APP_LOCAL_TELEMETRY_STATUS_BUFFER_SIZE - 1] = '\0';
    g_local_telemetry_message_kind = kind;
    g_local_telemetry_status_type_started_ms = millis();
    g_local_telemetry_status_complete_ms = 0;
    g_local_telemetry_status_type_complete = false;
  }

  app_local_telemetry_set_label_color(g_local_telemetry_message_1_label, color);
  app_local_telemetry_set_label_color(g_local_telemetry_message_2_label, color);
  app_local_telemetry_update_typewriter();
}

static void app_local_telemetry_update_clock(bool forceUpdate) {
  if (g_local_telemetry_clock_base_label == nullptr || g_local_telemetry_clock_colon_label == nullptr) return;

  uint32_t now = millis();
  if (!forceUpdate && g_local_telemetry_last_clock_ms != 0 && now - g_local_telemetry_last_clock_ms < APP_LOCAL_TELEMETRY_CLOCK_UPDATE_MS) return;
  g_local_telemetry_last_clock_ms = now;
  g_local_telemetry_clock_colon_visible = ((now / 1000UL) % 2UL) == 0UL;

  uint8_t hour = 19;
  uint8_t minute = 57;
  const AppClockState &clock = app_state_clock();
  if (clock.valid) {
    hour = clock.hour;
    minute = clock.minute;
  }

  char baseText[8];
  snprintf(baseText, sizeof(baseText), "%02u %02u", (unsigned int)hour, (unsigned int)minute);
  lv_label_set_text(g_local_telemetry_clock_base_label, baseText);
  lv_label_set_text(g_local_telemetry_clock_colon_label, g_local_telemetry_clock_colon_visible ? ":" : "");
}

static void app_local_telemetry_reset_typewriter() {
  g_local_telemetry_status_target_1[0] = '\0';
  g_local_telemetry_status_target_2[0] = '\0';
  g_local_telemetry_status_type_complete = false;
  g_local_telemetry_status_complete_ms = 0;
  g_local_telemetry_message_kind = APP_LOCAL_TELEMETRY_SCREEN_MESSAGE_FIXED;
}

static void app_screen_local_telemetry_move_visual_state(int8_t delta) {
  (void)delta;
  app_audio_ui_request_ui_click(app_state_settings().uiClicksEnabled);
  // Compatibility hook: LOCAL TELEMETRY runtime state is now sourced from app_state.localTelemetry.
}

static void app_screen_local_telemetry_back() {
  app_audio_ui_request_menu_beep(app_state_settings().menuBeepEnabled);
  app_screen_local_telemetry_mark_inactive();
  app_ui_show_screen(APP_SCREEN_MODE);
}

static void app_screen_local_telemetry_touch_cb(lv_event_t *event) {
  lv_event_code_t code = lv_event_get_code(event);
  if (code == LV_EVENT_PRESSED) {
    g_local_telemetry_touch_swipe_detected = false;
    g_local_telemetry_touch_tracking = app_ui_get_active_touch_point(&g_local_telemetry_touch_start_point);
    return;
  }
  if (code != LV_EVENT_RELEASED || !g_local_telemetry_touch_tracking) return;
  g_local_telemetry_touch_tracking = false;
  lv_point_t endPoint;
  if (!app_ui_get_active_touch_point(&endPoint)) return;
  lv_dir_t direction;
  if (!app_ui_decode_swipe(g_local_telemetry_touch_start_point, endPoint, &direction)) return;
  g_local_telemetry_touch_swipe_detected = true;
  if (direction == LV_DIR_LEFT) app_screen_local_telemetry_back();
  else if (direction == LV_DIR_BOTTOM || direction == LV_DIR_RIGHT) app_screen_local_telemetry_move_visual_state(1);
  else if (direction == LV_DIR_TOP) app_screen_local_telemetry_move_visual_state(-1);
}

static bool app_local_telemetry_status_ready_for_next_message() {
  if (!g_local_telemetry_status_type_complete) return false;
  if (g_local_telemetry_status_complete_ms == 0) return false;
  return millis() - g_local_telemetry_status_complete_ms >= APP_LOCAL_TELEMETRY_STATUS_HOLD_MS;
}

static void app_local_telemetry_select_next_nominal_message_if_ready() {
  bool noMessageYet = (g_local_telemetry_status_target_1[0] == '\0' && g_local_telemetry_status_target_2[0] == '\0');
  bool nominalOrLore = (g_local_telemetry_message_kind == APP_LOCAL_TELEMETRY_SCREEN_MESSAGE_NORMAL || g_local_telemetry_message_kind == APP_LOCAL_TELEMETRY_SCREEN_MESSAGE_LORE);
  if (!noMessageYet && nominalOrLore && !app_local_telemetry_status_ready_for_next_message()) return;

  if (random(0, 100) < APP_LOCAL_TELEMETRY_LORE_EVENT_CHANCE) {
    g_local_telemetry_show_lore_message = true;
    g_local_telemetry_lore_message_index = (uint8_t)random(0, sizeof(APP_LOCAL_TELEMETRY_LORE_MESSAGES) / sizeof(APP_LOCAL_TELEMETRY_LORE_MESSAGES[0]));
  } else {
    g_local_telemetry_show_lore_message = false;
    if (!noMessageYet && nominalOrLore) {
      g_local_telemetry_nominal_message_index++;
      if (g_local_telemetry_nominal_message_index >= (sizeof(APP_LOCAL_TELEMETRY_NOMINAL_MESSAGES) / sizeof(APP_LOCAL_TELEMETRY_NOMINAL_MESSAGES[0]))) {
        g_local_telemetry_nominal_message_index = 0;
      }
    }
  }
}

static void app_local_telemetry_set_state_message(AppLocalTelemetryRuntimeState state, lv_color_t normalColor, lv_color_t alarmColor) {
  switch (state) {
    case APP_LOCAL_TELEMETRY_STATE_WARMUP:
      app_local_telemetry_set_message("[!] NOTICE: GAS SENSOR WARMING UP", "DATA WILL STABILIZE SOON", normalColor, APP_LOCAL_TELEMETRY_SCREEN_MESSAGE_FIXED);
      break;
    case APP_LOCAL_TELEMETRY_STATE_WARNING_CO2:
      app_local_telemetry_set_message("[!] ALERT: CO2 LEVEL ELEVATED", "CHECK VENTILATION SYSTEM!", normalColor, APP_LOCAL_TELEMETRY_SCREEN_MESSAGE_FIXED);
      break;
    case APP_LOCAL_TELEMETRY_STATE_WARNING_TVOC:
      app_local_telemetry_set_message("[!] ALERT: ELEVATED TVOC LEVELS", "VENTILATION PURGE RECOMMENDED", normalColor, APP_LOCAL_TELEMETRY_SCREEN_MESSAGE_FIXED);
      break;
    case APP_LOCAL_TELEMETRY_STATE_DANGER_TOXIC:
      app_local_telemetry_set_message("[!!!] HAZARD: TOXIC PARTICLES", "LEAVE PREMISES IMMEDIATELY!", alarmColor, APP_LOCAL_TELEMETRY_SCREEN_MESSAGE_FIXED);
      break;
    case APP_LOCAL_TELEMETRY_STATE_DANGER_CRITICAL:
      app_local_telemetry_set_message("[!!!] CRITICAL: AIR CONTAMINATION", "LOCKDOWN INITIATED. EVACUATE!", alarmColor, APP_LOCAL_TELEMETRY_SCREEN_MESSAGE_FIXED);
      break;
    case APP_LOCAL_TELEMETRY_STATE_NO_SIGNAL:
    case APP_LOCAL_TELEMETRY_STATE_UNKNOWN:
      app_local_telemetry_set_message("[!] LOCAL SENSOR BUS OFFLINE", "WAITING FOR TELEMETRY SOURCE...", normalColor, APP_LOCAL_TELEMETRY_SCREEN_MESSAGE_FIXED);
      break;
    case APP_LOCAL_TELEMETRY_STATE_NOMINAL:
    default:
      app_local_telemetry_select_next_nominal_message_if_ready();
      if (g_local_telemetry_show_lore_message) {
        app_local_telemetry_set_message(APP_LOCAL_TELEMETRY_LORE_MESSAGES[g_local_telemetry_lore_message_index].line1, APP_LOCAL_TELEMETRY_LORE_MESSAGES[g_local_telemetry_lore_message_index].line2, normalColor, APP_LOCAL_TELEMETRY_SCREEN_MESSAGE_LORE);
      } else {
        app_local_telemetry_set_message(APP_LOCAL_TELEMETRY_NOMINAL_MESSAGES[g_local_telemetry_nominal_message_index].line1, APP_LOCAL_TELEMETRY_NOMINAL_MESSAGES[g_local_telemetry_nominal_message_index].line2, normalColor, APP_LOCAL_TELEMETRY_SCREEN_MESSAGE_NORMAL);
      }
      break;
  }
}

static bool app_local_telemetry_scd41_co2_fresh(
  const AppLocalEnvRawState &env,
  uint32_t now
) {
  if (!env.scd41Known || !env.scd41Co2Known) return false;
  if (env.scd41LastSampleMs == 0U) return false;
  return (now - env.scd41LastSampleMs) < APP_LOCAL_TELEMETRY_SCD41_TIMEOUT_MS;
}

static void app_local_telemetry_apply_values() {
  if (!g_local_telemetry_active) return;

  app_local_telemetry_apply_watchdog();

  const AppLocalTelemetryState &lt = app_state_local_telemetry();
  const AppLocalEnvRawState &env = app_state_local_env();
  const uint32_t now = millis();
  const bool trueCo2Fresh = app_local_telemetry_scd41_co2_fresh(env, now);

  lv_color_t normalColor = app_local_telemetry_normal_color();
  lv_color_t dimColor = app_local_telemetry_dim_color();
  lv_color_t alarmColor = app_local_telemetry_alarm_color();
  lv_color_t co2ValueColor = normalColor;
  lv_color_t tvocValueColor = normalColor;
  lv_color_t messageColor = normalColor;

  app_local_telemetry_update_clock(false);

  AppLocalTelemetryRuntimeState state = lt.state;
  if (!lt.online || !lt.known) state = APP_LOCAL_TELEMETRY_STATE_NO_SIGNAL;
  if (state != g_local_telemetry_last_state) {
    g_local_telemetry_last_state = state;
    app_local_telemetry_reset_typewriter();
  }

  char tempText[16];
  char humText[16];
  char co2Text[16];
  char tvocText[16];

  app_local_telemetry_format_cx10(
    tempText, sizeof(tempText), lt.temperatureKnown, lt.temperatureCx10, "°C"
  );
  app_local_telemetry_format_cx10(
    humText, sizeof(humText), lt.humidityKnown, (int16_t)lt.humidityRhX10, "%"
  );
  app_local_telemetry_format_u16(
    co2Text, sizeof(co2Text), trueCo2Fresh, env.scd41Co2Ppm, " PPM"
  );
  app_local_telemetry_format_u16(
    tvocText, sizeof(tvocText), lt.tvocKnown, lt.tvocPpb, " PPB"
  );

  if (state == APP_LOCAL_TELEMETRY_STATE_WARMUP && !lt.tvocKnown) {
    snprintf(tvocText, sizeof(tvocText), "WARM");
  }

  // SCD41 validity is independent of ENS160/AHT21/BMP280 Local Telemetry state.
  // Never replace missing true CO2 with ENS160 eCO2.
  if (!trueCo2Fresh) {
    snprintf(co2Text, sizeof(co2Text), "NO DATA");
  }

  if (state == APP_LOCAL_TELEMETRY_STATE_NO_SIGNAL ||
      state == APP_LOCAL_TELEMETRY_STATE_UNKNOWN) {
    snprintf(tvocText, sizeof(tvocText), "NO DATA");
  }

  // True CO2 and TVOC are independent measurements and must not share one alarm color.
  if (!trueCo2Fresh) {
    co2ValueColor = dimColor;
  } else if (env.scd41Co2Ppm >= APP_LOCAL_TELEMETRY_CO2_DANGER_PPM) {
    co2ValueColor = alarmColor;
  }

  if (!lt.tvocKnown ||
      state == APP_LOCAL_TELEMETRY_STATE_NO_SIGNAL ||
      state == APP_LOCAL_TELEMETRY_STATE_UNKNOWN) {
    tvocValueColor = dimColor;
  } else if (lt.tvocPpb >= APP_LOCAL_TELEMETRY_TVOC_DANGER_PPB) {
    tvocValueColor = alarmColor;
  }

  if (state == APP_LOCAL_TELEMETRY_STATE_DANGER_TOXIC ||
      state == APP_LOCAL_TELEMETRY_STATE_DANGER_CRITICAL) {
    messageColor = alarmColor;
  }

  lv_label_set_text(g_local_telemetry_temp_value_label, tempText);
  lv_label_set_text(g_local_telemetry_humidity_value_label, humText);
  lv_label_set_text(g_local_telemetry_co2_value_label, co2Text);
  lv_label_set_text(g_local_telemetry_toxins_value_label, tvocText);

  app_local_telemetry_set_state_message(state, normalColor, alarmColor);

  app_local_telemetry_set_label_color(g_local_telemetry_clock_base_label, normalColor);
  app_local_telemetry_set_label_color(g_local_telemetry_clock_colon_label, normalColor);
  app_local_telemetry_set_label_color(g_local_telemetry_temp_label, dimColor);
  app_local_telemetry_set_label_color(g_local_telemetry_humidity_label, dimColor);
  app_local_telemetry_set_label_color(g_local_telemetry_temp_value_label, normalColor);
  app_local_telemetry_set_label_color(g_local_telemetry_humidity_value_label, normalColor);
  app_local_telemetry_set_label_color(g_local_telemetry_co2_label, dimColor);
  app_local_telemetry_set_label_color(g_local_telemetry_toxins_label, dimColor);
  app_local_telemetry_set_label_color(
    g_local_telemetry_co2_value_label,
    co2ValueColor
  );
  app_local_telemetry_set_label_color(
    g_local_telemetry_toxins_value_label,
    tvocValueColor
  );
  app_local_telemetry_set_label_color(g_local_telemetry_message_1_label, messageColor);
  app_local_telemetry_set_label_color(g_local_telemetry_message_2_label, messageColor);
}

static void app_screen_local_telemetry_timer_cb(lv_timer_t *timer) {
  if (timer != g_local_telemetry_update_timer) return;
  if (!g_local_telemetry_active || app_state_get().ui.currentScreen != APP_SCREEN_MODE) {
    app_screen_local_telemetry_mark_inactive();
    return;
  }
  app_local_telemetry_apply_values();
}

static void app_screen_local_telemetry_create() {
  app_state_set_current_screen(APP_SCREEN_MODE);
  g_local_telemetry_active = true;
  g_local_telemetry_touch_tracking = false;
  g_local_telemetry_touch_swipe_detected = false;
  g_local_telemetry_last_clock_ms = 0;
  g_local_telemetry_last_state = APP_LOCAL_TELEMETRY_STATE_UNKNOWN;
  app_local_telemetry_reset_typewriter();

  if (g_local_telemetry_update_timer != nullptr) {
    lv_timer_del(g_local_telemetry_update_timer);
    g_local_telemetry_update_timer = nullptr;
  }

  lv_obj_t *root = app_ui_create_root();
  app_ui_create_header(root, false);
  app_ui_create_footer(root);
  lv_obj_add_flag(root, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(root, app_screen_local_telemetry_touch_cb, LV_EVENT_PRESSED, nullptr);
  lv_obj_add_event_cb(root, app_screen_local_telemetry_touch_cb, LV_EVENT_RELEASED, nullptr);

  g_local_telemetry_title_label = app_local_telemetry_create_label(root, "LOCAL TELEMETRY", 0, APP_LOCAL_TELEMETRY_TITLE_Y, APP_UI_WIDTH, &g_style_title_label);
  lv_obj_set_style_text_align(g_local_telemetry_title_label, LV_TEXT_ALIGN_CENTER, 0);

  g_local_telemetry_clock_base_label = app_local_telemetry_create_label(root, "19 57", 0, APP_LOCAL_TELEMETRY_CLOCK_Y, APP_UI_WIDTH, &g_style_giant_label);
  lv_obj_set_style_text_align(g_local_telemetry_clock_base_label, LV_TEXT_ALIGN_CENTER, 0);
  g_local_telemetry_clock_colon_label = app_local_telemetry_create_label(root, ":", 0, APP_LOCAL_TELEMETRY_CLOCK_Y, APP_UI_WIDTH, &g_style_giant_label);
  lv_obj_set_style_text_align(g_local_telemetry_clock_colon_label, LV_TEXT_ALIGN_CENTER, 0);
  app_local_telemetry_create_separator(root, APP_LOCAL_TELEMETRY_CLOCK_SEPARATOR_Y);

  g_local_telemetry_temp_value_label = app_local_telemetry_create_label(root, "--.-°C", APP_LOCAL_TELEMETRY_TEMP_X, APP_LOCAL_TELEMETRY_CLIMATE_VALUE_Y, APP_LOCAL_TELEMETRY_CLIMATE_W, &g_style_huge_label);
  lv_obj_set_style_text_align(g_local_telemetry_temp_value_label, LV_TEXT_ALIGN_CENTER, 0);
  g_local_telemetry_humidity_value_label = app_local_telemetry_create_label(root, "--.-%", APP_LOCAL_TELEMETRY_HUM_X, APP_LOCAL_TELEMETRY_CLIMATE_VALUE_Y, APP_LOCAL_TELEMETRY_CLIMATE_W, &g_style_huge_label);
  lv_obj_set_style_text_align(g_local_telemetry_humidity_value_label, LV_TEXT_ALIGN_CENTER, 0);
  g_local_telemetry_temp_label = app_local_telemetry_create_label(root, "TEMPERATURE", APP_LOCAL_TELEMETRY_TEMP_X, APP_LOCAL_TELEMETRY_CLIMATE_LABEL_Y, APP_LOCAL_TELEMETRY_CLIMATE_W, &g_style_tiny_label);
  lv_obj_set_style_text_align(g_local_telemetry_temp_label, LV_TEXT_ALIGN_CENTER, 0);
  g_local_telemetry_humidity_label = app_local_telemetry_create_label(root, "HUMIDITY", APP_LOCAL_TELEMETRY_HUM_X, APP_LOCAL_TELEMETRY_CLIMATE_LABEL_Y, APP_LOCAL_TELEMETRY_CLIMATE_W, &g_style_tiny_label);
  lv_obj_set_style_text_align(g_local_telemetry_humidity_label, LV_TEXT_ALIGN_CENTER, 0);

  // Climate and air-quality metrics are intentionally grouped as one dashboard data block.
  // app_local_telemetry_create_separator(root, APP_LOCAL_TELEMETRY_CLIMATE_SEPARATOR_Y);

  g_local_telemetry_co2_value_label = app_local_telemetry_create_label(root, "NO DATA", APP_LOCAL_TELEMETRY_CO2_X, APP_LOCAL_TELEMETRY_GAS_VALUE_Y, APP_LOCAL_TELEMETRY_GAS_W, &g_style_title_label);
  lv_obj_set_style_text_align(g_local_telemetry_co2_value_label, LV_TEXT_ALIGN_CENTER, 0);
  g_local_telemetry_toxins_value_label = app_local_telemetry_create_label(root, "NO DATA", APP_LOCAL_TELEMETRY_TOXINS_X, APP_LOCAL_TELEMETRY_GAS_VALUE_Y, APP_LOCAL_TELEMETRY_GAS_W, &g_style_title_label);
  lv_obj_set_style_text_align(g_local_telemetry_toxins_value_label, LV_TEXT_ALIGN_CENTER, 0);
  g_local_telemetry_co2_label = app_local_telemetry_create_label(root, "CARBON DIOXIDE", APP_LOCAL_TELEMETRY_CO2_X, APP_LOCAL_TELEMETRY_GAS_LABEL_Y, APP_LOCAL_TELEMETRY_GAS_W, &g_style_tiny_label);
  lv_obj_set_style_text_align(g_local_telemetry_co2_label, LV_TEXT_ALIGN_CENTER, 0);
  g_local_telemetry_toxins_label = app_local_telemetry_create_label(root, "TOXIC PARTICLES", APP_LOCAL_TELEMETRY_TOXINS_X, APP_LOCAL_TELEMETRY_GAS_LABEL_Y, APP_LOCAL_TELEMETRY_GAS_W, &g_style_tiny_label);
  lv_obj_set_style_text_align(g_local_telemetry_toxins_label, LV_TEXT_ALIGN_CENTER, 0);
  app_local_telemetry_create_separator(root, APP_LOCAL_TELEMETRY_GAS_SEPARATOR_Y);

  g_local_telemetry_message_1_label = app_local_telemetry_create_label(root, "", APP_LOCAL_TELEMETRY_MESSAGE_X, APP_LOCAL_TELEMETRY_MESSAGE_Y, APP_LOCAL_TELEMETRY_MESSAGE_W, &g_style_body_label);
  lv_obj_set_style_text_align(g_local_telemetry_message_1_label, LV_TEXT_ALIGN_CENTER, 0);
  g_local_telemetry_message_2_label = app_local_telemetry_create_label(root, "", APP_LOCAL_TELEMETRY_MESSAGE_X, APP_LOCAL_TELEMETRY_MESSAGE_Y + APP_LOCAL_TELEMETRY_MESSAGE_ROW_H, APP_LOCAL_TELEMETRY_MESSAGE_W, &g_style_body_label);
  lv_obj_set_style_text_align(g_local_telemetry_message_2_label, LV_TEXT_ALIGN_CENTER, 0);
  app_local_telemetry_create_separator(root, APP_LOCAL_TELEMETRY_STATUS_SEPARATOR_Y);

  app_local_telemetry_update_clock(true);
  app_local_telemetry_apply_values();
  g_local_telemetry_update_timer = lv_timer_create(app_screen_local_telemetry_timer_cb, APP_LOCAL_TELEMETRY_TIMER_MS, nullptr);
}

static void app_screen_local_telemetry_update() {
  if (!g_local_telemetry_active) return;
  if (app_state_get().ui.currentScreen != APP_SCREEN_MODE) return;
  app_local_telemetry_apply_values();
}

#endif // APP_SCREEN_LOCAL_TELEMETRY_H
