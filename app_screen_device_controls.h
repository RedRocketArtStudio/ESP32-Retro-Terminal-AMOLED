/*
  File: app_screen_device_controls.h
  Project: Fallout Central Terminal
  Layer: Application/UI Shared Device-Control Screens
  Application UI Version:   v0.6.10-door-unknown-control-zero-pressure-fix3
  Hardware Baseline: Hardware Initialization v0.0.1-pdu-fix1-hotfix1
  Status: Door Control reuses the approved demo-style progress and pressure effect for LIVE DoorState transitions

Ownership:
- Own LIGHT MODES, DOOR CONTROL and RADIO CONTROL screen rendering/helpers.
- Screens read state from app_state.
- UI actions create command intent only.
- Screens must not directly confirm device state.

  Change Log:
            v0.6.10-door-unknown-control-zero-pressure-fix3 - 2026-10-27
    - Fixed mid-position startup: module reachability now uses Door online OR Lamps online OR valid Lamps/Doors power telemetry.
    - Reachable DoorState UNKNOWN now renders UNCALIBRATED / 0 PSI and keeps MOVE DOOR available.
    - OPEN and CLOSED now display 0 PSI; pressure is visualized only while OPENING or CLOSING.
    - Preserved measured progress timings, dynamic moving-pressure curve, STOPPED progress freeze, offline 0% reset and BUTTON_PRESS intent.
    - No app_state, ESP-NOW protocol, external firmware, layout, colour or DEMO/HYBRID behavior changed.
        v0.6.9-door-live-states-fix2 - 2026-10-27
    - UNKNOWN with an online Lamps/Doors module is no longer a fault: shows UNCALIBRATED, 0 PSI, button MOVE DOOR.
    - MOVE DOOR uses the normal Door command path (frozen V2 BUTTON_PRESS); the module decides direction.
    - STOPPED keeps the frozen progress but pressure drops to 0 PSI (motor is not running).
    - NO SIGNAL / module offline resets the LIVE progress to 0% (no stale position shown).
    - ERROR and NO SIGNAL handling, DEMO/HYBRID animation, geometry and colours unchanged.
    v0.6.8-live-door-visual-model-fix1 - 2026-10-26
    - Added a Door Control-local LIVE visual model; no new source file or architecture layer added.
    - Reused the approved demo pressure curve, pulse pattern and 0-to-100 command-progress semantics.
    - Calibrated LIVE timing separately: OPENING 9375 ms, CLOSING 9629 ms, based on measured full-travel logs.
    - DEMO/HYBRID demoDoorEnabled continues to use app_demo_mode values without double simulation.
    - STOPPED freezes visual progress and pressure; OPEN/CLOSED anchor the final values; fault states stop animation.
    - Added STOPPED MID, UNKNOWN and NO SIGNAL display handling while preserving module authority and BUTTON_PRESS intent.
    - Preserved screen geometry, 18 progress segments, accepted colours, protocol, app_state and external firmware.\
      v0.6.6-light-modes-tripod-readonly-fix1 - 2026-10-26
    - Removed TRIPOD LIGHT from the interactive LIGHT MODES row list.
    - LIGHT MODES now contains three controllable rows: MAIN LIGHT, DESK LAMP and ALARM MODE.
    - Preserved TRIPOD telemetry in app_state for read-only GLOBAL STATUSES / monitoring display.
    - Removed the reachable UI path that created APP_LIGHT_COMMAND_TOGGLE_TRIPOD intents and an acknowledgement beep without a supported V2 control action.
    - Preserved Door Control, Radio Control, swipe routing, reveal animation, state-driven rendering and protocol contract.

    v-next-stage9-button-actions - 2026-10-01
    - Extracted app_screen_door_control_press_button() from the door button callback.
    - Extracted app_screen_radio_control_press_button(id) from the radio button callback.
    - Touch callbacks call the helpers; touch behavior unchanged. Helpers are reused by physical buttons.
    - Fix1: removed pasted markdown and the old dead radio callback body (compile error "stray `").
    
  v0.6.5-device-root-swipe-hook-fix1 - 2026-06-20
    - Added one shared app_device_control_attach_central_touch() helper for device-control root objects.
    - Connected LIGHT MODES, DOOR CONTROL and RADIO CONTROL root objects to app_ui_main_menu_touch_cb().
    - Kept centralized swipe routing in app_ui_screens.h; no individual Radio/Door button swipe logic was added.
    - Did not add event bubbling on buttons; swipe-back is intended to be used outside button areas.
    - Preserved Light Modes command-intent behavior.
    - Preserved Door Control app_state-driven command-intent behavior.
    - Preserved Radio Control app_state-driven command-intent behavior.

  v0.6.4-light-command-intent-fix2 - 2026-06-20
    - Regression fix: restored app_screen_door_control_back() cleanup/navigation helper.
    - No Door runtime/state logic changed.

  v0.6.4-light-command-intent-fix1 - 2026-06-20
    - Light Modes only: right-swipe / enter selected row now creates AppLightCommandIntent.
    - Light Modes only: UI no longer only beeps; it requests command intent through app_state_request_light_command().
    - Light Modes only: selected rows map to MAIN, DESK, TRIPOD and ALARM toggle commands.
    - Preserved Light Modes state-driven rendering: screen still reads only app_state.lights.
    - Preserved Door Control app_state-driven command-intent behavior.
    - Preserved Radio Control app_state-driven command-intent behavior.

  v0.6.3-radio-control-app-state-bind-test1 - 2026-06-20
    - Radio Control only: switched Radio visual state from local demo variables to app_state.radio.
    - Radio Control only: PREV / PLAY / STOP / NEXT buttons now create Radio command intent via app_state_request_radio_command().
    - Radio Control only: button press does not directly change radioState, playing, trackName, stationName, radioVolume, online, or known.
    - Radio Control only: RADIO STATUS, CURRENT TRACK and VOLUME LEVEL now update from app_state.radio telemetry/status fields.
    - Radio Control only: fixed-width fault controls remain active for ERROR / NO SIGNAL states.
    - Radio Control only: preserved accepted equalizer baseline at APP_RADIO_WAVE_BASE_Y 268.
*/
#ifndef APP_SCREEN_DEVICE_CONTROLS_H
#define APP_SCREEN_DEVICE_CONTROLS_H

#include <Arduino.h>
#include <lvgl.h>

#define APP_DEVICE_CONTROL_ROW_COUNT 3
#define APP_DEVICE_CONTROL_TITLE_Y 88
#define APP_DEVICE_CONTROL_ROW_Y 140
#define APP_DEVICE_CONTROL_ROW_H 32
#define APP_DEVICE_CONTROL_ROW_GAP 12
#define APP_DEVICE_CONTROL_CURSOR_X 24
#define APP_DEVICE_CONTROL_LABEL_X 50
#define APP_DEVICE_CONTROL_LABEL_W 172
#define APP_DEVICE_CONTROL_ON_X 244
#define APP_DEVICE_CONTROL_OFF_X 334
#define APP_DEVICE_CONTROL_BUTTON_W 82
#define APP_DEVICE_CONTROL_BUTTON_H 30
#define APP_DEVICE_CONTROL_BRACKET_W 12
#define APP_DEVICE_CONTROL_ERROR_X APP_DEVICE_CONTROL_ON_X
#define APP_DEVICE_CONTROL_ERROR_W ((APP_DEVICE_CONTROL_OFF_X + APP_DEVICE_CONTROL_BUTTON_W) - APP_DEVICE_CONTROL_ON_X)
#define APP_LIGHT_MODES_ERROR_VISIBLE_MS 4000UL
#define APP_LIGHT_MODES_ERROR_HIDDEN_MS 400UL
#define APP_LIGHT_MODES_REVEAL_STEP_MS 240UL
#define APP_LIGHT_MODES_TIMER_MS 50UL
#define APP_LIGHT_MODES_REVEAL_TOTAL_STEPS (APP_DEVICE_CONTROL_ROW_COUNT + 1)

static void app_ui_show_screen(AppScreenId screenId);
static void app_screen_light_modes_update();
static void app_screen_light_modes_timer_cb(lv_timer_t *timer);

struct AppDeviceControlStatusView { bool known; bool on; };
struct AppDeviceControlBracketControl { lv_obj_t *root; lv_obj_t *fill; lv_obj_t *leftBracket; lv_obj_t *text; lv_obj_t *rightBracket; };
struct AppDeviceControlErrorControl { lv_obj_t *root; lv_obj_t *leftBracket; lv_obj_t *text; lv_obj_t *rightBracket; };

static lv_color_t app_device_control_theme_color() {
  const AppSettingsState &settings = app_state_settings();
  return lv_color_make(settings.fontR, settings.fontG, settings.fontB);
}

static lv_color_t app_device_control_error_color() {
  AppRgbColor color = app_state_terminal_error_color();
  return lv_color_make(color.r, color.g, color.b);
}

static void app_device_control_set_hidden(lv_obj_t *obj, bool hidden) {
  if (obj == nullptr) return;
  if (hidden) lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
}

static void app_device_control_attach_central_touch(lv_obj_t *root) {
  if (root == nullptr) return;
  lv_obj_add_flag(root, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(root, app_ui_main_menu_touch_cb, LV_EVENT_PRESSED, nullptr);
  lv_obj_add_event_cb(root, app_ui_main_menu_touch_cb, LV_EVENT_RELEASED, nullptr);
}

static lv_obj_t *app_device_control_create_part_label(lv_obj_t *parent, const char *text, int16_t x, int16_t width, lv_text_align_t align) {
  lv_obj_t *label = lv_label_create(parent);
  lv_obj_add_style(label, &g_style_title_label, 0);
  lv_label_set_text(label, text);
  lv_label_set_long_mode(label, LV_LABEL_LONG_CLIP);
  lv_obj_set_pos(label, x, 0);
  lv_obj_set_size(label, width, APP_DEVICE_CONTROL_BUTTON_H);
  lv_obj_set_style_text_align(label, align, 0);
  lv_obj_set_style_text_color(label, app_device_control_theme_color(), 0);
  lv_obj_set_style_pad_top(label, 0, 0);
  lv_obj_set_style_pad_bottom(label, 0, 0);
  return label;
}

static AppDeviceControlBracketControl app_device_control_create_control(lv_obj_t *root, int16_t x, int16_t y, const char *text) {
  AppDeviceControlBracketControl control = { nullptr, nullptr, nullptr, nullptr, nullptr };

  control.root = lv_obj_create(root);
  lv_obj_remove_style_all(control.root);
  lv_obj_set_pos(control.root, x, y);
  lv_obj_set_size(control.root, APP_DEVICE_CONTROL_BUTTON_W, APP_DEVICE_CONTROL_BUTTON_H);
  lv_obj_set_style_bg_opa(control.root, LV_OPA_TRANSP, 0);
  lv_obj_clear_flag(control.root, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_clear_flag(control.root, LV_OBJ_FLAG_SCROLLABLE);

  control.fill = lv_obj_create(control.root);
  lv_obj_remove_style_all(control.fill);
  lv_obj_set_pos(control.fill, 14, 0);
  lv_obj_set_size(control.fill, APP_DEVICE_CONTROL_BUTTON_W - 28, APP_DEVICE_CONTROL_BUTTON_H - 5);
  lv_obj_set_style_radius(control.fill, 0, 0);
  lv_obj_set_style_bg_color(control.fill, app_device_control_theme_color(), 0);
  lv_obj_set_style_bg_opa(control.fill, LV_OPA_TRANSP, 0);
  lv_obj_clear_flag(control.fill, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_clear_flag(control.fill, LV_OBJ_FLAG_SCROLLABLE);

  control.leftBracket = app_device_control_create_part_label(control.root, "[", 0, 12, LV_TEXT_ALIGN_LEFT);
  control.text = app_device_control_create_part_label(control.root, text, 12, APP_DEVICE_CONTROL_BUTTON_W - 24, LV_TEXT_ALIGN_CENTER);
  control.rightBracket = app_device_control_create_part_label(control.root, "]", APP_DEVICE_CONTROL_BUTTON_W - 12, 12, LV_TEXT_ALIGN_RIGHT);

  lv_obj_move_foreground(control.fill);
  lv_obj_move_foreground(control.leftBracket);
  lv_obj_move_foreground(control.text);
  lv_obj_move_foreground(control.rightBracket);
  return control;
}

static AppDeviceControlErrorControl app_device_control_create_error_control(lv_obj_t *root, int16_t y) {
  AppDeviceControlErrorControl control = { nullptr, nullptr, nullptr, nullptr };
  control.root = lv_obj_create(root);
  lv_obj_remove_style_all(control.root);
  lv_obj_set_pos(control.root, APP_DEVICE_CONTROL_ERROR_X, y);
  lv_obj_set_size(control.root, APP_DEVICE_CONTROL_ERROR_W, APP_DEVICE_CONTROL_BUTTON_H);
  lv_obj_set_style_bg_opa(control.root, LV_OPA_TRANSP, 0);
  lv_obj_clear_flag(control.root, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_clear_flag(control.root, LV_OBJ_FLAG_SCROLLABLE);
  control.leftBracket = app_device_control_create_part_label(control.root, "[", 0, 12, LV_TEXT_ALIGN_LEFT);
  control.text = app_device_control_create_part_label(control.root, "ERROR", 12, APP_DEVICE_CONTROL_ERROR_W - 24, LV_TEXT_ALIGN_CENTER);
  control.rightBracket = app_device_control_create_part_label(control.root, "]", APP_DEVICE_CONTROL_ERROR_W - 12, 12, LV_TEXT_ALIGN_RIGHT);
  return control;
}

static void app_device_control_apply_control_state(AppDeviceControlBracketControl &control, const char *text, bool active) {
  if (control.root == nullptr) return;
  lv_color_t themeColor = app_device_control_theme_color();
  lv_label_set_text(control.text, text);
  lv_obj_set_style_text_color(control.leftBracket, themeColor, 0);
  lv_obj_set_style_text_color(control.rightBracket, themeColor, 0);
  if (active) {
    lv_obj_set_style_bg_color(control.fill, themeColor, 0);
    lv_obj_set_style_bg_opa(control.fill, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(control.text, APP_UI_COLOR_BLACK, 0);
  } else {
    lv_obj_set_style_bg_opa(control.fill, LV_OPA_TRANSP, 0);
    lv_obj_set_style_text_color(control.text, themeColor, 0);
  }
}

static void app_device_control_apply_error_text(AppDeviceControlErrorControl &control, const char *text, bool visible) {
  if (control.root == nullptr) return;
  app_device_control_set_hidden(control.root, !visible);
  if (!visible) return;
  lv_color_t errorColor = app_device_control_error_color();
  lv_label_set_text(control.text, text);
  lv_obj_set_style_text_color(control.leftBracket, errorColor, 0);
  lv_obj_set_style_text_color(control.text, errorColor, 0);
  lv_obj_set_style_text_color(control.rightBracket, errorColor, 0);
}

// -------------------------------------------------------------
// LIGHT MODES
// -------------------------------------------------------------
static lv_obj_t *g_light_modes_title_label = nullptr;
static lv_obj_t *g_light_modes_cursor_label = nullptr;
static lv_obj_t *g_light_modes_row_labels[APP_DEVICE_CONTROL_ROW_COUNT] = { nullptr };
static AppDeviceControlBracketControl g_light_modes_on_controls[APP_DEVICE_CONTROL_ROW_COUNT] = {};
static AppDeviceControlBracketControl g_light_modes_off_controls[APP_DEVICE_CONTROL_ROW_COUNT] = {};
static AppDeviceControlErrorControl g_light_modes_error_controls[APP_DEVICE_CONTROL_ROW_COUNT] = {};
static uint8_t g_light_modes_selected_index = 0;
static uint8_t g_light_modes_reveal_step = 0;
static bool g_light_modes_cursor_visible = true;
static bool g_light_modes_error_visible = true;
static bool g_light_modes_error_no_signal_text = false;
static uint32_t g_light_modes_last_blink_ms = 0;
static uint32_t g_light_modes_last_error_transition_ms = 0;
static uint32_t g_light_modes_seen_packet_ms = 0;
static uint32_t g_light_modes_last_reveal_ms = 0;
static lv_timer_t *g_light_modes_update_timer = nullptr;
static const char *APP_LIGHT_MODES_LABELS[APP_DEVICE_CONTROL_ROW_COUNT] = { "1. MAIN LIGHT", "2. DESK LAMP", "3. ALARM MODE" };

static const char *app_light_modes_error_text() { return g_light_modes_error_no_signal_text ? "NO SIGNAL" : "ERROR"; }

static AppDeviceControlStatusView app_light_modes_status_for_row(uint8_t index) {
  const AppState &state = app_state_get();
  AppDeviceControlStatusView view = { false, false };
  switch (index) {
    case 0: view.known = state.lights.mainLightKnown; view.on = state.lights.mainLightOn; break;
    case 1: view.known = state.lights.deskLampKnown; view.on = state.lights.deskLampOn; break;
    case 2: view.known = state.lights.alarmModeKnown; view.on = state.lights.alarmModeOn; break;
    default: break;
  }
  return view;
}

static AppLightCommandIntent app_light_modes_command_for_selected_row() {
  switch (g_light_modes_selected_index) {
    case 0: return APP_LIGHT_COMMAND_TOGGLE_MAIN;
    case 1: return APP_LIGHT_COMMAND_TOGGLE_DESK;
    case 2: return APP_LIGHT_COMMAND_TOGGLE_ALARM;
    default: return APP_LIGHT_COMMAND_NONE;
  }
}

static void app_light_modes_update_cursor_position() {
  if (g_light_modes_cursor_label == nullptr) return;
  int16_t y = APP_DEVICE_CONTROL_ROW_Y + ((APP_DEVICE_CONTROL_ROW_H + APP_DEVICE_CONTROL_ROW_GAP) * g_light_modes_selected_index) + 5;
  lv_obj_set_y(g_light_modes_cursor_label, y);
  lv_label_set_text(g_light_modes_cursor_label, g_light_modes_cursor_visible ? ">" : "");
}

static bool app_light_modes_title_revealed() { return g_light_modes_reveal_step >= 1; }
static bool app_light_modes_row_revealed(uint8_t index) { return g_light_modes_reveal_step >= (uint8_t)(index + 2); }

static void app_light_modes_set_row_hidden(uint8_t index, bool hidden) {
  if (index >= APP_DEVICE_CONTROL_ROW_COUNT) return;
  app_device_control_set_hidden(g_light_modes_row_labels[index], hidden);
  app_device_control_set_hidden(g_light_modes_on_controls[index].root, hidden);
  app_device_control_set_hidden(g_light_modes_off_controls[index].root, hidden);
  app_device_control_set_hidden(g_light_modes_error_controls[index].root, hidden);
}

static void app_light_modes_render_row(uint8_t index) {
  if (index >= APP_DEVICE_CONTROL_ROW_COUNT) return;
  if (!app_light_modes_row_revealed(index)) {
    app_light_modes_set_row_hidden(index, true);
    return;
  }
  app_device_control_set_hidden(g_light_modes_row_labels[index], false);
  AppDeviceControlStatusView status = app_light_modes_status_for_row(index);
  app_device_control_set_hidden(g_light_modes_error_controls[index].root, true);
  app_device_control_set_hidden(g_light_modes_on_controls[index].root, !status.known);
  app_device_control_set_hidden(g_light_modes_off_controls[index].root, !status.known);
  if (!status.known) {
    app_device_control_apply_error_text(g_light_modes_error_controls[index], app_light_modes_error_text(), g_light_modes_error_visible);
    return;
  }
  app_device_control_apply_control_state(g_light_modes_on_controls[index], "ON", status.on);
  app_device_control_apply_control_state(g_light_modes_off_controls[index], "OFF", !status.on);
}

static void app_screen_light_modes_refresh() {
  for (uint8_t i = 0; i < APP_DEVICE_CONTROL_ROW_COUNT; ++i) app_light_modes_render_row(i);
  app_light_modes_update_cursor_position();
  app_device_control_set_hidden(g_light_modes_title_label, !app_light_modes_title_revealed());
  app_device_control_set_hidden(g_light_modes_cursor_label, !app_light_modes_row_revealed(g_light_modes_selected_index));
}

static void app_screen_light_modes_move_selection(int8_t delta) {
  int16_t next = (int16_t)g_light_modes_selected_index + (int16_t)delta;
  if (next < 0) next = APP_DEVICE_CONTROL_ROW_COUNT - 1;
  if (next >= APP_DEVICE_CONTROL_ROW_COUNT) next = 0;
  g_light_modes_selected_index = (uint8_t)next;
  g_light_modes_cursor_visible = true;
  g_light_modes_last_blink_ms = millis();
  app_light_modes_update_cursor_position();
  app_screen_light_modes_refresh();
  app_audio_ui_request_ui_click(app_state_settings().uiClicksEnabled);
}

static void app_screen_light_modes_timer_cb(lv_timer_t *timer) {
  if (app_state_get().ui.currentScreen != APP_SCREEN_LIGHT_MODES) {
    if (timer == g_light_modes_update_timer) g_light_modes_update_timer = nullptr;
    lv_timer_del(timer);
    return;
  }
  app_screen_light_modes_update();
}

static void app_screen_light_modes_back() {
  if (g_light_modes_update_timer != nullptr) {
    lv_timer_del(g_light_modes_update_timer);
    g_light_modes_update_timer = nullptr;
  }
  app_audio_ui_request_menu_beep(app_state_settings().menuBeepEnabled);
  app_ui_show_screen(APP_SCREEN_MAIN_MENU);
}

static void app_screen_light_modes_enter_selected() {
  AppLightCommandIntent command = app_light_modes_command_for_selected_row();
  if (command != APP_LIGHT_COMMAND_NONE) app_state_request_light_command(command);
  app_audio_ui_request_menu_beep(app_state_settings().menuBeepEnabled);
  app_screen_light_modes_refresh();
}

static void app_screen_light_modes_create() {
  lv_obj_t *root = app_ui_create_root();
  app_ui_create_header(root, false);
  app_device_control_attach_central_touch(root);
  app_ui_create_footer(root);

  g_light_modes_title_label = app_ui_create_label(root, "LIGHT MODES", 0, APP_DEVICE_CONTROL_TITLE_Y, APP_UI_WIDTH, &g_style_title_label);
  lv_obj_set_style_text_align(g_light_modes_title_label, LV_TEXT_ALIGN_CENTER, 0);
  g_light_modes_cursor_label = app_ui_create_label(root, ">", APP_DEVICE_CONTROL_CURSOR_X, APP_DEVICE_CONTROL_ROW_Y + 5, 18, &g_style_menu_label);

  for (uint8_t i = 0; i < APP_DEVICE_CONTROL_ROW_COUNT; ++i) {
    int16_t y = APP_DEVICE_CONTROL_ROW_Y + ((APP_DEVICE_CONTROL_ROW_H + APP_DEVICE_CONTROL_ROW_GAP) * i);
    g_light_modes_row_labels[i] = app_ui_create_label(root, APP_LIGHT_MODES_LABELS[i], APP_DEVICE_CONTROL_LABEL_X, y + 5, APP_DEVICE_CONTROL_LABEL_W, &g_style_menu_label);
    g_light_modes_on_controls[i] = app_device_control_create_control(root, APP_DEVICE_CONTROL_ON_X, y, "ON");
    g_light_modes_off_controls[i] = app_device_control_create_control(root, APP_DEVICE_CONTROL_OFF_X, y, "OFF");
    g_light_modes_error_controls[i] = app_device_control_create_error_control(root, y);
  }

  g_light_modes_selected_index = 0;
  g_light_modes_cursor_visible = true;
  g_light_modes_error_visible = true;
  g_light_modes_error_no_signal_text = false;
  g_light_modes_last_blink_ms = millis();
  g_light_modes_last_error_transition_ms = millis();
  g_light_modes_seen_packet_ms = app_state_get().lights.lastPacketMs;
  g_light_modes_reveal_step = 0;
  g_light_modes_last_reveal_ms = millis();
  g_touch_tracking = false;
  g_touch_swipe_detected = false;

  if (g_light_modes_update_timer != nullptr) {
    lv_timer_del(g_light_modes_update_timer);
    g_light_modes_update_timer = nullptr;
  }
  g_light_modes_update_timer = lv_timer_create(app_screen_light_modes_timer_cb, APP_LIGHT_MODES_TIMER_MS, nullptr);

  for (uint8_t i = 0; i < APP_DEVICE_CONTROL_ROW_COUNT; ++i) app_light_modes_set_row_hidden(i, true);
  app_device_control_set_hidden(g_light_modes_title_label, true);
  app_device_control_set_hidden(g_light_modes_cursor_label, true);
  app_screen_light_modes_refresh();
}

static void app_screen_light_modes_update() {
  if (app_state_get().ui.currentScreen != APP_SCREEN_LIGHT_MODES) return;
  bool needsRefresh = false;
  uint32_t now = millis();
  uint32_t packetMs = app_state_get().lights.lastPacketMs;
  if (packetMs != g_light_modes_seen_packet_ms) {
    g_light_modes_seen_packet_ms = packetMs;
    needsRefresh = true;
  }
  if (g_light_modes_reveal_step < APP_LIGHT_MODES_REVEAL_TOTAL_STEPS && now - g_light_modes_last_reveal_ms >= APP_LIGHT_MODES_REVEAL_STEP_MS) {
    g_light_modes_last_reveal_ms = now;
    g_light_modes_reveal_step++;
    needsRefresh = true;
  }
  if (now - g_light_modes_last_blink_ms >= APP_UI_MENU_BLINK_MS) {
    g_light_modes_last_blink_ms = now;
    g_light_modes_cursor_visible = !g_light_modes_cursor_visible;
    needsRefresh = true;
  }
  if (g_light_modes_error_visible && now - g_light_modes_last_error_transition_ms >= APP_LIGHT_MODES_ERROR_VISIBLE_MS) {
    g_light_modes_error_visible = false;
    g_light_modes_last_error_transition_ms = now;
    g_light_modes_error_no_signal_text = !g_light_modes_error_no_signal_text;
    needsRefresh = true;
  } else if (!g_light_modes_error_visible && now - g_light_modes_last_error_transition_ms >= APP_LIGHT_MODES_ERROR_HIDDEN_MS) {
    g_light_modes_error_visible = true;
    g_light_modes_last_error_transition_ms = now;
    needsRefresh = true;
  }
  if (needsRefresh) app_screen_light_modes_refresh();
}

// -------------------------------------------------------------
// Door Control - preserved app_state-driven behavior
// -------------------------------------------------------------
#define APP_DOOR_CONTROL_TIMER_MS 50UL
// LIVE Door Control visual model. These are decorative UI values, not wire telemetry.
#define APP_DOOR_LIVE_OPENING_MS 9375UL
#define APP_DOOR_LIVE_CLOSING_MS 9629UL
// Pressure is a movement-only visual effect. A stationary door has no pump pressure.
#define APP_DOOR_VISUAL_PRESSURE_CLOSED_PSI 0U
#define APP_DOOR_VISUAL_PRESSURE_MOVING_BASE_PSI 1188U
#define APP_DOOR_VISUAL_PRESSURE_OPEN_PSI 0U
#define APP_DOOR_PROGRESS_SEGMENTS 18U
#define APP_DOOR_TITLE_Y 86
#define APP_DOOR_STATUS_Y 138
#define APP_DOOR_PRESSURE_Y 168
#define APP_DOOR_PROGRESS_Y 214
#define APP_DOOR_BUTTON_Y 260
#define APP_DOOR_BUTTON_X 104
#define APP_DOOR_BUTTON_W 240

static lv_obj_t *g_door_status_value_label = nullptr;
static lv_obj_t *g_door_pressure_value_label = nullptr;
static lv_obj_t *g_door_progress_percent_label = nullptr;
static lv_obj_t *g_door_button_text = nullptr;
static lv_obj_t *g_door_progress_blocks[APP_DOOR_PROGRESS_SEGMENTS] = { nullptr };
static AppDeviceControlErrorControl g_door_status_fault_control = { nullptr, nullptr, nullptr, nullptr };
static AppDeviceControlErrorControl g_door_pressure_fault_control = { nullptr, nullptr, nullptr, nullptr };
static lv_timer_t *g_door_update_timer = nullptr;
static bool g_door_error_visible = true;
static bool g_door_error_no_signal_text = false;
static uint32_t g_door_last_error_transition_ms = 0;
// Door Control-local LIVE visual state. app_demo_mode remains unchanged.
static bool g_door_live_visual_initialized = false;
static AppDoorRuntimeState g_door_live_visual_last_state = APP_DOOR_STATE_UNKNOWN;
static AppDoorRuntimeState g_door_live_visual_last_motion = APP_DOOR_STATE_UNKNOWN;
static uint32_t g_door_live_visual_motion_started_ms = 0U;
static uint8_t g_door_live_visual_progress = 0U;
static uint16_t g_door_live_visual_pressure_psi = APP_DOOR_VISUAL_PRESSURE_CLOSED_PSI;

static void app_screen_door_control_update();

static const char *app_door_fault_text() { return g_door_error_no_signal_text ? "NO SIGNAL" : "ERROR"; }

static bool app_door_module_reachable() {
  const AppState &state = app_state_get();
  const AppDoorState &door = app_state_door();

  // Lamps, Door and power telemetry come from the same Lamps/Doors V2 status packet.
  // DoorState UNKNOWN means neither limit is active; it must not make the whole module unreachable.
  return door.online ||
         state.lights.remoteOnline ||
         state.remoteTelemetry.lampsDoorsPower.known;
}

static bool app_door_fault() {
  const AppDoorState &door = app_state_door();

  // Mid-position startup: the shared module is alive, but the absolute door
  // reference is unknown until one limit is reached. Control remains available.
  if (app_door_module_reachable() &&
      door.doorState == APP_DOOR_STATE_UNKNOWN) {
    return false;
  }

  return app_state_door_is_fault();
}

static const char *app_door_button_text() {
  const AppDoorState &door = app_state_door();
  if (app_door_fault()) return "NOT AVAILABLE";
  switch (door.doorState) {
    case APP_DOOR_STATE_OPEN: return "CLOSE DOOR";
    case APP_DOOR_STATE_CLOSED: return "OPEN DOOR";
    case APP_DOOR_STATE_OPENING:
    case APP_DOOR_STATE_CLOSING: return "EMERGENCY STOP";
    case APP_DOOR_STATE_UNKNOWN:
      // Direction is unknown to the Terminal; the module decides.
      return "MOVE DOOR";
    case APP_DOOR_STATE_STOPPED:
      return g_door_live_visual_last_motion == APP_DOOR_STATE_OPENING
        ? "CLOSE DOOR"
        : "OPEN DOOR";
    default: return "NOT AVAILABLE";
  }
}

static AppDoorCommandIntent app_door_command() {
  const AppDoorState &door = app_state_door();
  if (app_door_fault()) return APP_DOOR_COMMAND_NONE;
  switch (door.doorState) {
    case APP_DOOR_STATE_OPEN: return APP_DOOR_COMMAND_CLOSE;
    case APP_DOOR_STATE_CLOSED: return APP_DOOR_COMMAND_OPEN;
    case APP_DOOR_STATE_OPENING:
    case APP_DOOR_STATE_CLOSING: return APP_DOOR_COMMAND_STOP;
    case APP_DOOR_STATE_UNKNOWN:
      // UI bookkeeping only (non-NONE): sent as the same V2 BUTTON_PRESS intent.
      return APP_DOOR_COMMAND_OPEN;
    case APP_DOOR_STATE_STOPPED:
      // UI bookkeeping only: app_state_request_door_command() sends the same
      // frozen V2 BUTTON_PRESS intent for every non-NONE Door command.
      return g_door_live_visual_last_motion == APP_DOOR_STATE_OPENING
        ? APP_DOOR_COMMAND_CLOSE
        : APP_DOOR_COMMAND_OPEN;
    default: return APP_DOOR_COMMAND_NONE;
  }
}

static uint8_t app_door_live_clamp_percent(uint32_t value) {
  return value > 100UL ? 100U : (uint8_t)value;
}

// Reuses the approved app_demo_mode pressure effect without changing demo ownership.
static uint16_t app_door_live_motion_pressure_psi(bool targetOpen, uint8_t commandProgress) {
  uint16_t mirrored = commandProgress <= 50U
    ? (uint16_t)commandProgress
    : (uint16_t)(100U - commandProgress);

  // 0 at both ends, strongest near the middle. This matches the demo load-curve shape.
  uint16_t loadCurve = (uint16_t)((mirrored * mirrored) / 25U);

  static const uint8_t pulse[5] = { 0U, 3U, 6U, 3U, 0U };
  uint8_t pulseValue = pulse[(millis() / 220UL) % 5UL];

  uint16_t directionalBase = targetOpen
    ? APP_DOOR_VISUAL_PRESSURE_MOVING_BASE_PSI
    : (uint16_t)(APP_DOOR_VISUAL_PRESSURE_MOVING_BASE_PSI + 8U);

  uint16_t dynamicLoad = (uint16_t)(loadCurve / 4U);
  return (uint16_t)(directionalBase + dynamicLoad + pulseValue);
}

static const char *app_door_live_status_text() {
  const AppDoorState &door = app_state_door();

  if (!app_door_module_reachable() ||
      door.doorState == APP_DOOR_STATE_NO_SIGNAL) {
    return "NO SIGNAL";
  }

  if (!door.known || door.doorState == APP_DOOR_STATE_UNKNOWN) {
    return "UNCALIBRATED";
  }

  if (door.doorState == APP_DOOR_STATE_STOPPED) return "STOPPED MID";
  return app_state_door_state_label(door.doorState);
}

static void app_door_update_live_visual_model() {
  const AppDoorState &door = app_state_door();

  // Demo owns progressPercent/pressurePsi whenever Door demo is enabled.
  // Do not run a second visual simulation on top of app_demo_mode.
  if (app_state_settings().demoDoorEnabled) {
    g_door_live_visual_progress = door.progressPercent;
    g_door_live_visual_pressure_psi = door.pressurePsi;
    g_door_live_visual_last_state = door.doorState;
    if (door.doorState == APP_DOOR_STATE_OPENING ||
        door.doorState == APP_DOOR_STATE_CLOSING) {
      g_door_live_visual_last_motion = door.doorState;
    }
    return;
  }

  uint32_t nowMs = millis();

  if (!g_door_live_visual_initialized) {
    g_door_live_visual_initialized = true;
    g_door_live_visual_last_state = door.doorState;
    g_door_live_visual_motion_started_ms = nowMs;

    if (door.doorState == APP_DOOR_STATE_OPEN) {
      g_door_live_visual_progress = 100U;
      g_door_live_visual_pressure_psi = APP_DOOR_VISUAL_PRESSURE_OPEN_PSI;
    } else if (door.doorState == APP_DOOR_STATE_CLOSED) {
      g_door_live_visual_progress = 100U;
      g_door_live_visual_pressure_psi = APP_DOOR_VISUAL_PRESSURE_CLOSED_PSI;
    } else {
      g_door_live_visual_progress = 0U;
      g_door_live_visual_pressure_psi = 0U;
    }
  }

  bool stateChanged = door.doorState != g_door_live_visual_last_state;
  if (stateChanged &&
      (door.doorState == APP_DOOR_STATE_OPENING ||
       door.doorState == APP_DOOR_STATE_CLOSING)) {
    // The status packet is the motion trigger. Displayed command progress restarts at 0,
    // exactly like the existing demo model, in both directions.
    g_door_live_visual_motion_started_ms = nowMs;
    g_door_live_visual_progress = 0U;
    g_door_live_visual_last_motion = door.doorState;
  }

  switch (door.doorState) {
    case APP_DOOR_STATE_OPENING: {
      uint32_t elapsed = nowMs - g_door_live_visual_motion_started_ms;
      if (elapsed > APP_DOOR_LIVE_OPENING_MS) elapsed = APP_DOOR_LIVE_OPENING_MS;
      g_door_live_visual_progress = app_door_live_clamp_percent(
        (elapsed * 100UL) / APP_DOOR_LIVE_OPENING_MS
      );
      g_door_live_visual_pressure_psi =
        app_door_live_motion_pressure_psi(true, g_door_live_visual_progress);
      g_door_live_visual_last_motion = APP_DOOR_STATE_OPENING;
      break;
    }

    case APP_DOOR_STATE_CLOSING: {
      uint32_t elapsed = nowMs - g_door_live_visual_motion_started_ms;
      if (elapsed > APP_DOOR_LIVE_CLOSING_MS) elapsed = APP_DOOR_LIVE_CLOSING_MS;
      g_door_live_visual_progress = app_door_live_clamp_percent(
        (elapsed * 100UL) / APP_DOOR_LIVE_CLOSING_MS
      );
      g_door_live_visual_pressure_psi =
        app_door_live_motion_pressure_psi(false, g_door_live_visual_progress);
      g_door_live_visual_last_motion = APP_DOOR_STATE_CLOSING;
      break;
    }

    case APP_DOOR_STATE_OPEN:
      g_door_live_visual_progress = 100U;
      g_door_live_visual_pressure_psi = APP_DOOR_VISUAL_PRESSURE_OPEN_PSI;
      break;

    case APP_DOOR_STATE_CLOSED:
      g_door_live_visual_progress = 100U;
      g_door_live_visual_pressure_psi = APP_DOOR_VISUAL_PRESSURE_CLOSED_PSI;
      break;

    case APP_DOOR_STATE_STOPPED:
      // Keep the frozen progress. The motor is not running, so there is no pump pressure.
      g_door_live_visual_pressure_psi = 0U;
      break;

    case APP_DOOR_STATE_ERROR:
    case APP_DOOR_STATE_NO_SIGNAL:
    case APP_DOOR_STATE_UNKNOWN:
    default:
      // State/error text is authoritative. Remove fictional pressure.
      g_door_live_visual_pressure_psi = 0U;
      // Module lost: a stale position must not be shown as live data.
      // ERROR / UNKNOWN with an online module keep the frozen progress.
      if (!door.online || door.doorState == APP_DOOR_STATE_NO_SIGNAL) {
        g_door_live_visual_progress = 0U;
      }
      break;
  }

  g_door_live_visual_last_state = door.doorState;
}

static void app_door_set_progress(uint8_t progress) {
  if (progress > 100U) progress = 100U;
  uint8_t filled = (uint8_t)(((uint16_t)progress * APP_DOOR_PROGRESS_SEGMENTS + 50U) / 100U);
  lv_color_t themeColor = app_device_control_theme_color();
  for (uint8_t i = 0; i < APP_DOOR_PROGRESS_SEGMENTS; ++i) {
    if (g_door_progress_blocks[i] == nullptr) continue;
    lv_obj_set_style_bg_color(g_door_progress_blocks[i], themeColor, 0);
    lv_obj_set_style_bg_opa(g_door_progress_blocks[i], i < filled ? LV_OPA_COVER : LV_OPA_30, 0);
  }
  if (g_door_progress_percent_label != nullptr) {
    char buffer[8];
    snprintf(buffer, sizeof(buffer), "%u%%", (unsigned int)progress);
    lv_label_set_text(g_door_progress_percent_label, buffer);
  }
}

static void app_door_blink() {
  if (!app_door_fault()) return;
  uint32_t now = millis();
  if (g_door_error_visible && now - g_door_last_error_transition_ms >= APP_LIGHT_MODES_ERROR_VISIBLE_MS) {
    g_door_error_visible = false;
    g_door_last_error_transition_ms = now;
    g_door_error_no_signal_text = !g_door_error_no_signal_text;
  } else if (!g_door_error_visible && now - g_door_last_error_transition_ms >= APP_LIGHT_MODES_ERROR_HIDDEN_MS) {
    g_door_error_visible = true;
    g_door_last_error_transition_ms = now;
  }
}

static AppDeviceControlErrorControl app_door_fault_control(lv_obj_t *root, int16_t x, int16_t y) {
  AppDeviceControlErrorControl control = { nullptr, nullptr, nullptr, nullptr };
  control.root = lv_obj_create(root);
  lv_obj_remove_style_all(control.root);
  lv_obj_set_pos(control.root, x, y);
  lv_obj_set_size(control.root, 170, APP_DEVICE_CONTROL_BUTTON_H);
  control.leftBracket = app_device_control_create_part_label(control.root, "[", 0, 18, LV_TEXT_ALIGN_LEFT);
  control.text = app_device_control_create_part_label(control.root, "ERROR", 18, 134, LV_TEXT_ALIGN_CENTER);
  control.rightBracket = app_device_control_create_part_label(control.root, "]", 152, 18, LV_TEXT_ALIGN_RIGHT);
  return control;
}



static void app_door_refresh() {
  app_door_update_live_visual_model();
  app_door_blink();
  bool fault = app_door_fault();
  if (fault) {
    app_device_control_set_hidden(g_door_status_value_label, true);
    app_device_control_set_hidden(g_door_pressure_value_label, true);
    app_device_control_apply_error_text(g_door_status_fault_control, app_door_fault_text(), g_door_error_visible);
    app_device_control_apply_error_text(g_door_pressure_fault_control, app_door_fault_text(), g_door_error_visible);
  } else {
    app_device_control_set_hidden(g_door_status_value_label, false);
    app_device_control_set_hidden(g_door_pressure_value_label, false);
    app_device_control_set_hidden(g_door_status_fault_control.root, true);
    app_device_control_set_hidden(g_door_pressure_fault_control.root, true);
    char psi[24];
    lv_label_set_text(g_door_status_value_label, app_door_live_status_text());
    lv_obj_set_style_text_color(g_door_status_value_label, APP_UI_COLOR_DIM_GREEN, 0);
    const AppDoorRuntimeState visualDoorState = app_state_door().doorState;
    const bool doorMoving =
      visualDoorState == APP_DOOR_STATE_OPENING ||
      visualDoorState == APP_DOOR_STATE_CLOSING;
    const uint16_t displayedPressurePsi =
      doorMoving ? g_door_live_visual_pressure_psi : 0U;
    snprintf(psi, sizeof(psi), "%u PSI", (unsigned int)displayedPressurePsi);
    lv_label_set_text(g_door_pressure_value_label, psi);
    lv_obj_set_style_text_color(g_door_pressure_value_label, APP_UI_COLOR_DIM_GREEN, 0);
  }
  if (g_door_button_text != nullptr) {
    lv_label_set_text(g_door_button_text, app_door_button_text());
    lv_obj_set_style_text_color(g_door_button_text, fault ? APP_UI_COLOR_DIM_GREEN : app_device_control_theme_color(), 0);
  }
  app_door_set_progress(g_door_live_visual_progress);
}

static void app_screen_door_control_press_button() {
  if (app_state_get().ui.currentScreen != APP_SCREEN_DOOR_CONTROL) return;
  AppDoorCommandIntent command = app_door_command();
  if (command != APP_DOOR_COMMAND_NONE) app_state_request_door_command(command);
  app_audio_ui_request_menu_beep(app_state_settings().menuBeepEnabled);
  app_door_refresh();
}
static void app_door_button_cb(lv_event_t *event) {
  if (lv_event_get_code(event) != LV_EVENT_CLICKED) return;
  app_screen_door_control_press_button();
}

static void app_screen_door_control_timer_cb(lv_timer_t *timer) {
  if (app_state_get().ui.currentScreen != APP_SCREEN_DOOR_CONTROL) {
    if (timer == g_door_update_timer) g_door_update_timer = nullptr;
    lv_timer_del(timer);
    return;
  }
  app_screen_door_control_update();
}

static void app_screen_door_control_create() {
  lv_obj_t *root = app_ui_create_root();
  app_ui_create_header(root, false);
  app_device_control_attach_central_touch(root);

  lv_obj_t *title = app_ui_create_label(root, "DOOR CONTROL", 0, APP_DOOR_TITLE_Y, APP_UI_WIDTH, &g_style_title_label);
  lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
  app_ui_create_label(root, "SYSTEM STATUS", 36, APP_DOOR_STATUS_Y, 154, &g_style_body_label);
  g_door_status_value_label = app_ui_create_label(root, "--", 281, APP_DOOR_STATUS_Y - 2, 170, &g_style_title_label);
  g_door_status_fault_control = app_door_fault_control(root, 281, APP_DOOR_STATUS_Y - 2);
  app_ui_create_label(root, "PUMP PRESSURE", 36, APP_DOOR_PRESSURE_Y, 154, &g_style_body_label);
  g_door_pressure_value_label = app_ui_create_label(root, "---- PSI", 281, APP_DOOR_PRESSURE_Y, 170, &g_style_body_label);
  g_door_pressure_fault_control = app_door_fault_control(root, 281, APP_DOOR_PRESSURE_Y - 2);
  app_ui_create_label(root, "PROGRESS:", 52, APP_DOOR_PROGRESS_Y - 2, 102, &g_style_body_label);

  for (uint8_t i = 0; i < APP_DOOR_PROGRESS_SEGMENTS; ++i) {
    lv_obj_t *block = lv_obj_create(root);
    lv_obj_remove_style_all(block);
    lv_obj_set_pos(block, 160 + (i * 11), APP_DOOR_PROGRESS_Y + 2);
    lv_obj_set_size(block, 8, 15);
    lv_obj_set_style_radius(block, 0, 0);
    lv_obj_set_style_border_width(block, 0, 0);
    g_door_progress_blocks[i] = block;
  }

  g_door_progress_percent_label = app_ui_create_label(root, "0%", 365, APP_DOOR_PROGRESS_Y - 2, 64, &g_style_body_label);

  lv_obj_t *button = lv_obj_create(root);
  lv_obj_remove_style_all(button);
  lv_obj_set_pos(button, APP_DOOR_BUTTON_X, APP_DOOR_BUTTON_Y);
  lv_obj_set_size(button, APP_DOOR_BUTTON_W, 34);
  lv_obj_add_flag(button, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(button, app_door_button_cb, LV_EVENT_CLICKED, nullptr);
  app_device_control_create_part_label(button, "[", 0, 18, LV_TEXT_ALIGN_LEFT);
  g_door_button_text = app_device_control_create_part_label(button, "NOT AVAILABLE", 18, 204, LV_TEXT_ALIGN_CENTER);
  app_device_control_create_part_label(button, "]", 222, 18, LV_TEXT_ALIGN_RIGHT);

g_door_error_visible = true;
g_door_last_error_transition_ms = millis();

// Re-anchor the screen-local visual model to the latest authoritative DoorState.
g_door_live_visual_initialized = false;
g_door_live_visual_last_state = APP_DOOR_STATE_UNKNOWN;
g_door_live_visual_last_motion = APP_DOOR_STATE_UNKNOWN;
g_door_live_visual_motion_started_ms = millis();
  
  if (g_door_update_timer != nullptr) {
    lv_timer_del(g_door_update_timer);
    g_door_update_timer = nullptr;
  }
  g_door_update_timer = lv_timer_create(app_screen_door_control_timer_cb, APP_DOOR_CONTROL_TIMER_MS, nullptr);
  app_door_refresh();
  app_ui_create_footer(root);
}

static void app_screen_door_control_update() {
  if (app_state_get().ui.currentScreen != APP_SCREEN_DOOR_CONTROL) return;
  app_door_refresh();
}

static void app_screen_door_control_back() {
  if (g_door_update_timer != nullptr) {
    lv_timer_del(g_door_update_timer);
    g_door_update_timer = nullptr;
  }
  app_audio_ui_request_menu_beep(app_state_settings().menuBeepEnabled);
  app_ui_show_screen(APP_SCREEN_MAIN_MENU);
}

// -------------------------------------------------------------
// Radio Control - preserved app_state-driven behavior
// -------------------------------------------------------------
#define APP_RADIO_WAVE_BAR_COUNT 9
#define APP_RADIO_WAVE_BASE_Y 268
#define APP_RADIO_WAVE_MIN_H 4
#define APP_RADIO_WAVE_MAX_H 42
#define APP_RADIO_WAVE_TIMER_MS 180UL

static lv_obj_t *g_radio_status_value_label = nullptr;
static lv_obj_t *g_radio_track_value_label = nullptr;
static lv_obj_t *g_radio_volume_value_label = nullptr;
static lv_obj_t *g_radio_play_text = nullptr;
static lv_obj_t *g_radio_wave_bars[APP_RADIO_WAVE_BAR_COUNT] = { nullptr };
static AppDeviceControlErrorControl g_radio_status_fault_control = { nullptr, nullptr, nullptr, nullptr };
static AppDeviceControlErrorControl g_radio_track_fault_control = { nullptr, nullptr, nullptr, nullptr };
static AppDeviceControlErrorControl g_radio_volume_fault_control = { nullptr, nullptr, nullptr, nullptr };
static lv_timer_t *g_radio_update_timer = nullptr;
static bool g_radio_error_visible = true;
static bool g_radio_error_no_signal_text = false;
static uint32_t g_radio_last_error_transition_ms = 0;
static void app_screen_radio_control_update();

static bool app_radio_fault() { return app_state_radio_is_fault(); }
static const char *app_radio_fault_text() { return g_radio_error_no_signal_text ? "NO SIGNAL" : "ERROR"; }
static const char *app_radio_track_text() {
  const AppRadioState &radio = app_state_radio();
  return radio.trackName[0] ? radio.trackName : (radio.playing ? "TRACK_00" : "NONE");
}

    static void app_screen_radio_control_press_button(uintptr_t id) {
      AppRadioCommandIntent command = APP_RADIO_COMMAND_NONE;
      if (!app_radio_fault()) {
        if (id == 1) command = APP_RADIO_COMMAND_PREV;
        else if (id == 2) command = app_state_radio().playing ? APP_RADIO_COMMAND_STOP : APP_RADIO_COMMAND_PLAY;
        else if (id == 3) command = APP_RADIO_COMMAND_NEXT;
      }
      if (command != APP_RADIO_COMMAND_NONE) app_state_request_radio_command(command);
      app_audio_ui_request_menu_beep(app_state_settings().menuBeepEnabled);
    }

    static void app_radio_button_cb(lv_event_t *event) {
      if (lv_event_get_code(event) != LV_EVENT_CLICKED) return;
      app_screen_radio_control_press_button((uintptr_t)lv_event_get_user_data(event));
    }

static AppDeviceControlErrorControl app_radio_button(lv_obj_t *root, int16_t x, const char *text, uintptr_t id) {
  AppDeviceControlErrorControl button = { nullptr, nullptr, nullptr, nullptr };
  button.root = lv_obj_create(root);
  lv_obj_remove_style_all(button.root);
  lv_obj_set_pos(button.root, x, 286);
  lv_obj_set_size(button.root, 104, 34);
  lv_obj_add_flag(button.root, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(button.root, app_radio_button_cb, LV_EVENT_CLICKED, (void *)id);
  button.leftBracket = app_device_control_create_part_label(button.root, "[", 0, 16, LV_TEXT_ALIGN_LEFT);
  button.text = app_device_control_create_part_label(button.root, text, 16, 72, LV_TEXT_ALIGN_CENTER);
  button.rightBracket = app_device_control_create_part_label(button.root, "]", 88, 16, LV_TEXT_ALIGN_RIGHT);
  return button;
}

static AppDeviceControlErrorControl app_radio_fault_control(lv_obj_t *root, int16_t y) {
  AppDeviceControlErrorControl control = { nullptr, nullptr, nullptr, nullptr };
  control.root = lv_obj_create(root);
  lv_obj_remove_style_all(control.root);
  lv_obj_set_pos(control.root, 270, y);
  lv_obj_set_size(control.root, 166, APP_DEVICE_CONTROL_BUTTON_H);
  control.leftBracket = app_device_control_create_part_label(control.root, "[", 0, 18, LV_TEXT_ALIGN_LEFT);
  control.text = app_device_control_create_part_label(control.root, "ERROR", 18, 130, LV_TEXT_ALIGN_CENTER);
  control.rightBracket = app_device_control_create_part_label(control.root, "]", 148, 18, LV_TEXT_ALIGN_RIGHT);
  return control;
}

static void app_radio_wave_stopped() {
  for (uint8_t i = 0; i < APP_RADIO_WAVE_BAR_COUNT; ++i) {
    if (g_radio_wave_bars[i] == nullptr) continue;
    lv_anim_del(g_radio_wave_bars[i], nullptr);
    lv_obj_set_height(g_radio_wave_bars[i], APP_RADIO_WAVE_MIN_H);
    lv_obj_set_y(g_radio_wave_bars[i], APP_RADIO_WAVE_BASE_Y - APP_RADIO_WAVE_MIN_H);
  }
}

static void app_radio_wave_step() {
  if (app_radio_fault() || !app_state_radio().playing) {
    app_radio_wave_stopped();
    return;
  }
  for (uint8_t i = 0; i < APP_RADIO_WAVE_BAR_COUNT; ++i) {
    if (g_radio_wave_bars[i] == nullptr) continue;
    int height = random(APP_RADIO_WAVE_MIN_H, APP_RADIO_WAVE_MAX_H + 1);
    lv_obj_set_height(g_radio_wave_bars[i], height);
    lv_obj_set_y(g_radio_wave_bars[i], APP_RADIO_WAVE_BASE_Y - height);
  }
}

static void app_radio_blink() {
  if (!app_radio_fault()) return;
  uint32_t now = millis();
  if (g_radio_error_visible && now - g_radio_last_error_transition_ms >= APP_LIGHT_MODES_ERROR_VISIBLE_MS) {
    g_radio_error_visible = false;
    g_radio_last_error_transition_ms = now;
    g_radio_error_no_signal_text = !g_radio_error_no_signal_text;
  } else if (!g_radio_error_visible && now - g_radio_last_error_transition_ms >= APP_LIGHT_MODES_ERROR_HIDDEN_MS) {
    g_radio_error_visible = true;
    g_radio_last_error_transition_ms = now;
  }
}

static void app_radio_refresh() {
  app_radio_blink();
  bool fault = app_radio_fault();
  if (fault) {
    app_device_control_set_hidden(g_radio_status_value_label, true);
    app_device_control_set_hidden(g_radio_track_value_label, true);
    app_device_control_set_hidden(g_radio_volume_value_label, true);
    app_device_control_apply_error_text(g_radio_status_fault_control, app_radio_fault_text(), g_radio_error_visible);
    app_device_control_apply_error_text(g_radio_track_fault_control, app_radio_fault_text(), g_radio_error_visible);
    app_device_control_apply_error_text(g_radio_volume_fault_control, app_radio_fault_text(), g_radio_error_visible);
    if (g_radio_play_text != nullptr) lv_label_set_text(g_radio_play_text, "PLAY");
    app_radio_wave_stopped();
    return;
  }

  app_device_control_set_hidden(g_radio_status_value_label, false);
  app_device_control_set_hidden(g_radio_track_value_label, false);
  app_device_control_set_hidden(g_radio_volume_value_label, false);
  app_device_control_set_hidden(g_radio_status_fault_control.root, true);
  app_device_control_set_hidden(g_radio_track_fault_control.root, true);
  app_device_control_set_hidden(g_radio_volume_fault_control.root, true);

  char volumeText[12];
  snprintf(volumeText, sizeof(volumeText), "%u%%", (unsigned int)app_state_radio().radioVolume);
  lv_label_set_text(g_radio_status_value_label, app_state_radio_state_label(app_state_radio().radioState));
  lv_label_set_text(g_radio_track_value_label, app_radio_track_text());
  lv_label_set_text(g_radio_volume_value_label, volumeText);
  if (g_radio_play_text != nullptr) lv_label_set_text(g_radio_play_text, app_state_radio().playing ? "STOP" : "PLAY");
}

static void app_screen_radio_control_timer_cb(lv_timer_t *timer) {
  if (app_state_get().ui.currentScreen != APP_SCREEN_RADIO_CONTROL) {
    if (timer == g_radio_update_timer) g_radio_update_timer = nullptr;
    lv_timer_del(timer);
    return;
  }
  app_radio_refresh();
  app_radio_wave_step();
}

static void app_screen_radio_control_create() {
  lv_obj_t *root = app_ui_create_root();
  app_ui_create_header(root, false);
  app_device_control_attach_central_touch(root);

  lv_obj_t *title = app_ui_create_label(root, "RADIO CONTROL", 0, 86, APP_UI_WIDTH, &g_style_title_label);
  lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
  app_ui_create_label(root, "RADIO STATUS", 36, 132, 160, &g_style_body_label);
  g_radio_status_value_label = app_ui_create_label(root, "STOPPED", 270, 130, 166, &g_style_title_label);
  g_radio_status_fault_control = app_radio_fault_control(root, 130);
  app_ui_create_label(root, "CURRENT TRACK", 36, 162, 160, &g_style_body_label);
  g_radio_track_value_label = app_ui_create_label(root, "NONE", 270, 160, 166, &g_style_title_label);
  g_radio_track_fault_control = app_radio_fault_control(root, 160);
  app_ui_create_label(root, "VOLUME LEVEL", 36, 192, 160, &g_style_body_label);
  g_radio_volume_value_label = app_ui_create_label(root, "65%", 270, 190, 166, &g_style_title_label);
  g_radio_volume_fault_control = app_radio_fault_control(root, 190);

  for (uint8_t i = 0; i < APP_RADIO_WAVE_BAR_COUNT; ++i) {
    lv_obj_t *bar = lv_obj_create(root);
    lv_obj_remove_style_all(bar);
    lv_obj_set_pos(bar, 158 + (i * 13), APP_RADIO_WAVE_BASE_Y - APP_RADIO_WAVE_MIN_H);
    lv_obj_set_size(bar, 5, APP_RADIO_WAVE_MIN_H);
    lv_obj_set_style_bg_color(bar, app_device_control_theme_color(), 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(bar, 0, 0);
    g_radio_wave_bars[i] = bar;
  }

  app_radio_button(root, 34, "PREV", 1);
  AppDeviceControlErrorControl playButton = app_radio_button(root, 172, "PLAY", 2);
  g_radio_play_text = playButton.text;
  app_radio_button(root, 310, "NEXT", 3);

  g_radio_error_visible = true;
  g_radio_error_no_signal_text = false;
  g_radio_last_error_transition_ms = millis();
  app_radio_refresh();
  app_radio_wave_stopped();

  if (g_radio_update_timer != nullptr) {
    lv_timer_del(g_radio_update_timer);
    g_radio_update_timer = nullptr;
  }
  g_radio_update_timer = lv_timer_create(app_screen_radio_control_timer_cb, APP_RADIO_WAVE_TIMER_MS, nullptr);
  app_ui_create_footer(root);
}

static void app_screen_radio_control_update() {
  if (app_state_get().ui.currentScreen != APP_SCREEN_RADIO_CONTROL) return;
  app_radio_refresh();
}

static void app_screen_radio_control_back() {
  if (g_radio_update_timer != nullptr) {
    lv_timer_del(g_radio_update_timer);
    g_radio_update_timer = nullptr;
  }
  app_audio_ui_request_menu_beep(app_state_settings().menuBeepEnabled);
  app_ui_show_screen(APP_SCREEN_MAIN_MENU);
}

#endif // APP_SCREEN_DEVICE_CONTROLS_H
