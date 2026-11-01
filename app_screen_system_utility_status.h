/*
  File: app_screen_system_utility_status.h
  Project: Fallout Central Terminal
  Layer: Application/UI System Utilities transient status screen
  Application UI Version: v0.2.4-system-utility-terminal-no-dots-fit4
  Status: Shared terminal-style rows without dotted filler for ATOMIC COMMAND and HOLOTAPE READER

  Ownership:
  - Own transient utility status screens opened from SYSTEM UTILITIES.
  - Render ATOMIC COMMAND and HOLOTAPE READER as terminal-style diagnostic status screens.
  - Use left-aligned typed terminal rows only; no dotted filler and no right-side status field.
  - Keep final critical status centered between two fixed LVGL separator lines.
  - Return to SYSTEM UTILITIES on left swipe.
  - Do not touch app_state settings, demo, ESP-NOW, hardware, Local Telemetry, screensaver or NVS logic.

  Integration rules:
  - Include after app_ui_theme/app_ui helper declarations and after app_state.h.
  - app_ui_screens.h should call:
      app_screen_system_utility_status_create_atomic_command();
      app_screen_system_utility_status_create_holotape_reader();
  - app_ui_screens.h update loop should call:
      app_screen_system_utility_status_update();
  - app_ui_screens.h should call app_screen_system_utility_status_mark_inactive() when another screen is created.

  Design rules:
  - Standard header and footer are preserved.
  - The screen title is centered below the header with extra vertical breathing room.
  - Diagnostic rows are left-aligned typed text only.
  - The final critical status block is centered between fixed separator lines.
  - Only one [!] warning marker is used in the final status block.

  Change Log:
  v0.2.4-system-utility-terminal-no-dots-fit4 - 2026-06-25
    - Removed dotted filler objects completely.
    - Removed row status field remnants from the row object model.
    - Expanded left text row width to use the available terminal content area.
    - Preserved centered final critical error block between fixed separator lines.
    - Preserved title spacing, screen-local LVGL timer and swipe-left return to SYSTEM UTILITIES.
    - Preserved app_state, settings, demo, ESP-NOW, hardware, Local Telemetry, screensaver and NVS behavior.

  v0.2.3-system-utility-terminal-two-field-fit3 - 2026-06-25
    - Removed the third right-aligned status field because it visually collided with long row names.
    - Kept each diagnostic row as left text plus trailing dotted filler only.
    - Extended dotted filler toward the right side while keeping the row text unclipped.
    - Preserved centered final critical error block between fixed separator lines.
    - Preserved screen-local LVGL timer and swipe-left return to SYSTEM UTILITIES.
    - Preserved app_state, settings, demo, ESP-NOW, hardware, Local Telemetry, screensaver and NVS behavior.

  v0.2.2-system-utility-terminal-rows-fit2 - 2026-06-25
    - Reworked diagnostic rows into separate left/dots/status objects to avoid ragged forced wrapping.
    - Locked separator line positions and centered the final status block between them.
    - Reduced [!] marker usage to one critical warning marker.
    - Lowered the screen title to improve spacing below the header separator.
    - Preserved screen-local LVGL timer and swipe-left return to SYSTEM UTILITIES.
    - Preserved app_state, settings, demo, ESP-NOW, hardware, Local Telemetry, screensaver and NVS behavior.

  v0.2.1-system-utility-terminal-log-fit1 - 2026-06-25
    - Shortened terminal log lines to avoid forced line wrapping on the 448x368 display.
    - Replaced ASCII ===== dividers with two LVGL separator lines.
    - Added [!] warning markers to final critical error lines.
    - Preserved typewriter effect, screen-local timer and swipe-left return to SYSTEM UTILITIES.
    - Preserved app_state, settings, demo, ESP-NOW, hardware, Local Telemetry, screensaver and NVS behavior.

  v0.2.0-system-utility-terminal-log - 2026-06-25
    - Replaced animated CONNECTING placeholder with terminal-style typed diagnostic log.
    - Added ATOMIC COMMAND log sequence with REMOTE WARHEAD LINK unavailable error.
    - Added HOLOTAPE READER log sequence with HOLOTAPE DATA BUS unavailable error.
    - Preserved screen-local LVGL timer and swipe-left return to SYSTEM UTILITIES.
    - Preserved app_state, settings, demo, ESP-NOW, hardware, Local Telemetry, screensaver and NVS behavior.

  v0.1.0-system-utility-status-placeholders - 2026-06-24
    - Added shared animated placeholder for ATOMIC COMMAND and HOLOTAPE READER.
    - Added screen-local LVGL timer for CONNECTING dot animation.
    - Added swipe-left return to SYSTEM UTILITIES.
    - No app_state fields, settings, demo, ESP-NOW, hardware or Local Telemetry behavior changed.
*/
#ifndef APP_SCREEN_SYSTEM_UTILITY_STATUS_H
#define APP_SCREEN_SYSTEM_UTILITY_STATUS_H

#include <Arduino.h>
#include <stdint.h>
#include <string.h>
#include <lvgl.h>

#define APP_SYSTEM_UTILITY_STATUS_TITLE_Y 84
#define APP_SYSTEM_UTILITY_ROW_LEFT_X 24
#define APP_SYSTEM_UTILITY_ROW_LEFT_W 396
#define APP_SYSTEM_UTILITY_ROW_Y 126
#define APP_SYSTEM_UTILITY_ROW_H 24
#define APP_SYSTEM_UTILITY_ROW_GAP 4
#define APP_SYSTEM_UTILITY_SEPARATOR_X 28
#define APP_SYSTEM_UTILITY_SEPARATOR_W 392
#define APP_SYSTEM_UTILITY_SEPARATOR_TOP_Y 242
#define APP_SYSTEM_UTILITY_SEPARATOR_BOTTOM_Y 312
#define APP_SYSTEM_UTILITY_ERROR_BLOCK_Y 259
#define APP_SYSTEM_UTILITY_ERROR_BLOCK_LINE_GAP 25
#define APP_SYSTEM_UTILITY_TYPE_MS 24UL
#define APP_SYSTEM_UTILITY_ROW_PAUSE_MS 180UL
#define APP_SYSTEM_UTILITY_TIMER_MS 20UL
#define APP_SYSTEM_UTILITY_MAX_ROW_CHARS 64U
#define APP_SYSTEM_UTILITY_ROW_COUNT 4U

enum AppSystemUtilityStatusKind : uint8_t {
  APP_SYSTEM_UTILITY_STATUS_ATOMIC_COMMAND = 0,
  APP_SYSTEM_UTILITY_STATUS_HOLOTAPE_READER
};

enum AppSystemUtilityTypePhase : uint8_t {
  APP_SYSTEM_UTILITY_PHASE_ROWS = 0,
  APP_SYSTEM_UTILITY_PHASE_ERROR_1,
  APP_SYSTEM_UTILITY_PHASE_ERROR_2,
  APP_SYSTEM_UTILITY_PHASE_DONE
};

struct AppSystemUtilityStatusRowSpec {
  const char *left;
};

struct AppSystemUtilityStatusRowObjects {
  lv_obj_t *left;
  char leftBuffer[APP_SYSTEM_UTILITY_MAX_ROW_CHARS];
};

static bool app_screen_system_utility_status_is_active();
static void app_screen_system_utility_status_mark_inactive();
static void app_screen_system_utility_status_create_atomic_command();
static void app_screen_system_utility_status_create_holotape_reader();
static void app_screen_system_utility_status_update();
static void app_screen_system_utility_status_back();
static void app_screen_system_utility_status_timer_cb(lv_timer_t *timer);

static bool g_system_utility_status_active = false;
static AppSystemUtilityStatusKind g_system_utility_status_kind = APP_SYSTEM_UTILITY_STATUS_ATOMIC_COMMAND;
static AppSystemUtilityTypePhase g_system_utility_status_phase = APP_SYSTEM_UTILITY_PHASE_ROWS;
static uint32_t g_system_utility_status_last_type_ms = 0;
static uint32_t g_system_utility_status_pause_until_ms = 0;
static uint8_t g_system_utility_status_current_row = 0;
static uint8_t g_system_utility_status_current_char = 0;
static lv_timer_t *g_system_utility_status_timer = nullptr;

static lv_point_t g_system_utility_status_touch_start_point;
static bool g_system_utility_status_touch_tracking = false;
static bool g_system_utility_status_touch_swipe_detected = false;

static lv_obj_t *g_system_utility_status_title_label = nullptr;
static lv_obj_t *g_system_utility_status_separator_top = nullptr;
static lv_obj_t *g_system_utility_status_separator_bottom = nullptr;
static lv_obj_t *g_system_utility_status_error_1_label = nullptr;
static lv_obj_t *g_system_utility_status_error_2_label = nullptr;
static char g_system_utility_status_error_1_buffer[48];
static char g_system_utility_status_error_2_buffer[48];
static AppSystemUtilityStatusRowObjects g_system_utility_status_rows[APP_SYSTEM_UTILITY_ROW_COUNT];

static const AppSystemUtilityStatusRowSpec APP_SYSTEM_UTILITY_ATOMIC_ROWS[APP_SYSTEM_UTILITY_ROW_COUNT] = {
  { "> LOADING ATOMIC COMMAND" },
  { "> LINK PROTOCOL" },
  { "> CONNECTING TO WARHEAD" },
  { "  [ERROR] CONNECTION TIMEOUT" }
};

static const AppSystemUtilityStatusRowSpec APP_SYSTEM_UTILITY_HOLOTAPE_ROWS[APP_SYSTEM_UTILITY_ROW_COUNT] = {
  { "> LOADING HOLOTAPE READER" },
  { "> TAPE INTERFACE" },
  { "> READING ARCHIVE INDEX" },
  { "  [ERROR] DATA BUS TIMEOUT" }
};

static const char APP_SYSTEM_UTILITY_ATOMIC_ERROR_1[] = "[!] CRITICAL ERROR: OFFLINE";
static const char APP_SYSTEM_UTILITY_ATOMIC_ERROR_2[] = "WARHEAD LINK UNAVAILABLE";
static const char APP_SYSTEM_UTILITY_HOLOTAPE_ERROR_1[] = "[!] CRITICAL ERROR: OFFLINE";
static const char APP_SYSTEM_UTILITY_HOLOTAPE_ERROR_2[] = "HOLOTAPE BUS UNAVAILABLE";

static bool app_screen_system_utility_status_is_active() {
  return g_system_utility_status_active;
}

static const char *app_system_utility_status_title() {
  switch (g_system_utility_status_kind) {
    case APP_SYSTEM_UTILITY_STATUS_HOLOTAPE_READER:
      return "HOLOTAPE READER";
    case APP_SYSTEM_UTILITY_STATUS_ATOMIC_COMMAND:
    default:
      return "ATOMIC COMMAND";
  }
}

static const AppSystemUtilityStatusRowSpec *app_system_utility_status_rows_source() {
  switch (g_system_utility_status_kind) {
    case APP_SYSTEM_UTILITY_STATUS_HOLOTAPE_READER:
      return APP_SYSTEM_UTILITY_HOLOTAPE_ROWS;
    case APP_SYSTEM_UTILITY_STATUS_ATOMIC_COMMAND:
    default:
      return APP_SYSTEM_UTILITY_ATOMIC_ROWS;
  }
}

static const char *app_system_utility_status_error_1_source() {
  switch (g_system_utility_status_kind) {
    case APP_SYSTEM_UTILITY_STATUS_HOLOTAPE_READER:
      return APP_SYSTEM_UTILITY_HOLOTAPE_ERROR_1;
    case APP_SYSTEM_UTILITY_STATUS_ATOMIC_COMMAND:
    default:
      return APP_SYSTEM_UTILITY_ATOMIC_ERROR_1;
  }
}

static const char *app_system_utility_status_error_2_source() {
  switch (g_system_utility_status_kind) {
    case APP_SYSTEM_UTILITY_STATUS_HOLOTAPE_READER:
      return APP_SYSTEM_UTILITY_HOLOTAPE_ERROR_2;
    case APP_SYSTEM_UTILITY_STATUS_ATOMIC_COMMAND:
    default:
      return APP_SYSTEM_UTILITY_ATOMIC_ERROR_2;
  }
}

static void app_screen_system_utility_status_mark_inactive() {
  g_system_utility_status_active = false;
  if (g_system_utility_status_timer != nullptr) {
    lv_timer_del(g_system_utility_status_timer);
    g_system_utility_status_timer = nullptr;
  }
}

static lv_obj_t *app_system_utility_status_create_label(lv_obj_t *root, const char *text, int16_t x, int16_t y, int16_t w, lv_style_t *style, lv_text_align_t align) {
  lv_obj_t *label = app_ui_create_label(root, text, x, y, w, style);
  lv_label_set_long_mode(label, LV_LABEL_LONG_CLIP);
  lv_obj_set_style_text_align(label, align, 0);
  return label;
}

static lv_obj_t *app_system_utility_status_create_separator(lv_obj_t *root, int16_t y) {
  lv_obj_t *line = lv_obj_create(root);
  lv_obj_remove_style_all(line);
  lv_obj_set_pos(line, APP_SYSTEM_UTILITY_SEPARATOR_X, y);
  lv_obj_set_size(line, APP_SYSTEM_UTILITY_SEPARATOR_W, 1);
  lv_obj_set_style_bg_color(line, app_ui_color_secondary(), 0);
  lv_obj_set_style_bg_opa(line, LV_OPA_70, 0);
  lv_obj_clear_flag(line, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_clear_flag(line, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(line, LV_OBJ_FLAG_HIDDEN);
  return line;
}

static void app_system_utility_status_reset_typewriter() {
  g_system_utility_status_phase = APP_SYSTEM_UTILITY_PHASE_ROWS;
  g_system_utility_status_last_type_ms = 0;
  g_system_utility_status_pause_until_ms = 0;
  g_system_utility_status_current_row = 0;
  g_system_utility_status_current_char = 0;

  memset(g_system_utility_status_error_1_buffer, 0, sizeof(g_system_utility_status_error_1_buffer));
  memset(g_system_utility_status_error_2_buffer, 0, sizeof(g_system_utility_status_error_2_buffer));

  for (uint8_t i = 0; i < APP_SYSTEM_UTILITY_ROW_COUNT; ++i) {
    memset(g_system_utility_status_rows[i].leftBuffer, 0, sizeof(g_system_utility_status_rows[i].leftBuffer));
  }
}

static void app_system_utility_status_set_row_text(uint8_t rowIndex) {
  if (rowIndex >= APP_SYSTEM_UTILITY_ROW_COUNT) return;
  AppSystemUtilityStatusRowObjects &row = g_system_utility_status_rows[rowIndex];
  if (row.left != nullptr) lv_label_set_text(row.left, row.leftBuffer);
}

static void app_system_utility_status_show_error_block() {
  if (g_system_utility_status_separator_top != nullptr) lv_obj_clear_flag(g_system_utility_status_separator_top, LV_OBJ_FLAG_HIDDEN);
  if (g_system_utility_status_separator_bottom != nullptr) lv_obj_clear_flag(g_system_utility_status_separator_bottom, LV_OBJ_FLAG_HIDDEN);
}

static void app_system_utility_status_type_row() {
  const AppSystemUtilityStatusRowSpec *rows = app_system_utility_status_rows_source();

  if (g_system_utility_status_current_row >= APP_SYSTEM_UTILITY_ROW_COUNT) {
    app_system_utility_status_show_error_block();
    g_system_utility_status_phase = APP_SYSTEM_UTILITY_PHASE_ERROR_1;
    g_system_utility_status_current_char = 0;
    g_system_utility_status_pause_until_ms = millis() + APP_SYSTEM_UTILITY_ROW_PAUSE_MS;
    return;
  }

  uint8_t rowIndex = g_system_utility_status_current_row;
  AppSystemUtilityStatusRowObjects &row = g_system_utility_status_rows[rowIndex];
  const AppSystemUtilityStatusRowSpec &spec = rows[rowIndex];
  size_t leftLen = strlen(spec.left);

  if (g_system_utility_status_current_char < leftLen && g_system_utility_status_current_char < (APP_SYSTEM_UTILITY_MAX_ROW_CHARS - 1U)) {
    row.leftBuffer[g_system_utility_status_current_char] = spec.left[g_system_utility_status_current_char];
    row.leftBuffer[g_system_utility_status_current_char + 1U] = '\0';
    g_system_utility_status_current_char++;
    app_system_utility_status_set_row_text(rowIndex);
    return;
  }

  g_system_utility_status_current_row++;
  g_system_utility_status_current_char = 0;
  g_system_utility_status_pause_until_ms = millis() + APP_SYSTEM_UTILITY_ROW_PAUSE_MS;
}

static void app_system_utility_status_type_error_line(const char *source, char *buffer, size_t bufferSize, lv_obj_t *label, AppSystemUtilityTypePhase nextPhase) {
  if (source == nullptr || buffer == nullptr || bufferSize == 0 || label == nullptr) return;

  size_t len = strlen(source);
  if (g_system_utility_status_current_char < len && g_system_utility_status_current_char < (bufferSize - 1U)) {
    buffer[g_system_utility_status_current_char] = source[g_system_utility_status_current_char];
    buffer[g_system_utility_status_current_char + 1U] = '\0';
    g_system_utility_status_current_char++;
    lv_label_set_text(label, buffer);
    return;
  }

  g_system_utility_status_phase = nextPhase;
  g_system_utility_status_current_char = 0;
  g_system_utility_status_pause_until_ms = millis() + APP_SYSTEM_UTILITY_ROW_PAUSE_MS;
}

static void app_screen_system_utility_status_apply() {
  if (!g_system_utility_status_active) return;

  uint32_t now = millis();
  if (g_system_utility_status_pause_until_ms > now) return;
  if (now - g_system_utility_status_last_type_ms < APP_SYSTEM_UTILITY_TYPE_MS) return;

  g_system_utility_status_last_type_ms = now;

  switch (g_system_utility_status_phase) {
    case APP_SYSTEM_UTILITY_PHASE_ROWS:
      app_system_utility_status_type_row();
      break;
    case APP_SYSTEM_UTILITY_PHASE_ERROR_1:
      app_system_utility_status_type_error_line(app_system_utility_status_error_1_source(), g_system_utility_status_error_1_buffer, sizeof(g_system_utility_status_error_1_buffer), g_system_utility_status_error_1_label, APP_SYSTEM_UTILITY_PHASE_ERROR_2);
      break;
    case APP_SYSTEM_UTILITY_PHASE_ERROR_2:
      app_system_utility_status_type_error_line(app_system_utility_status_error_2_source(), g_system_utility_status_error_2_buffer, sizeof(g_system_utility_status_error_2_buffer), g_system_utility_status_error_2_label, APP_SYSTEM_UTILITY_PHASE_DONE);
      break;
    case APP_SYSTEM_UTILITY_PHASE_DONE:
    default:
      break;
  }
}

static void app_screen_system_utility_status_timer_cb(lv_timer_t *timer) {
  if (timer != g_system_utility_status_timer) return;

  if (!g_system_utility_status_active || app_state_get().ui.currentScreen != APP_SCREEN_MODE) {
    app_screen_system_utility_status_mark_inactive();
    return;
  }

  app_screen_system_utility_status_apply();
}

static void app_screen_system_utility_status_back() {
  app_audio_ui_request_menu_beep(app_state_settings().menuBeepEnabled);
  app_screen_system_utility_status_mark_inactive();
  app_ui_show_screen(APP_SCREEN_MODE);
}

static void app_screen_system_utility_status_touch_cb(lv_event_t *event) {
  lv_event_code_t code = lv_event_get_code(event);

  if (code == LV_EVENT_PRESSED) {
    g_system_utility_status_touch_swipe_detected = false;
    g_system_utility_status_touch_tracking = app_ui_get_active_touch_point(&g_system_utility_status_touch_start_point);
    return;
  }

  if (code != LV_EVENT_RELEASED || !g_system_utility_status_touch_tracking) return;
  g_system_utility_status_touch_tracking = false;

  lv_point_t endPoint;
  if (!app_ui_get_active_touch_point(&endPoint)) return;

  lv_dir_t direction;
  if (!app_ui_decode_swipe(g_system_utility_status_touch_start_point, endPoint, &direction)) return;

  g_system_utility_status_touch_swipe_detected = true;
  if (direction == LV_DIR_LEFT) app_screen_system_utility_status_back();
}

static void app_screen_system_utility_status_create_rows(lv_obj_t *root) {
  for (uint8_t i = 0; i < APP_SYSTEM_UTILITY_ROW_COUNT; ++i) {
    int16_t y = APP_SYSTEM_UTILITY_ROW_Y + ((APP_SYSTEM_UTILITY_ROW_H + APP_SYSTEM_UTILITY_ROW_GAP) * i);
    g_system_utility_status_rows[i].left = app_system_utility_status_create_label(root, "", APP_SYSTEM_UTILITY_ROW_LEFT_X, y, APP_SYSTEM_UTILITY_ROW_LEFT_W, &g_style_body_label, LV_TEXT_ALIGN_LEFT);
  }
}

static void app_screen_system_utility_status_create(AppSystemUtilityStatusKind kind) {
  app_state_set_current_screen(APP_SCREEN_MODE);
  app_screen_system_utility_status_mark_inactive();

  g_system_utility_status_active = true;
  g_system_utility_status_kind = kind;
  g_system_utility_status_touch_tracking = false;
  g_system_utility_status_touch_swipe_detected = false;
  app_system_utility_status_reset_typewriter();

  lv_obj_t *root = app_ui_create_root();
  app_ui_create_header(root, false);
  app_ui_create_footer(root);

  lv_obj_add_flag(root, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(root, app_screen_system_utility_status_touch_cb, LV_EVENT_PRESSED, nullptr);
  lv_obj_add_event_cb(root, app_screen_system_utility_status_touch_cb, LV_EVENT_RELEASED, nullptr);

  g_system_utility_status_title_label = app_system_utility_status_create_label(root, app_system_utility_status_title(), 0, APP_SYSTEM_UTILITY_STATUS_TITLE_Y, APP_UI_WIDTH, &g_style_title_label, LV_TEXT_ALIGN_CENTER);
  app_screen_system_utility_status_create_rows(root);

  g_system_utility_status_separator_top = app_system_utility_status_create_separator(root, APP_SYSTEM_UTILITY_SEPARATOR_TOP_Y);
  g_system_utility_status_separator_bottom = app_system_utility_status_create_separator(root, APP_SYSTEM_UTILITY_SEPARATOR_BOTTOM_Y);
  g_system_utility_status_error_1_label = app_system_utility_status_create_label(root, "", 0, APP_SYSTEM_UTILITY_ERROR_BLOCK_Y, APP_UI_WIDTH, &g_style_body_label, LV_TEXT_ALIGN_CENTER);
  g_system_utility_status_error_2_label = app_system_utility_status_create_label(root, "", 0, APP_SYSTEM_UTILITY_ERROR_BLOCK_Y + APP_SYSTEM_UTILITY_ERROR_BLOCK_LINE_GAP, APP_UI_WIDTH, &g_style_body_label, LV_TEXT_ALIGN_CENTER);

  app_screen_system_utility_status_apply();
  g_system_utility_status_timer = lv_timer_create(app_screen_system_utility_status_timer_cb, APP_SYSTEM_UTILITY_TIMER_MS, nullptr);
}

static void app_screen_system_utility_status_create_atomic_command() {
  app_audio_ui_request_menu_beep(app_state_settings().menuBeepEnabled);
  app_screen_system_utility_status_create(APP_SYSTEM_UTILITY_STATUS_ATOMIC_COMMAND);
}

static void app_screen_system_utility_status_create_holotape_reader() {
  app_audio_ui_request_menu_beep(app_state_settings().menuBeepEnabled);
  app_screen_system_utility_status_create(APP_SYSTEM_UTILITY_STATUS_HOLOTAPE_READER);
}

static void app_screen_system_utility_status_update() {
  if (!g_system_utility_status_active) return;
  app_screen_system_utility_status_apply();
}

#endif // APP_SCREEN_SYSTEM_UTILITY_STATUS_H
