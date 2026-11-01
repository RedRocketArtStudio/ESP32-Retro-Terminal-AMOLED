/*
  File: app_ui_screens.h
  Project: Fallout Central Terminal
  Layer: Application/UI Screens
  Application UI Version: v0.7.2-system-utilities-router-final
  Status: SYSTEM UTILITIES menu finalized with LOCAL TELEMETRY, ATOMIC COMMAND, HOLOTAPE READER and LOCK TERMINAL sub-views

  Ownership:
  - Own screen flow, boot loading/splash flow, main menu navigation and centralized swipe routing.
  - Include app_screen_device_controls.h after shared touch helpers.
  - Do not own persistent settings storage.
  - Do not own ESP-NOW protocol or hardware initialization.

  Change Log:
    v-next-stage9-input-service - 2026-10-01
    - Extracted app_ui_route_direction() from app_ui_main_menu_touch_cb; routing chain moved 1:1.
    - Added app_ui_input_to_direction(), app_ui_route_input() and app_ui_input_service().
    - Physical buttons: first press while dim/off only wakes the display; buttons ignored on BOOT screens.
    - Button-only actions: DOOR (ENTER = press), RADIO (UP = PREV, DOWN = NEXT, ENTER = PLAY/STOP),
      LOCK TERMINAL (any button = back), GLOBAL/SERIAL monitoring (scroll / page).
    - Touch swipe behavior unchanged.
    - Fix1: restored "//" on the input service comment line (compile error "expected unqualified-id before '/'").
    
    v0.7.2-system-utilities-router-final - 2026-06-25
    - Expanded SYSTEM UTILITIES submenu from 1 item to 4 items: LOCAL TELEMETRY, ATOMIC COMMAND, HOLOTAPE READER, LOCK TERMINAL.
    - Routed ATOMIC COMMAND and HOLOTAPE READER to app_screen_system_utility_status.h shared animated CONNECTING/SERVICE OFFLINE sub-view.
    - Routed LOCK TERMINAL to app_screen_lock_terminal.h separate sub-view.
    - Updated SYSTEM UTILITIES visual layout to match MAIN MENU geometry more closely.
    - Added blinking SYSTEM UTILITIES cursor using the same APP_UI_MENU_BLINK_MS timing as MAIN MENU.
    - Fixed SYSTEM UTILITIES cursor so the > marker follows the selected row instead of staying at the top.
    - Added inactive cleanup and update calls for the new SYSTEM UTILITIES sub-views.
    - Preserved LOCAL TELEMETRY routing and screen-local watchdog/data path.
    - No ESP-NOW, Demo mode, Settings, app_state telemetry model, hardware sensor or audio behavior changed.

    v0.7.1-system-utilities-local-telemetry-visual - 2026-06-24
    - Renamed MAIN MENU item 1 from MODE to SYSTEM UTILITIES without changing APP_SCREEN_MODE enum.
    - Added SYSTEM UTILITIES submenu inside app_ui_screens.h.
    - Added routing from SYSTEM UTILITIES to visual-only LOCAL TELEMETRY screen in app_screen_local_telemetry.h.
    - LOCAL TELEMETRY is currently an APP_SCREEN_MODE sub-view; app_state screen enum/model is intentionally not added in this stage.
    - Preserved existing MAIN MENU reveal, SETTINGS, LIGHT MODES, DOOR CONTROL, RADIO CONTROL, SERIAL MONITORING and GLOBAL STATUSES routing.
    - No ESP-NOW, Demo mode, Settings, app_state telemetry model, hardware sensor or audio behavior changed.
  v0.6.1-device-swipe-router-fix1 - 2026-06-20
    - Normalized centralized LEFT swipe routing for DEVICE CONTROL screens.
    - Added missing DOOR CONTROL function declarations for create/update/back.
    - Routed APP_SCREEN_DOOR_CONTROL LEFT swipe through app_screen_door_control_back().
    - Added APP_SCREEN_RADIO_CONTROL LEFT swipe routing through app_screen_radio_control_back().
    - Preserved MAIN MENU, SETTINGS and LIGHT MODES centralized swipe behavior.
    - No individual Radio/Door button swipe logic was added.

  v0.6.0-radio-control-router-fix1 - 2026-06-20
    - Added minimal RADIO CONTROL router integration only.
    - Added app_screen_radio_control_create(), app_screen_radio_control_update(), and app_screen_radio_control_back() declarations.
    - Routed APP_SCREEN_RADIO_CONTROL to app_screen_radio_control_create().
    - Added app_screen_radio_control_update() to the existing UI update loop.
    - Documented that LIGHT MODES and DOOR CONTROL are already routed to real screens.
    - Preserved Integrity Check, Boot Splash, MAIN MENU, SETTINGS, LIGHT MODES and DOOR CONTROL routing.

  v0.5.6-door-control-app-state-router-note - 2026-06-20
    - DOOR CONTROL remains routed to the real app_state-driven screen.
    - Door button actions create command intent only; confirmed door status is read from app_state.door.
    - No router logic changes were required for this state-driven Door Control step.

  v0.4.4-light-modes-router-note - 2026-06-19
    - LIGHT MODES was routed to the real device-control screen and uses centralized swipe/navigation handling.
    - LIGHT MODES reads semantic lamp status fields from app_state.lights.

  v0.4.6-door-control-router-fix1 - 2026-06-19
    - Added minimal DOOR CONTROL router integration only.
    - Added app_screen_door_control_create() and app_screen_door_control_update() declarations.
    - Routed APP_SCREEN_DOOR_CONTROL to app_screen_door_control_create().
    - Added app_screen_door_control_update() to the existing UI update loop.
    - Added centralized LEFT swipe fallback for APP_SCREEN_DOOR_CONTROL.
    - Preserved Integrity Check, Boot Splash, MAIN MENU, SETTINGS and LIGHT MODES code.

  v0.4.5-main-menu-reveal-fix1 - 2026-06-19
    - Restored sequential MAIN MENU reveal animation.
    - Header and footer are created immediately; MAIN MENU title appears first, then menu rows appear one by one.
    - Added APP_MAIN_MENU_REVEAL_STEP_MS as a simple tuning point for reveal speed.
    - Added a screen-local LVGL update timer for MAIN MENU reveal and cursor blink compatibility.
    - Kept existing centralized navigation and SFX menu hooks.
    - Kept APP_SCREEN_LIGHT_MODES routed to app_screen_light_modes_create().
    - Kept app_screen_device_controls.h include after shared touch helpers.

  v0.4.4-light-modes-visual-test2-router-fix2 - 2026-06-19
    - Added centralized swipe routing for APP_SCREEN_LIGHT_MODES.
    - LIGHT MODES uses the same central navigation path as MAIN MENU and SETTINGS.
    - Preserved app_screen_device_controls.h include after shared touch helpers.

  v0.4.3-sfx-stage2-menu-hooks-fix1 - 2026-06-19
    - Added app_audio_ui_request_ui_click() calls to main menu and settings selection movement.
    - Added app_audio_ui_request_menu_beep() calls to main menu enter/back and touch button routing.
    - Preserved boot loading and splash screen flow.
*/
#ifndef APP_UI_SCREENS_H
#define APP_UI_SCREENS_H

#include <Arduino.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <lvgl.h>

LV_IMG_DECLARE(Vault_Tec_Logo);
LV_IMG_DECLARE(RobCo_logo);
LV_IMG_DECLARE(RedRocket_Logo);

#define APP_UI_MENU_ITEM_COUNT 7
#define APP_UI_MENU_BLINK_MS 900UL
#define APP_UI_SWIPE_THRESHOLD_PX 35
#define APP_UI_MENU_CURSOR_X_OFFSET -18
#define APP_MAIN_MENU_REVEAL_STEP_MS 240UL
#define APP_MAIN_MENU_TIMER_MS 50UL
#define APP_SYSTEM_UTILITIES_TIMER_MS 50UL
#define APP_MAIN_MENU_REVEAL_TOTAL_STEPS (APP_UI_MENU_ITEM_COUNT + 1)

#define APP_BOOT_EXTRA_VIRTUAL_ITEMS 1
#define APP_BOOT_LINE_COUNT (APP_HARDWARE_ITEM_COUNT + APP_BOOT_EXTRA_VIRTUAL_ITEMS)
#define APP_BOOT_LOG_VISIBLE_LINES 7
#define APP_BOOT_DOT_MAX 18
#define APP_BOOT_STATUS_COLUMN 30
#define APP_BOOT_READY_HOLD_MS 800UL
#define APP_BOOT_CONTENT_REVEAL_DELAY_MS 350UL
#define APP_BOOT_LOADING_LOOP_MODE 0
#define APP_BOOT_LOADING_TAP_PAUSE_ENABLED 1
#define APP_BOOT_SPLASH_HOLD_MS 4000UL
#define APP_BOOT_SPLASH_LOGO_ZOOM 256
#define APP_BOOT_PROGRESS_SEGMENTS 20
#define APP_BOOT_PROGRESS_BLOCK_W 7
#define APP_BOOT_PROGRESS_BLOCK_H 12
#define APP_BOOT_PROGRESS_BLOCK_GAP 2

static void app_screen_settings_move_selection(int8_t delta);
static void app_screen_settings_enter_selected();
static void app_screen_settings_back();
static void app_screen_settings_update();
static void app_screen_settings_create();

static void app_screen_light_modes_move_selection(int8_t delta);
static void app_screen_light_modes_enter_selected();
static void app_screen_light_modes_back();
static void app_screen_light_modes_update();
static void app_screen_light_modes_create();

static void app_screen_door_control_create();
static void app_screen_door_control_update();
static void app_screen_door_control_back();

static void app_screen_radio_control_create();
static void app_screen_radio_control_update();
static void app_screen_radio_control_back();

static void app_ui_main_menu_event_cb(lv_event_t *event);
static void app_ui_main_menu_touch_cb(lv_event_t *event);
static void app_ui_placeholder_touch_cb(lv_event_t *event);
static void app_ui_back_to_main_event_cb(lv_event_t *event);
static void app_ui_boot_loading_touch_cb(lv_event_t *event);
static void app_ui_show_screen(AppScreenId screenId);
static void app_ui_screens_update();
static void app_screen_main_menu_move_selection(int8_t delta);
static void app_screen_main_menu_enter_selected();
static void app_screen_main_menu_back();
static void app_screen_boot_loading_update();
static void app_screen_main_menu_update();
static void app_screen_main_menu_timer_cb(lv_timer_t *timer);
static void app_screen_system_utilities_timer_cb(lv_timer_t *timer);
static void app_boot_splash_timer_cb(lv_timer_t *timer);
static void app_screen_placeholder_create(AppScreenId targetScreen);
static void app_screen_main_menu_create();
static void app_screen_system_utilities_create();
static void app_screen_system_utilities_update();
static void app_screen_system_utilities_move_selection(int8_t delta);
static void app_screen_system_utilities_enter_selected();
static void app_screen_system_utilities_back();
static void app_system_utilities_event_cb(lv_event_t *event);

#include "app_screen_global_statuses.h"
#include "app_screen_settings.h"

static lv_obj_t *g_main_menu_title_label = nullptr;
static lv_obj_t *g_main_menu_buttons[APP_UI_MENU_ITEM_COUNT] = { nullptr };
static lv_obj_t *g_main_menu_cursor_label = nullptr;
static lv_timer_t *g_main_menu_update_timer = nullptr;
static uint8_t g_main_menu_reveal_step = 0;
static uint32_t g_main_menu_last_reveal_ms = 0;

static AppScreenId g_main_menu_targets[APP_UI_MENU_ITEM_COUNT] = {
  APP_SCREEN_MODE,
  APP_SCREEN_LIGHT_MODES,
  APP_SCREEN_RADIO_CONTROL,
  APP_SCREEN_DOOR_CONTROL,
  APP_SCREEN_SERIAL_MONITORING,
  APP_SCREEN_GLOBAL_STATUSES,
  APP_SCREEN_SETTINGS
};

static const char *g_main_menu_text[APP_UI_MENU_ITEM_COUNT] = {
  "1. SYSTEM UTILITIES",
  "2. LIGHT MODES",
  "3. RADIO CONTROL",
  "4. DOOR CONTROL",
  "5. SERIAL MONITORING",
  "6. GLOBAL STATUSES",
  "7. SETTINGS"
};

static bool g_main_menu_active = false;
static bool g_main_menu_selection_visible = false;
static uint32_t g_main_menu_last_blink_ms = 0;
static bool g_main_menu_cursor_visible = true;

#define APP_SYSTEM_UTILITIES_ITEM_COUNT 4

static lv_obj_t *g_system_utilities_title_label = nullptr;
static lv_obj_t *g_system_utilities_buttons[APP_SYSTEM_UTILITIES_ITEM_COUNT] = { nullptr };
static lv_obj_t *g_system_utilities_cursor_label = nullptr;
static lv_timer_t *g_system_utilities_update_timer = nullptr;
static uint8_t g_system_utilities_selected_index = 0;
static bool g_system_utilities_active = false;
static bool g_system_utilities_cursor_visible = true;
static uint32_t g_system_utilities_last_blink_ms = 0;

static const char *g_system_utilities_text[APP_SYSTEM_UTILITIES_ITEM_COUNT] = {
  "1. LOCAL TELEMETRY",
  "2. ATOMIC COMMAND",
  "3. HOLOTAPE READER",
  "4. LOCK TERMINAL"
};

static lv_point_t g_touch_start_point;
static bool g_touch_tracking = false;
static bool g_touch_swipe_detected = false;

static lv_point_t g_boot_touch_start_point;
static bool g_boot_touch_tracking = false;

static lv_obj_t *g_boot_title_label = nullptr;
static lv_obj_t *g_boot_lines[APP_BOOT_LOG_VISIBLE_LINES] = { nullptr };
static lv_obj_t *g_boot_progress_label = nullptr;
static lv_obj_t *g_boot_progress_percent_label = nullptr;
static lv_obj_t *g_boot_progress_blocks[APP_BOOT_PROGRESS_SEGMENTS] = { nullptr };

static char g_boot_log_buffer[APP_BOOT_LINE_COUNT][96];
static uint8_t g_boot_completed_line_count = 0;
static uint32_t g_boot_started_ms = 0;
static uint32_t g_boot_total_paused_ms = 0;
static uint32_t g_boot_pause_started_ms = 0;
static uint32_t g_boot_progress_revealed_ms = 0;
static bool g_boot_timing_started = false;
static bool g_boot_loop_paused = false;
static bool g_boot_progress_visible = false;
static bool g_boot_log_visible = false;
static lv_timer_t *g_boot_splash_timer = nullptr;

static const char *APP_BOOT_DISPLAY_LABELS[APP_BOOT_LINE_COUNT] = {
  "ESP32 CHIPSET",
  "USB TERMINAL PORT",
  "I2C SYSTEM BUS",
  "POWER MANAGEMENT UNIT",
  "GPIO EXPANDER",
  "REAL TIME CLOCK",
  "INERTIAL MEASUREMENT UNIT",
  "TOUCH SENSOR ARRAY",
  "SD STORAGE READER",
  "AUDIO DATA BUS",
  "AUDIO CODEC",
  "MICROPHONE INPUT",
  "DISPLAY PANEL",
  "VIDEO INTERFACE"
};

static bool app_ui_get_active_touch_point(lv_point_t *point) {
  lv_indev_t *indev = lv_indev_get_act();
  if (indev == nullptr || point == nullptr) return false;
  lv_indev_get_point(indev, point);
  return true;
}

static bool app_ui_decode_swipe(const lv_point_t &startPoint, const lv_point_t &endPoint, lv_dir_t *direction) {
  if (direction == nullptr) return false;
  int16_t dx = endPoint.x - startPoint.x;
  int16_t dy = endPoint.y - startPoint.y;
  int16_t absDx = abs(dx);
  int16_t absDy = abs(dy);
  if (absDx < APP_UI_SWIPE_THRESHOLD_PX && absDy < APP_UI_SWIPE_THRESHOLD_PX) return false;
  if (absDx > absDy) *direction = (dx > 0) ? LV_DIR_RIGHT : LV_DIR_LEFT;
  else *direction = (dy > 0) ? LV_DIR_BOTTOM : LV_DIR_TOP;
  return true;
}

#include "app_screen_local_telemetry.h"
#include "app_screen_system_utility_status.h"
#include "app_screen_lock_terminal.h"
#include "app_screen_device_controls.h"

static bool app_screen_system_utilities_subview_active() {
  return app_screen_local_telemetry_is_active() || app_screen_system_utility_status_is_active() || app_screen_lock_terminal_is_active();
}

static void app_screen_system_utilities_mark_subviews_inactive() {
  app_screen_local_telemetry_mark_inactive();
  app_screen_system_utility_status_mark_inactive();
  app_screen_lock_terminal_mark_inactive();
}

static void app_ui_set_hidden(lv_obj_t *obj, bool hidden) {
  if (obj == nullptr) return;
  if (hidden) lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
}

static bool app_main_menu_title_revealed() { return g_main_menu_reveal_step >= 1; }
static bool app_main_menu_row_revealed(uint8_t rowIndex) { return g_main_menu_reveal_step >= (uint8_t)(rowIndex + 2); }

static void app_screen_main_menu_apply_reveal_state() {
  app_ui_set_hidden(g_main_menu_title_label, !app_main_menu_title_revealed());
  app_ui_set_hidden(g_main_menu_cursor_label, !app_main_menu_row_revealed(app_state_get().ui.selectedIndex));
  for (uint8_t i = 0; i < APP_UI_MENU_ITEM_COUNT; ++i) app_ui_set_hidden(g_main_menu_buttons[i], !app_main_menu_row_revealed(i));
}

static const lv_img_dsc_t *app_boot_splash_logo_src() {
  switch (app_state_settings().bootLogo) {
    case APP_SETTINGS_BOOT_LOGO_ROBCO: return &RobCo_logo;
    case APP_SETTINGS_BOOT_LOGO_RED_ROCKET: return &RedRocket_Logo;
    case APP_SETTINGS_BOOT_LOGO_VAULT_TEC:
    default: return &Vault_Tec_Logo;
  }
}

static const char *app_boot_display_label(uint8_t bootIndex) { return bootIndex < APP_BOOT_LINE_COUNT ? APP_BOOT_DISPLAY_LABELS[bootIndex] : "UNKNOWN UNIT"; }

static AppHardwareStatus app_boot_status(uint8_t bootIndex) {
  if (bootIndex == 0) return APP_HW_STATUS_OK;
  uint8_t hardwareIndex = bootIndex - 1;
  if (hardwareIndex >= APP_HARDWARE_ITEM_COUNT) return APP_HW_STATUS_FAIL;
  return app_state_get_hardware_status(APP_BOOT_ITEM_ORDER[hardwareIndex]);
}

static void app_boot_set_obj_hidden(lv_obj_t *obj, bool hidden) { app_ui_set_hidden(obj, hidden); }

static void app_boot_set_line_status_color(lv_obj_t *label, uint8_t bootIndex, bool finalStatus) {
  if (label == nullptr) return;
  if (!finalStatus) {
    lv_obj_set_style_text_color(label, APP_UI_COLOR_GREEN, 0);
    return;
  }
  AppHardwareStatus status = app_boot_status(bootIndex);
  lv_obj_set_style_text_color(label, status == APP_HW_STATUS_OK ? APP_UI_COLOR_GREEN : lv_color_make(120, 24, 18), 0);
}

static void app_boot_set_progress_visible(bool visible) {
  app_boot_set_obj_hidden(g_boot_progress_label, !visible);
  app_boot_set_obj_hidden(g_boot_progress_percent_label, !visible);
  for (uint8_t i = 0; i < APP_BOOT_PROGRESS_SEGMENTS; ++i) app_boot_set_obj_hidden(g_boot_progress_blocks[i], !visible);
}

static void app_boot_set_log_visible(bool visible) {
  app_boot_set_obj_hidden(g_boot_title_label, !visible);
  for (uint8_t i = 0; i < APP_BOOT_LOG_VISIBLE_LINES; ++i) app_boot_set_obj_hidden(g_boot_lines[i], !visible);
}

static void app_boot_make_dots(char *buffer, size_t bufferSize, uint8_t dotCount) {
  if (buffer == nullptr || bufferSize == 0) return;
  uint8_t safeDots = dotCount;
  if (safeDots > APP_BOOT_DOT_MAX) safeDots = APP_BOOT_DOT_MAX;
  if (safeDots >= bufferSize) safeDots = bufferSize - 1;
  for (uint8_t i = 0; i < safeDots; ++i) buffer[i] = '.';
  buffer[safeDots] = '\0';
}

static void app_boot_format_line(char *buffer, size_t bufferSize, uint8_t bootIndex, bool finalStatus, uint8_t liveDotCount) {
  if (buffer == nullptr || bufferSize == 0) return;
  const char *label = app_boot_display_label(bootIndex);
  const char *statusLabel = finalStatus ? app_state_hardware_status_label(app_boot_status(bootIndex)) : "";
  char prefix[8];
  snprintf(prefix, sizeof(prefix), "%u. ", (unsigned int)(bootIndex + 1));
  uint8_t usedBeforeDots = strlen(prefix) + strlen(label) + 1;
  uint8_t dotCount = finalStatus && APP_BOOT_STATUS_COLUMN > usedBeforeDots ? APP_BOOT_STATUS_COLUMN - usedBeforeDots : liveDotCount;
  if (dotCount == 0) dotCount = 1;
  char dots[APP_BOOT_DOT_MAX + 1];
  app_boot_make_dots(dots, sizeof(dots), dotCount);
  if (finalStatus) snprintf(buffer, bufferSize, "%s%s %s [%s]", prefix, label, dots, statusLabel);
  else snprintf(buffer, bufferSize, "%s%s %s", prefix, label, dots);
}

static void app_boot_update_progress(uint8_t progressPercent) {
  if (progressPercent > 100) progressPercent = 100;
  if (g_boot_progress_percent_label != nullptr) {
    char percentText[8];
    snprintf(percentText, sizeof(percentText), "%u%%", progressPercent);
    lv_label_set_text(g_boot_progress_percent_label, percentText);
  }
  uint8_t filled = (uint8_t)((progressPercent * APP_BOOT_PROGRESS_SEGMENTS) / 100);
  if (filled > APP_BOOT_PROGRESS_SEGMENTS) filled = APP_BOOT_PROGRESS_SEGMENTS;
  for (uint8_t i = 0; i < APP_BOOT_PROGRESS_SEGMENTS; ++i) {
    if (g_boot_progress_blocks[i] == nullptr) continue;
    if (i < filled) {
      lv_obj_set_style_bg_color(g_boot_progress_blocks[i], APP_UI_COLOR_GREEN, 0);
      lv_obj_set_style_bg_opa(g_boot_progress_blocks[i], LV_OPA_COVER, 0);
    } else {
      lv_obj_set_style_bg_color(g_boot_progress_blocks[i], APP_UI_COLOR_DIM_GREEN, 0);
      lv_obj_set_style_bg_opa(g_boot_progress_blocks[i], LV_OPA_40, 0);
    }
  }
}

static void app_boot_clear_log_state() {
  g_boot_completed_line_count = 0;
  for (uint8_t i = 0; i < APP_BOOT_LINE_COUNT; ++i) g_boot_log_buffer[i][0] = '\0';
  for (uint8_t i = 0; i < APP_BOOT_LOG_VISIBLE_LINES; ++i) {
    if (g_boot_lines[i] == nullptr) continue;
    lv_label_set_text(g_boot_lines[i], "");
    lv_obj_set_style_text_color(g_boot_lines[i], APP_UI_COLOR_GREEN, 0);
  }
  app_boot_update_progress(0);
}

static uint32_t app_boot_elapsed_ms() {
  if (!g_boot_timing_started) return 0;
  uint32_t now = millis();
  uint32_t pausedNow = g_boot_loop_paused ? (now - g_boot_pause_started_ms) : 0;
  return now - g_boot_started_ms - g_boot_total_paused_ms - pausedNow;
}

static void app_boot_refresh_visible_log(uint8_t liveIndex, bool hasLiveLine, uint8_t liveDots) {
  uint8_t totalKnownLines = g_boot_completed_line_count + (hasLiveLine ? 1 : 0);
  uint8_t first = totalKnownLines > APP_BOOT_LOG_VISIBLE_LINES ? totalKnownLines - APP_BOOT_LOG_VISIBLE_LINES : 0;
  for (uint8_t row = 0; row < APP_BOOT_LOG_VISIBLE_LINES; ++row) {
    uint8_t sourceIndex = first + row;
    if (g_boot_lines[row] == nullptr) continue;
    if (sourceIndex < g_boot_completed_line_count) {
      lv_label_set_text(g_boot_lines[row], g_boot_log_buffer[sourceIndex]);
      app_boot_set_line_status_color(g_boot_lines[row], sourceIndex, true);
    } else if (hasLiveLine && sourceIndex == liveIndex) {
      char liveBuffer[96];
      app_boot_format_line(liveBuffer, sizeof(liveBuffer), liveIndex, false, liveDots);
      lv_label_set_text(g_boot_lines[row], liveBuffer);
      app_boot_set_line_status_color(g_boot_lines[row], liveIndex, false);
    } else {
      lv_label_set_text(g_boot_lines[row], "");
    }
  }
}

static void app_boot_restart_loop_cycle() {
  app_boot_clear_log_state();
  g_boot_started_ms = millis();
  g_boot_total_paused_ms = 0;
  g_boot_pause_started_ms = 0;
  g_boot_timing_started = true;
  g_boot_loop_paused = false;
}

static void app_boot_toggle_pause() {
#if APP_BOOT_LOADING_TAP_PAUSE_ENABLED
  uint32_t now = millis();
  if (g_boot_loop_paused) {
    g_boot_total_paused_ms += now - g_boot_pause_started_ms;
    g_boot_pause_started_ms = 0;
    g_boot_loop_paused = false;
  } else {
    g_boot_pause_started_ms = now;
    g_boot_loop_paused = true;
  }
#endif
}

static void app_screen_boot_loading_update() {
  if (app_state_get().ui.currentScreen != APP_SCREEN_BOOT_LOADING) return;
  if (!app_state_settings().bootCheckEnabled) { app_ui_show_screen(APP_SCREEN_BOOT_SPLASH); return; }
  if (!app_ui_header_typewriter_is_done()) { app_ui_update_header_typewriter(); g_boot_started_ms = millis(); return; }
  if (!g_boot_progress_visible) { g_boot_progress_visible = true; g_boot_progress_revealed_ms = millis(); app_boot_set_progress_visible(true); return; }
  if (!g_boot_log_visible) { if (millis() - g_boot_progress_revealed_ms < APP_BOOT_CONTENT_REVEAL_DELAY_MS) return; g_boot_log_visible = true; app_boot_set_log_visible(true); }
  if (!g_boot_timing_started) { g_boot_started_ms = millis(); g_boot_timing_started = true; }
  if (g_boot_loop_paused) return;
  uint32_t elapsed = app_boot_elapsed_ms();
  uint32_t configuredTotalMs = (uint32_t)app_state_settings().bootCheckTimeSec * 1000UL;
  if (configuredTotalMs < 3000UL) configuredTotalMs = 3000UL;
  uint32_t readyHoldMs = APP_BOOT_READY_HOLD_MS;
  if (configuredTotalMs <= readyHoldMs) readyHoldMs = configuredTotalMs / 4UL;
  uint32_t revealDuration = configuredTotalMs - readyHoldMs;
  if (elapsed >= configuredTotalMs) {
#if APP_BOOT_LOADING_LOOP_MODE
    app_boot_restart_loop_cycle();
    return;
#else
    app_ui_show_screen(APP_SCREEN_BOOT_SPLASH);
    return;
#endif
  }
  uint8_t targetCompleted = 0;
  bool showLiveLine = false;
  uint8_t liveIndex = 0;
  uint8_t liveDots = 0;
  if (elapsed < revealDuration) {
    uint32_t scaled = elapsed * APP_BOOT_LINE_COUNT;
    targetCompleted = (uint8_t)(scaled / revealDuration);
    if (targetCompleted > APP_BOOT_LINE_COUNT) targetCompleted = APP_BOOT_LINE_COUNT;
    showLiveLine = targetCompleted < APP_BOOT_LINE_COUNT;
    liveIndex = targetCompleted;
    liveDots = (uint8_t)((elapsed / 160UL) % (APP_BOOT_DOT_MAX + 1));
  } else {
    targetCompleted = APP_BOOT_LINE_COUNT;
    showLiveLine = false;
    liveIndex = APP_BOOT_LINE_COUNT - 1;
  }
  while (g_boot_completed_line_count < targetCompleted && g_boot_completed_line_count < APP_BOOT_LINE_COUNT) {
    app_boot_format_line(g_boot_log_buffer[g_boot_completed_line_count], sizeof(g_boot_log_buffer[g_boot_completed_line_count]), g_boot_completed_line_count, true, APP_BOOT_DOT_MAX);
    g_boot_completed_line_count++;
  }
  uint8_t progress = (uint8_t)((elapsed * 100UL) / configuredTotalMs);
  if (progress > 100) progress = 100;
  app_boot_update_progress(progress);
  app_boot_refresh_visible_log(liveIndex, showLiveLine, liveDots);
}

static void app_boot_create_progress_bar(lv_obj_t *root) {
  const int16_t y = 318;
  const int16_t groupX = 52;
  const int16_t labelX = groupX;
  const int16_t blocksX = groupX + 166;
  const int16_t percentX = blocksX + (APP_BOOT_PROGRESS_SEGMENTS * (APP_BOOT_PROGRESS_BLOCK_W + APP_BOOT_PROGRESS_BLOCK_GAP)) + 10;
  g_boot_progress_label = app_ui_create_label(root, "SYSTEM LOADING: ", labelX, y, 164, &g_style_footer);
  for (uint8_t i = 0; i < APP_BOOT_PROGRESS_SEGMENTS; ++i) {
    lv_obj_t *block = lv_obj_create(root);
    lv_obj_remove_style_all(block);
    lv_obj_set_pos(block, blocksX + (i * (APP_BOOT_PROGRESS_BLOCK_W + APP_BOOT_PROGRESS_BLOCK_GAP)), y + 3);
    lv_obj_set_size(block, APP_BOOT_PROGRESS_BLOCK_W, APP_BOOT_PROGRESS_BLOCK_H);
    lv_obj_set_style_bg_color(block, APP_UI_COLOR_DIM_GREEN, 0);
    lv_obj_set_style_bg_opa(block, LV_OPA_40, 0);
    lv_obj_set_style_border_width(block, 0, 0);
    lv_obj_set_style_radius(block, 0, 0);
    lv_obj_clear_flag(block, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(block, LV_OBJ_FLAG_SCROLLABLE);
    g_boot_progress_blocks[i] = block;
  }
  g_boot_progress_percent_label = app_ui_create_label(root, "0%", percentX, y, 56, &g_style_footer);
  app_boot_update_progress(0);
  app_boot_set_progress_visible(false);
}

static void app_screen_boot_loading_create() {
  lv_obj_t *root = app_ui_create_root();
  app_ui_create_boot_header(root, true);
  lv_obj_add_flag(root, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(root, app_ui_boot_loading_touch_cb, LV_EVENT_PRESSED, nullptr);
  lv_obj_add_event_cb(root, app_ui_boot_loading_touch_cb, LV_EVENT_RELEASED, nullptr);
  g_main_menu_active = false;
  g_system_utilities_active = false;
  g_touch_tracking = false;
  g_touch_swipe_detected = false;
  g_boot_touch_tracking = false;
  g_boot_completed_line_count = 0;
  g_boot_started_ms = millis();
  g_boot_total_paused_ms = 0;
  g_boot_pause_started_ms = 0;
  g_boot_progress_revealed_ms = 0;
  g_boot_timing_started = false;
  g_boot_loop_paused = false;
  g_boot_progress_visible = false;
  g_boot_log_visible = false;
  for (uint8_t i = 0; i < APP_BOOT_LINE_COUNT; ++i) g_boot_log_buffer[i][0] = '\0';
  for (uint8_t i = 0; i < APP_BOOT_PROGRESS_SEGMENTS; ++i) g_boot_progress_blocks[i] = nullptr;
  g_boot_title_label = app_ui_create_label(root, "INTEGRITY CHECK", 0, 100, APP_UI_WIDTH, &g_style_body_label);
  lv_obj_set_style_text_align(g_boot_title_label, LV_TEXT_ALIGN_CENTER, 0);
  const int16_t lineX = 24;
  const int16_t lineY = 136;
  const int16_t lineH = 24;
  for (uint8_t i = 0; i < APP_BOOT_LOG_VISIBLE_LINES; ++i) g_boot_lines[i] = app_ui_create_label(root, "", lineX, lineY + (i * lineH), 416, &g_style_body_label);
  app_boot_create_progress_bar(root);
  app_boot_set_log_visible(false);
}

static void app_screen_boot_splash_create() {
  lv_obj_t *root = app_ui_create_root();
  g_main_menu_active = false;
  g_system_utilities_active = false;
  g_touch_tracking = false;
  g_touch_swipe_detected = false;
  lv_obj_t *logo = lv_img_create(root);
  lv_img_set_src(logo, app_boot_splash_logo_src());
  lv_img_set_zoom(logo, APP_BOOT_SPLASH_LOGO_ZOOM);
  lv_obj_set_style_img_opa(logo, LV_OPA_COVER, 0);
  lv_obj_set_style_img_recolor(logo, APP_UI_COLOR_GREEN, 0);
  lv_obj_set_style_img_recolor_opa(logo, LV_OPA_COVER, 0);
  lv_obj_center(logo);
  lv_obj_move_foreground(logo);
  lv_obj_clear_flag(logo, LV_OBJ_FLAG_CLICKABLE);
  if (g_boot_splash_timer != nullptr) { lv_timer_del(g_boot_splash_timer); g_boot_splash_timer = nullptr; }
  uint32_t holdMs = (uint32_t)app_state_settings().logoHoldSec * 1000UL;
  if (holdMs < 1000UL) holdMs = APP_BOOT_SPLASH_HOLD_MS;
  g_boot_splash_timer = lv_timer_create(app_boot_splash_timer_cb, holdMs, nullptr);
}

static void app_ui_show_screen(AppScreenId screenId) {
  if (screenId != APP_SCREEN_BOOT_SPLASH && g_boot_splash_timer != nullptr) { lv_timer_del(g_boot_splash_timer); g_boot_splash_timer = nullptr; }
if (screenId != APP_SCREEN_MAIN_MENU && g_main_menu_update_timer != nullptr) {
  lv_timer_del(g_main_menu_update_timer);
  g_main_menu_update_timer = nullptr;
}
if (screenId != APP_SCREEN_MODE && g_system_utilities_update_timer != nullptr) {
  lv_timer_del(g_system_utilities_update_timer);
  g_system_utilities_update_timer = nullptr;
}
if (screenId != APP_SCREEN_MODE) app_screen_system_utilities_mark_subviews_inactive();
  
  app_state_set_current_screen(screenId);
  switch (screenId) {
    case APP_SCREEN_BOOT_LOADING: app_screen_boot_loading_create(); break;
    case APP_SCREEN_BOOT_SPLASH: app_screen_boot_splash_create(); break;
    case APP_SCREEN_MAIN_MENU: app_screen_main_menu_create(); break;
    case APP_SCREEN_LIGHT_MODES: app_screen_light_modes_create(); break;
    case APP_SCREEN_DOOR_CONTROL: app_screen_door_control_create(); break;
    case APP_SCREEN_RADIO_CONTROL: app_screen_radio_control_create(); break;
    case APP_SCREEN_SERIAL_MONITORING: app_screen_serial_monitoring_create(); break;
    case APP_SCREEN_GLOBAL_STATUSES: app_screen_global_statuses_create(); break;
    case APP_SCREEN_SETTINGS: app_screen_settings_create(); break;
    case APP_SCREEN_MODE: app_screen_system_utilities_create(); break;
    default: app_screen_placeholder_create(screenId); break;
  }
}

static void app_boot_splash_timer_cb(lv_timer_t *timer) {
  if (timer == g_boot_splash_timer) g_boot_splash_timer = nullptr;
  lv_timer_del(timer);
  if (app_state_get().ui.currentScreen == APP_SCREEN_BOOT_SPLASH) app_ui_show_screen(APP_SCREEN_MAIN_MENU);
}

static void app_screen_main_menu_create() {
  lv_obj_t *root = app_ui_create_root();
  app_ui_create_header(root, true);
  app_ui_create_footer(root);
  lv_obj_add_flag(root, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(root, app_ui_main_menu_touch_cb, LV_EVENT_PRESSED, nullptr);
  lv_obj_add_event_cb(root, app_ui_main_menu_touch_cb, LV_EVENT_RELEASED, nullptr);
  g_main_menu_title_label = app_ui_create_label(root, "MAIN MENU", 0, 86, APP_UI_WIDTH, &g_style_title_label);
  lv_obj_set_style_text_align(g_main_menu_title_label, LV_TEXT_ALIGN_CENTER, 0);
  const int16_t x = 42;
  const int16_t y = 128;
  const int16_t w = 370;
  const int16_t h = 24;
  const int16_t gap = 2;
  for (uint8_t i = 0; i < APP_UI_MENU_ITEM_COUNT; ++i) {
    bool selected = (i == app_state_get().ui.selectedIndex);
    g_main_menu_buttons[i] = app_ui_create_menu_button(root, g_main_menu_text[i], x, y + (h + gap) * i, w, h, selected, app_ui_main_menu_event_cb, (void *)(uintptr_t)g_main_menu_targets[i]);
    lv_obj_add_event_cb(g_main_menu_buttons[i], app_ui_main_menu_touch_cb, LV_EVENT_PRESSED, nullptr);
    lv_obj_add_event_cb(g_main_menu_buttons[i], app_ui_main_menu_touch_cb, LV_EVENT_RELEASED, nullptr);
  }
  g_main_menu_cursor_label = app_ui_create_label(root, ">", x + APP_UI_MENU_CURSOR_X_OFFSET, y + 2, 18, &g_style_menu_label);
  g_main_menu_active = true;
  g_system_utilities_active = false;
  g_main_menu_selection_visible = true;
  g_main_menu_last_blink_ms = millis();
  g_main_menu_cursor_visible = true;
  g_main_menu_reveal_step = 0;
  g_main_menu_last_reveal_ms = millis();
  g_touch_tracking = false;
  g_touch_swipe_detected = false;
  app_screen_main_menu_apply_reveal_state();
  if (g_main_menu_update_timer != nullptr) { lv_timer_del(g_main_menu_update_timer); g_main_menu_update_timer = nullptr; }
  g_main_menu_update_timer = lv_timer_create(app_screen_main_menu_timer_cb, APP_MAIN_MENU_TIMER_MS, nullptr);
}

static void app_screen_system_utilities_apply_selection_style() {
  if (app_screen_system_utilities_subview_active()) return;
  for (uint8_t i = 0; i < APP_SYSTEM_UTILITIES_ITEM_COUNT; ++i) {
    if (g_system_utilities_buttons[i] == nullptr) continue;
    lv_obj_remove_style(g_system_utilities_buttons[i], &g_style_menu_button, 0);
    lv_obj_remove_style(g_system_utilities_buttons[i], &g_style_menu_button_selected, 0);
    lv_obj_add_style(g_system_utilities_buttons[i], (i == g_system_utilities_selected_index) ? &g_style_menu_button_selected : &g_style_menu_button, 0);
  }
if (g_system_utilities_cursor_label != nullptr && g_system_utilities_buttons[g_system_utilities_selected_index] != nullptr) {
  lv_obj_set_pos(
    g_system_utilities_cursor_label,
    lv_obj_get_x(g_system_utilities_buttons[g_system_utilities_selected_index]) + APP_UI_MENU_CURSOR_X_OFFSET,
    lv_obj_get_y(g_system_utilities_buttons[g_system_utilities_selected_index]) + 2
  );

  lv_label_set_text(g_system_utilities_cursor_label, g_system_utilities_cursor_visible ? ">" : "");
}
}

static void app_screen_system_utilities_create() {
  app_screen_system_utilities_mark_subviews_inactive();
  app_state_set_current_screen(APP_SCREEN_MODE);
  g_main_menu_active = false;
  g_system_utilities_active = true;
  g_touch_tracking = false;
  g_touch_swipe_detected = false;
  g_system_utilities_selected_index = 0;
  g_system_utilities_cursor_visible = true;
  g_system_utilities_last_blink_ms = millis();

if (g_system_utilities_update_timer != nullptr) {
  lv_timer_del(g_system_utilities_update_timer);
  g_system_utilities_update_timer = nullptr;
}

lv_obj_t *root = app_ui_create_root();

  app_ui_create_header(root, false);
  app_ui_create_footer(root);
  lv_obj_add_flag(root, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(root, app_ui_main_menu_touch_cb, LV_EVENT_PRESSED, nullptr);
  lv_obj_add_event_cb(root, app_ui_main_menu_touch_cb, LV_EVENT_RELEASED, nullptr);
  g_system_utilities_title_label = app_ui_create_label(root, "SYSTEM UTILITIES", 0, 86, APP_UI_WIDTH, &g_style_title_label);
  lv_obj_set_style_text_align(g_system_utilities_title_label, LV_TEXT_ALIGN_CENTER, 0);
  const int16_t x = 42;
  const int16_t y = 128;
  const int16_t w = 370;
  const int16_t h = 24;
  const int16_t gap = 2;
  for (uint8_t i = 0; i < APP_SYSTEM_UTILITIES_ITEM_COUNT; ++i) {
    g_system_utilities_buttons[i] = app_ui_create_menu_button(root, g_system_utilities_text[i], x, y + (h + gap) * i, w, h, i == g_system_utilities_selected_index, app_system_utilities_event_cb, (void *)(uintptr_t)i);
    lv_obj_add_event_cb(g_system_utilities_buttons[i], app_ui_main_menu_touch_cb, LV_EVENT_PRESSED, nullptr);
    lv_obj_add_event_cb(g_system_utilities_buttons[i], app_ui_main_menu_touch_cb, LV_EVENT_RELEASED, nullptr);
  }
g_system_utilities_cursor_label = app_ui_create_label(root, ">", x + APP_UI_MENU_CURSOR_X_OFFSET, y + 2, 18, &g_style_menu_label);
app_screen_system_utilities_apply_selection_style();

g_system_utilities_update_timer = lv_timer_create(
  app_screen_system_utilities_timer_cb,
  APP_SYSTEM_UTILITIES_TIMER_MS,
  nullptr
);
}

static void app_screen_system_utilities_update() {
  if (app_state_get().ui.currentScreen != APP_SCREEN_MODE) return;
  if (app_screen_system_utilities_subview_active()) return;
  if (!g_system_utilities_active) return;
  uint32_t now = millis();
  if (now - g_system_utilities_last_blink_ms >= APP_UI_MENU_BLINK_MS) {
    g_system_utilities_last_blink_ms = now;
    g_system_utilities_cursor_visible = !g_system_utilities_cursor_visible;
  }
  app_screen_system_utilities_apply_selection_style();
}

static void app_screen_system_utilities_timer_cb(lv_timer_t *timer) {
  if (timer != g_system_utilities_update_timer) return;

  if (app_state_get().ui.currentScreen != APP_SCREEN_MODE || app_screen_system_utilities_subview_active()) {
    if (g_system_utilities_update_timer != nullptr) {
      lv_timer_del(g_system_utilities_update_timer);
      g_system_utilities_update_timer = nullptr;
    }
    return;
  }

  app_screen_system_utilities_update();
}

static void app_screen_system_utilities_move_selection(int8_t delta) {
  if (app_screen_system_utilities_subview_active()) return;
  int16_t nextIndex = (int16_t)g_system_utilities_selected_index + (int16_t)delta;
  if (nextIndex < 0) nextIndex = APP_SYSTEM_UTILITIES_ITEM_COUNT - 1;
  else if (nextIndex >= APP_SYSTEM_UTILITIES_ITEM_COUNT) nextIndex = 0;
  g_system_utilities_selected_index = (uint8_t)nextIndex;
  g_system_utilities_cursor_visible = true;
  g_system_utilities_last_blink_ms = millis();
  app_audio_ui_request_ui_click(app_state_settings().uiClicksEnabled);
  app_screen_system_utilities_apply_selection_style();
}

static void app_screen_system_utilities_enter_selected() {
  if (app_screen_system_utilities_subview_active()) return;
  switch (g_system_utilities_selected_index) {
    case 0: app_audio_ui_request_menu_beep(app_state_settings().menuBeepEnabled); app_screen_local_telemetry_create(); break;
    case 1: app_screen_system_utility_status_create_atomic_command(); break;
    case 2: app_screen_system_utility_status_create_holotape_reader(); break;
    case 3: app_screen_lock_terminal_create(); break;
    default: break;
  }
}

static void app_screen_system_utilities_back() {
  if (app_screen_local_telemetry_is_active()) { app_screen_local_telemetry_back(); return; }
  if (app_screen_system_utility_status_is_active()) { app_screen_system_utility_status_back(); return; }
  if (app_screen_lock_terminal_is_active()) { app_screen_lock_terminal_back(); return; }
  app_audio_ui_request_menu_beep(app_state_settings().menuBeepEnabled);
  app_ui_show_screen(APP_SCREEN_MAIN_MENU);
}

static void app_system_utilities_event_cb(lv_event_t *event) {
  if (g_touch_swipe_detected) { g_touch_swipe_detected = false; return; }
  uintptr_t index = (uintptr_t)lv_event_get_user_data(event);
  if (index < APP_SYSTEM_UTILITIES_ITEM_COUNT) g_system_utilities_selected_index = (uint8_t)index;
  g_system_utilities_cursor_visible = true;
  g_system_utilities_last_blink_ms = millis();
  app_screen_system_utilities_apply_selection_style();
  app_screen_system_utilities_enter_selected();
}

static void app_screen_placeholder_create(AppScreenId targetScreen) {
  g_main_menu_active = false;
  g_system_utilities_active = false;
  g_touch_tracking = false;
  g_touch_swipe_detected = false;
  lv_obj_t *root = app_ui_create_root();
  app_ui_create_header(root, false);
  lv_obj_add_flag(root, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(root, app_ui_placeholder_touch_cb, LV_EVENT_PRESSED, nullptr);
  lv_obj_add_event_cb(root, app_ui_placeholder_touch_cb, LV_EVENT_RELEASED, nullptr);
  const char *screenName = app_state_screen_label(targetScreen);
  app_ui_create_label(root, screenName, 40, 100, 368, &g_style_body_label);
  app_ui_create_label(root, "PLACEHOLDER MODULE\nSwipe left or press BACK to return.", 40, 136, 368, &g_style_body_label);
  app_ui_create_menu_button(root, "> BACK TO MAIN MENU", 70, 288, 306, 26, true, app_ui_back_to_main_event_cb, nullptr);
  app_ui_create_footer(root);
}

static void app_screen_main_menu_apply_selection_style() {
  uint8_t selectedIndex = app_state_get().ui.selectedIndex;
  if (selectedIndex >= APP_UI_MENU_ITEM_COUNT) selectedIndex = 0;
  for (uint8_t i = 0; i < APP_UI_MENU_ITEM_COUNT; ++i) {
    if (g_main_menu_buttons[i] == nullptr) continue;
    lv_obj_remove_style(g_main_menu_buttons[i], &g_style_menu_button, 0);
    lv_obj_remove_style(g_main_menu_buttons[i], &g_style_menu_button_selected, 0);
    lv_obj_add_style(g_main_menu_buttons[i], (i == selectedIndex) ? &g_style_menu_button_selected : &g_style_menu_button, 0);
  }
  if (g_main_menu_cursor_label != nullptr && g_main_menu_buttons[selectedIndex] != nullptr) lv_obj_set_y(g_main_menu_cursor_label, lv_obj_get_y(g_main_menu_buttons[selectedIndex]) + 2);
  app_screen_main_menu_apply_reveal_state();
}

static void app_screen_main_menu_update() {
  if (app_state_get().ui.currentScreen != APP_SCREEN_MAIN_MENU) return;
  bool needsRevealUpdate = false;
  app_ui_update_header_typewriter();
  uint32_t now = millis();
  if (g_main_menu_reveal_step < APP_MAIN_MENU_REVEAL_TOTAL_STEPS && now - g_main_menu_last_reveal_ms >= APP_MAIN_MENU_REVEAL_STEP_MS) {
    g_main_menu_last_reveal_ms = now;
    g_main_menu_reveal_step++;
    needsRevealUpdate = true;
  }
  if (needsRevealUpdate) app_screen_main_menu_apply_reveal_state();
  if (!g_main_menu_active || !g_main_menu_selection_visible) return;
  if (now - g_main_menu_last_blink_ms >= APP_UI_MENU_BLINK_MS) {
    g_main_menu_last_blink_ms = now;
    g_main_menu_cursor_visible = !g_main_menu_cursor_visible;
    if (g_main_menu_cursor_label != nullptr) {
      bool rowVisible = app_main_menu_row_revealed(app_state_get().ui.selectedIndex);
      lv_label_set_text(g_main_menu_cursor_label, (g_main_menu_cursor_visible && rowVisible) ? ">" : "");
    }
  }
}

static void app_screen_main_menu_timer_cb(lv_timer_t *timer) {
  if (app_state_get().ui.currentScreen != APP_SCREEN_MAIN_MENU) {
    if (timer == g_main_menu_update_timer) g_main_menu_update_timer = nullptr;
    lv_timer_del(timer);
    return;
  }
  app_screen_main_menu_update();
}

static void app_screen_main_menu_move_selection(int8_t delta) {
  uint8_t selectedIndex = app_state_get().ui.selectedIndex;
  if (selectedIndex >= APP_UI_MENU_ITEM_COUNT) selectedIndex = 0;
  int16_t nextIndex = (int16_t)selectedIndex + (int16_t)delta;
  if (nextIndex < 0) nextIndex = APP_UI_MENU_ITEM_COUNT - 1;
  else if (nextIndex >= APP_UI_MENU_ITEM_COUNT) nextIndex = 0;
  app_state_set_selected_index((uint8_t)nextIndex);
  g_main_menu_cursor_visible = true;
  g_main_menu_last_blink_ms = millis();
  app_screen_main_menu_apply_selection_style();
  app_audio_ui_request_ui_click(app_state_settings().uiClicksEnabled);
}

static void app_screen_main_menu_enter_selected() {
  uint8_t selectedIndex = app_state_get().ui.selectedIndex;
  if (selectedIndex >= APP_UI_MENU_ITEM_COUNT) selectedIndex = 0;
  app_audio_ui_request_menu_beep(app_state_settings().menuBeepEnabled);
  app_ui_show_screen(g_main_menu_targets[selectedIndex]);
}

static void app_screen_main_menu_back() {
  app_audio_ui_request_menu_beep(app_state_settings().menuBeepEnabled);
  app_ui_show_screen(APP_SCREEN_MAIN_MENU);
}

static void app_ui_main_menu_event_cb(lv_event_t *event) {
  if (g_touch_swipe_detected) { g_touch_swipe_detected = false; return; }
  AppScreenId targetScreen = (AppScreenId)(uintptr_t)lv_event_get_user_data(event);
  app_state_set_placeholder_return_screen(APP_SCREEN_MAIN_MENU);
  app_audio_ui_request_menu_beep(app_state_settings().menuBeepEnabled);
  app_ui_show_screen(targetScreen);
}

// Stage 9: shared direction router for touch swipes and physical buttons.
static void app_ui_route_direction(lv_dir_t direction) {
  AppScreenId activeScreen = app_state_get().ui.currentScreen;
  if (activeScreen == APP_SCREEN_MAIN_MENU) {
    if (direction == LV_DIR_BOTTOM) app_screen_main_menu_move_selection(1);
    else if (direction == LV_DIR_TOP) app_screen_main_menu_move_selection(-1);
    else if (direction == LV_DIR_RIGHT) app_screen_main_menu_enter_selected();
    else if (direction == LV_DIR_LEFT) app_screen_main_menu_back();
  } else if (activeScreen == APP_SCREEN_MODE) {
    if (app_screen_local_telemetry_is_active()) {
      if (direction == LV_DIR_LEFT) app_screen_local_telemetry_back();
      else if (direction == LV_DIR_BOTTOM || direction == LV_DIR_RIGHT) app_screen_local_telemetry_move_visual_state(1);
      else if (direction == LV_DIR_TOP) app_screen_local_telemetry_move_visual_state(-1);
    } else if (app_screen_system_utility_status_is_active()) {
      if (direction == LV_DIR_LEFT) app_screen_system_utility_status_back();
    } else if (app_screen_lock_terminal_is_active()) {
      if (direction == LV_DIR_LEFT) app_screen_lock_terminal_back();
    } else {
      if (direction == LV_DIR_BOTTOM) app_screen_system_utilities_move_selection(1);
      else if (direction == LV_DIR_TOP) app_screen_system_utilities_move_selection(-1);
      else if (direction == LV_DIR_RIGHT) app_screen_system_utilities_enter_selected();
      else if (direction == LV_DIR_LEFT) app_screen_system_utilities_back();
    }
  } else if (activeScreen == APP_SCREEN_SETTINGS) {
    if (direction == LV_DIR_BOTTOM) { app_audio_ui_request_ui_click(app_state_settings().uiClicksEnabled); app_screen_settings_move_selection(1); }
    else if (direction == LV_DIR_TOP) { app_audio_ui_request_ui_click(app_state_settings().uiClicksEnabled); app_screen_settings_move_selection(-1); }
    else if (direction == LV_DIR_RIGHT) { app_audio_ui_request_menu_beep(app_state_settings().menuBeepEnabled); app_screen_settings_enter_selected(); }
    else if (direction == LV_DIR_LEFT) { app_audio_ui_request_menu_beep(app_state_settings().menuBeepEnabled); app_screen_settings_back(); }
  } else if (activeScreen == APP_SCREEN_LIGHT_MODES) {
    if (direction == LV_DIR_BOTTOM) app_screen_light_modes_move_selection(1);
    else if (direction == LV_DIR_TOP) app_screen_light_modes_move_selection(-1);
    else if (direction == LV_DIR_RIGHT) app_screen_light_modes_enter_selected();
    else if (direction == LV_DIR_LEFT) app_screen_light_modes_back();
  } else if (activeScreen == APP_SCREEN_DOOR_CONTROL) {
    if (direction == LV_DIR_LEFT) app_screen_door_control_back();
  } else if (activeScreen == APP_SCREEN_RADIO_CONTROL) {
    if (direction == LV_DIR_LEFT) app_screen_radio_control_back();
  }
}

static void app_ui_main_menu_touch_cb(lv_event_t *event) {
  lv_event_code_t code = lv_event_get_code(event);
  if (code == LV_EVENT_PRESSED) {
    g_touch_swipe_detected = false;
    g_touch_tracking = app_ui_get_active_touch_point(&g_touch_start_point);
    return;
  }
  if (code != LV_EVENT_RELEASED || !g_touch_tracking) return;
  g_touch_tracking = false;
  lv_point_t endPoint;
  if (!app_ui_get_active_touch_point(&endPoint)) return;
  lv_dir_t direction;
  if (!app_ui_decode_swipe(g_touch_start_point, endPoint, &direction)) return;
  g_touch_swipe_detected = true;
  app_ui_route_direction(direction);
}

static void app_ui_placeholder_touch_cb(lv_event_t *event) {
  lv_event_code_t code = lv_event_get_code(event);
  if (code == LV_EVENT_PRESSED) { g_touch_swipe_detected = false; g_touch_tracking = app_ui_get_active_touch_point(&g_touch_start_point); return; }
  if (code != LV_EVENT_RELEASED || !g_touch_tracking) return;
  g_touch_tracking = false;
  lv_point_t endPoint;
  if (!app_ui_get_active_touch_point(&endPoint)) return;
  lv_dir_t direction;
  if (!app_ui_decode_swipe(g_touch_start_point, endPoint, &direction)) return;
  g_touch_swipe_detected = true;
  if (direction == LV_DIR_LEFT) { app_audio_ui_request_menu_beep(app_state_settings().menuBeepEnabled); app_ui_show_screen(APP_SCREEN_MAIN_MENU); }
}

static void app_ui_back_to_main_event_cb(lv_event_t *event) {
  (void)event;
  if (g_touch_swipe_detected) { g_touch_swipe_detected = false; return; }
  app_audio_ui_request_menu_beep(app_state_settings().menuBeepEnabled);
  app_ui_show_screen(APP_SCREEN_MAIN_MENU);
}

static void app_ui_boot_loading_touch_cb(lv_event_t *event) {
  lv_event_code_t code = lv_event_get_code(event);
#if APP_BOOT_LOADING_TAP_PAUSE_ENABLED
  if (code == LV_EVENT_PRESSED) { g_boot_touch_tracking = app_ui_get_active_touch_point(&g_boot_touch_start_point); return; }
  if (code == LV_EVENT_RELEASED && g_boot_touch_tracking) {
    g_boot_touch_tracking = false;
    lv_point_t endPoint;
    if (!app_ui_get_active_touch_point(&endPoint)) return;
    lv_dir_t direction;
    if (app_ui_decode_swipe(g_boot_touch_start_point, endPoint, &direction)) return;
    app_boot_toggle_pause();
  }
#else
  (void)code;
#endif
}

// -------------------------------------------------------------
// Stage 9: physical button input service.
// Consumes semantic events from app_state.input (published by app_local_hw).
// Owns wake behavior: while idle (dim/off) the first press only wakes the display.
// Button-only actions (Door, Radio, monitoring scroll) do not change touch behavior.
// -------------------------------------------------------------
static lv_dir_t app_ui_input_to_direction(AppInputEvent input) {
  switch (input) {
    case APP_INPUT_UP: return LV_DIR_TOP;
    case APP_INPUT_DOWN: return LV_DIR_BOTTOM;
    case APP_INPUT_ENTER: return LV_DIR_RIGHT;
    case APP_INPUT_BACK: return LV_DIR_LEFT;
    default: return LV_DIR_NONE;
  }
}

static void app_ui_route_input(AppInputEvent input) {
  AppScreenId activeScreen = app_state_get().ui.currentScreen;
  if (activeScreen == APP_SCREEN_BOOT_LOADING || activeScreen == APP_SCREEN_BOOT_SPLASH) return;
  if (activeScreen == APP_SCREEN_GLOBAL_STATUSES || activeScreen == APP_SCREEN_SERIAL_MONITORING) { app_monitoring_route_input(input); return; }
  if (activeScreen == APP_SCREEN_DOOR_CONTROL && input == APP_INPUT_ENTER) { app_screen_door_control_press_button(); return; }
  if (activeScreen == APP_SCREEN_RADIO_CONTROL) {
    if (input == APP_INPUT_UP) { app_screen_radio_control_press_button(1); return; }
    if (input == APP_INPUT_DOWN) { app_screen_radio_control_press_button(3); return; }
    if (input == APP_INPUT_ENTER) { app_screen_radio_control_press_button(2); return; }
  }
  if (activeScreen == APP_SCREEN_MODE && app_screen_lock_terminal_is_active()) { app_screen_lock_terminal_back(); return; }
  lv_dir_t direction = app_ui_input_to_direction(input);
  if (direction != LV_DIR_NONE) app_ui_route_direction(direction);
}

static void app_ui_input_service() {
  AppInputEvent input = app_state_take_input();
  if (input == APP_INPUT_NONE) return;
  if (app_state_display_is_idle(lv_disp_get_inactive_time(nullptr))) {
    AppSettingsWakeMode wakeMode = app_state_settings().wakeMode;
    if (wakeMode == APP_SETTINGS_WAKE_ANY_INPUT || wakeMode == APP_SETTINGS_WAKE_BUTTON) lv_disp_trig_activity(nullptr);
    return;
  }
  lv_disp_trig_activity(nullptr);
  app_ui_route_input(input);
}

static void app_ui_screens_update() {
  app_screen_boot_loading_update();
  app_screen_main_menu_update();
  app_screen_system_utilities_update();
  app_screen_local_telemetry_update();
  app_screen_system_utility_status_update();
  app_screen_lock_terminal_update();
  app_screen_settings_update();
  app_screen_light_modes_update();
  app_screen_door_control_update();
  app_screen_radio_control_update();
  app_screen_global_statuses_update();
  app_screen_serial_monitoring_update();
}

#endif // APP_UI_SCREENS_H
