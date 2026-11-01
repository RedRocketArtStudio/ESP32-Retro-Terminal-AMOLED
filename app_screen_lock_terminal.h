/*
  File: app_screen_lock_terminal.h
  Project: Fallout Central Terminal
  Layer: Application/UI Lock Terminal Screen
  Application UI Version: v0.2.2-lock-terminal-matrix-burst-tuning
  Status: TERMINAL LOCKED matrix with multi-slot unstable symbol bursts and redistributed keyword layout

  Ownership:
  - Own LOCK TERMINAL screen opened from SYSTEM UTILITIES.
  - Display a Fallout/RobCo-inspired terminal lockout matrix.
  - Animate only the local screen text buffer; do not write to app_state.
  - Return to SYSTEM UTILITIES on any tap or swipe.
  - Do not touch screensaver, power management, NVS, settings, ESP-NOW, demo or hardware state.

  Integration rules:
  - app_ui_screens.h already routes SYSTEM UTILITIES item 4 to app_screen_lock_terminal_create().
  - app_ui_screens_update() should call app_screen_lock_terminal_update().
  - This screen keeps its own LVGL timer and deletes it on exit.

  Design rules:
  - Standard app header and footer are used.
  - Top block before the first separator is preserved: title/warning/attempts.
  - Internal screen title is TERMINAL LOCKED.
  - Attempts left are represented by three small blocks, using the same object principle as the boot progress bar.
  - Matrix uses one wide column to better use the 448 px width.
  - Matrix uses g_style_body_label / ShareTech_20 style.
  - Addresses and alphanumeric keywords stay stable.
  - Several selected special symbols can enter short unstable bursts at the same time.
  - Each unstable symbol cycles through several symbols before freezing on a final value.

  Tuning:
  - APP_LOCK_TERMINAL_BURST_SLOT_COUNT controls effect intensity: how many symbols may scramble simultaneously.
  - APP_LOCK_TERMINAL_PICK_MS controls how often a free slot picks a new symbol.
  - APP_LOCK_TERMINAL_BURST_STEP_MS controls how fast an unstable symbol cycles.
  - APP_LOCK_TERMINAL_BURST_STEPS controls how many variants are displayed before the symbol freezes.

  Change Log:
  v0.2.2-lock-terminal-matrix-burst-tuning - 2026-06-25
    - Added configurable multi-slot burst animation for simultaneous unstable symbols.
    - Made burst animation slightly faster and longer than v0.2.1.
    - Added APP_LOCK_TERMINAL_BURST_SLOT_COUNT for effect intensity.
    - Redistributed keywords across the matrix instead of keeping them mostly at the right edge.
    - Kept the matrix visually column-like with a cleaner right boundary.
    - Preserved TERMINAL LOCKED title, top block, attempts blocks, standard header/footer and any-input cancel behavior.
    - No app_ui_screens.h, app_state, app_demo_mode, ESP-NOW, settings, hardware, sensor or Local Telemetry behavior changed.

  v0.2.1-lock-terminal-matrix-v2 - 2026-06-25
    - Changed internal title from LOCK TERMINAL to TERMINAL LOCKED.
    - Expanded matrix area horizontally and slightly upward to fit 8 visible rows.
    - Removed bottom hint label to give the matrix more vertical room.
    - Replaced broad per-tick scrambling with slower single-symbol burst animation.
    - Each burst cycles quickly through several symbols before freezing to a final symbol.
    - Preserved attempts blocks, standard header/footer, any-input cancel behavior and router function names.
    - No app_ui_screens.h, app_state, app_demo_mode, ESP-NOW, settings, hardware, sensor or Local Telemetry behavior changed.
*/
#ifndef APP_SCREEN_LOCK_TERMINAL_H
#define APP_SCREEN_LOCK_TERMINAL_H

#include <Arduino.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>
#include <lvgl.h>

#define APP_LOCK_TERMINAL_TITLE_Y 74
#define APP_LOCK_TERMINAL_WARNING_Y 104
#define APP_LOCK_TERMINAL_ATTEMPTS_Y 132
#define APP_LOCK_TERMINAL_ATTEMPTS_LABEL_X 34
#define APP_LOCK_TERMINAL_ATTEMPTS_LABEL_W 236
#define APP_LOCK_TERMINAL_ATTEMPT_BLOCK_X 278
#define APP_LOCK_TERMINAL_ATTEMPT_BLOCK_Y 137
#define APP_LOCK_TERMINAL_ATTEMPT_BLOCK_W 11
#define APP_LOCK_TERMINAL_ATTEMPT_BLOCK_H 11
#define APP_LOCK_TERMINAL_ATTEMPT_BLOCK_GAP 8
#define APP_LOCK_TERMINAL_LINE_X 28
#define APP_LOCK_TERMINAL_LINE_W 392
#define APP_LOCK_TERMINAL_LINE1_Y 158
#define APP_LOCK_TERMINAL_LINE2_Y 333
#define APP_LOCK_TERMINAL_MATRIX_X 16
#define APP_LOCK_TERMINAL_MATRIX_Y 160
#define APP_LOCK_TERMINAL_MATRIX_W 420
#define APP_LOCK_TERMINAL_PICK_MS 250UL
#define APP_LOCK_TERMINAL_BURST_STEP_MS 28UL
#define APP_LOCK_TERMINAL_BURST_STEPS 9U
#define APP_LOCK_TERMINAL_BURST_SLOT_COUNT 3U
#define APP_LOCK_TERMINAL_TIMER_MS 20UL

static bool app_screen_lock_terminal_is_active();
static void app_screen_lock_terminal_mark_inactive();
static void app_screen_lock_terminal_create();
static void app_screen_lock_terminal_update();
static void app_screen_lock_terminal_back();
static void app_screen_lock_terminal_timer_cb(lv_timer_t *timer);

struct AppLockTerminalBurstSlot {
  bool active;
  int16_t index;
  uint8_t step;
  uint32_t lastStepMs;
};

static bool g_lock_terminal_active = false;
static uint32_t g_lock_terminal_last_pick_ms = 0;
static lv_timer_t *g_lock_terminal_timer = nullptr;
static AppLockTerminalBurstSlot g_lock_terminal_burst_slots[APP_LOCK_TERMINAL_BURST_SLOT_COUNT];

static lv_point_t g_lock_terminal_touch_start_point;
static bool g_lock_terminal_touch_tracking = false;
static bool g_lock_terminal_touch_swipe_detected = false;

static lv_obj_t *g_lock_terminal_title_label = nullptr;
static lv_obj_t *g_lock_terminal_warning_label = nullptr;
static lv_obj_t *g_lock_terminal_attempts_label = nullptr;
static lv_obj_t *g_lock_terminal_attempt_blocks[3] = { nullptr, nullptr, nullptr };
static lv_obj_t *g_lock_terminal_matrix_label = nullptr;

static const char APP_LOCK_TERMINAL_SYMBOL_POOL[] = "<>=$*,'\":;][}{!@#%^&+-\\|/?~";

static const char APP_LOCK_TERMINAL_MATRIX_SEED[] =
  "0xF964  <<<<LOCK$$$'}};+~@!*##%&<{\n"
  "0xF970  $:_:^-^[!*+=)SPIE>%%({%};.\n"
  "0xF97C  $$>*JOIN][<<-,.:);++-=.+#&\n"
  "0xF988  |!><,+$@#|?~~%+@+&>:<[CODE\n"
  "0xF994  =-|!!%[*+.[]NODE:_:_<#%!&~\n"
  "0xF9A0  *+LINK[]_@-**$@|*%//%~%+=>\n"
  "0xF9AC  ~!@#%^&*()_+=--=TRICK{}|[]\n"
  "0xF9B8  +- TRIED =_=:<#%!&~&+=->:(";



static char g_lock_terminal_matrix_text[sizeof(APP_LOCK_TERMINAL_MATRIX_SEED)] = "";

static bool app_screen_lock_terminal_is_active() {
  return g_lock_terminal_active;
}

static lv_color_t app_lock_terminal_normal_color() { return app_ui_color_primary(); }
static lv_color_t app_lock_terminal_dim_color() { return app_ui_color_secondary(); }

static void app_lock_terminal_reset_matrix() {
  strncpy(g_lock_terminal_matrix_text, APP_LOCK_TERMINAL_MATRIX_SEED, sizeof(g_lock_terminal_matrix_text) - 1);
  g_lock_terminal_matrix_text[sizeof(g_lock_terminal_matrix_text) - 1] = '\0';
}

static void app_lock_terminal_reset_burst_slots() {
  for (uint8_t i = 0; i < APP_LOCK_TERMINAL_BURST_SLOT_COUNT; ++i) {
    g_lock_terminal_burst_slots[i].active = false;
    g_lock_terminal_burst_slots[i].index = -1;
    g_lock_terminal_burst_slots[i].step = 0;
    g_lock_terminal_burst_slots[i].lastStepMs = 0;
  }
}

static void app_screen_lock_terminal_mark_inactive() {
  g_lock_terminal_active = false;
  if (g_lock_terminal_timer != nullptr) {
    lv_timer_del(g_lock_terminal_timer);
    g_lock_terminal_timer = nullptr;
  }
}

static lv_obj_t *app_lock_terminal_create_label(lv_obj_t *root, const char *text, int16_t x, int16_t y, int16_t w, lv_style_t *style, lv_text_align_t align) {
  lv_obj_t *label = app_ui_create_label(root, text, x, y, w, style);
  lv_label_set_long_mode(label, LV_LABEL_LONG_CLIP);
  lv_obj_set_style_text_align(label, align, 0);
  return label;
}

static void app_lock_terminal_create_separator(lv_obj_t *root, int16_t y) {
  lv_obj_t *line = lv_obj_create(root);
  lv_obj_remove_style_all(line);
  lv_obj_set_pos(line, APP_LOCK_TERMINAL_LINE_X, y);
  lv_obj_set_size(line, APP_LOCK_TERMINAL_LINE_W, 1);
  lv_obj_set_style_bg_color(line, app_lock_terminal_dim_color(), 0);
  lv_obj_set_style_bg_opa(line, LV_OPA_70, 0);
  lv_obj_clear_flag(line, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_clear_flag(line, LV_OBJ_FLAG_SCROLLABLE);
}

static void app_lock_terminal_create_attempt_blocks(lv_obj_t *root) {
  for (uint8_t i = 0; i < 3; ++i) {
    lv_obj_t *block = lv_obj_create(root);
    lv_obj_remove_style_all(block);
    lv_obj_set_pos(
      block,
      APP_LOCK_TERMINAL_ATTEMPT_BLOCK_X + (i * (APP_LOCK_TERMINAL_ATTEMPT_BLOCK_W + APP_LOCK_TERMINAL_ATTEMPT_BLOCK_GAP)),
      APP_LOCK_TERMINAL_ATTEMPT_BLOCK_Y
    );
    lv_obj_set_size(block, APP_LOCK_TERMINAL_ATTEMPT_BLOCK_W, APP_LOCK_TERMINAL_ATTEMPT_BLOCK_H);
    lv_obj_set_style_bg_color(block, app_lock_terminal_normal_color(), 0);
    lv_obj_set_style_bg_opa(block, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(block, 0, 0);
    lv_obj_set_style_radius(block, 0, 0);
    lv_obj_clear_flag(block, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(block, LV_OBJ_FLAG_SCROLLABLE);
    g_lock_terminal_attempt_blocks[i] = block;
  }
}

static bool app_lock_terminal_is_scramble_candidate(char c) {
  if (c == '\0' || c == '\n' || c == ' ') return false;
  if (isalnum((unsigned char)c)) return false;
  return true;
}

static bool app_lock_terminal_index_already_active(int16_t index) {
  if (index < 0) return false;
  for (uint8_t i = 0; i < APP_LOCK_TERMINAL_BURST_SLOT_COUNT; ++i) {
    if (g_lock_terminal_burst_slots[i].active && g_lock_terminal_burst_slots[i].index == index) return true;
  }
  return false;
}

static int16_t app_lock_terminal_pick_scramble_index() {
  const size_t len = strlen(g_lock_terminal_matrix_text);
  if (len == 0) return -1;

  for (uint8_t attempt = 0; attempt < 50; ++attempt) {
    size_t index = random(len);
    if (!app_lock_terminal_is_scramble_candidate(g_lock_terminal_matrix_text[index])) continue;
    if (app_lock_terminal_index_already_active((int16_t)index)) continue;
    return (int16_t)index;
  }

  for (size_t i = 0; i < len; ++i) {
    if (!app_lock_terminal_is_scramble_candidate(g_lock_terminal_matrix_text[i])) continue;
    if (app_lock_terminal_index_already_active((int16_t)i)) continue;
    return (int16_t)i;
  }

  return -1;
}

static char app_lock_terminal_random_symbol() {
  const size_t poolLen = strlen(APP_LOCK_TERMINAL_SYMBOL_POOL);
  return APP_LOCK_TERMINAL_SYMBOL_POOL[random(poolLen)];
}

static int8_t app_lock_terminal_find_free_burst_slot() {
  for (uint8_t i = 0; i < APP_LOCK_TERMINAL_BURST_SLOT_COUNT; ++i) {
    if (!g_lock_terminal_burst_slots[i].active) return (int8_t)i;
  }
  return -1;
}

static void app_lock_terminal_maybe_start_burst() {
  uint32_t now = millis();
  if (now - g_lock_terminal_last_pick_ms < APP_LOCK_TERMINAL_PICK_MS) return;
  g_lock_terminal_last_pick_ms = now;

  int8_t slotIndex = app_lock_terminal_find_free_burst_slot();
  if (slotIndex < 0) return;

  int16_t matrixIndex = app_lock_terminal_pick_scramble_index();
  if (matrixIndex < 0) return;

  g_lock_terminal_burst_slots[slotIndex].active = true;
  g_lock_terminal_burst_slots[slotIndex].index = matrixIndex;
  g_lock_terminal_burst_slots[slotIndex].step = 0;
  g_lock_terminal_burst_slots[slotIndex].lastStepMs = 0;
}

static bool app_lock_terminal_update_burst_slots() {
  bool changed = false;
  uint32_t now = millis();

  for (uint8_t i = 0; i < APP_LOCK_TERMINAL_BURST_SLOT_COUNT; ++i) {
    AppLockTerminalBurstSlot &slot = g_lock_terminal_burst_slots[i];
    if (!slot.active) continue;
    if (now - slot.lastStepMs < APP_LOCK_TERMINAL_BURST_STEP_MS) continue;

    slot.lastStepMs = now;

    if (slot.index >= 0) {
      g_lock_terminal_matrix_text[slot.index] = app_lock_terminal_random_symbol();
      changed = true;
    }

    slot.step++;
    if (slot.step >= APP_LOCK_TERMINAL_BURST_STEPS) {
      slot.active = false;
      slot.index = -1;
      slot.step = 0;
      slot.lastStepMs = 0;
    }
  }

  return changed;
}

static void app_lock_terminal_update_matrix() {
  if (g_lock_terminal_matrix_label == nullptr) return;

  app_lock_terminal_maybe_start_burst();
  bool changed = app_lock_terminal_update_burst_slots();
  if (changed) lv_label_set_text(g_lock_terminal_matrix_label, g_lock_terminal_matrix_text);
}

static void app_screen_lock_terminal_apply() {
  if (!g_lock_terminal_active) return;
  app_lock_terminal_update_matrix();
}

static void app_screen_lock_terminal_timer_cb(lv_timer_t *timer) {
  if (timer != g_lock_terminal_timer) return;
  if (!g_lock_terminal_active || app_state_get().ui.currentScreen != APP_SCREEN_MODE) {
    app_screen_lock_terminal_mark_inactive();
    return;
  }
  app_screen_lock_terminal_apply();
}

static void app_screen_lock_terminal_back() {
  app_audio_ui_request_menu_beep(app_state_settings().menuBeepEnabled);
  app_screen_lock_terminal_mark_inactive();
  app_ui_show_screen(APP_SCREEN_MODE);
}

static void app_screen_lock_terminal_touch_cb(lv_event_t *event) {
  lv_event_code_t code = lv_event_get_code(event);

  if (code == LV_EVENT_PRESSED) {
    g_lock_terminal_touch_swipe_detected = false;
    g_lock_terminal_touch_tracking = app_ui_get_active_touch_point(&g_lock_terminal_touch_start_point);
    return;
  }

  if (code != LV_EVENT_RELEASED || !g_lock_terminal_touch_tracking) return;
  g_lock_terminal_touch_tracking = false;

  lv_point_t endPoint;
  if (!app_ui_get_active_touch_point(&endPoint)) {
    app_screen_lock_terminal_back();
    return;
  }

  lv_dir_t direction;
  if (app_ui_decode_swipe(g_lock_terminal_touch_start_point, endPoint, &direction)) {
    g_lock_terminal_touch_swipe_detected = true;
    app_screen_lock_terminal_back();
    return;
  }

  app_screen_lock_terminal_back();
}

static void app_screen_lock_terminal_create() {
  app_state_set_current_screen(APP_SCREEN_MODE);
  app_screen_lock_terminal_mark_inactive();
  app_lock_terminal_reset_matrix();
  app_lock_terminal_reset_burst_slots();

  g_lock_terminal_active = true;
  g_lock_terminal_last_pick_ms = millis();
  g_lock_terminal_touch_tracking = false;
  g_lock_terminal_touch_swipe_detected = false;

  lv_obj_t *root = app_ui_create_root();
  app_ui_create_header(root, false);
  app_ui_create_footer(root);

  lv_obj_add_flag(root, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(root, app_screen_lock_terminal_touch_cb, LV_EVENT_PRESSED, nullptr);
  lv_obj_add_event_cb(root, app_screen_lock_terminal_touch_cb, LV_EVENT_RELEASED, nullptr);

  g_lock_terminal_title_label = app_lock_terminal_create_label(root, "TERMINAL LOCKED", 0, APP_LOCK_TERMINAL_TITLE_Y, APP_UI_WIDTH, &g_style_title_label, LV_TEXT_ALIGN_CENTER);
  g_lock_terminal_warning_label = app_lock_terminal_create_label(root, "!!! WARNING: LOCKOUT IMMINENT !!!", 0, APP_LOCK_TERMINAL_WARNING_Y, APP_UI_WIDTH, &g_style_body_label, LV_TEXT_ALIGN_CENTER);
  g_lock_terminal_attempts_label = app_lock_terminal_create_label(root, "3 ATTEMPT(S) LEFT:", APP_LOCK_TERMINAL_ATTEMPTS_LABEL_X, APP_LOCK_TERMINAL_ATTEMPTS_Y, APP_LOCK_TERMINAL_ATTEMPTS_LABEL_W, &g_style_body_label, LV_TEXT_ALIGN_LEFT);
  app_lock_terminal_create_attempt_blocks(root);

  app_lock_terminal_create_separator(root, APP_LOCK_TERMINAL_LINE1_Y);

  g_lock_terminal_matrix_label = app_lock_terminal_create_label(root, g_lock_terminal_matrix_text, APP_LOCK_TERMINAL_MATRIX_X, APP_LOCK_TERMINAL_MATRIX_Y, APP_LOCK_TERMINAL_MATRIX_W, &g_style_body_label, LV_TEXT_ALIGN_LEFT);

  app_lock_terminal_create_separator(root, APP_LOCK_TERMINAL_LINE2_Y);

  app_screen_lock_terminal_apply();
  g_lock_terminal_timer = lv_timer_create(app_screen_lock_terminal_timer_cb, APP_LOCK_TERMINAL_TIMER_MS, nullptr);
}

static void app_screen_lock_terminal_update() {
  if (!g_lock_terminal_active) return;
  app_screen_lock_terminal_apply();
}

#endif // APP_SCREEN_LOCK_TERMINAL_H
