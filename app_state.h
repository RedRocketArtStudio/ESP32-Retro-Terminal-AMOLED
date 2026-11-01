/*
  File: app_state.h
  Project: Fallout Central Terminal
  Layer: Central Application State
Application UI Version: v0.5.8-scd41-true-data-state-fix1
Status: Added central Local Telemetry state model for AHT21/ENS160 dashboard data
  Hardware Baseline: Hardware Initialization v0.0.1-pdu-fix1-hotfix1

  Central color rule:
  - Screens must not create local palette colors with hardcoded RGB values.
  - Screens must use centralized semantic colors from app_state/app_ui_theme.
  - Accepted palette ratios and RGB presets must not be simplified or changed unless explicitly requested.

  Light modes state / command-intent rule:
  - Pressing or swiping a Light Modes UI row must create only a command intent for ESP-NOW TX.
  - A UI action must not directly change mainLightOn, deskLampOn, tripodLightOn, alarmModeOn, online, or known state.
  - Light visual state must change only after a received light telemetry/status packet updates app_state.lights.
  - Demo mode may simulate this received status packet, but the screen still must use the same command-intent path.

  Door control state / command-intent rule:
  - Pressing a Door Control UI button must create only a command intent for ESP-NOW TX.
  - A button press must not directly change doorState, progressPercent, pressurePsi, or online/known telemetry state.
  - Door visual state must change only after a received door telemetry/status packet updates app_state.door.
  - Door progressPercent and pressurePsi are preserved as terminal-side display/demo values; they are not required wire telemetry.

  Radio control state / command-intent rule:
  - Pressing a Radio Control UI button must create only a command intent for ESP-NOW TX.
  - A button press must not directly change radioState, playing, trackName, stationName, radioVolume, or online/known telemetry state.
  - Radio visual state must change only after a received radio telemetry/status packet updates app_state.radio.
  - ESP-NOW radio status uses trackIndex as the wire/display source; trackName is still preserved as a local UI cache.

  Demo mode settings rule:
  - Demo enable/disable flags are stored in app_state.settings so SETTINGS can display and persist user choices.
  - Demo behavior and simulation algorithms must remain outside app_state.h, in app_demo_mode.h.
  - Demo mode must simulate received status packets by writing to app_state through existing helper APIs.

  ESP-NOW Stage 5A rule:
  - This file now contains app_state-side apply helpers for decoded ESP-NOW values.
  - This file does not depend on app_espnow_link.h to avoid circular include coupling.
  - Link/parser code should call the primitive helper APIs added here.
  - No TX sender is implemented here.
  - No timeout/no-signal service is implemented here.

  ESP-NOW protocol dependency rule:
- app_state.h intentionally duplicates selected wire-level constants to avoid depending on app_espnow_protocol.h.
- app_espnow_link.h is the integration layer that includes both files and verifies constants with static_assert.
- Do not include app_espnow_protocol.h directly from app_state.h unless the architecture is deliberately changed.

  Threading / execution context rule:
  - app_state is not thread-safe by design.
  - All reads and writes to g_app_state must happen from Arduino loop context.
  - ESP-NOW callbacks must not write app_state directly.
  - ESP-NOW callbacks may only copy raw packets into a queue.
  - app_espnow_link_update() is responsible for loop-side parsing and app_state apply.
  - LVGL screens must read app_state from the same loop-owned UI/update context.
  - Do not move app_espnow_link_update() or app_state writes to a separate FreeRTOS task without adding explicit synchronization.

  Change Log:
      v.0.5.8 2026-10-27
    - Added independent SCD41 true CO2, temperature and humidity raw channels to AppLocalEnvRawState.
    - Added SCD41 sample apply/invalidate helpers and a dedicated freshness timestamp.
    - Preserved ENS160 eCO2/TVOC/AQI, current UI temperature/humidity source, NVS schema and protocol.
    - Rebased CO2 warning/danger derivation from ENS160 eCO2 to fresh SCD41 true CO2.
    - Set true CO2 warning at 1000 ppm and critical at 2500 ppm.
    - Preserved ENS160 WARMUP as the higher-priority startup state.
    - Preserved ENS160 eCO2 for diagnostics and preserved existing TVOC thresholds/colors/messages.

      v0.5.7-state-screensaver-off-persistence-fix1 - 2026-10-27
    - Preserved 0 = OFF for screensaverTimeoutSec, dimAfterSec and offAfterSec in app_state_sanitize_settings().
    - Replaced only obsolete non-zero debug values below 60 seconds with production defaults.
    - Changed initial screensaverTimeoutSec 5 -> 180 and offAfterSec 600 -> 900 to match SETTINGS reset defaults.
    - Kept AppSettingsState layout, NVS schema/keys, wakeMode, brightness service and touch routing unchanged.

      v0.5.6-state-rx-age-offline-fix1 - 2026-10-26
    - Changed remote module offline handling so synthetic NO SIGNAL events do not refresh lastPacketMs.
    - Added Lamps/Doors power telemetry invalidation while preserving the real last RX timestamp.
    - Lamps/Doors timeout no longer clears Audio Server-owned TRIPOD status.
    - Lamps/Doors timeout no longer clears the Terminal-owned local DESK LAMP state.
    - Preserved wire protocol, packet layouts, command intents, demo mode and NVS schema.

    v-next-stage9.1-local-env-raw - 2026-10-02
    - Added AppTemperatureSource and AppLocalEnvRawState (AHT21 T/RH, BMP280 T/P, ENS160 test flag, UI T source).
    - Added app_state.localEnv field (appended after clock) and its initializer.
    - Added app_state_local_env() and app_state_set_local_env_raw().
    - NVS schema 3 unchanged. No existing field, setter or screen behavior changed.

    v-next-stage9-input-localdev-clock - 2026-10-01
    - Added AppInputEvent / AppInputState for physical button semantic events.
    - Added AppLocalDeviceState with the DESK LAMP local command intent.
    - Added AppClockSource / AppClockState as the central date/time model (RTC is the persistent source).
    - Added app_state_push_input(), app_state_take_input() and app_state_take_local_desk_lamp_toggle().
    - Added app_state_clock(), app_state_set_clock() (also updates terminal.timeText) and app_state_set_clock_invalid().
    - Added app_state_display_is_idle() as the shared idle rule for button wake.
    - TOGGLE_DESK now creates a local intent instead of being discarded; no ESP-NOW command is emitted.
    - New fields appended after command in declaration and initializer; NVS schema 3 unchanged.
    
    v0.5.5-state-local-telemetry-model - 2026-06-24
    - Added AppLocalTelemetryState for local AHT21/ENS160 telemetry.
    - Added app_state.localTelemetry to central AppState.
    - Added eCO2, TVOC, temperature and humidity fields with known/online/warmup flags.
    - Added local telemetry runtime state enum and helper APIs.
    - Kept code naming honest: ENS160 CO2-like value is stored as eco2Ppm.
    - BARO PRESSURE is intentionally not added because current hardware has no pressure sensor.
    - No screen routing, UI layout, Settings, Demo mode, ESP-NOW, hardware driver or persistence behavior changed.
  v0.5.4-state-hardware-pending-defaults - 2026-06-23
- Changed default AppHardwareBootState items from optimistic OK/SKIP values to APP_HW_STATUS_PENDING.
- Hardware boot state is now considered unproven until app_sync_hardware_status_from_robco() copies real robco_hardware_init results into app_state.
- Preserved APP_HARDWARE_ITEM_COUNT, AppHardwareItemId order, APP_BOOT_ITEM_ORDER, hardware labels and app_state_hardware_ready() behavior.
- No hardware initialization, boot animation, UI routing, settings, ESP-NOW, demo mode or protocol behavior changed.
    v0.5.3-state-sfx-telemetry-clear-fix1 - 2026-06-22
    - Added app_state_clear_confirmed_sfx_telemetry() helper.
    - Radio NO SIGNAL now clears confirmed SFX values and lastSfxTelemetryMs.
    - Prevents SETTINGS SFX VOLUME from showing stale demo/live values after Radio/Audio Server is no longer confirmed.
    - Preserved Radio volume, SFX desired settings, command intents and ESP-NOW apply helpers.
  v0.5.2-state-radio-sfx-volume-command-fix1 - 2026-06-22
    - Added APP_RADIO_COMMAND_ID_SET_SFX_VOLUME for terminal-to-Audio-Server SFX volume requests.
    - APP_RADIO_COMMAND_ID_SET_SFX_VOLUME is fixed at 6U and must match ROBCO_CMD_RADIO_SET_SFX_VOL.
    - Added APP_RADIO_COMMAND_SET_SFX_VOLUME intent enum value.
    - Added app_state_request_radio_sfx_volume_command(slotIndex, volumePercent).
    - SFX volume command uses CommandMsg payload arg0=slotIndex and arg1=volumePercent through existing TX path.
    - Preserved existing Radio PREV/PLAY/STOP/NEXT command IDs and all Stage 5A apply helpers.
   v0.5.1-state-espnow-apply-helpers-stage5a - 2026-06-21
    - Added AppRemoteIna219Telemetry for two INA219 telemetry sources: Audio Server and Lamps&Doors.
    - Extended AppRemoteTelemetryState without removing legacy radioBusVoltageMv/radioCurrentMa fields.
    - Added confirmedSfxVolume[4] and lastSfxTelemetryMs for Audio Server confirmed SFX levels.
    - Extended AppRadioState with trackIndex and sfxActive while preserving trackName, stationName and sfxVolume.
    - Added wire mapping helpers for LampMode, DoorState and RadioState.
    - Added app_state_apply_wall_lamp_mode() using LampMode as source of truth for Main/Alarm.
    - Added app_state_apply_door_wire_state() without touching display-only progressPercent/pressurePsi.
    - Added app_state_apply_lamps_doors_status_decoded() and app_state_apply_radio_status_decoded().
    - Added INA219 apply helpers for Audio Server and Lamps&Doors.
    - Added helper to format radio trackName from trackIndex as TRACK 04 / NONE.
    - No existing command intent, demo settings, color architecture, door progress/pressure, or UI state fields were removed.

  v0.5.0-state-light-command-intent-fix1 - 2026-06-20
    - Added Light command IDs for MAIN, DESK, TRIPOD and ALARM toggle commands.
    - Added AppLightCommandIntent enum.
    - Extended AppLightState with pendingCommand and lastCommandMs.
    - Added Light command helper API: app_state_request_light_command() and app_state_clear_light_command_intent().
    - Preserved v0.4.9 demo settings flags, v0.4.8 Radio model, v0.4.7 Door model, and central color architecture.
    - No demo runtime logic was added to app_state.h.

  v0.4.9-state-demo-settings-flags-fix2 - 2026-06-20
    - Added separate demo settings flags for RADIO, DOOR, MAIN LIGHT, DESK LAMP, TRIPOD LIGHT and ALARM MODE.
    - Added default false values for all demo settings flags.
    - Preserved v0.4.8 Radio state model and command intent API.
    - Preserved v0.4.7 Door state model and command intent API.
    - Preserved LIGHT MODES semantic state fields and central color architecture.
    - No demo runtime logic was added to app_state.h.
    - Restored previously removed v0.4.6 Change Log block in the file header.

  v0.4.8-state-radio-model-command-intent-fix1 - 2026-06-20
    - Preserved restored v0.4.7 terminal color architecture, LIGHT MODES fields, and DOOR CONTROL state model.
    - Added AppRadioRuntimeState for STOPPED, PLAYING, ERROR and NO SIGNAL display states.
    - Added AppRadioCommandIntent for PREV, PLAY, STOP and NEXT command intents.
    - Extended AppRadioState with known, radioState, pendingCommand and lastCommandMs.
    - Added Radio state helper API for online/offline, telemetry/status packet application, fault/no-signal packet handling, and command intent handling.
    - Added Radio command target and command IDs without removing existing AppCommandState fields.
    - Documented that Radio command intent does not locally switch radio playback state.

  v0.4.7-state-door-model-command-intent-fix1 - 2026-06-20
    - Preserved restored v0.4.6 terminal color architecture and LIGHT MODES semantic status fields.
    - Extended AppDoorRuntimeState with APP_DOOR_STATE_ERROR and APP_DOOR_STATE_NO_SIGNAL.
    - Extended AppDoorState with known, progressPercent, pressurePsi, lastChangeMs, pendingCommand, and lastCommandMs.
    - Added Door state helper API for online/offline, telemetry/status packet application, and command intent handling.
    - Added generic command helper API without removing existing AppCommandState fields.
    - Documented that command intent does not locally switch the door state.

  v0.4.6-state-color-restore-light-status-fix2 - 2026-06-19
    - Preserved restored v0.4.2 terminal color architecture.
    - Preserved accepted palette ratios: secondary 45%, selected background 18%, panel=secondary, error=APP_TERMINAL_RGB_ERROR.
    - Preserved LIGHT MODES semantic status fields and helper API.
    - Added explicit central color rule in comments.
*/
#ifndef APP_STATE_H
#define APP_STATE_H

#include <Arduino.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#define APP_HARDWARE_ITEM_COUNT 13
#define APP_SETTINGS_NVS_SAVE_DELAY_MS 5000UL

#define APP_COMMAND_TARGET_NONE 0U
#define APP_COMMAND_TARGET_LIGHTS 1U
#define APP_COMMAND_TARGET_DOOR 2U
#define APP_COMMAND_TARGET_RADIO 3U

#define APP_LIGHT_COMMAND_ID_NONE 0U
#define APP_LIGHT_COMMAND_ID_TOGGLE_MAIN 1U
#define APP_LIGHT_COMMAND_ID_TOGGLE_DESK 2U
#define APP_LIGHT_COMMAND_ID_TOGGLE_TRIPOD 3U
#define APP_LIGHT_COMMAND_ID_TOGGLE_ALARM 4U

#define APP_DOOR_COMMAND_ID_NONE 0U
#define APP_DOOR_COMMAND_ID_OPEN 1U
#define APP_DOOR_COMMAND_ID_CLOSE 2U
#define APP_DOOR_COMMAND_ID_STOP 3U

#define APP_LIGHT_COMMAND_ID_INTENT 2U
#define APP_LIGHT_INTENT_MAIN_PRESS 1U
#define APP_LIGHT_INTENT_ALARM_PRESS 2U

#define APP_DOOR_COMMAND_ID_INTENT 4U
#define APP_DOOR_INTENT_BUTTON_PRESS 1U

#define APP_RADIO_COMMAND_ID_NONE 0U
#define APP_RADIO_COMMAND_ID_PREV 1U
#define APP_RADIO_COMMAND_ID_PLAY 2U
#define APP_RADIO_COMMAND_ID_STOP 3U
#define APP_RADIO_COMMAND_ID_NEXT 4U
#define APP_RADIO_COMMAND_ID_SET_SFX_VOLUME 6U // Must match ROBCO_CMD_RADIO_SET_SFX_VOL in app_espnow_protocol.h.

// Wire-level constants duplicated locally to avoid app_state.h depending on app_espnow_protocol.h.
#define APP_WIRE_LAMP_MODE_WARM 0U
#define APP_WIRE_LAMP_MODE_ALARM 1U
#define APP_WIRE_LAMP_MODE_OFF 2U
#define APP_WIRE_LAMP_MODE_UNKNOWN 255U

#define APP_WIRE_DOOR_STATE_UNKNOWN 0U
#define APP_WIRE_DOOR_STATE_CLOSED 1U
#define APP_WIRE_DOOR_STATE_OPENING 2U
#define APP_WIRE_DOOR_STATE_OPEN 3U
#define APP_WIRE_DOOR_STATE_CLOSING 4U
#define APP_WIRE_DOOR_STATE_STOPPED 5U
#define APP_WIRE_DOOR_STATE_ERROR 6U

#define APP_WIRE_RADIO_STATE_UNKNOWN 0U
#define APP_WIRE_RADIO_STATE_STOPPED 1U
#define APP_WIRE_RADIO_STATE_PLAYING 2U
#define APP_WIRE_RADIO_STATE_ERROR 3U
#define APP_WIRE_RADIO_STATE_NO_SIGNAL 4U

#define APP_REMOTE_SFX_SLOT_COUNT 4U
#define APP_REMOTE_SFX_SLOT_TRIPOD 0U
#define APP_REMOTE_SFX_SLOT_WALL_LAMP 1U
#define APP_REMOTE_SFX_SLOT_DOOR 2U
#define APP_REMOTE_SFX_SLOT_ALARM 3U

// SCD41 direct CO2 thresholds used by Local Telemetry alert derivation.
#define APP_LOCAL_TELEMETRY_CO2_WARNING_PPM 1000U
#define APP_LOCAL_TELEMETRY_CO2_DANGER_PPM 2500U

// Legacy ENS160 equivalent-CO2 thresholds retained for diagnostics only.
// They no longer drive Local Telemetry CO2 warning/danger states.
#define APP_LOCAL_TELEMETRY_ECO2_WARNING_PPM 1000U
#define APP_LOCAL_TELEMETRY_ECO2_DANGER_PPM 1500U
#define APP_LOCAL_TELEMETRY_TVOC_WARNING_PPB 650U
#define APP_LOCAL_TELEMETRY_TVOC_DANGER_PPB 1400U
#define APP_LOCAL_TELEMETRY_AQI_UNKNOWN 255U

enum AppScreenId : uint8_t { APP_SCREEN_BOOT_LOADING = 0, APP_SCREEN_BOOT_SPLASH, APP_SCREEN_MAIN_MENU, APP_SCREEN_MODE, APP_SCREEN_LIGHT_MODES, APP_SCREEN_RADIO_CONTROL, APP_SCREEN_DOOR_CONTROL, APP_SCREEN_SERIAL_MONITORING, APP_SCREEN_GLOBAL_STATUSES, APP_SCREEN_SETTINGS };
enum AppHardwareItemId : uint8_t { APP_HW_USB_TERMINAL_PORT = 0, APP_HW_I2C_SYSTEM_BUS, APP_HW_AXP2101_POWER_MANAGEMENT_UNIT, APP_HW_XCA9554_GPIO_EXPANDER, APP_HW_PCF85063_REAL_TIME_CLOCK, APP_HW_QMI8658_INERTIAL_MEASUREMENT_UNIT, APP_HW_FT3168_TOUCH_SENSOR_ARRAY, APP_HW_SD_MMC_STORAGE_READER, APP_HW_I2S_AUDIO_DATA_BUS, APP_HW_ES8311_AUDIO_CODEC, APP_HW_ES8311_MICROPHONE_INPUT, APP_HW_SH8601_DISPLAY_PANEL, APP_HW_LVGL_VIDEO_INTERFACE };
enum AppHardwareStatus : uint8_t { APP_HW_STATUS_PENDING = 0, APP_HW_STATUS_OK, APP_HW_STATUS_SKIP, APP_HW_STATUS_FAIL };
enum AppSettingsScreensaverMode : uint8_t { APP_SETTINGS_SCREENSAVER_STATUS = 0, APP_SETTINGS_SCREENSAVER_VAULT_TEC, APP_SETTINGS_SCREENSAVER_ROBCO, APP_SETTINGS_SCREENSAVER_RED_ROCKET, APP_SETTINGS_SCREENSAVER_BLACK };
enum AppSettingsWakeMode : uint8_t { APP_SETTINGS_WAKE_ANY_INPUT = 0, APP_SETTINGS_WAKE_TOUCH, APP_SETTINGS_WAKE_BUTTON, APP_SETTINGS_WAKE_DOUBLE_TOUCH };
enum AppSettingsBootLogo : uint8_t { APP_SETTINGS_BOOT_LOGO_VAULT_TEC = 0, APP_SETTINGS_BOOT_LOGO_ROBCO, APP_SETTINGS_BOOT_LOGO_RED_ROCKET };

struct AppRgbColor { uint8_t r; uint8_t g; uint8_t b; };
enum AppTerminalColorPreset : uint8_t { APP_TERMINAL_COLOR_GREEN = 0, APP_TERMINAL_COLOR_AMBER, APP_TERMINAL_COLOR_BLUE, APP_TERMINAL_COLOR_WHITE, APP_TERMINAL_COLOR_CUSTOM };
static const AppRgbColor APP_TERMINAL_RGB_GREEN = { 18, 255, 18 };
static const AppRgbColor APP_TERMINAL_RGB_AMBER = { 255, 182, 66 };
static const AppRgbColor APP_TERMINAL_RGB_BLUE  = { 46, 207, 255 };
static const AppRgbColor APP_TERMINAL_RGB_WHITE = { 192, 255, 255 };
static const AppRgbColor APP_TERMINAL_RGB_ERROR = { 120, 24, 18 };

struct AppSettingsState {
  uint8_t brightness; uint8_t fontR; uint8_t fontG; uint8_t fontB;
  bool screensaverEnabled; uint16_t screensaverTimeoutSec; AppSettingsScreensaverMode screensaverMode; AppSettingsWakeMode wakeMode; uint16_t dimAfterSec; uint16_t offAfterSec;
  bool uiClicksEnabled; uint8_t terminalVolume; bool menuBeepEnabled;
  bool bootCheckEnabled; uint8_t bootCheckTimeSec; AppSettingsBootLogo bootLogo; uint8_t logoHoldSec; bool bootBeepEnabled;
  bool espNowEnabled; bool demoRadioEnabled; bool demoDoorEnabled; bool demoMainLightEnabled; bool demoDeskLampEnabled; bool demoTripodLightEnabled; bool demoAlarmModeEnabled;
  uint8_t sfxWallLampsVolume; uint8_t sfxTripodLightVolume; uint8_t sfxAlarmVolume; uint8_t sfxDoorVolume;
};

enum AppLightCommandIntent : uint8_t { APP_LIGHT_COMMAND_NONE = 0, APP_LIGHT_COMMAND_TOGGLE_MAIN, APP_LIGHT_COMMAND_TOGGLE_DESK, APP_LIGHT_COMMAND_TOGGLE_TRIPOD, APP_LIGHT_COMMAND_TOGGLE_ALARM };
enum AppDoorRuntimeState : uint8_t { APP_DOOR_STATE_UNKNOWN = 0, APP_DOOR_STATE_CLOSED, APP_DOOR_STATE_OPENING, APP_DOOR_STATE_OPEN, APP_DOOR_STATE_CLOSING, APP_DOOR_STATE_STOPPED, APP_DOOR_STATE_ERROR, APP_DOOR_STATE_NO_SIGNAL };
enum AppDoorCommandIntent : uint8_t { APP_DOOR_COMMAND_NONE = 0, APP_DOOR_COMMAND_OPEN, APP_DOOR_COMMAND_CLOSE, APP_DOOR_COMMAND_STOP };
enum AppRadioRuntimeState : uint8_t { APP_RADIO_STATE_UNKNOWN = 0, APP_RADIO_STATE_STOPPED, APP_RADIO_STATE_PLAYING, APP_RADIO_STATE_ERROR, APP_RADIO_STATE_NO_SIGNAL };
enum AppRadioCommandIntent : uint8_t { APP_RADIO_COMMAND_NONE = 0, APP_RADIO_COMMAND_PREV, APP_RADIO_COMMAND_PLAY, APP_RADIO_COMMAND_STOP, APP_RADIO_COMMAND_NEXT, APP_RADIO_COMMAND_SET_SFX_VOLUME };
enum AppLocalTelemetryRuntimeState : uint8_t {
  APP_LOCAL_TELEMETRY_STATE_UNKNOWN = 0,
  APP_LOCAL_TELEMETRY_STATE_NOMINAL,
  APP_LOCAL_TELEMETRY_STATE_WARMUP,
  APP_LOCAL_TELEMETRY_STATE_WARNING_CO2,
  APP_LOCAL_TELEMETRY_STATE_WARNING_TVOC,
  APP_LOCAL_TELEMETRY_STATE_DANGER_TOXIC,
  APP_LOCAL_TELEMETRY_STATE_DANGER_CRITICAL,
  APP_LOCAL_TELEMETRY_STATE_NO_SIGNAL
};

struct AppLightState {
  bool localDeskLampOn; bool remoteOnline; uint8_t remoteLightMode;
  bool mainLightKnown; bool mainLightOn; bool deskLampKnown; bool deskLampOn; bool tripodLightKnown; bool tripodLightOn; bool alarmModeKnown; bool alarmModeOn;
  uint32_t lastPacketMs; AppLightCommandIntent pendingCommand; uint32_t lastCommandMs;
};
struct AppRadioState { bool online; bool known; bool playing; AppRadioRuntimeState radioState; uint8_t radioVolume; uint8_t sfxVolume; uint8_t trackIndex; bool sfxActive; char trackName[48]; char stationName[24]; uint32_t lastPacketMs; uint32_t lastChangeMs; AppRadioCommandIntent pendingCommand; uint32_t lastCommandMs; };
struct AppDoorState { bool online; bool known; AppDoorRuntimeState doorState; uint8_t progressPercent; uint16_t pressurePsi; uint32_t lastPacketMs; uint32_t lastChangeMs; AppDoorCommandIntent pendingCommand; uint32_t lastCommandMs; };
struct AppRemoteIna219Telemetry { bool known; bool batteryKnown; uint8_t batteryPercent; uint16_t busVoltageMv; int16_t currentMa; uint8_t flags; uint32_t lastPacketMs; };
struct AppRemoteTelemetryState { uint16_t radioBusVoltageMv; int16_t radioCurrentMa; uint32_t lastRadioTelemetryMs; AppRemoteIna219Telemetry audioServerPower; AppRemoteIna219Telemetry lampsDoorsPower; uint8_t confirmedSfxVolume[APP_REMOTE_SFX_SLOT_COUNT]; uint32_t lastSfxTelemetryMs; };
struct AppLocalTelemetryState {
  bool online;
  bool known;
  bool warmingUp;

  bool temperatureKnown;
  bool humidityKnown;
  bool eco2Known;
  bool tvocKnown;
  bool aqiKnown;

  int16_t temperatureCx10;
  uint16_t humidityRhX10;
  uint16_t eco2Ppm;
  uint16_t tvocPpb;
  uint8_t ens160Aqi;

  AppLocalTelemetryRuntimeState state;

  uint32_t lastSampleMs;
  uint32_t lastChangeMs;
};
struct AppCommandState { bool pending; uint8_t targetModule; uint8_t commandId; uint8_t payload[8]; uint8_t payloadSize; uint32_t createdMs; };
struct AppTerminalState { char timeText[8]; int batteryPercent; };
struct AppUiState { uint8_t selectedIndex; AppScreenId currentScreen; AppScreenId placeholderReturnScreen; };
struct AppHardwareBootItemState { AppHardwareStatus status; const char *detail; };
struct AppHardwareBootState { AppHardwareBootItemState items[APP_HARDWARE_ITEM_COUNT]; };
// Stage 9: semantic input events from physical buttons (consumed by UI input service).
enum AppInputEvent : uint8_t { APP_INPUT_NONE = 0, APP_INPUT_UP, APP_INPUT_DOWN, APP_INPUT_ENTER, APP_INPUT_BACK };
struct AppInputState { AppInputEvent pending; uint32_t lastEventMs; };
// Stage 9: command intents for actuators owned by the Terminal itself (not ESP-NOW).
struct AppLocalDeviceState { bool deskLampTogglePending; uint32_t lastCommandMs; };
// Stage 9: central clock model; RTC is the persistent source.
enum AppClockSource : uint8_t { APP_CLOCK_SOURCE_NONE = 0, APP_CLOCK_SOURCE_RTC, APP_CLOCK_SOURCE_NVS, APP_CLOCK_SOURCE_MANUAL };
struct AppClockState { bool valid; AppClockSource source; uint16_t year; uint8_t month; uint8_t day; uint8_t hour; uint8_t minute; uint8_t second; uint32_t lastUpdateMs; };
// Stage 9.1: raw local environment channels (diagnostics and future climate fusion).

enum AppTemperatureSource : uint8_t {
  APP_TEMP_SOURCE_NONE = 0,
  APP_TEMP_SOURCE_AHT21,
  APP_TEMP_SOURCE_BMP280,
  APP_TEMP_SOURCE_SCD41
};

struct AppLocalEnvRawState {
  bool ahtKnown;
  int16_t ahtTempCx10;
  uint16_t ahtHumX10;

  bool bmpKnown;
  int16_t bmpTempCx100;
  uint32_t pressurePa;

  bool scd41Known;
  bool scd41Co2Known;
  bool scd41TemperatureKnown;
  bool scd41HumidityKnown;
  uint16_t scd41Co2Ppm;
  int16_t scd41TempCx100;
  uint16_t scd41HumRhX100;
  uint32_t scd41LastSampleMs;

  bool ens160DeepSleepTest;
  AppTemperatureSource temperatureSource;
  uint32_t lastUpdateMs;
};

struct AppState {
  AppTerminalState terminal;
  AppUiState ui;
  AppHardwareBootState hardware;
  AppSettingsState settings;
  bool settingsDirty;
  uint32_t settingsLastChangeMs;
  AppLightState lights;
  AppRadioState radio;
  AppDoorState door;
  AppRemoteTelemetryState remoteTelemetry;

  AppLocalTelemetryState localTelemetry;
  AppCommandState command;
  AppInputState input;
  AppLocalDeviceState localDevices;
  AppClockState clock;
  AppLocalEnvRawState localEnv;
};



static AppState g_app_state = {
  .terminal = { .timeText = "00:00", .batteryPercent = -1 },
  .ui = { .selectedIndex = 0, .currentScreen = APP_SCREEN_BOOT_LOADING, .placeholderReturnScreen = APP_SCREEN_MAIN_MENU },
.hardware = { .items = {
  { APP_HW_STATUS_PENDING, "USB CDC Serial" },
  { APP_HW_STATUS_PENDING, "I2C devices detected" },
  { APP_HW_STATUS_PENDING, "AXP2101 PMU" },
  { APP_HW_STATUS_PENDING, "XCA9554 GPIO expander" },
  { APP_HW_STATUS_PENDING, "PCF85063 RTC" },
  { APP_HW_STATUS_PENDING, "QMI8658 IMU" },
  { APP_HW_STATUS_PENDING, "FT3168 touch controller" },
  { APP_HW_STATUS_PENDING, "SD card status not synchronized yet" },
  { APP_HW_STATUS_PENDING, "I2S bus" },
  { APP_HW_STATUS_PENDING, "ES8311 codec" },
  { APP_HW_STATUS_PENDING, "ES8311 microphone input" },
  { APP_HW_STATUS_PENDING, "SH8601 display panel" },
  { APP_HW_STATUS_PENDING, "LVGL native 90, 448x368" }
} },
  .settings = { .brightness = 220, .fontR = 18, .fontG = 255, .fontB = 18, .screensaverEnabled = true, .screensaverTimeoutSec = 180, .screensaverMode = APP_SETTINGS_SCREENSAVER_STATUS, .wakeMode = APP_SETTINGS_WAKE_ANY_INPUT, .dimAfterSec = 300, .offAfterSec = 900, .uiClicksEnabled = false, .terminalVolume = 1, .menuBeepEnabled = false, .bootCheckEnabled = true, .bootCheckTimeSec = 10, .bootLogo = APP_SETTINGS_BOOT_LOGO_VAULT_TEC, .logoHoldSec = 4, .bootBeepEnabled = false, .espNowEnabled = false, .demoRadioEnabled = false, .demoDoorEnabled = false, .demoMainLightEnabled = false, .demoDeskLampEnabled = false, .demoTripodLightEnabled = false, .demoAlarmModeEnabled = false, .sfxWallLampsVolume = 50, .sfxTripodLightVolume = 50, .sfxAlarmVolume = 50, .sfxDoorVolume = 50 },
  .settingsDirty = false, .settingsLastChangeMs = 0,
  .lights = { .localDeskLampOn = false, .remoteOnline = false, .remoteLightMode = APP_WIRE_LAMP_MODE_UNKNOWN, .mainLightKnown = false, .mainLightOn = false, .deskLampKnown = false, .deskLampOn = false, .tripodLightKnown = false, .tripodLightOn = false, .alarmModeKnown = false, .alarmModeOn = false, .lastPacketMs = 0, .pendingCommand = APP_LIGHT_COMMAND_NONE, .lastCommandMs = 0 },
  .radio = { .online = false, .known = false, .playing = false, .radioState = APP_RADIO_STATE_UNKNOWN, .radioVolume = 65, .sfxVolume = 50, .trackIndex = 0, .sfxActive = false, .trackName = "NONE", .stationName = "RADIO OFFLINE", .lastPacketMs = 0, .lastChangeMs = 0, .pendingCommand = APP_RADIO_COMMAND_NONE, .lastCommandMs = 0 },
  .door = { .online = false, .known = false, .doorState = APP_DOOR_STATE_UNKNOWN, .progressPercent = 0, .pressurePsi = 0, .lastPacketMs = 0, .lastChangeMs = 0, .pendingCommand = APP_DOOR_COMMAND_NONE, .lastCommandMs = 0 },
  .remoteTelemetry = { .radioBusVoltageMv = 0, .radioCurrentMa = 0, .lastRadioTelemetryMs = 0, .audioServerPower = { .known = false, .batteryKnown = false, .batteryPercent = 255, .busVoltageMv = 0, .currentMa = 0, .flags = 0, .lastPacketMs = 0 }, .lampsDoorsPower = { .known = false, .batteryKnown = false, .batteryPercent = 255, .busVoltageMv = 0, .currentMa = 0, .flags = 0, .lastPacketMs = 0 }, .confirmedSfxVolume = { 0, 0, 0, 0 }, .lastSfxTelemetryMs = 0 },
  .localTelemetry = {
    .online = false,
    .known = false,
    .warmingUp = false,
    .temperatureKnown = false,
    .humidityKnown = false,
    .eco2Known = false,
    .tvocKnown = false,
    .aqiKnown = false,
    .temperatureCx10 = 0,
    .humidityRhX10 = 0,
    .eco2Ppm = 0,
    .tvocPpb = 0,
    .ens160Aqi = APP_LOCAL_TELEMETRY_AQI_UNKNOWN,
    .state = APP_LOCAL_TELEMETRY_STATE_UNKNOWN,
    .lastSampleMs = 0,
    .lastChangeMs = 0
  },
  .command = { .pending = false, .targetModule = APP_COMMAND_TARGET_NONE, .commandId = 0, .payload = { 0,0,0,0,0,0,0,0 }, .payloadSize = 0, .createdMs = 0 },
  .input = { .pending = APP_INPUT_NONE, .lastEventMs = 0 },
  .localDevices = { .deskLampTogglePending = false, .lastCommandMs = 0 },
  .clock = { .valid = false, .source = APP_CLOCK_SOURCE_NONE, .year = 2026, .month = 1, .day = 1, .hour = 0, .minute = 0, .second = 0, .lastUpdateMs = 0 },
  .localEnv = {
    .ahtKnown = false,
    .ahtTempCx10 = 0,
    .ahtHumX10 = 0,
    .bmpKnown = false,
    .bmpTempCx100 = 0,
    .pressurePa = 0,
    .scd41Known = false,
    .scd41Co2Known = false,
    .scd41TemperatureKnown = false,
    .scd41HumidityKnown = false,
    .scd41Co2Ppm = 0,
    .scd41TempCx100 = 0,
    .scd41HumRhX100 = 0,
    .scd41LastSampleMs = 0,
    .ens160DeepSleepTest = false,
    .temperatureSource = APP_TEMP_SOURCE_NONE,
    .lastUpdateMs = 0
  }

};

static const char *APP_HARDWARE_ITEM_LABELS[APP_HARDWARE_ITEM_COUNT] = { "USB TERMINAL PORT", "I2C SYSTEM BUS", "AXP2101 POWER MANAGEMENT UNIT", "XCA9554 GPIO EXPANDER CHIP", "PCF85063 REAL TIME CLOCK", "QMI8658 INERTIAL MEASUREMENT UNIT", "FT3168 TOUCH SENSOR ARRAY", "SD_MMC STORAGE READER", "I2S AUDIO DATA BUS", "ES8311 AUDIO CODEC", "ES8311 MICROPHONE INPUT", "SH8601 DISPLAY PANEL", "LVGL VIDEO INTERFACE" };
static const AppHardwareItemId APP_BOOT_ITEM_ORDER[APP_HARDWARE_ITEM_COUNT] = { APP_HW_USB_TERMINAL_PORT, APP_HW_I2C_SYSTEM_BUS, APP_HW_AXP2101_POWER_MANAGEMENT_UNIT, APP_HW_XCA9554_GPIO_EXPANDER, APP_HW_PCF85063_REAL_TIME_CLOCK, APP_HW_QMI8658_INERTIAL_MEASUREMENT_UNIT, APP_HW_FT3168_TOUCH_SENSOR_ARRAY, APP_HW_SD_MMC_STORAGE_READER, APP_HW_I2S_AUDIO_DATA_BUS, APP_HW_ES8311_AUDIO_CODEC, APP_HW_ES8311_MICROPHONE_INPUT, APP_HW_SH8601_DISPLAY_PANEL, APP_HW_LVGL_VIDEO_INTERFACE };

static const AppState &app_state_get() { return g_app_state; }
static AppState &app_state_get_mutable() { return g_app_state; }
static const AppSettingsState &app_state_settings() { return g_app_state.settings; }
static AppSettingsState &app_state_settings_mutable() { return g_app_state.settings; }

static void app_state_sanitize_settings() {
  AppSettingsState &settings = g_app_state.settings;

  // 0 means OFF and is a valid value saved by SETTINGS.
  // Normalize only obsolete non-zero development values below the production minimum.
  if (settings.screensaverTimeoutSec != 0U && settings.screensaverTimeoutSec < 60U) {
    settings.screensaverTimeoutSec = 180U;
  }

  if ((uint8_t)settings.screensaverMode > (uint8_t)APP_SETTINGS_SCREENSAVER_BLACK) {
    settings.screensaverMode = APP_SETTINGS_SCREENSAVER_STATUS;
  }

  if ((uint8_t)settings.wakeMode > (uint8_t)APP_SETTINGS_WAKE_DOUBLE_TOUCH) {
    settings.wakeMode = APP_SETTINGS_WAKE_ANY_INPUT;
  }

  if (settings.dimAfterSec != 0U && settings.dimAfterSec < 60U) {
    settings.dimAfterSec = 300U;
  }

  if (settings.offAfterSec != 0U && settings.offAfterSec < 60U) {
    settings.offAfterSec = 900U;
  }

  // When both timers are enabled, OFF must happen later than DIM.
  if (settings.dimAfterSec != 0U &&
      settings.offAfterSec != 0U &&
      settings.offAfterSec <= settings.dimAfterSec) {
    // Use only values offered by SETTINGS: 5, 10, 15 or 30 minutes.
    static const uint16_t OFF_VALUES[] = { 300U, 600U, 900U, 1800U };
    for (uint8_t i = 0U; i < (uint8_t)(sizeof(OFF_VALUES) / sizeof(OFF_VALUES[0])); ++i) {
      if (OFF_VALUES[i] > settings.dimAfterSec) {
        settings.offAfterSec = OFF_VALUES[i];
        break;
      }
    }
    // DIM can be 30 minutes only if data was edited externally/corrupted.
    // In that case no offered OFF value is later, so disable OFF safely.
    if (settings.offAfterSec <= settings.dimAfterSec) settings.offAfterSec = 0U;
  }

  if (settings.terminalVolume > 10U) settings.terminalVolume = 10U;
  if (settings.bootCheckTimeSec == 0U) settings.bootCheckTimeSec = 10U;
  if ((uint8_t)settings.bootLogo > (uint8_t)APP_SETTINGS_BOOT_LOGO_RED_ROCKET) settings.bootLogo = APP_SETTINGS_BOOT_LOGO_VAULT_TEC;
  if (settings.logoHoldSec == 0U) settings.logoHoldSec = 4U;
  if (settings.sfxWallLampsVolume > 100U) settings.sfxWallLampsVolume = 100U;
  if (settings.sfxTripodLightVolume > 100U) settings.sfxTripodLightVolume = 100U;
  if (settings.sfxAlarmVolume > 100U) settings.sfxAlarmVolume = 100U;
  if (settings.sfxDoorVolume > 100U) settings.sfxDoorVolume = 100U;
}


static void app_state_mark_settings_dirty() { g_app_state.settingsDirty = true; g_app_state.settingsLastChangeMs = millis(); }
static bool app_state_settings_is_dirty() { return g_app_state.settingsDirty; }
static uint32_t app_state_settings_last_change_ms() { return g_app_state.settingsLastChangeMs; }
static bool app_state_settings_should_save_now() { return g_app_state.settingsDirty && (millis() - g_app_state.settingsLastChangeMs) >= APP_SETTINGS_NVS_SAVE_DELAY_MS; }
static void app_state_clear_settings_dirty() { g_app_state.settingsDirty = false; }
static void app_state_set_selected_index(uint8_t selectedIndex) { g_app_state.ui.selectedIndex = selectedIndex; }
static void app_state_set_current_screen(AppScreenId screenId) { g_app_state.ui.currentScreen = screenId; }
static void app_state_set_placeholder_return_screen(AppScreenId screenId) { g_app_state.ui.placeholderReturnScreen = screenId; }
static void app_state_set_terminal_time(const char *timeText) { if (timeText != nullptr) snprintf(g_app_state.terminal.timeText, sizeof(g_app_state.terminal.timeText), "%s", timeText); }
static void app_state_set_battery_percent(int batteryPercent) { g_app_state.terminal.batteryPercent = batteryPercent; }
// Stage 9: input events (written by app_local_hw, consumed by app_ui_input_service).
static void app_state_push_input(AppInputEvent input) { if (input == APP_INPUT_NONE) return; g_app_state.input.pending = input; g_app_state.input.lastEventMs = millis(); }
static AppInputEvent app_state_take_input() { AppInputEvent input = g_app_state.input.pending; g_app_state.input.pending = APP_INPUT_NONE; return input; }
// Stage 9: local DESK LAMP command intent (consumed by app_local_hw).
static bool app_state_take_local_desk_lamp_toggle() { bool pending = g_app_state.localDevices.deskLampTogglePending; g_app_state.localDevices.deskLampTogglePending = false; return pending; }
// Stage 9: clock model.
static const AppClockState &app_state_clock() { return g_app_state.clock; }
static void app_state_set_clock(AppClockSource source, uint16_t year, uint8_t month, uint8_t day, uint8_t hour, uint8_t minute, uint8_t second) { AppClockState &c = g_app_state.clock; c.valid = true; c.source = source; c.year = year; c.month = month; c.day = day; c.hour = hour; c.minute = minute; c.second = second; c.lastUpdateMs = millis(); snprintf(g_app_state.terminal.timeText, sizeof(g_app_state.terminal.timeText), "%02u:%02u", (unsigned int)hour, (unsigned int)minute); }
static void app_state_set_clock_invalid() { g_app_state.clock.valid = false; g_app_state.clock.lastUpdateMs = millis(); }
// Stage 9.1: raw environment channels (written by app_local_hw only).
static const AppLocalEnvRawState &app_state_local_env() { return g_app_state.localEnv; }

static void app_state_set_local_env_raw(
  bool ahtKnown,
  int16_t ahtTempCx10,
  uint16_t ahtHumX10,
  bool bmpKnown,
  int16_t bmpTempCx100,
  uint32_t pressurePa,
  bool ens160DeepSleepTest,
  AppTemperatureSource temperatureSource
) {
  AppLocalEnvRawState &e = g_app_state.localEnv;
  e.ahtKnown = ahtKnown;
  e.ahtTempCx10 = ahtTempCx10;
  e.ahtHumX10 = ahtHumX10;
  e.bmpKnown = bmpKnown;
  e.bmpTempCx100 = bmpTempCx100;
  e.pressurePa = pressurePa;
  e.ens160DeepSleepTest = ens160DeepSleepTest;
  e.temperatureSource = temperatureSource;
  e.lastUpdateMs = millis();
}

static void app_state_apply_scd41_sample(
  uint16_t co2Ppm,
  int16_t temperatureCx100,
  uint16_t humidityRhX100,
  uint32_t sampleMs = 0
) {
  if (sampleMs == 0U) sampleMs = millis();

  AppLocalEnvRawState &e = g_app_state.localEnv;
  e.scd41Known = true;
  e.scd41Co2Known = true;
  e.scd41TemperatureKnown = true;
  e.scd41HumidityKnown = true;
  e.scd41Co2Ppm = co2Ppm;
  e.scd41TempCx100 = temperatureCx100;
  e.scd41HumRhX100 = humidityRhX100;
  e.scd41LastSampleMs = sampleMs;
  e.lastUpdateMs = sampleMs;
}

static void app_state_invalidate_scd41() {
  AppLocalEnvRawState &e = g_app_state.localEnv;
  e.scd41Known = false;
  e.scd41Co2Known = false;
  e.scd41TemperatureKnown = false;
  e.scd41HumidityKnown = false;
  // Keep the last numeric values and timestamp for diagnostics.
  // Consumers must always check the Known flags before display/use.
}

// Stage 9: pure idle rule shared by brightness service and button wake (same rule as app_display_target_brightness()).
static bool app_state_display_is_idle(uint32_t inactiveMs) { const AppSettingsState &s = g_app_state.settings; if (!s.screensaverEnabled) return false; uint32_t sec = inactiveMs / 1000UL; if (s.offAfterSec > 0U && sec >= s.offAfterSec) return true; if (s.dimAfterSec > 0U && sec >= s.dimAfterSec) return true; return false; }

static bool app_state_rgb_equals(const AppRgbColor &a, const AppRgbColor &b) { return a.r == b.r && a.g == b.g && a.b == b.b; }
static uint8_t app_state_scale_channel(uint8_t value, uint8_t percent) { return (uint8_t)(((uint16_t)value * (uint16_t)percent) / 100U); }
static AppRgbColor app_state_scale_rgb(const AppRgbColor &color, uint8_t percent) { AppRgbColor scaled = { app_state_scale_channel(color.r, percent), app_state_scale_channel(color.g, percent), app_state_scale_channel(color.b, percent) }; return scaled; }
static AppRgbColor app_state_terminal_primary_color() { const AppSettingsState &settings = app_state_settings(); AppRgbColor color = { settings.fontR, settings.fontG, settings.fontB }; return color; }
static AppRgbColor app_state_terminal_secondary_color() { return app_state_scale_rgb(app_state_terminal_primary_color(), 45U); }
static AppRgbColor app_state_terminal_select_bg_color() { return app_state_scale_rgb(app_state_terminal_primary_color(), 18U); }
static AppRgbColor app_state_terminal_panel_color() { return app_state_terminal_secondary_color(); }
static AppRgbColor app_state_terminal_error_color() { return APP_TERMINAL_RGB_ERROR; }
static AppTerminalColorPreset app_state_terminal_color_preset() { AppRgbColor current = app_state_terminal_primary_color(); if (app_state_rgb_equals(current, APP_TERMINAL_RGB_GREEN)) return APP_TERMINAL_COLOR_GREEN; if (app_state_rgb_equals(current, APP_TERMINAL_RGB_AMBER)) return APP_TERMINAL_COLOR_AMBER; if (app_state_rgb_equals(current, APP_TERMINAL_RGB_BLUE)) return APP_TERMINAL_COLOR_BLUE; if (app_state_rgb_equals(current, APP_TERMINAL_RGB_WHITE)) return APP_TERMINAL_COLOR_WHITE; return APP_TERMINAL_COLOR_CUSTOM; }
static const char *app_state_terminal_color_label() { switch (app_state_terminal_color_preset()) { case APP_TERMINAL_COLOR_GREEN: return "GREEN"; case APP_TERMINAL_COLOR_AMBER: return "AMBER"; case APP_TERMINAL_COLOR_BLUE: return "BLUE"; case APP_TERMINAL_COLOR_WHITE: return "WHITE"; default: return "CUSTOM"; } }
static void app_state_set_terminal_primary_color(const AppRgbColor &color) { AppSettingsState &settings = app_state_settings_mutable(); if (settings.fontR == color.r && settings.fontG == color.g && settings.fontB == color.b) return; settings.fontR = color.r; settings.fontG = color.g; settings.fontB = color.b; app_state_mark_settings_dirty(); }
static void app_state_apply_terminal_color_preset(AppTerminalColorPreset preset) { switch (preset) { case APP_TERMINAL_COLOR_GREEN: app_state_set_terminal_primary_color(APP_TERMINAL_RGB_GREEN); break; case APP_TERMINAL_COLOR_AMBER: app_state_set_terminal_primary_color(APP_TERMINAL_RGB_AMBER); break; case APP_TERMINAL_COLOR_BLUE: app_state_set_terminal_primary_color(APP_TERMINAL_RGB_BLUE); break; case APP_TERMINAL_COLOR_WHITE: app_state_set_terminal_primary_color(APP_TERMINAL_RGB_WHITE); break; default: break; } }
static void app_state_apply_terminal_custom_primary(uint8_t r, uint8_t g, uint8_t b) { AppRgbColor color = { r, g, b }; app_state_set_terminal_primary_color(color); }
static AppTerminalColorPreset app_state_next_terminal_color_preset() { switch (app_state_terminal_color_preset()) { case APP_TERMINAL_COLOR_GREEN: return APP_TERMINAL_COLOR_AMBER; case APP_TERMINAL_COLOR_AMBER: return APP_TERMINAL_COLOR_BLUE; case APP_TERMINAL_COLOR_BLUE: return APP_TERMINAL_COLOR_WHITE; case APP_TERMINAL_COLOR_WHITE: return APP_TERMINAL_COLOR_GREEN; default: return APP_TERMINAL_COLOR_GREEN; } }

static void app_state_clear_light_statuses() {
  // Lamps/Doors owns only the remote wall lamp mode and alarm state.
  // DESK LAMP is owned locally by the Terminal.
  // TRIPOD status is owned by the Audio Server.
  g_app_state.lights.mainLightKnown = false;
  g_app_state.lights.mainLightOn = false;
  g_app_state.lights.alarmModeKnown = false;
  g_app_state.lights.alarmModeOn = false;
  g_app_state.lights.remoteLightMode = APP_WIRE_LAMP_MODE_UNKNOWN;
}

static void app_state_set_light_module_online(bool online) {
  g_app_state.lights.remoteOnline = online;

  // Only a real online/status event may refresh lastPacketMs.
  // Synthetic OFFLINE / NO SIGNAL handling must preserve LAST SEEN.
  if (online) {
    g_app_state.lights.lastPacketMs = millis();
  } else {
    app_state_clear_light_statuses();
  }
}

static void app_state_set_main_light_status(bool known, bool on) { g_app_state.lights.mainLightKnown=known; g_app_state.lights.mainLightOn=known?on:false; }
static void app_state_set_desk_lamp_status(bool known, bool on) { g_app_state.lights.deskLampKnown=known; g_app_state.lights.deskLampOn=known?on:false; g_app_state.lights.localDeskLampOn=known?on:false; }
static void app_state_set_tripod_light_status(bool known, bool on) { g_app_state.lights.tripodLightKnown=known; g_app_state.lights.tripodLightOn=known?on:false; }
static void app_state_set_alarm_mode_status(bool known, bool on) { g_app_state.lights.alarmModeKnown=known; g_app_state.lights.alarmModeOn=known?on:false; }
static void app_state_apply_light_status_packet(bool mainLightOn, bool deskLampOn, bool tripodLightOn, bool alarmModeOn, uint8_t rawLightMode = 0) { g_app_state.lights.remoteOnline=true; g_app_state.lights.lastPacketMs=millis(); g_app_state.lights.remoteLightMode=rawLightMode; app_state_set_main_light_status(true, mainLightOn); app_state_set_desk_lamp_status(true, deskLampOn); app_state_set_tripod_light_status(true, tripodLightOn); app_state_set_alarm_mode_status(true, alarmModeOn); }
static uint8_t app_state_light_command_id(AppLightCommandIntent command) { switch(command){ case APP_LIGHT_COMMAND_TOGGLE_MAIN:return APP_LIGHT_COMMAND_ID_TOGGLE_MAIN; case APP_LIGHT_COMMAND_TOGGLE_DESK:return APP_LIGHT_COMMAND_ID_TOGGLE_DESK; case APP_LIGHT_COMMAND_TOGGLE_TRIPOD:return APP_LIGHT_COMMAND_ID_TOGGLE_TRIPOD; case APP_LIGHT_COMMAND_TOGGLE_ALARM:return APP_LIGHT_COMMAND_ID_TOGGLE_ALARM; default:return APP_LIGHT_COMMAND_ID_NONE; } }
static const char *app_state_light_command_label(AppLightCommandIntent command) { switch(command){ case APP_LIGHT_COMMAND_TOGGLE_MAIN:return "TOGGLE MAIN"; case APP_LIGHT_COMMAND_TOGGLE_DESK:return "TOGGLE DESK"; case APP_LIGHT_COMMAND_TOGGLE_TRIPOD:return "TOGGLE TRIPOD"; case APP_LIGHT_COMMAND_TOGGLE_ALARM:return "TOGGLE ALARM"; default:return "NONE"; } }

static bool app_state_lamp_mode_known(uint8_t lampMode) { return lampMode == APP_WIRE_LAMP_MODE_WARM || lampMode == APP_WIRE_LAMP_MODE_ALARM || lampMode == APP_WIRE_LAMP_MODE_OFF; }
static void app_state_apply_wall_lamp_mode(uint8_t lampMode, uint32_t packetMs = 0) { uint32_t nowMs = millis(); if(packetMs == 0) packetMs = nowMs; g_app_state.lights.remoteLightMode = lampMode; g_app_state.lights.remoteOnline = app_state_lamp_mode_known(lampMode); g_app_state.lights.lastPacketMs = packetMs; if(lampMode == APP_WIRE_LAMP_MODE_WARM){ app_state_set_main_light_status(true,true); app_state_set_alarm_mode_status(true,false); } else if(lampMode == APP_WIRE_LAMP_MODE_ALARM){ app_state_set_main_light_status(true,false); app_state_set_alarm_mode_status(true,true); } else if(lampMode == APP_WIRE_LAMP_MODE_OFF){ app_state_set_main_light_status(true,false); app_state_set_alarm_mode_status(true,false); } else { app_state_set_main_light_status(false,false); app_state_set_alarm_mode_status(false,false); } }

static uint8_t app_state_sanitize_radio_volume(uint8_t volume) { return (volume > 100U) ? 100U : volume; }
static const AppRadioState &app_state_radio() { return g_app_state.radio; }
static AppRadioState &app_state_radio_mutable() { return g_app_state.radio; }
static bool app_state_radio_is_fault() { return !g_app_state.radio.known || !g_app_state.radio.online || g_app_state.radio.radioState == APP_RADIO_STATE_ERROR || g_app_state.radio.radioState == APP_RADIO_STATE_NO_SIGNAL || g_app_state.radio.radioState == APP_RADIO_STATE_UNKNOWN; }
static const char *app_state_radio_state_label(AppRadioRuntimeState state) { switch(state){ case APP_RADIO_STATE_STOPPED:return "STOPPED"; case APP_RADIO_STATE_PLAYING:return "PLAYING"; case APP_RADIO_STATE_ERROR:return "ERROR"; case APP_RADIO_STATE_NO_SIGNAL:return "NO SIGNAL"; default:return "UNKNOWN"; } }
static const char *app_state_radio_command_label(AppRadioCommandIntent command) { switch(command){ case APP_RADIO_COMMAND_PREV:return "PREV"; case APP_RADIO_COMMAND_PLAY:return "PLAY"; case APP_RADIO_COMMAND_STOP:return "STOP"; case APP_RADIO_COMMAND_NEXT:return "NEXT"; case APP_RADIO_COMMAND_SET_SFX_VOLUME:return "SET SFX VOL"; default:return "NONE"; } }

static void app_state_format_radio_track_from_index(uint8_t trackIndex) { g_app_state.radio.trackIndex = trackIndex; if(trackIndex > 0U) snprintf(g_app_state.radio.trackName, sizeof(g_app_state.radio.trackName), "TRACK %02u", (unsigned int)trackIndex); else snprintf(g_app_state.radio.trackName, sizeof(g_app_state.radio.trackName), "%s", "NONE"); }

static void app_state_clear_confirmed_sfx_telemetry() {
  for (uint8_t i = 0; i < APP_REMOTE_SFX_SLOT_COUNT; ++i) {
    g_app_state.remoteTelemetry.confirmedSfxVolume[i] = 0U;
  }
  g_app_state.remoteTelemetry.lastSfxTelemetryMs = 0U;
}

static void app_state_clear_lamps_doors_power_telemetry() {
  AppRemoteIna219Telemetry &power =
    g_app_state.remoteTelemetry.lampsDoorsPower;

  // Preserve lastPacketMs as the timestamp of the last real RX packet.
  // Only telemetry validity and displayed values are cleared.
  power.known = false;
  power.batteryKnown = false;
  power.batteryPercent = 255U;
  power.busVoltageMv = 0U;
  power.currentMa = 0;
  power.flags = 0U;
}

static void app_state_clear_audio_server_power_telemetry() {
  g_app_state.remoteTelemetry.audioServerPower.known = false;
  g_app_state.remoteTelemetry.audioServerPower.batteryKnown = false;
  g_app_state.remoteTelemetry.audioServerPower.batteryPercent = 255U;
  g_app_state.remoteTelemetry.audioServerPower.busVoltageMv = 0U;
  g_app_state.remoteTelemetry.audioServerPower.currentMa = 0;
  g_app_state.remoteTelemetry.audioServerPower.flags = 0U;
  g_app_state.remoteTelemetry.audioServerPower.lastPacketMs = 0U;

  g_app_state.remoteTelemetry.radioBusVoltageMv = 0U;
  g_app_state.remoteTelemetry.radioCurrentMa = 0;
  g_app_state.remoteTelemetry.lastRadioTelemetryMs = 0U;
}

static void app_state_clear_radio_statuses() {
  g_app_state.radio.known = false;
  g_app_state.radio.playing = false;
  g_app_state.radio.radioState = APP_RADIO_STATE_UNKNOWN;
  g_app_state.radio.radioVolume = 65;
  g_app_state.radio.trackIndex = 0;
  g_app_state.radio.sfxActive = false;

  app_state_clear_confirmed_sfx_telemetry();
  app_state_clear_audio_server_power_telemetry();

  snprintf(g_app_state.radio.trackName, sizeof(g_app_state.radio.trackName), "%s", "NONE");
  snprintf(g_app_state.radio.stationName, sizeof(g_app_state.radio.stationName), "%s", "RADIO OFFLINE");
}

static void app_state_set_radio_module_online(bool online) {
  g_app_state.radio.online = online;

  // Preserve the timestamp of the last real Audio Server packet when offline.
  if (online) {
    g_app_state.radio.lastPacketMs = millis();
  } else {
    app_state_clear_radio_statuses();
  }
}

static void app_state_set_radio_status(bool known, AppRadioRuntimeState state, uint8_t volume=65, const char *trackName=nullptr, const char *stationName=nullptr) { AppRadioRuntimeState previousState=g_app_state.radio.radioState; g_app_state.radio.known=known; g_app_state.radio.radioState=known?state:APP_RADIO_STATE_UNKNOWN; g_app_state.radio.playing=known&&state==APP_RADIO_STATE_PLAYING; g_app_state.radio.radioVolume=known?app_state_sanitize_radio_volume(volume):65; if(trackName!=nullptr) snprintf(g_app_state.radio.trackName,sizeof(g_app_state.radio.trackName),"%s",trackName); else if(!known||state==APP_RADIO_STATE_STOPPED) snprintf(g_app_state.radio.trackName,sizeof(g_app_state.radio.trackName),"%s","NONE"); if(stationName!=nullptr) snprintf(g_app_state.radio.stationName,sizeof(g_app_state.radio.stationName),"%s",stationName); if(previousState!=g_app_state.radio.radioState) g_app_state.radio.lastChangeMs=millis(); }
static void app_state_apply_radio_status_packet(AppRadioRuntimeState state, uint8_t volume, const char *trackName=nullptr, const char *stationName=nullptr) { g_app_state.radio.online=true; g_app_state.radio.lastPacketMs=millis(); app_state_set_radio_status(true,state,volume,trackName,stationName); }
static void app_state_apply_radio_fault_packet(AppRadioRuntimeState faultState=APP_RADIO_STATE_ERROR) { g_app_state.radio.online=true; g_app_state.radio.lastPacketMs=millis(); if(faultState!=APP_RADIO_STATE_NO_SIGNAL) faultState=APP_RADIO_STATE_ERROR; app_state_set_radio_status(true,faultState,g_app_state.radio.radioVolume,nullptr,nullptr); }

static void app_state_apply_radio_no_signal() {
  g_app_state.radio.online = false;

  // Do not modify radio.lastPacketMs here.
  // It must remain the time of the last real RadioStatusMsg.
  app_state_clear_confirmed_sfx_telemetry();
  app_state_clear_audio_server_power_telemetry();

  app_state_set_radio_status(
    true,
    APP_RADIO_STATE_NO_SIGNAL,
    g_app_state.radio.radioVolume,
    nullptr,
    "RADIO OFFLINE"
  );
}

static uint8_t app_state_radio_command_id(AppRadioCommandIntent command) { switch(command){ case APP_RADIO_COMMAND_PREV:return APP_RADIO_COMMAND_ID_PREV; case APP_RADIO_COMMAND_PLAY:return APP_RADIO_COMMAND_ID_PLAY; case APP_RADIO_COMMAND_STOP:return APP_RADIO_COMMAND_ID_STOP; case APP_RADIO_COMMAND_NEXT:return APP_RADIO_COMMAND_ID_NEXT; case APP_RADIO_COMMAND_SET_SFX_VOLUME:return APP_RADIO_COMMAND_ID_SET_SFX_VOLUME; default:return APP_RADIO_COMMAND_ID_NONE; } }

static AppRadioRuntimeState app_state_wire_radio_state_to_app(uint8_t radioState) { switch(radioState){ case APP_WIRE_RADIO_STATE_STOPPED:return APP_RADIO_STATE_STOPPED; case APP_WIRE_RADIO_STATE_PLAYING:return APP_RADIO_STATE_PLAYING; case APP_WIRE_RADIO_STATE_ERROR:return APP_RADIO_STATE_ERROR; case APP_WIRE_RADIO_STATE_NO_SIGNAL:return APP_RADIO_STATE_NO_SIGNAL; default:return APP_RADIO_STATE_UNKNOWN; } }

static uint8_t app_state_sanitize_door_progress(uint8_t progressPercent) { return (progressPercent > 100U) ? 100U : progressPercent; }
static const AppDoorState &app_state_door() { return g_app_state.door; }
static AppDoorState &app_state_door_mutable() { return g_app_state.door; }
static bool app_state_door_is_fault() { return !g_app_state.door.known || !g_app_state.door.online || g_app_state.door.doorState == APP_DOOR_STATE_ERROR || g_app_state.door.doorState == APP_DOOR_STATE_NO_SIGNAL || g_app_state.door.doorState == APP_DOOR_STATE_UNKNOWN; }
static const char *app_state_door_state_label(AppDoorRuntimeState state) { switch(state){ case APP_DOOR_STATE_CLOSED:return "CLOSED"; case APP_DOOR_STATE_OPENING:return "OPENING"; case APP_DOOR_STATE_OPEN:return "OPEN"; case APP_DOOR_STATE_CLOSING:return "CLOSING"; case APP_DOOR_STATE_STOPPED:return "STOPPED"; case APP_DOOR_STATE_ERROR:return "ERROR"; case APP_DOOR_STATE_NO_SIGNAL:return "NO SIGNAL"; default:return "UNKNOWN"; } }
static const char *app_state_door_command_label(AppDoorCommandIntent command) { switch(command){ case APP_DOOR_COMMAND_OPEN:return "OPEN"; case APP_DOOR_COMMAND_CLOSE:return "CLOSE"; case APP_DOOR_COMMAND_STOP:return "STOP"; default:return "NONE"; } }
static void app_state_clear_door_statuses() { g_app_state.door.known=false; g_app_state.door.doorState=APP_DOOR_STATE_UNKNOWN; g_app_state.door.progressPercent=0; g_app_state.door.pressurePsi=0; }

static void app_state_set_door_module_online(bool online) {
  g_app_state.door.online = online;

  // Only a real online/status event may refresh lastPacketMs.
  if (online) {
    g_app_state.door.lastPacketMs = millis();
  } else {
    app_state_clear_door_statuses();
  }
}

static void app_state_set_door_status(bool known, AppDoorRuntimeState state, uint8_t progressPercent=0, uint16_t pressurePsi=0) { AppDoorRuntimeState previousState=g_app_state.door.doorState; g_app_state.door.known=known; g_app_state.door.doorState=known?state:APP_DOOR_STATE_UNKNOWN; g_app_state.door.progressPercent=known?app_state_sanitize_door_progress(progressPercent):0; g_app_state.door.pressurePsi=known?pressurePsi:0; if(previousState!=g_app_state.door.doorState) g_app_state.door.lastChangeMs=millis(); }
static void app_state_apply_door_status_packet(AppDoorRuntimeState state, uint8_t progressPercent, uint16_t pressurePsi) { g_app_state.door.online=true; g_app_state.door.lastPacketMs=millis(); app_state_set_door_status(true,state,progressPercent,pressurePsi); }
static void app_state_apply_door_fault_packet(AppDoorRuntimeState faultState=APP_DOOR_STATE_ERROR) { g_app_state.door.online=true; g_app_state.door.lastPacketMs=millis(); if(faultState!=APP_DOOR_STATE_NO_SIGNAL) faultState=APP_DOOR_STATE_ERROR; app_state_set_door_status(true,faultState,0,0); }

static void app_state_apply_door_no_signal() {
  g_app_state.door.online = false;

  // Do not modify door.lastPacketMs here.
  // It must remain the time of the last real LampsDoorsStatusMsg.
  app_state_set_door_status(
    true,
    APP_DOOR_STATE_NO_SIGNAL,
    0,
    0
  );
}

static uint8_t app_state_door_command_id(AppDoorCommandIntent command) { switch(command){ case APP_DOOR_COMMAND_OPEN:return APP_DOOR_COMMAND_ID_OPEN; case APP_DOOR_COMMAND_CLOSE:return APP_DOOR_COMMAND_ID_CLOSE; case APP_DOOR_COMMAND_STOP:return APP_DOOR_COMMAND_ID_STOP; default:return APP_DOOR_COMMAND_ID_NONE; } }
static AppDoorRuntimeState app_state_wire_door_state_to_app(uint8_t doorState) { switch(doorState){ case APP_WIRE_DOOR_STATE_CLOSED:return APP_DOOR_STATE_CLOSED; case APP_WIRE_DOOR_STATE_OPENING:return APP_DOOR_STATE_OPENING; case APP_WIRE_DOOR_STATE_OPEN:return APP_DOOR_STATE_OPEN; case APP_WIRE_DOOR_STATE_CLOSING:return APP_DOOR_STATE_CLOSING; case APP_WIRE_DOOR_STATE_STOPPED:return APP_DOOR_STATE_STOPPED; case APP_WIRE_DOOR_STATE_ERROR:return APP_DOOR_STATE_ERROR; default:return APP_DOOR_STATE_UNKNOWN; } }
static void app_state_apply_door_wire_state(uint8_t wireDoorState, uint32_t packetMs = 0) { uint32_t nowMs=millis(); if(packetMs==0) packetMs=nowMs; AppDoorRuntimeState mappedState=app_state_wire_door_state_to_app(wireDoorState); g_app_state.door.online=mappedState!=APP_DOOR_STATE_UNKNOWN; g_app_state.door.lastPacketMs=packetMs; app_state_set_door_status(mappedState!=APP_DOOR_STATE_UNKNOWN,mappedState,g_app_state.door.progressPercent,g_app_state.door.pressurePsi); }

static void app_state_apply_remote_power_raw(AppRemoteIna219Telemetry &target, bool known, bool batteryKnown, uint8_t batteryPercent, uint16_t busVoltageMv, int16_t currentMa, uint8_t flags, uint32_t packetMs = 0) { if(packetMs==0) packetMs=millis(); target.known=known; target.batteryKnown=batteryKnown; target.batteryPercent=batteryPercent; target.busVoltageMv=busVoltageMv; target.currentMa=currentMa; target.flags=flags; target.lastPacketMs=packetMs; }
static void app_state_apply_audio_server_power_raw(bool known, bool batteryKnown, uint8_t batteryPercent, uint16_t busVoltageMv, int16_t currentMa, uint8_t flags, uint32_t packetMs = 0) { app_state_apply_remote_power_raw(g_app_state.remoteTelemetry.audioServerPower,known,batteryKnown,batteryPercent,busVoltageMv,currentMa,flags,packetMs); g_app_state.remoteTelemetry.radioBusVoltageMv=busVoltageMv; g_app_state.remoteTelemetry.radioCurrentMa=currentMa; g_app_state.remoteTelemetry.lastRadioTelemetryMs=packetMs==0?millis():packetMs; }
static void app_state_apply_lamps_doors_power_raw(bool known, bool batteryKnown, uint8_t batteryPercent, uint16_t busVoltageMv, int16_t currentMa, uint8_t flags, uint32_t packetMs = 0) { app_state_apply_remote_power_raw(g_app_state.remoteTelemetry.lampsDoorsPower,known,batteryKnown,batteryPercent,busVoltageMv,currentMa,flags,packetMs); }

static void app_state_apply_confirmed_sfx_volumes(const uint8_t *sfxVolume, uint8_t count, uint32_t packetMs = 0) { if(packetMs==0) packetMs=millis(); if(sfxVolume==nullptr) return; if(count>APP_REMOTE_SFX_SLOT_COUNT) count=APP_REMOTE_SFX_SLOT_COUNT; for(uint8_t i=0;i<count;++i) g_app_state.remoteTelemetry.confirmedSfxVolume[i]=sfxVolume[i]>100U?100U:sfxVolume[i]; g_app_state.remoteTelemetry.lastSfxTelemetryMs=packetMs; }

static void app_state_apply_lamps_doors_status_decoded(
  bool known,
  uint8_t lampMode,
  uint8_t doorState,
  bool inaKnown,
  bool batteryKnown,
  uint8_t batteryPercent,
  uint16_t busVoltageMv,
  int16_t currentMa,
  uint8_t flags,
  uint32_t packetMs = 0
) {
  if (known) {
    if (packetMs == 0U) packetMs = millis();

    app_state_apply_wall_lamp_mode(lampMode, packetMs);
    app_state_apply_door_wire_state(doorState, packetMs);

    app_state_apply_lamps_doors_power_raw(
      inaKnown,
      batteryKnown,
      batteryPercent,
      busVoltageMv,
      currentMa,
      flags,
      packetMs
    );
  } else {
    app_state_set_light_module_online(false);
    app_state_apply_door_no_signal();
    app_state_clear_lamps_doors_power_telemetry();
  }
}

static void app_state_apply_radio_status_decoded(
  bool known,
  uint8_t radioState,
  bool playing,
  bool sfxActive,
  bool tripodLightKnown,
  bool tripodLightOn,
  uint8_t radioVolume,
  uint8_t trackIndex,
  const uint8_t *sfxVolume,
  bool inaKnown,
  bool batteryKnown,
  uint8_t batteryPercent,
  uint16_t busVoltageMv,
  int16_t currentMa,
  uint8_t flags,
  uint32_t packetMs = 0
) {
  if (packetMs == 0) packetMs = millis();

  AppRadioRuntimeState mappedState = app_state_wire_radio_state_to_app(radioState);

  g_app_state.radio.online = known;
  g_app_state.radio.known = known;
  g_app_state.radio.radioState = known ? mappedState : APP_RADIO_STATE_UNKNOWN;
  g_app_state.radio.playing = known ? playing : false;
  g_app_state.radio.sfxActive = known ? sfxActive : false;
  g_app_state.radio.radioVolume = known ? app_state_sanitize_radio_volume(radioVolume) : 65;
  g_app_state.radio.lastPacketMs = packetMs;
  g_app_state.radio.lastChangeMs = millis();

  if (known) {
    app_state_format_radio_track_from_index(trackIndex);
  } else {
    app_state_format_radio_track_from_index(0);
  }

  snprintf(
    g_app_state.radio.stationName,
    sizeof(g_app_state.radio.stationName),
    "%s",
    known ? "AUDIO SERVER" : "RADIO OFFLINE"
  );

  app_state_set_tripod_light_status(tripodLightKnown, tripodLightOn);

  if (known && sfxVolume != nullptr) {
    app_state_apply_confirmed_sfx_volumes(sfxVolume, APP_REMOTE_SFX_SLOT_COUNT, packetMs);
  } else {
    app_state_clear_confirmed_sfx_telemetry();
  }

  if (known && inaKnown) {
    app_state_apply_audio_server_power_raw(
      inaKnown,
      batteryKnown,
      batteryPercent,
      busVoltageMv,
      currentMa,
      flags,
      packetMs
    );
  } else {
    app_state_clear_audio_server_power_telemetry();
  }
}

static const AppLocalTelemetryState &app_state_local_telemetry() {
  return g_app_state.localTelemetry;
}

static AppLocalTelemetryState &app_state_local_telemetry_mutable() {
  return g_app_state.localTelemetry;
}

static const char *app_state_local_telemetry_state_label(AppLocalTelemetryRuntimeState state) {
  switch (state) {
    case APP_LOCAL_TELEMETRY_STATE_NOMINAL:
      return "NOMINAL";
    case APP_LOCAL_TELEMETRY_STATE_WARMUP:
      return "WARMUP";
    case APP_LOCAL_TELEMETRY_STATE_WARNING_CO2:
      return "WARNING CO2";
    case APP_LOCAL_TELEMETRY_STATE_WARNING_TVOC:
      return "WARNING TVOC";
    case APP_LOCAL_TELEMETRY_STATE_DANGER_TOXIC:
      return "DANGER TOXIC";
    case APP_LOCAL_TELEMETRY_STATE_DANGER_CRITICAL:
      return "DANGER CRITICAL";
    case APP_LOCAL_TELEMETRY_STATE_NO_SIGNAL:
      return "NO SIGNAL";
    case APP_LOCAL_TELEMETRY_STATE_UNKNOWN:
    default:
      return "UNKNOWN";
  }
}

static AppLocalTelemetryRuntimeState app_state_derive_local_telemetry_state(
  bool known,
  bool online,
  bool warmingUp,
  bool eco2Known,
  uint16_t eco2Ppm,
  bool tvocKnown,
  uint16_t tvocPpb
) {
  // ENS160 eCO2 remains stored for calibration/diagnostics only.
  // Direct CO2 warnings are derived from SCD41 below.
  (void)eco2Known;
  (void)eco2Ppm;

  if (!online || !known) {
    return APP_LOCAL_TELEMETRY_STATE_NO_SIGNAL;
  }

  // Preserve the existing startup behavior exactly as requested.
  if (warmingUp) {
    return APP_LOCAL_TELEMETRY_STATE_WARMUP;
  }

  const AppLocalEnvRawState &env = g_app_state.localEnv;
  const uint32_t now = millis();
  const bool trueCo2Fresh =
    env.scd41Known &&
    env.scd41Co2Known &&
    env.scd41LastSampleMs != 0U &&
    (now - env.scd41LastSampleMs) < 15000UL;

  // Preserve the existing TVOC-first priority.
  if (tvocKnown && tvocPpb >= APP_LOCAL_TELEMETRY_TVOC_DANGER_PPB) {
    return APP_LOCAL_TELEMETRY_STATE_DANGER_TOXIC;
  }

  if (trueCo2Fresh &&
      env.scd41Co2Ppm >= APP_LOCAL_TELEMETRY_CO2_DANGER_PPM) {
    return APP_LOCAL_TELEMETRY_STATE_DANGER_CRITICAL;
  }

  if (tvocKnown && tvocPpb >= APP_LOCAL_TELEMETRY_TVOC_WARNING_PPB) {
    return APP_LOCAL_TELEMETRY_STATE_WARNING_TVOC;
  }

  if (trueCo2Fresh &&
      env.scd41Co2Ppm >= APP_LOCAL_TELEMETRY_CO2_WARNING_PPM) {
    return APP_LOCAL_TELEMETRY_STATE_WARNING_CO2;
  }

  return APP_LOCAL_TELEMETRY_STATE_NOMINAL;
}


static void app_state_clear_local_telemetry() {
  AppLocalTelemetryState &lt = g_app_state.localTelemetry;

  lt.online = false;
  lt.known = false;
  lt.warmingUp = false;

  lt.temperatureKnown = false;
  lt.humidityKnown = false;
  lt.eco2Known = false;
  lt.tvocKnown = false;
  lt.aqiKnown = false;

  lt.temperatureCx10 = 0;
  lt.humidityRhX10 = 0;
  lt.eco2Ppm = 0;
  lt.tvocPpb = 0;
  lt.ens160Aqi = APP_LOCAL_TELEMETRY_AQI_UNKNOWN;

  lt.state = APP_LOCAL_TELEMETRY_STATE_NO_SIGNAL;
  lt.lastSampleMs = 0;
  lt.lastChangeMs = millis();
}

static void app_state_set_local_telemetry_online(bool online) {
  AppLocalTelemetryState &lt = g_app_state.localTelemetry;

  lt.online = online;

  if (!online) {
    app_state_clear_local_telemetry();
    return;
  }

  lt.lastSampleMs = millis();
}

static void app_state_apply_local_telemetry_sample(
  bool temperatureKnown,
  int16_t temperatureCx10,
  bool humidityKnown,
  uint16_t humidityRhX10,
  bool eco2Known,
  uint16_t eco2Ppm,
  bool tvocKnown,
  uint16_t tvocPpb,
  bool aqiKnown,
  uint8_t ens160Aqi,
  bool warmingUp,
  uint32_t sampleMs = 0
) {
  if (sampleMs == 0) sampleMs = millis();

  AppLocalTelemetryState &lt = g_app_state.localTelemetry;
  AppLocalTelemetryRuntimeState previousState = lt.state;

  lt.online = true;
  lt.known = temperatureKnown || humidityKnown || eco2Known || tvocKnown || aqiKnown;
  lt.warmingUp = warmingUp;

  lt.temperatureKnown = temperatureKnown;
  lt.humidityKnown = humidityKnown;
  lt.eco2Known = eco2Known;
  lt.tvocKnown = tvocKnown;
  lt.aqiKnown = aqiKnown;

  lt.temperatureCx10 = temperatureKnown ? temperatureCx10 : 0;
  lt.humidityRhX10 = humidityKnown ? humidityRhX10 : 0;
  lt.eco2Ppm = eco2Known ? eco2Ppm : 0;
  lt.tvocPpb = tvocKnown ? tvocPpb : 0;
  lt.ens160Aqi = aqiKnown ? ens160Aqi : APP_LOCAL_TELEMETRY_AQI_UNKNOWN;

  lt.state = app_state_derive_local_telemetry_state(
    lt.known,
    lt.online,
    lt.warmingUp,
    lt.eco2Known,
    lt.eco2Ppm,
    lt.tvocKnown,
    lt.tvocPpb
  );

  lt.lastSampleMs = sampleMs;

  if (previousState != lt.state) {
    lt.lastChangeMs = millis();
  }
}

static void app_state_apply_local_telemetry_no_signal() {
  app_state_clear_local_telemetry();
}

static void app_state_set_command(uint8_t targetModule, uint8_t commandId, const uint8_t *payload=nullptr, uint8_t payloadSize=0) { g_app_state.command.pending=commandId!=0U; g_app_state.command.targetModule=targetModule; g_app_state.command.commandId=commandId; if(payloadSize>sizeof(g_app_state.command.payload)) payloadSize=sizeof(g_app_state.command.payload); g_app_state.command.payloadSize=payloadSize; memset(g_app_state.command.payload,0,sizeof(g_app_state.command.payload)); if(payload!=nullptr&&payloadSize>0U) memcpy(g_app_state.command.payload,payload,payloadSize); g_app_state.command.createdMs=millis(); }
static void app_state_clear_command() { g_app_state.command.pending=false; g_app_state.command.targetModule=APP_COMMAND_TARGET_NONE; g_app_state.command.commandId=0; g_app_state.command.payloadSize=0; memset(g_app_state.command.payload,0,sizeof(g_app_state.command.payload)); g_app_state.command.createdMs=0; }

static void app_state_request_light_command(AppLightCommandIntent command) {
  uint8_t payload[1] = { 0U };
  uint8_t commandId = APP_LIGHT_COMMAND_ID_NONE;

  switch (command) {
    case APP_LIGHT_COMMAND_TOGGLE_MAIN:
      commandId = APP_LIGHT_COMMAND_ID_INTENT;
      payload[0] = APP_LIGHT_INTENT_MAIN_PRESS;
      break;

    case APP_LIGHT_COMMAND_TOGGLE_ALARM:
      commandId = APP_LIGHT_COMMAND_ID_INTENT;
      payload[0] = APP_LIGHT_INTENT_ALARM_PRESS;
      break;

    case APP_LIGHT_COMMAND_TOGGLE_DESK:
      // DESK LAMP is local to Terminal and is not controlled by ESP-NOW v2.
      // Stage 9: create a local command intent; app_local_hw executes it and reports the confirmed status.
      g_app_state.lights.pendingCommand = APP_LIGHT_COMMAND_NONE;
      g_app_state.lights.lastCommandMs = 0;
      g_app_state.localDevices.deskLampTogglePending = true;
      g_app_state.localDevices.lastCommandMs = millis();
      return;

    case APP_LIGHT_COMMAND_TOGGLE_TRIPOD:
      // TRIPOD is owned by Radio/Audio Server and must not be routed to ROBCO_TARGET_LIGHTS.
      // Add a dedicated Radio/Audio intent later when Radio v2 control is implemented.
      g_app_state.lights.pendingCommand = APP_LIGHT_COMMAND_NONE;
      g_app_state.lights.lastCommandMs = 0;
      return;

    default:
      g_app_state.lights.pendingCommand = APP_LIGHT_COMMAND_NONE;
      g_app_state.lights.lastCommandMs = 0;
      return;
  }

  g_app_state.lights.pendingCommand = command;
  g_app_state.lights.lastCommandMs = millis();
  app_state_set_command(APP_COMMAND_TARGET_LIGHTS, commandId, payload, sizeof(payload));
}
static void app_state_clear_light_command_intent() { g_app_state.lights.pendingCommand=APP_LIGHT_COMMAND_NONE; g_app_state.lights.lastCommandMs=0; if(g_app_state.command.targetModule==APP_COMMAND_TARGET_LIGHTS) app_state_clear_command(); }

static void app_state_request_door_command(AppDoorCommandIntent command) {
  if (command == APP_DOOR_COMMAND_NONE) {
    g_app_state.door.pendingCommand = APP_DOOR_COMMAND_NONE;
    g_app_state.door.lastCommandMs = 0;
    return;
  }

  uint8_t payload[1] = { APP_DOOR_INTENT_BUTTON_PRESS };
  g_app_state.door.pendingCommand = command;
  g_app_state.door.lastCommandMs = millis();
  app_state_set_command(APP_COMMAND_TARGET_DOOR, APP_DOOR_COMMAND_ID_INTENT, payload, sizeof(payload));
}
static void app_state_clear_door_command_intent() { g_app_state.door.pendingCommand=APP_DOOR_COMMAND_NONE; g_app_state.door.lastCommandMs=0; if(g_app_state.command.targetModule==APP_COMMAND_TARGET_DOOR) app_state_clear_command(); }
static void app_state_request_radio_command(AppRadioCommandIntent command) { g_app_state.radio.pendingCommand=command; g_app_state.radio.lastCommandMs=millis(); app_state_set_command(APP_COMMAND_TARGET_RADIO,app_state_radio_command_id(command)); }
static void app_state_request_radio_sfx_volume_command(uint8_t slotIndex, uint8_t volumePercent) {
  if (slotIndex >= APP_REMOTE_SFX_SLOT_COUNT) return;
  if (volumePercent > 100U) volumePercent = 100U;

  uint8_t payload[2] = { slotIndex, volumePercent };
  g_app_state.radio.pendingCommand = APP_RADIO_COMMAND_SET_SFX_VOLUME;
  g_app_state.radio.lastCommandMs = millis();
  app_state_set_command(APP_COMMAND_TARGET_RADIO, APP_RADIO_COMMAND_ID_SET_SFX_VOLUME, payload, sizeof(payload));
}
static void app_state_clear_radio_command_intent() { g_app_state.radio.pendingCommand=APP_RADIO_COMMAND_NONE; g_app_state.radio.lastCommandMs=0; if(g_app_state.command.targetModule==APP_COMMAND_TARGET_RADIO) app_state_clear_command(); }

static void app_state_set_hardware_status(AppHardwareItemId itemId, AppHardwareStatus status, const char *detail=nullptr) { if((uint8_t)itemId>=APP_HARDWARE_ITEM_COUNT) return; g_app_state.hardware.items[(uint8_t)itemId].status=status; if(detail!=nullptr) g_app_state.hardware.items[(uint8_t)itemId].detail=detail; }
static AppHardwareStatus app_state_get_hardware_status(AppHardwareItemId itemId) { if((uint8_t)itemId>=APP_HARDWARE_ITEM_COUNT) return APP_HW_STATUS_FAIL; return g_app_state.hardware.items[(uint8_t)itemId].status; }
static bool app_state_hardware_ready() { for(uint8_t i=0;i<APP_HARDWARE_ITEM_COUNT;++i){ AppHardwareStatus status=g_app_state.hardware.items[i].status; if(status!=APP_HW_STATUS_OK&&status!=APP_HW_STATUS_SKIP) return false; } return true; }
static const char *app_state_hardware_status_label(AppHardwareStatus status) { switch(status){ case APP_HW_STATUS_OK:return "OK"; case APP_HW_STATUS_SKIP:return "SKIP"; case APP_HW_STATUS_FAIL:return "FAIL"; default:return "WAIT"; } }
static const char *app_state_hardware_item_label(AppHardwareItemId itemId) { if((uint8_t)itemId>=APP_HARDWARE_ITEM_COUNT) return "UNKNOWN SUBSYSTEM"; return APP_HARDWARE_ITEM_LABELS[(uint8_t)itemId]; }
static const char *app_state_screen_label(AppScreenId screenId) { switch(screenId){ case APP_SCREEN_BOOT_LOADING:return "BOOT LOADING"; case APP_SCREEN_BOOT_SPLASH:return "VAULT-TEC SPLASH"; case APP_SCREEN_MAIN_MENU:return "MAIN MENU"; case APP_SCREEN_MODE:return "MODE"; case APP_SCREEN_LIGHT_MODES:return "LIGHT MODES"; case APP_SCREEN_RADIO_CONTROL:return "RADIO CONTROL"; case APP_SCREEN_DOOR_CONTROL:return "DOOR CONTROL"; case APP_SCREEN_SERIAL_MONITORING:return "SERIAL MONITORING"; case APP_SCREEN_GLOBAL_STATUSES:return "GLOBAL STATUSES"; case APP_SCREEN_SETTINGS:return "SETTINGS"; default:return "UNKNOWN"; } }

#endif // APP_STATE_H
