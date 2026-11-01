/*
  File: app_demo_mode.h
  Project: Fallout Central Terminal
  Layer: Demo / Simulation Service
  Application UI Version: v0.4.3-demo-local-telemetry-app-state
  Status: Demo writes LOCAL TELEMETRY samples into app_state.localTelemetry for dashboard testing
  Hardware Baseline: Hardware Initialization v0.0.1-pdu-fix1-hotfix1

  Integration rules:
  - Include after app_state.h, or include normally because this file includes app_state.h itself.
  - Call app_demo_update() once from the main loop.
  - Recommended loop order: app_demo_update(); app_espnow_link_update();
  - Demo mode must not call LVGL.
  - Demo mode must not add local screen state back into UI files.
  - Demo mode simulates received/status data by writing into app_state through helper APIs.

  Local Telemetry demo rule:
  - LOCAL TELEMETRY demo is enabled whenever at least one existing demo flag is enabled.
  - No new settings flag is added in this stage.
  - LIVE mode with all demo flags off clears Local Telemetry to NO SIGNAL if the last sample was demo-owned.
  - Future real AHT21/ENS160 service wins over demo when it writes recent samples into app_state.localTelemetry.
  - Demo writes through app_state_apply_local_telemetry_sample().
  - Demo does not read sensors and does not call LVGL.

  Run mode policy:
  - LIVE mode:
      ESP-NOW ON, all demo flags OFF.
  - PRESENTATION mode:
      ESP-NOW OFF, RADIO/DOOR/MAIN/DESK/ALARM demo ON, TRIPOD demo OFF.
      Tripod intentionally remains unknown so UI can show ERROR / NO SIGNAL behavior.
  - HYBRID DEBUG mode:
      ESP-NOW ON, RADIO/DOOR/MAIN/DESK/ALARM demo ON, TRIPOD demo OFF.
      Demo simulates local responses while TX still goes out.
      Real RX packets always have priority over demo writes.

  Architecture rules:
  - Demo mode simulates received ESP-NOW status packets.
  - Screens continue to read only app_state.
  - Button presses and swipes still create command intent first.
  - Demo mode handles command intent and writes fake telemetry/status responses into app_state.
  - If ESP-NOW is ON, demo does not clear command intent; TX layer sends and clears it.
  - If ESP-NOW is OFF, demo clears command intent after local simulated response.
  - Demo mode must not add local screen state back into UI files.
  - Demo mode must not call LVGL.

  Change Log:
    v0.4.3-demo-local-telemetry-app-state - 2026-06-24
    - Added LOCAL TELEMETRY demo writer using app_state_apply_local_telemetry_sample().
    - Demo local telemetry is enabled when any existing demo flag is enabled; no new Settings field added.
    - Added real/local-sensor suppression guard so future real AHT21/ENS160 samples are not overwritten by demo refresh.
    - Added demo disable path that clears Local Telemetry only if there is no recent non-demo sample.
    - Preserved Radio, Door, Light demo behavior and command-intent handling.
    - No LVGL, screen, ESP-NOW protocol, app_ui_theme or hardware driver behavior changed.

    v0.4.2-demo-radio-disable-clears-sfx-fix1 - 2026-06-22
    - Radio demo disable path now relies on app_state_apply_radio_no_signal() to clear confirmed SFX telemetry.
    - Prevents stale demo SFX values from remaining visible in SETTINGS after leaving DEMO/PRESENT mode.
    - Preserved PRESENT/HYBRID command handling and real RX priority behavior.

    v0.4.1-demo-radio-sfx-volume-command-fix1 - 2026-06-22
    - Added handling for APP_RADIO_COMMAND_ID_SET_SFX_VOLUME in demo radio command path.
    - PRESENT mode now applies local SFX volume changes and clears command intent when ESP-NOW is OFF.
    - HYBRID mode applies local demo response while preserving command intent for ESP-NOW TX.
    - Demo confirmation continues through app_demo_apply_radio_state() and app_state_apply_radio_status_decoded().

    v0.4.0-demo-run-modes-real-rx-priority-fix1 - 2026-06-22
    - Added AppDemoRunMode and helpers for LIVE, PRESENTATION and HYBRID DEBUG settings profiles.
    - Added Real RX suppression window so recent real packets are not overwritten by demo refresh.
    - Changed command handling: demo clears command intents only when ESP-NOW is OFF.
    - Preserved ESP-NOW TX path in HYBRID DEBUG mode.
    - Changed default demo tripod runtime state to OFF and presentation/hybrid tripod flag to OFF.
    - Updated Radio demo to use app_state_apply_radio_status_decoded() so trackIndex, SFX and telemetry fields are simulated consistently.
    - Preserved Door decorative progress and pump pressure simulation on the terminal side.

    v0.3.1-demo-door-pressure-progress-fix1 - 2026-06-20
    - Restored dynamic pump pressure simulation during Door OPENING/CLOSING.
    - Changed Door demo progress semantics so CLOSING also displays 0 -> 100, same as OPENING.
    - Added internal physical door position tracking separate from displayed command progress.
    - Preserved STOP behavior and reverse-direction behavior after STOP.
    - Preserved Light command-intent handling and runtime light demo states.
    - Preserved Radio PLAY/STOP/PREV/NEXT command simulation.

    v0.3.0-demo-mode-light-command-intent-fix1 - 2026-06-20
    - Added Light command-intent handling for APP_COMMAND_TARGET_LIGHTS.
    - Added runtime demo light states for MAIN, DESK, TRIPOD and ALARM.
    - Light demo status is no longer fixed; Light Modes commands can toggle runtime demo states.
    - Preserved separate Settings flags for known/unknown row control.
    - Preserved Radio PLAY/STOP/PREV/NEXT command simulation.
    - Preserved Door 6-second movement simulation and STOP reverse-direction behavior.

    v0.2.0-demo-mode-separated-settings-state-simulator - 2026-06-20
    - Reworked demo mode to use separate app_state.settings demo flags.
    - Added independent demo enable logic for RADIO, DOOR, MAIN LIGHT, DESK LAMP, TRIPOD LIGHT and ALARM MODE.
    - Added 6-second time-based Door motion simulation.
    - Added STOP handling with reverse-direction behavior on the next Door command.
    - Added Radio PLAY/STOP/PREV/NEXT command simulation through app_state command intent.
    - Added Light row simulation where each row can be independently known/unknown.
*/
#ifndef APP_DEMO_MODE_H
#define APP_DEMO_MODE_H

#include <Arduino.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "app_state.h"

#define APP_DEMO_REFRESH_MS 1000UL
#define APP_DEMO_REAL_RX_SUPPRESS_MS 5000UL
#define APP_DEMO_DOOR_MOTION_MS 6000UL
#define APP_DEMO_DOOR_PRESSURE_CLOSED_PSI 1180U
#define APP_DEMO_DOOR_PRESSURE_MOVING_BASE_PSI 1188U
#define APP_DEMO_DOOR_PRESSURE_OPEN_PSI 1175U
#define APP_DEMO_RADIO_DEFAULT_VOLUME 65U
#define APP_DEMO_RADIO_TRACK_COUNT 9U
#define APP_DEMO_LOCAL_TELEMETRY_REFRESH_MS 1000UL

enum AppDemoRunMode : uint8_t {
  APP_DEMO_RUN_MODE_LIVE = 0,
  APP_DEMO_RUN_MODE_PRESENTATION,
  APP_DEMO_RUN_MODE_HYBRID_DEBUG,
  APP_DEMO_RUN_MODE_CUSTOM
};

static bool g_app_demo_radio_was_enabled = false;
static bool g_app_demo_door_was_enabled = false;
static bool g_app_demo_any_light_was_enabled = false;
static bool g_app_demo_local_telemetry_was_enabled = false;
static uint32_t g_app_demo_last_refresh_ms = 0;
static uint32_t g_app_demo_local_telemetry_started_ms = 0;

static bool g_app_demo_main_light_on = true;
static bool g_app_demo_desk_lamp_on = true;
static bool g_app_demo_tripod_light_on = false;
static bool g_app_demo_alarm_mode_on = false;
static bool g_app_demo_pre_alarm_main_light_on = false;

static bool g_app_demo_radio_playing = false;
static uint8_t g_app_demo_radio_track = 3;

static bool g_app_demo_door_open = false;
static bool g_app_demo_door_moving = false;
static bool g_app_demo_door_target_open = false;
static bool g_app_demo_door_stopped_after_motion = false;
static bool g_app_demo_door_last_motion_was_opening = false;
static uint8_t g_app_demo_door_progress = 0;
static uint8_t g_app_demo_door_position_percent = 0;
static uint8_t g_app_demo_door_motion_start_position = 0;
static uint8_t g_app_demo_door_motion_target_position = 0;
static uint32_t g_app_demo_door_motion_started_ms = 0;
static uint16_t g_app_demo_door_last_pressure_psi = APP_DEMO_DOOR_PRESSURE_CLOSED_PSI;

static uint32_t g_app_demo_last_written_light_packet_ms = 0;
static uint32_t g_app_demo_last_written_radio_packet_ms = 0;
static uint32_t g_app_demo_last_written_door_packet_ms = 0;
static uint32_t g_app_demo_last_written_local_telemetry_sample_ms = 0;

static bool app_demo_any_light_enabled();
static bool app_demo_any_enabled();
static bool app_demo_local_telemetry_enabled();
static void app_demo_apply_lights_from_settings();
static void app_demo_apply_radio_state();
static void app_demo_apply_door_rest_state();
static void app_demo_apply_local_telemetry_state();

static bool app_demo_profile_is_demo_pack_enabled(const AppSettingsState &settings) {
  return settings.demoRadioEnabled &&
         settings.demoDoorEnabled &&
         settings.demoMainLightEnabled &&
         settings.demoDeskLampEnabled &&
         !settings.demoTripodLightEnabled &&
         settings.demoAlarmModeEnabled;
}

static AppDemoRunMode app_demo_current_run_mode() {
  const AppSettingsState &settings = app_state_settings();
  bool anyDemo = settings.demoRadioEnabled || settings.demoDoorEnabled || settings.demoMainLightEnabled || settings.demoDeskLampEnabled || settings.demoTripodLightEnabled || settings.demoAlarmModeEnabled;

  if (settings.espNowEnabled && !anyDemo) return APP_DEMO_RUN_MODE_LIVE;
  if (!settings.espNowEnabled && app_demo_profile_is_demo_pack_enabled(settings)) return APP_DEMO_RUN_MODE_PRESENTATION;
  if (settings.espNowEnabled && app_demo_profile_is_demo_pack_enabled(settings)) return APP_DEMO_RUN_MODE_HYBRID_DEBUG;
  return APP_DEMO_RUN_MODE_CUSTOM;
}

static const char *app_demo_run_mode_label(AppDemoRunMode mode) {
  switch (mode) {
    case APP_DEMO_RUN_MODE_LIVE: return "LIVE";
    case APP_DEMO_RUN_MODE_PRESENTATION: return "DEMO";
    case APP_DEMO_RUN_MODE_HYBRID_DEBUG: return "HYBRID";
    default: return "CUSTOM";
  }
}

static const char *app_demo_current_run_mode_label() {
  return app_demo_run_mode_label(app_demo_current_run_mode());
}

static void app_demo_apply_live_mode_settings() {
  AppSettingsState &settings = app_state_settings_mutable();
  settings.espNowEnabled = true;
  settings.demoRadioEnabled = false;
  settings.demoDoorEnabled = false;
  settings.demoMainLightEnabled = false;
  settings.demoDeskLampEnabled = false;
  settings.demoTripodLightEnabled = false;
  settings.demoAlarmModeEnabled = false;
}

static void app_demo_apply_presentation_mode_settings() {
  AppSettingsState &settings = app_state_settings_mutable();
  settings.espNowEnabled = false;
  settings.demoRadioEnabled = true;
  settings.demoDoorEnabled = true;
  settings.demoMainLightEnabled = true;
  settings.demoDeskLampEnabled = true;
  settings.demoTripodLightEnabled = false;
  settings.demoAlarmModeEnabled = true;
}

static void app_demo_apply_hybrid_debug_mode_settings() {
  AppSettingsState &settings = app_state_settings_mutable();
  settings.espNowEnabled = true;
  settings.demoRadioEnabled = true;
  settings.demoDoorEnabled = true;
  settings.demoMainLightEnabled = true;
  settings.demoDeskLampEnabled = true;
  settings.demoTripodLightEnabled = false;
  settings.demoAlarmModeEnabled = true;
}

static void app_demo_cycle_run_mode_settings() {
  switch (app_demo_current_run_mode()) {
    case APP_DEMO_RUN_MODE_LIVE:
      app_demo_apply_presentation_mode_settings();
      break;
    case APP_DEMO_RUN_MODE_PRESENTATION:
      app_demo_apply_hybrid_debug_mode_settings();
      break;
    case APP_DEMO_RUN_MODE_HYBRID_DEBUG:
    case APP_DEMO_RUN_MODE_CUSTOM:
    default:
      app_demo_apply_live_mode_settings();
      break;
  }
}

static bool app_demo_command_transport_enabled() {
  return app_state_settings().espNowEnabled;
}

static void app_demo_clear_light_command_if_local_only() {
  if (!app_demo_command_transport_enabled()) app_state_clear_light_command_intent();
}

static void app_demo_clear_radio_command_if_local_only() {
  if (!app_demo_command_transport_enabled()) app_state_clear_radio_command_intent();
}

static void app_demo_clear_door_command_if_local_only() {
  if (!app_demo_command_transport_enabled()) app_state_clear_door_command_intent();
}

static bool app_demo_recent_real_packet(uint32_t packetMs, uint32_t lastDemoWriteMs) {
  if (packetMs == 0U) return false;
  if (packetMs == lastDemoWriteMs) return false;
  return (millis() - packetMs) < APP_DEMO_REAL_RX_SUPPRESS_MS;
}

static bool app_demo_real_lights_recent() {
  return app_demo_recent_real_packet(app_state_get().lights.lastPacketMs, g_app_demo_last_written_light_packet_ms);
}

static bool app_demo_real_radio_recent() {
  return app_demo_recent_real_packet(app_state_get().radio.lastPacketMs, g_app_demo_last_written_radio_packet_ms);
}

static bool app_demo_real_door_recent() {
  return app_demo_recent_real_packet(app_state_get().door.lastPacketMs, g_app_demo_last_written_door_packet_ms);
}

static bool app_demo_real_local_telemetry_recent() {
  return app_demo_recent_real_packet(app_state_get().localTelemetry.lastSampleMs, g_app_demo_last_written_local_telemetry_sample_ms);
}

static bool app_demo_any_light_enabled() {
  const AppSettingsState &settings = app_state_settings();
  return settings.demoMainLightEnabled ||
         settings.demoDeskLampEnabled ||
         settings.demoTripodLightEnabled ||
         settings.demoAlarmModeEnabled;
}

static bool app_demo_any_enabled() {
  const AppSettingsState &settings = app_state_settings();
  return settings.demoRadioEnabled ||
         settings.demoDoorEnabled ||
         settings.demoMainLightEnabled ||
         settings.demoDeskLampEnabled ||
         settings.demoTripodLightEnabled ||
         settings.demoAlarmModeEnabled;
}

static bool app_demo_local_telemetry_enabled() {
  return app_demo_any_enabled();
}

static void app_demo_initialize_lights() {
  g_app_demo_main_light_on = true;
  g_app_demo_desk_lamp_on = true;
  g_app_demo_tripod_light_on = false;
  g_app_demo_alarm_mode_on = false;
  g_app_demo_pre_alarm_main_light_on = false;
}


static uint8_t app_demo_current_light_mode_raw() {
  if (g_app_demo_alarm_mode_on) return APP_WIRE_LAMP_MODE_ALARM;
  if (g_app_demo_main_light_on) return APP_WIRE_LAMP_MODE_WARM;
  return APP_WIRE_LAMP_MODE_OFF;
}

static void app_demo_apply_lights_from_settings() {
  const AppSettingsState &settings = app_state_settings();
  if (!app_demo_any_light_enabled()) return;
  if (app_demo_real_lights_recent()) return;

  AppState &state = app_state_get_mutable();
  state.lights.remoteOnline = true;
  state.lights.lastPacketMs = millis();
  state.lights.remoteLightMode = app_demo_current_light_mode_raw();

  app_state_set_main_light_status(settings.demoMainLightEnabled, g_app_demo_main_light_on);
  app_state_set_desk_lamp_status(settings.demoDeskLampEnabled, g_app_demo_desk_lamp_on);
  app_state_set_tripod_light_status(settings.demoTripodLightEnabled, g_app_demo_tripod_light_on);
  app_state_set_alarm_mode_status(settings.demoAlarmModeEnabled, g_app_demo_alarm_mode_on);

  g_app_demo_last_written_light_packet_ms = app_state_get().lights.lastPacketMs;
}

static void app_demo_disable_lights_if_needed() {
  bool anyLightEnabled = app_demo_any_light_enabled();

  if (anyLightEnabled && !g_app_demo_any_light_was_enabled) {
    app_demo_initialize_lights();
    app_demo_apply_lights_from_settings();
  }

  if (!anyLightEnabled && g_app_demo_any_light_was_enabled && !app_demo_real_lights_recent()) {
    app_state_set_light_module_online(false);
  }

  g_app_demo_any_light_was_enabled = anyLightEnabled;
}

static bool app_demo_light_command_is_enabled(AppLightCommandIntent command) {
  const AppSettingsState &settings = app_state_settings();
  switch (command) {
    case APP_LIGHT_COMMAND_TOGGLE_MAIN: return settings.demoMainLightEnabled;
    case APP_LIGHT_COMMAND_TOGGLE_DESK: return settings.demoDeskLampEnabled;
    case APP_LIGHT_COMMAND_TOGGLE_TRIPOD: return settings.demoTripodLightEnabled;
    case APP_LIGHT_COMMAND_TOGGLE_ALARM: return settings.demoAlarmModeEnabled;
    case APP_LIGHT_COMMAND_NONE:
    default: return false;
  }
}

static void app_demo_apply_light_main_press_intent() {
  // Match Lamps/Door module short wall-button behavior:
  // OFF -> WARM, WARM -> OFF, ALARM -> ignored.
  if (g_app_demo_alarm_mode_on) return;
  g_app_demo_main_light_on = !g_app_demo_main_light_on;
}

static void app_demo_apply_light_alarm_press_intent() {
  // Match Lamps/Door module long wall-button behavior:
  // not ALARM -> save previous WARM/OFF state and enter ALARM.
  // ALARM -> restore previous WARM/OFF state.
  if (!g_app_demo_alarm_mode_on) {
    g_app_demo_pre_alarm_main_light_on = g_app_demo_main_light_on;
    g_app_demo_alarm_mode_on = true;
    g_app_demo_main_light_on = false;
  } else {
    g_app_demo_alarm_mode_on = false;
    g_app_demo_main_light_on = g_app_demo_pre_alarm_main_light_on;
  }
}

static void app_demo_handle_light_command() {
  if (!app_demo_any_light_enabled()) return;

  const AppState &state = app_state_get();
  if (!state.command.pending) return;
  if (state.command.targetModule != APP_COMMAND_TARGET_LIGHTS) return;
  if (app_demo_real_lights_recent()) return;

  bool handled = false;

  // New v2 intent path. Important: APP_LIGHT_COMMAND_ID_INTENT has value 2,
  // which overlaps the old DESK command ID. Therefore payloadSize is used to
  // distinguish new intent commands from old legacy demo commands.
  if (state.command.commandId == APP_LIGHT_COMMAND_ID_INTENT && state.command.payloadSize >= 1U) {
    uint8_t intent = state.command.payload[0];

    if (intent == APP_LIGHT_INTENT_MAIN_PRESS) {
      if (app_state_settings().demoMainLightEnabled) {
        app_demo_apply_light_main_press_intent();
        handled = true;
      }
    } else if (intent == APP_LIGHT_INTENT_ALARM_PRESS) {
      if (app_state_settings().demoAlarmModeEnabled) {
        app_demo_apply_light_alarm_press_intent();
        handled = true;
      }
    }
  } else {
    // Legacy demo fallback for old app_state command IDs.
    AppLightCommandIntent command = APP_LIGHT_COMMAND_NONE;
    switch (state.command.commandId) {
      case APP_LIGHT_COMMAND_ID_TOGGLE_MAIN: command = APP_LIGHT_COMMAND_TOGGLE_MAIN; break;
      case APP_LIGHT_COMMAND_ID_TOGGLE_DESK: command = APP_LIGHT_COMMAND_TOGGLE_DESK; break;
      case APP_LIGHT_COMMAND_ID_TOGGLE_TRIPOD: command = APP_LIGHT_COMMAND_TOGGLE_TRIPOD; break;
      case APP_LIGHT_COMMAND_ID_TOGGLE_ALARM: command = APP_LIGHT_COMMAND_TOGGLE_ALARM; break;
      default: command = APP_LIGHT_COMMAND_NONE; break;
    }

    if (command != APP_LIGHT_COMMAND_NONE && app_demo_light_command_is_enabled(command)) {
      switch (command) {
        case APP_LIGHT_COMMAND_TOGGLE_MAIN:
          app_demo_apply_light_main_press_intent();
          handled = true;
          break;
        case APP_LIGHT_COMMAND_TOGGLE_DESK:
          g_app_demo_desk_lamp_on = !g_app_demo_desk_lamp_on;
          handled = true;
          break;
        case APP_LIGHT_COMMAND_TOGGLE_TRIPOD:
          g_app_demo_tripod_light_on = !g_app_demo_tripod_light_on;
          handled = true;
          break;
        case APP_LIGHT_COMMAND_TOGGLE_ALARM:
          app_demo_apply_light_alarm_press_intent();
          handled = true;
          break;
        case APP_LIGHT_COMMAND_NONE:
        default:
          break;
      }
    }
  }
    if (!handled) return;

  app_demo_apply_lights_from_settings();
  app_demo_clear_light_command_if_local_only();
}

static void app_demo_apply_radio_state() {
  if (!app_state_settings().demoRadioEnabled) return;
  if (app_demo_real_radio_recent()) return;

  uint8_t sfxVolume[APP_REMOTE_SFX_SLOT_COUNT] = {
    app_state_settings().sfxTripodLightVolume,
    app_state_settings().sfxWallLampsVolume,
    app_state_settings().sfxDoorVolume,
    app_state_settings().sfxAlarmVolume
  };

  app_state_apply_radio_status_decoded(
    true,
    g_app_demo_radio_playing ? APP_WIRE_RADIO_STATE_PLAYING : APP_WIRE_RADIO_STATE_STOPPED,
    g_app_demo_radio_playing,
    false,
    app_state_settings().demoTripodLightEnabled,
    app_state_settings().demoTripodLightEnabled ? g_app_demo_tripod_light_on : false,
    APP_DEMO_RADIO_DEFAULT_VOLUME,
    g_app_demo_radio_playing ? g_app_demo_radio_track : 0U,
    sfxVolume,
    true,
    true,
    91U,
    4990U,
    320,
    ROBCO_STATUS_FLAG_VALID | ROBCO_STATUS_FLAG_INA219_VALID | ROBCO_STATUS_FLAG_BATTERY_VALID,
    millis()
  );

  g_app_demo_last_written_radio_packet_ms = app_state_get().radio.lastPacketMs;
}

static void app_demo_initialize_radio() {
  g_app_demo_radio_playing = false;
  g_app_demo_radio_track = 3;
  app_demo_apply_radio_state();
}

static void app_demo_disable_radio_if_needed() {
  bool enabled = app_state_settings().demoRadioEnabled;

  if (!enabled && g_app_demo_radio_was_enabled && !app_demo_real_radio_recent()) {
    app_state_apply_radio_no_signal();
  }

  if (enabled && !g_app_demo_radio_was_enabled) {
    app_demo_initialize_radio();
  }

  g_app_demo_radio_was_enabled = enabled;
}

static void app_demo_handle_radio_command() {
  if (!app_state_settings().demoRadioEnabled) return;

  const AppState &state = app_state_get();
  if (!state.command.pending) return;
  if (state.command.targetModule != APP_COMMAND_TARGET_RADIO) return;
  if (app_demo_real_radio_recent()) return;

  if (state.command.commandId == APP_RADIO_COMMAND_ID_SET_SFX_VOLUME) {
    if (state.command.payloadSize >= 2U) {
      uint8_t slotIndex = state.command.payload[0];
      uint8_t volume = state.command.payload[1];
      if (volume > 100U) volume = 100U;

      AppSettingsState &settings = app_state_settings_mutable();

      switch (slotIndex) {
        case APP_REMOTE_SFX_SLOT_TRIPOD:
          settings.sfxTripodLightVolume = volume;
          break;
        case APP_REMOTE_SFX_SLOT_WALL_LAMP:
          settings.sfxWallLampsVolume = volume;
          break;
        case APP_REMOTE_SFX_SLOT_DOOR:
          settings.sfxDoorVolume = volume;
          break;
        case APP_REMOTE_SFX_SLOT_ALARM:
          settings.sfxAlarmVolume = volume;
          break;
        default:
          break;
      }

      app_demo_apply_radio_state();
      app_state_mark_settings_dirty();
    }

    app_demo_clear_radio_command_if_local_only();
    return;
  }

  if (state.command.commandId == APP_RADIO_COMMAND_ID_PREV) {
    if (g_app_demo_radio_track > 1U) g_app_demo_radio_track--;
    else g_app_demo_radio_track = APP_DEMO_RADIO_TRACK_COUNT;
    app_demo_apply_radio_state();
    app_demo_clear_radio_command_if_local_only();
    return;
  }

  if (state.command.commandId == APP_RADIO_COMMAND_ID_NEXT) {
    g_app_demo_radio_track++;
    if (g_app_demo_radio_track > APP_DEMO_RADIO_TRACK_COUNT) g_app_demo_radio_track = 1U;
    app_demo_apply_radio_state();
    app_demo_clear_radio_command_if_local_only();
    return;
  }

  if (state.command.commandId == APP_RADIO_COMMAND_ID_PLAY) {
    g_app_demo_radio_playing = true;
    app_demo_apply_radio_state();
    app_demo_clear_radio_command_if_local_only();
    return;
  }

  if (state.command.commandId == APP_RADIO_COMMAND_ID_STOP) {
    g_app_demo_radio_playing = false;
    app_demo_apply_radio_state();
    app_demo_clear_radio_command_if_local_only();
    return;
  }
}

static uint8_t app_demo_clamp_percent(uint8_t value) { return value > 100U ? 100U : value; }

static uint16_t app_demo_door_motion_pressure_psi(bool targetOpen, uint8_t commandProgressPercent) {
  uint8_t progress = app_demo_clamp_percent(commandProgressPercent);
  uint8_t loadCurve = progress <= 50U ? (uint8_t)(progress * 2U) : (uint8_t)((100U - progress) * 2U);
  static const uint8_t pulse[5] = { 0U, 3U, 6U, 3U, 0U };
  uint8_t pulseValue = pulse[(millis() / 220UL) % 5UL];
  uint16_t directionalBase = targetOpen ? APP_DEMO_DOOR_PRESSURE_MOVING_BASE_PSI : (uint16_t)(APP_DEMO_DOOR_PRESSURE_MOVING_BASE_PSI + 8U);
  uint16_t dynamicLoad = (uint16_t)(loadCurve / 4U);
  return (uint16_t)(directionalBase + dynamicLoad + pulseValue);
}

static void app_demo_apply_door_state(AppDoorRuntimeState state, uint8_t progressPercent, uint16_t pressurePsi) {
  if (!app_state_settings().demoDoorEnabled) return;
  if (app_demo_real_door_recent()) return;
  g_app_demo_door_last_pressure_psi = pressurePsi;
  app_state_apply_door_status_packet(state, app_demo_clamp_percent(progressPercent), pressurePsi);
  g_app_demo_last_written_door_packet_ms = app_state_get().door.lastPacketMs;
}

static void app_demo_apply_door_rest_state() {
  if (!app_state_settings().demoDoorEnabled) return;

  if (g_app_demo_door_open) {
    g_app_demo_door_position_percent = 100U;
    app_demo_apply_door_state(APP_DOOR_STATE_OPEN, g_app_demo_door_progress, APP_DEMO_DOOR_PRESSURE_OPEN_PSI);
  } else {
    g_app_demo_door_position_percent = 0U;
    app_demo_apply_door_state(APP_DOOR_STATE_CLOSED, g_app_demo_door_progress, APP_DEMO_DOOR_PRESSURE_CLOSED_PSI);
  }
}

static void app_demo_initialize_door() {
  g_app_demo_door_open = false;
  g_app_demo_door_moving = false;
  g_app_demo_door_target_open = false;
  g_app_demo_door_stopped_after_motion = false;
  g_app_demo_door_last_motion_was_opening = false;
  g_app_demo_door_progress = 0;
  g_app_demo_door_position_percent = 0;
  g_app_demo_door_motion_start_position = 0;
  g_app_demo_door_motion_target_position = 0;
  g_app_demo_door_motion_started_ms = millis();
  g_app_demo_door_last_pressure_psi = APP_DEMO_DOOR_PRESSURE_CLOSED_PSI;
  app_demo_apply_door_rest_state();
}

static void app_demo_disable_door_if_needed() {
  bool enabled = app_state_settings().demoDoorEnabled;

  if (!enabled && g_app_demo_door_was_enabled && !app_demo_real_door_recent()) {
    app_state_apply_door_no_signal();
  }

  if (enabled && !g_app_demo_door_was_enabled) {
    app_demo_initialize_door();
  }

  g_app_demo_door_was_enabled = enabled;
}

static void app_demo_start_door_motion(bool targetOpen) {
  if (!app_state_settings().demoDoorEnabled) return;
  if (app_demo_real_door_recent()) return;

  if (g_app_demo_door_stopped_after_motion) {
    targetOpen = !g_app_demo_door_last_motion_was_opening;
    g_app_demo_door_stopped_after_motion = false;
  }

  g_app_demo_door_target_open = targetOpen;
  g_app_demo_door_moving = true;
  g_app_demo_door_progress = 0;
  g_app_demo_door_motion_start_position = g_app_demo_door_position_percent;
  g_app_demo_door_motion_target_position = targetOpen ? 100U : 0U;
  g_app_demo_door_motion_started_ms = millis();
  g_app_demo_door_last_motion_was_opening = targetOpen;

  app_demo_apply_door_state(targetOpen ? APP_DOOR_STATE_OPENING : APP_DOOR_STATE_CLOSING, 0, app_demo_door_motion_pressure_psi(targetOpen, 0));
}

static void app_demo_update_door_motion() {
  if (!app_state_settings().demoDoorEnabled) return;
  if (!g_app_demo_door_moving) return;
  if (app_demo_real_door_recent()) return;

  uint32_t elapsed = millis() - g_app_demo_door_motion_started_ms;
  if (elapsed >= APP_DEMO_DOOR_MOTION_MS) elapsed = APP_DEMO_DOOR_MOTION_MS;

  uint8_t commandProgress = (uint8_t)((elapsed * 100UL) / APP_DEMO_DOOR_MOTION_MS);
  if (commandProgress > 100U) commandProgress = 100U;
  g_app_demo_door_progress = commandProgress;

  int16_t distance = (int16_t)g_app_demo_door_motion_target_position - (int16_t)g_app_demo_door_motion_start_position;
  int16_t physicalPosition = (int16_t)g_app_demo_door_motion_start_position + (int16_t)((distance * (int32_t)commandProgress) / 100L);
  if (physicalPosition < 0) physicalPosition = 0;
  if (physicalPosition > 100) physicalPosition = 100;
  g_app_demo_door_position_percent = (uint8_t)physicalPosition;

  uint16_t pressurePsi = app_demo_door_motion_pressure_psi(g_app_demo_door_target_open, commandProgress);

  if (elapsed >= APP_DEMO_DOOR_MOTION_MS) {
    g_app_demo_door_moving = false;
    g_app_demo_door_open = g_app_demo_door_target_open;
    g_app_demo_door_position_percent = g_app_demo_door_open ? 100U : 0U;
    g_app_demo_door_progress = 100U;
    app_demo_apply_door_rest_state();
    return;
  }

  app_demo_apply_door_state(g_app_demo_door_target_open ? APP_DOOR_STATE_OPENING : APP_DOOR_STATE_CLOSING, commandProgress, pressurePsi);
}

static void app_demo_stop_door_motion() {
  if (!app_state_settings().demoDoorEnabled) return;
  if (app_demo_real_door_recent()) return;
  if (g_app_demo_door_moving) app_demo_update_door_motion();
  g_app_demo_door_moving = false;
  g_app_demo_door_stopped_after_motion = true;
  app_demo_apply_door_state(APP_DOOR_STATE_STOPPED, g_app_demo_door_progress, g_app_demo_door_last_pressure_psi);
}

static void app_demo_apply_door_button_press_intent() {
  // Match physical one-button door behavior.
  if (g_app_demo_door_moving) {
    app_demo_stop_door_motion();
    return;
  }

  if (g_app_demo_door_stopped_after_motion) {
    // app_demo_start_door_motion() already applies reverse-direction logic when
    // g_app_demo_door_stopped_after_motion is true.
    app_demo_start_door_motion(true);
    return;
  }

  if (g_app_demo_door_open) app_demo_start_door_motion(false);
  else app_demo_start_door_motion(true);
}

static void app_demo_handle_door_command() {
  if (!app_state_settings().demoDoorEnabled) return;

  const AppState &state = app_state_get();
  if (!state.command.pending) return;
  if (state.command.targetModule != APP_COMMAND_TARGET_DOOR) return;
  if (app_demo_real_door_recent()) return;

  // New v2 intent path.
  if (state.command.commandId == APP_DOOR_COMMAND_ID_INTENT && state.command.payloadSize >= 1U) {
    if (state.command.payload[0] == APP_DOOR_INTENT_BUTTON_PRESS) {
      app_demo_apply_door_button_press_intent();
      app_demo_clear_door_command_if_local_only();
      return;
    }
  }

  // Legacy explicit service/debug fallback.
  if (state.command.commandId == APP_DOOR_COMMAND_ID_OPEN) {
    app_demo_start_door_motion(true);
    app_demo_clear_door_command_if_local_only();
    return;
  }

  if (state.command.commandId == APP_DOOR_COMMAND_ID_CLOSE) {
    app_demo_start_door_motion(false);
    app_demo_clear_door_command_if_local_only();
    return;
  }

  if (state.command.commandId == APP_DOOR_COMMAND_ID_STOP) {
    app_demo_stop_door_motion();
    app_demo_clear_door_command_if_local_only();
    return;
  }
}

static int16_t app_demo_triangle_i16(uint32_t phase, uint32_t period, int16_t amplitude) {
  if (period == 0U) return 0;
  uint32_t p = phase % period;
  int32_t half = (int32_t)(period / 2U);
  int32_t value = 0;
  if ((int32_t)p <= half) value = ((int32_t)p * 2L * amplitude) / half - amplitude;
  else value = amplitude - (((int32_t)p - half) * 2L * amplitude) / half;
  return (int16_t)value;
}

static void app_demo_initialize_local_telemetry() {
  g_app_demo_local_telemetry_started_ms = millis();
  app_demo_apply_local_telemetry_state();
}

static void app_demo_apply_local_telemetry_state() {
  if (!app_demo_local_telemetry_enabled()) return;
  if (app_demo_real_local_telemetry_recent()) return;

  uint32_t now = millis();
  uint32_t elapsed = now - g_app_demo_local_telemetry_started_ms;

  int16_t temperatureCx10 = (int16_t)(241 + app_demo_triangle_i16(elapsed / 100UL, 120U, 4));       // 23.7..24.5 C
  uint16_t humidityRhX10 = (uint16_t)(485 + app_demo_triangle_i16(elapsed / 130UL, 100U, 7));       // 47.8..49.2 %
  uint16_t eco2Ppm = (uint16_t)(650 + app_demo_triangle_i16(elapsed / 160UL, 90U, 35));             // 615..685 PPM
  uint16_t tvocPpb = (uint16_t)(24 + app_demo_triangle_i16(elapsed / 210UL, 70U, 5));               // 19..29 PPB

  app_state_apply_local_telemetry_sample(
    true,
    temperatureCx10,
    true,
    humidityRhX10,
    true,
    eco2Ppm,
    true,
    tvocPpb,
    true,
    1U,
    false,
    now
  );

  g_app_demo_last_written_local_telemetry_sample_ms = app_state_get().localTelemetry.lastSampleMs;
}

static void app_demo_disable_local_telemetry_if_needed() {
  bool enabled = app_demo_local_telemetry_enabled();

  if (enabled && !g_app_demo_local_telemetry_was_enabled) {
    app_demo_initialize_local_telemetry();
  }

  if (!enabled && g_app_demo_local_telemetry_was_enabled && !app_demo_real_local_telemetry_recent()) {
    app_state_apply_local_telemetry_no_signal();
  }

  g_app_demo_local_telemetry_was_enabled = enabled;
}

static void app_demo_refresh_enabled_states() {
  uint32_t now = millis();
  if (now - g_app_demo_last_refresh_ms < APP_DEMO_REFRESH_MS) return;
  g_app_demo_last_refresh_ms = now;

  app_demo_apply_lights_from_settings();
  if (app_state_settings().demoRadioEnabled) app_demo_apply_radio_state();
  if (app_state_settings().demoDoorEnabled && !g_app_demo_door_moving) app_demo_apply_door_rest_state();
  if (app_demo_local_telemetry_enabled()) app_demo_apply_local_telemetry_state();
}

static void app_demo_update() {
  app_demo_disable_lights_if_needed();
  app_demo_disable_radio_if_needed();
  app_demo_disable_door_if_needed();
  app_demo_disable_local_telemetry_if_needed();

  app_demo_handle_light_command();
  app_demo_handle_radio_command();
  app_demo_handle_door_command();
  app_demo_update_door_motion();
  app_demo_refresh_enabled_states();
}

#endif // APP_DEMO_MODE_H
