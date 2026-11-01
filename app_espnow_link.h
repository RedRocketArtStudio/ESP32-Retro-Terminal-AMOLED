/*
  File: app_espnow_link.h
  Project: Fallout Central Terminal
  Layer: ESP-NOW Safe Link / RX Queue + Decoded Protocol Cache + app_state Apply + TX Command Sender
 Link Version: v0.8.9-stage6-5-watchdog-rx-age-fix1

 Status: Watchdog uses real decoded RX timestamps and preserves LAST SEEN semantics

  Ownership:
  - app_espnow_protocol.h owns wire constants and packed packet structs.
  - app_espnow_link.h owns ESP-NOW runtime, RX queue, parser/dispatcher, decoded cache, app_state apply bridge, TX command sender and watchdog.
  - Do not duplicate protocol struct/constant definitions here.
  - Keep #include "app_espnow_protocol.h" and use protocol definitions from that file.
  - Do not call LVGL from ESP-NOW callbacks.
  - ESP-NOW callbacks must not write app_state directly; callback side only queues raw packets.
  - app_state apply is intentionally loop-context only through app_espnow_link_update().

  Change Log:
    v0.8.9-stage6-5-watchdog-rx-age-fix1 - 2026-10-26
    - Watchdog now uses decoded lastPacketMs values written only by accepted real RX status packets.
    - Synthetic NO SIGNAL handling no longer refreshes module packet timestamps.
    - Lamps/Doors timeout now invalidates stale INA219 and battery telemetry.
    - Lamps/Doors timeout no longer clears Audio Server-owned TRIPOD status.
    - Disabling ESP-NOW now invalidates remote module state immediately.
    - Reduced module watchdog timeouts from 5000 ms to 3000 ms for 1000 ms status heartbeats.
    - Preserved packet layouts, protocol constants, TX command path and demo ownership rules.

    v0.8.8-stage-c-intent-tx-contract - 2026-06-26
    - Updated app_state/app_espnow_protocol static_assert contract for v0.3.1 intent protocol.
    - Added checks for ROBCO_CMD_LIGHT_INTENT, ROBCO_LIGHT_INTENT_MAIN_PRESS and ROBCO_LIGHT_INTENT_ALARM_PRESS.
    - Added checks for ROBCO_CMD_DOOR_INTENT and ROBCO_DOOR_INTENT_BUTTON_PRESS.
    - Marked old direct Light SET_LAMP_MODE assertion as obsolete for normal UI flow.
    - Verified TX builder already forwards app_state.command.payload[0]/[1] into CommandMsg.arg0/arg1.
    - Preserved TX sequence semantics from v0.8.7: seq increments only after local esp_now_send() accepts the packet.
    - No RX parser, packet layout, watchdog, app_state apply bridge, settings, demo mode or UI behavior changed.
  v0.8.7-stage-p2-1-link-hygiene - 2026-06-26
    - Changed TX command sequence semantics from pre-increment to post-accepted-send increment.
    - A failed local esp_now_send() acceptance no longer consumes a command sequence value.
    - Retries for the same pending command intent keep the same sequence value until esp_now_send() accepts the packet.
    - Documented incoming ROBCO_MSG_COMMAND handling as intentional no-execute behavior on the Central Terminal.
    - Added loop-context ownership comments for app_state apply path.
    - Preserved RX queue, parser, decoded cache, watchdog, status packet apply, packet layouts, settings, demo and UI behavior.

  v0.8.6-stage6-7d-protocol-static-asserts - 2026-06-23
    - Added compile-time static_assert cross-checks between app_state.h command/wire constants and app_espnow_protocol.h protocol constants.
    - Protects ESP-NOW command IDs, target IDs, SFX slot mapping, lamp mode values, door state values and radio state values from silent drift.
    - No packet layouts, parser logic, TX sender, watchdog, settings, demo mode, UI or hardware behavior changed.
  v0.8.5-stage6-7a-valid-flag-gate - 2026-06-23
    - Added protocol-level VALID flag gate for Lamps&Doors status packets.
    - Added protocol-level VALID flag gate for Radio/Audio Server status packets.
    - Packets with correct version/type/length but without ROBCO_STATUS_FLAG_VALID are rejected before app_state apply.
    - Preserved legacy 5-byte WireEventMsg handling, RX queue, TX command path, watchdog, Settings runtime toggle and all packet layouts.
  v0.8.4-stage6-5d-tx-command-log-fix1 - 2026-06-22
    - Added optional APP_ESPNOW_TX_COMMAND_LOG_ENABLED diagnostic flag.
    - TX command log prints target, commandId, arg0, arg1 and seq before esp_now_send().
    - Useful for verifying SFX volume command packets: commandId=6, arg0=slot, arg1=volume.
    - Preserved generic CommandMsg forwarding and all RX/TX/watchdog behavior.
  v0.8.3-stage6-5-watchdog-no-signal - 2026-06-22
    - Added loop-side ESP-NOW watchdog / NO SIGNAL service.
    - Watchdog marks Lamps&Doors and Radio subsystems stale when no packet arrives within timeout.
    - Watchdog respects demo flags so PRESENTATION and HYBRID demo-owned subsystems are not killed.
    - Watchdog is inactive when ESP-NOW runtime is disabled.
    - Preserved RX queue, parser, TX CommandMsg sender, Settings runtime toggle, and callback safety.
    - No LVGL calls and no callback-side app_state writes were added.
  v0.8.2-stage6-3-settings-runtime-toggle - 2026-06-22
    - Added app_espnow_link_set_enabled() runtime control API.
    - Added app_espnow_link_end() with esp_now_deinit().
    - Added app_espnow_link_is_enabled().
    - Added guard to app_espnow_link_update() so RX/TX/self-test processing is skipped when runtime is disabled.
    - Added repeat-begin protection to app_espnow_link_begin().
    - Preserved Stage 6 TX CommandMsg sender and Stage 5 RX/app_state apply bridge.
    - Preserved callback safety: callbacks do not write app_state and do not call LVGL.
  v0.8.1-stage6-tx-send-callback-fix1 - 2026-06-22
    - Fixed esp_now_register_send_cb() compilation on Arduino ESP32 core 3.3.x / ESP-IDF 5.x.
    - Added new send callback signature using const wifi_tx_info_t * for modern cores.
    - Kept legacy const uint8_t * send callback for older cores.
    - Added common app_espnow_link_record_send_result() helper.
    - Preserved TX statistics, broadcast peer setup, RX parser and app_state apply bridge.
    - Preserved rule: no app_state writes and no LVGL calls from ESP-NOW callbacks.
  v0.8.0-stage6-tx-command-sender - 2026-06-22
    - Added APP_ESPNOW_TX_ENABLED, APP_ESPNOW_TX_BROADCAST_ENABLED and APP_ESPNOW_TX_CLEAR_INTENT_ON_ACCEPT flags.
    - Added ESP-NOW broadcast peer setup.
    - Added CommandMsg builder from app_state.command.
    - Added app_espnow_tx_process_command_intent() called from loop context.
    - Added TX statistics and send callback diagnostics.
    - Preserved RX parser and app_state apply bridge from Stage 5B.
*/
#ifndef APP_ESPNOW_LINK_H
#define APP_ESPNOW_LINK_H

#include <Arduino.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_mac.h>
#include "app_state.h"
#include "app_espnow_protocol.h"

// -------------------------------------------------------------
// app_state.h / app_espnow_protocol.h compile-time contract
// -------------------------------------------------------------
// app_state.h intentionally duplicates selected wire-level constants
// to avoid depending on app_espnow_protocol.h directly. This integration
// layer includes both headers, so it is the safe place to verify that the
// duplicated values still match the ESP-NOW protocol contract.
static_assert(APP_COMMAND_TARGET_LIGHTS == ROBCO_TARGET_LIGHTS, "APP_COMMAND_TARGET_LIGHTS must match ROBCO_TARGET_LIGHTS");
static_assert(APP_COMMAND_TARGET_DOOR == ROBCO_TARGET_DOOR, "APP_COMMAND_TARGET_DOOR must match ROBCO_TARGET_DOOR");
static_assert(APP_COMMAND_TARGET_RADIO == ROBCO_TARGET_RADIO, "APP_COMMAND_TARGET_RADIO must match ROBCO_TARGET_RADIO");

static_assert(APP_LIGHT_COMMAND_ID_INTENT == ROBCO_CMD_LIGHT_INTENT, "APP_LIGHT_COMMAND_ID_INTENT must match ROBCO_CMD_LIGHT_INTENT");
static_assert(APP_LIGHT_INTENT_MAIN_PRESS == ROBCO_LIGHT_INTENT_MAIN_PRESS, "APP_LIGHT_INTENT_MAIN_PRESS must match ROBCO_LIGHT_INTENT_MAIN_PRESS");
static_assert(APP_LIGHT_INTENT_ALARM_PRESS == ROBCO_LIGHT_INTENT_ALARM_PRESS, "APP_LIGHT_INTENT_ALARM_PRESS must match ROBCO_LIGHT_INTENT_ALARM_PRESS");

static_assert(APP_DOOR_COMMAND_ID_OPEN == ROBCO_CMD_DOOR_OPEN, "APP_DOOR_COMMAND_ID_OPEN must match ROBCO_CMD_DOOR_OPEN");
static_assert(APP_DOOR_COMMAND_ID_CLOSE == ROBCO_CMD_DOOR_CLOSE, "APP_DOOR_COMMAND_ID_CLOSE must match ROBCO_CMD_DOOR_CLOSE");
static_assert(APP_DOOR_COMMAND_ID_STOP == ROBCO_CMD_DOOR_STOP, "APP_DOOR_COMMAND_ID_STOP must match ROBCO_CMD_DOOR_STOP");
static_assert(APP_DOOR_COMMAND_ID_INTENT == ROBCO_CMD_DOOR_INTENT, "APP_DOOR_COMMAND_ID_INTENT must match ROBCO_CMD_DOOR_INTENT");
static_assert(APP_DOOR_INTENT_BUTTON_PRESS == ROBCO_DOOR_INTENT_BUTTON_PRESS, "APP_DOOR_INTENT_BUTTON_PRESS must match ROBCO_DOOR_INTENT_BUTTON_PRESS");
static_assert(APP_RADIO_COMMAND_ID_PREV == ROBCO_CMD_RADIO_PREV, "APP_RADIO_COMMAND_ID_PREV must match ROBCO_CMD_RADIO_PREV");
static_assert(APP_RADIO_COMMAND_ID_PLAY == ROBCO_CMD_RADIO_PLAY, "APP_RADIO_COMMAND_ID_PLAY must match ROBCO_CMD_RADIO_PLAY");
static_assert(APP_RADIO_COMMAND_ID_STOP == ROBCO_CMD_RADIO_STOP, "APP_RADIO_COMMAND_ID_STOP must match ROBCO_CMD_RADIO_STOP");
static_assert(APP_RADIO_COMMAND_ID_NEXT == ROBCO_CMD_RADIO_NEXT, "APP_RADIO_COMMAND_ID_NEXT must match ROBCO_CMD_RADIO_NEXT");
static_assert(APP_RADIO_COMMAND_ID_SET_SFX_VOLUME == ROBCO_CMD_RADIO_SET_SFX_VOL, "APP_RADIO_COMMAND_ID_SET_SFX_VOLUME must match ROBCO_CMD_RADIO_SET_SFX_VOL");

static_assert(APP_REMOTE_SFX_SLOT_COUNT == ROBCO_SFX_SLOT_COUNT, "APP_REMOTE_SFX_SLOT_COUNT must match ROBCO_SFX_SLOT_COUNT");
static_assert(APP_REMOTE_SFX_SLOT_TRIPOD == ROBCO_SFX_SLOT_TRIPOD, "APP_REMOTE_SFX_SLOT_TRIPOD must match ROBCO_SFX_SLOT_TRIPOD");
static_assert(APP_REMOTE_SFX_SLOT_WALL_LAMP == ROBCO_SFX_SLOT_WALL_LAMP, "APP_REMOTE_SFX_SLOT_WALL_LAMP must match ROBCO_SFX_SLOT_WALL_LAMP");
static_assert(APP_REMOTE_SFX_SLOT_DOOR == ROBCO_SFX_SLOT_DOOR, "APP_REMOTE_SFX_SLOT_DOOR must match ROBCO_SFX_SLOT_DOOR");
static_assert(APP_REMOTE_SFX_SLOT_ALARM == ROBCO_SFX_SLOT_ALARM, "APP_REMOTE_SFX_SLOT_ALARM must match ROBCO_SFX_SLOT_ALARM");

static_assert(APP_WIRE_LAMP_MODE_WARM == ROBCO_LAMP_MODE_WARM, "APP_WIRE_LAMP_MODE_WARM must match ROBCO_LAMP_MODE_WARM");
static_assert(APP_WIRE_LAMP_MODE_ALARM == ROBCO_LAMP_MODE_ALARM, "APP_WIRE_LAMP_MODE_ALARM must match ROBCO_LAMP_MODE_ALARM");
static_assert(APP_WIRE_LAMP_MODE_OFF == ROBCO_LAMP_MODE_OFF, "APP_WIRE_LAMP_MODE_OFF must match ROBCO_LAMP_MODE_OFF");
static_assert(APP_WIRE_LAMP_MODE_UNKNOWN == ROBCO_LAMP_MODE_UNKNOWN, "APP_WIRE_LAMP_MODE_UNKNOWN must match ROBCO_LAMP_MODE_UNKNOWN");

static_assert(APP_WIRE_DOOR_STATE_UNKNOWN == ROBCO_DOOR_STATE_UNKNOWN, "APP_WIRE_DOOR_STATE_UNKNOWN must match ROBCO_DOOR_STATE_UNKNOWN");
static_assert(APP_WIRE_DOOR_STATE_CLOSED == ROBCO_DOOR_STATE_CLOSED, "APP_WIRE_DOOR_STATE_CLOSED must match ROBCO_DOOR_STATE_CLOSED");
static_assert(APP_WIRE_DOOR_STATE_OPENING == ROBCO_DOOR_STATE_OPENING, "APP_WIRE_DOOR_STATE_OPENING must match ROBCO_DOOR_STATE_OPENING");
static_assert(APP_WIRE_DOOR_STATE_OPEN == ROBCO_DOOR_STATE_OPEN, "APP_WIRE_DOOR_STATE_OPEN must match ROBCO_DOOR_STATE_OPEN");
static_assert(APP_WIRE_DOOR_STATE_CLOSING == ROBCO_DOOR_STATE_CLOSING, "APP_WIRE_DOOR_STATE_CLOSING must match ROBCO_DOOR_STATE_CLOSING");
static_assert(APP_WIRE_DOOR_STATE_STOPPED == ROBCO_DOOR_STATE_STOPPED, "APP_WIRE_DOOR_STATE_STOPPED must match ROBCO_DOOR_STATE_STOPPED");
static_assert(APP_WIRE_DOOR_STATE_ERROR == ROBCO_DOOR_STATE_ERROR, "APP_WIRE_DOOR_STATE_ERROR must match ROBCO_DOOR_STATE_ERROR");

static_assert(APP_WIRE_RADIO_STATE_UNKNOWN == ROBCO_RADIO_STATE_UNKNOWN, "APP_WIRE_RADIO_STATE_UNKNOWN must match ROBCO_RADIO_STATE_UNKNOWN");
static_assert(APP_WIRE_RADIO_STATE_STOPPED == ROBCO_RADIO_STATE_STOPPED, "APP_WIRE_RADIO_STATE_STOPPED must match ROBCO_RADIO_STATE_STOPPED");
static_assert(APP_WIRE_RADIO_STATE_PLAYING == ROBCO_RADIO_STATE_PLAYING, "APP_WIRE_RADIO_STATE_PLAYING must match ROBCO_RADIO_STATE_PLAYING");
static_assert(APP_WIRE_RADIO_STATE_ERROR == ROBCO_RADIO_STATE_ERROR, "APP_WIRE_RADIO_STATE_ERROR must match ROBCO_RADIO_STATE_ERROR");
static_assert(APP_WIRE_RADIO_STATE_NO_SIGNAL == ROBCO_RADIO_STATE_NO_SIGNAL, "APP_WIRE_RADIO_STATE_NO_SIGNAL must match ROBCO_RADIO_STATE_NO_SIGNAL");

#ifndef APP_ESPNOW_RUNTIME_ENABLED
#define APP_ESPNOW_RUNTIME_ENABLED 1
#endif

#ifndef APP_ESPNOW_APPLY_TO_APP_STATE
#define APP_ESPNOW_APPLY_TO_APP_STATE 1
#endif

#ifndef APP_ESPNOW_TX_ENABLED
#define APP_ESPNOW_TX_ENABLED 1
#endif

#ifndef APP_ESPNOW_TX_BROADCAST_ENABLED
#define APP_ESPNOW_TX_BROADCAST_ENABLED 1
#endif

#ifndef APP_ESPNOW_TX_CLEAR_INTENT_ON_ACCEPT
#define APP_ESPNOW_TX_CLEAR_INTENT_ON_ACCEPT 1
#endif

#ifndef APP_ESPNOW_TX_RETRY_INTERVAL_MS
#define APP_ESPNOW_TX_RETRY_INTERVAL_MS 300UL
#endif

#ifndef APP_ESPNOW_WIFI_SLEEP_DISABLED
#define APP_ESPNOW_WIFI_SLEEP_DISABLED 1
#endif

#ifndef APP_ESPNOW_SERIAL_DIAG_ENABLED
#define APP_ESPNOW_SERIAL_DIAG_ENABLED 0
#endif

#ifndef APP_ESPNOW_TX_COMMAND_LOG_ENABLED
#define APP_ESPNOW_TX_COMMAND_LOG_ENABLED 0
#endif

#ifndef APP_ESPNOW_SERIAL_DIAG_MS
#define APP_ESPNOW_SERIAL_DIAG_MS 3000UL
#endif

#ifndef APP_ESPNOW_SELF_TEST_ENABLED
#define APP_ESPNOW_SELF_TEST_ENABLED 0
#endif

#ifndef APP_ESPNOW_WATCHDOG_ENABLED
#define APP_ESPNOW_WATCHDOG_ENABLED 1
#endif

#ifndef APP_ESPNOW_LAMPS_DOORS_TIMEOUT_MS
#define APP_ESPNOW_LAMPS_DOORS_TIMEOUT_MS 3000UL
#endif

#ifndef APP_ESPNOW_RADIO_TIMEOUT_MS
#define APP_ESPNOW_RADIO_TIMEOUT_MS 3000UL
#endif

#ifndef APP_ESPNOW_WATCHDOG_CHECK_MS
#define APP_ESPNOW_WATCHDOG_CHECK_MS 500UL
#endif

#define APP_ESPNOW_RX_QUEUE_SIZE 8U
#define APP_ESPNOW_RX_MAX_LEN    32U
#define APP_ESPNOW_DIAG_LINE_LEN 256U

struct AppEspNowRxPacket {
  uint8_t mac[6];
  uint8_t len;
  uint8_t data[APP_ESPNOW_RX_MAX_LEN];
  uint32_t receivedMs;
};

struct AppEspNowRxStats {
  uint32_t received;
  uint32_t queued;
  uint32_t processed;
  uint32_t droppedOverflow;
  uint32_t droppedBadLength;
};

struct AppEspNowProtocolStats {
  uint32_t legacyEventAccepted;
  uint32_t lampsDoorsStatusAccepted;
  uint32_t radioStatusAccepted;
  uint32_t commandAccepted;
  uint32_t rejectedBadLength;
  uint32_t rejectedBadVersion;
  uint32_t rejectedBadType;
  uint32_t rejectedUnknown;
};

struct AppEspNowTxStats {
  uint32_t peerAddOk;
  uint32_t peerAddFailed;
  uint32_t sendAttempts;
  uint32_t sendAccepted;
  uint32_t sendFailed;
  uint32_t sendCompletedOk;
  uint32_t sendCompletedFail;
  uint32_t skippedNotReady;
  uint32_t unsupportedTarget;
};

struct AppEspNowIna219Decoded {
  bool known;
  bool batteryKnown;
  uint8_t batteryPercent;
  uint16_t busVoltageMv;
  int16_t currentMa;
  uint8_t flags;
  uint8_t seq;
  uint32_t lastPacketMs;
};

struct AppEspNowLampsDoorsDecoded {
  bool known;
  uint8_t lampMode;
  uint8_t doorState;
  AppEspNowIna219Decoded power;
  uint8_t seq;
  uint32_t lastPacketMs;
};

struct AppEspNowRadioDecoded {
  bool known;
  uint8_t radioState;
  bool playing;
  bool sfxActive;
  bool tripodLightKnown;
  bool tripodLightOn;
  uint8_t radioVolume;
  uint8_t trackIndex;
  uint8_t sfxVolume[ROBCO_SFX_SLOT_COUNT];
  AppEspNowIna219Decoded power;
  uint8_t seq;
  uint32_t lastPacketMs;
};

struct AppEspNowDecodedState {
  AppEspNowLampsDoorsDecoded lampsDoors;
  AppEspNowRadioDecoded radio;
  WireEventMsg lastLegacyEvent;
  bool hasLegacyEvent;
  uint32_t lastLegacyEventMs;
};

enum AppEspNowRuntimeStatus : uint8_t {
  APP_ESPNOW_RUNTIME_NOT_STARTED = 0,
  APP_ESPNOW_RUNTIME_DISABLED,
  APP_ESPNOW_RUNTIME_WIFI_READY,
  APP_ESPNOW_RUNTIME_READY,
  APP_ESPNOW_RUNTIME_INIT_FAILED,
  APP_ESPNOW_RUNTIME_CALLBACK_FAILED
};

static AppEspNowRxPacket g_app_espnow_rx_queue[APP_ESPNOW_RX_QUEUE_SIZE];
static volatile uint8_t g_app_espnow_rx_head = 0;
static volatile uint8_t g_app_espnow_rx_tail = 0;
static portMUX_TYPE g_app_espnow_rx_mux = portMUX_INITIALIZER_UNLOCKED;
static AppEspNowRxStats g_app_espnow_rx_stats = { 0, 0, 0, 0, 0 };
static AppEspNowProtocolStats g_app_espnow_protocol_stats = { 0, 0, 0, 0, 0, 0, 0, 0 };
static AppEspNowTxStats g_app_espnow_tx_stats = { 0, 0, 0, 0, 0, 0, 0, 0, 0 };
static AppEspNowDecodedState g_app_espnow_decoded = {};
static AppEspNowRuntimeStatus g_app_espnow_runtime_status = APP_ESPNOW_RUNTIME_NOT_STARTED;
static bool g_app_espnow_runtime_ready = false;
static uint32_t g_app_espnow_runtime_last_diag_ms = 0;
static bool g_app_espnow_self_test_done = false;
static bool g_app_espnow_broadcast_peer_ready = false;
static uint32_t g_app_espnow_last_tx_attempt_ms = 0;
static uint8_t g_app_espnow_tx_seq = 0;
static const uint8_t APP_ESPNOW_BROADCAST_MAC[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

static uint32_t g_app_espnow_watchdog_last_check_ms = 0;
static bool g_app_espnow_watchdog_lamps_doors_no_signal = false;
static bool g_app_espnow_watchdog_radio_no_signal = false;

static uint8_t app_espnow_rx_next_index(uint8_t index) {
  return (uint8_t)((index + 1U) % APP_ESPNOW_RX_QUEUE_SIZE);
}

static bool app_espnow_rx_queue_empty() {
  bool empty;
  portENTER_CRITICAL(&g_app_espnow_rx_mux);
  empty = (g_app_espnow_rx_head == g_app_espnow_rx_tail);
  portEXIT_CRITICAL(&g_app_espnow_rx_mux);
  return empty;
}

static bool app_espnow_rx_push_packet(const uint8_t *mac, const uint8_t *data, uint8_t len) {
  if (data == nullptr || len == 0U || len > APP_ESPNOW_RX_MAX_LEN) {
    g_app_espnow_rx_stats.droppedBadLength++;
    return false;
  }

  bool pushed = false;
  portENTER_CRITICAL(&g_app_espnow_rx_mux);
  uint8_t nextHead = app_espnow_rx_next_index(g_app_espnow_rx_head);

  if (nextHead == g_app_espnow_rx_tail) {
    g_app_espnow_rx_stats.droppedOverflow++;
  } else {
    AppEspNowRxPacket &slot = g_app_espnow_rx_queue[g_app_espnow_rx_head];
    if (mac != nullptr) memcpy(slot.mac, mac, sizeof(slot.mac));
    else memset(slot.mac, 0, sizeof(slot.mac));
    slot.len = len;
    memcpy(slot.data, data, len);
    slot.receivedMs = millis();
    g_app_espnow_rx_head = nextHead;
    g_app_espnow_rx_stats.queued++;
    pushed = true;
  }

  portEXIT_CRITICAL(&g_app_espnow_rx_mux);
  return pushed;
}

static bool app_espnow_rx_pop_packet(AppEspNowRxPacket *outPacket) {
  if (outPacket == nullptr) return false;

  bool popped = false;
  portENTER_CRITICAL(&g_app_espnow_rx_mux);
  if (g_app_espnow_rx_head != g_app_espnow_rx_tail) {
    *outPacket = g_app_espnow_rx_queue[g_app_espnow_rx_tail];
    g_app_espnow_rx_tail = app_espnow_rx_next_index(g_app_espnow_rx_tail);
    popped = true;
  }
  portEXIT_CRITICAL(&g_app_espnow_rx_mux);
  return popped;
}

static const AppEspNowRxStats &app_espnow_rx_stats() { return g_app_espnow_rx_stats; }
static const AppEspNowProtocolStats &app_espnow_protocol_stats() { return g_app_espnow_protocol_stats; }
static const AppEspNowTxStats &app_espnow_tx_stats() { return g_app_espnow_tx_stats; }
static const AppEspNowDecodedState &app_espnow_decoded_state() { return g_app_espnow_decoded; }
static const AppEspNowLampsDoorsDecoded &app_espnow_decoded_lamps_doors() { return g_app_espnow_decoded.lampsDoors; }
static const AppEspNowRadioDecoded &app_espnow_decoded_radio() { return g_app_espnow_decoded.radio; }

static const char *app_espnow_runtime_status_label(AppEspNowRuntimeStatus status) {
  switch (status) {
    case APP_ESPNOW_RUNTIME_NOT_STARTED: return "NOT_STARTED";
    case APP_ESPNOW_RUNTIME_DISABLED: return "DISABLED";
    case APP_ESPNOW_RUNTIME_WIFI_READY: return "WIFI_READY";
    case APP_ESPNOW_RUNTIME_READY: return "READY";
    case APP_ESPNOW_RUNTIME_INIT_FAILED: return "INIT_FAILED";
    case APP_ESPNOW_RUNTIME_CALLBACK_FAILED: return "CALLBACK_FAILED";
    default: return "UNKNOWN";
  }
}

static AppEspNowRuntimeStatus app_espnow_runtime_status() { return g_app_espnow_runtime_status; }
static bool app_espnow_runtime_is_ready() { return g_app_espnow_runtime_ready; }

static bool app_espnow_link_is_enabled() {
  return g_app_espnow_runtime_status == APP_ESPNOW_RUNTIME_READY ||
         g_app_espnow_runtime_status == APP_ESPNOW_RUNTIME_WIFI_READY;
}

static void app_espnow_runtime_print_status(Stream *out) {
  if (out == nullptr) return;
  out->print("[ESP-NOW] runtime status: ");
  out->println(app_espnow_runtime_status_label(g_app_espnow_runtime_status));
}

static void app_espnow_print_sta_mac(Stream *out) {
  if (out == nullptr) return;

  uint8_t mac[6] = {0, 0, 0, 0, 0, 0};
  esp_err_t macResult = esp_read_mac(mac, ESP_MAC_WIFI_STA);

  out->print("[ESP-NOW] STA MAC raw: ");
  if (macResult == ESP_OK) {
    char macText[18];
    snprintf(macText, sizeof(macText), "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    out->println(macText);
  } else {
    out->print("read failed: ");
    out->println((int)macResult);
  }

  out->print("[ESP-NOW] WiFi.macAddress(): ");
  out->println(WiFi.macAddress());
}

static void app_espnow_decoded_reset() {
  memset(&g_app_espnow_decoded, 0, sizeof(g_app_espnow_decoded));
  g_app_espnow_decoded.lampsDoors.lampMode = ROBCO_LAMP_MODE_UNKNOWN;
  g_app_espnow_decoded.lampsDoors.doorState = ROBCO_DOOR_STATE_UNKNOWN;
  g_app_espnow_decoded.radio.radioState = ROBCO_RADIO_STATE_UNKNOWN;
  g_app_espnow_decoded.radio.trackIndex = 0;
  g_app_espnow_decoded.lampsDoors.power.batteryPercent = ROBCO_BATTERY_PERCENT_UNKNOWN;
  g_app_espnow_decoded.radio.power.batteryPercent = ROBCO_BATTERY_PERCENT_UNKNOWN;
}

static void app_espnow_link_reset_runtime_data() {
  portENTER_CRITICAL(&g_app_espnow_rx_mux);
  g_app_espnow_rx_head = 0;
  g_app_espnow_rx_tail = 0;
  memset(g_app_espnow_rx_queue, 0, sizeof(g_app_espnow_rx_queue));
  memset(&g_app_espnow_rx_stats, 0, sizeof(g_app_espnow_rx_stats));
  memset(&g_app_espnow_protocol_stats, 0, sizeof(g_app_espnow_protocol_stats));
  memset(&g_app_espnow_tx_stats, 0, sizeof(g_app_espnow_tx_stats));
  portEXIT_CRITICAL(&g_app_espnow_rx_mux);

  app_espnow_decoded_reset();
  g_app_espnow_runtime_ready = false;
  g_app_espnow_runtime_last_diag_ms = 0;
  g_app_espnow_self_test_done = false;
  g_app_espnow_broadcast_peer_ready = false;
  g_app_espnow_last_tx_attempt_ms = 0;
  g_app_espnow_tx_seq = 0;
  g_app_espnow_watchdog_last_check_ms = 0;
  g_app_espnow_watchdog_lamps_doors_no_signal = false;
  g_app_espnow_watchdog_radio_no_signal = false;
}

static void app_espnow_link_on_data_recv(const uint8_t *mac, const uint8_t *incomingData, int len) {
  g_app_espnow_rx_stats.received++;
  if (len <= 0 || len > (int)APP_ESPNOW_RX_MAX_LEN) {
    g_app_espnow_rx_stats.droppedBadLength++;
    return;
  }
  app_espnow_rx_push_packet(mac, incomingData, (uint8_t)len);
}

#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
static void app_espnow_link_on_data_recv_new(const esp_now_recv_info_t *recvInfo, const uint8_t *incomingData, int len) {
  const uint8_t *mac = nullptr;
  if (recvInfo != nullptr) mac = recvInfo->src_addr;
  app_espnow_link_on_data_recv(mac, incomingData, len);
}
#endif

static void app_espnow_link_record_send_result(esp_now_send_status_t status) {
  if (status == ESP_NOW_SEND_SUCCESS) g_app_espnow_tx_stats.sendCompletedOk++;
  else g_app_espnow_tx_stats.sendCompletedFail++;
}

#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
static void app_espnow_link_on_data_sent_new(const wifi_tx_info_t *txInfo, esp_now_send_status_t status) {
  (void)txInfo;
  app_espnow_link_record_send_result(status);
}
#else
static void app_espnow_link_on_data_sent(const uint8_t *mac, esp_now_send_status_t status) {
  (void)mac;
  app_espnow_link_record_send_result(status);
}
#endif

static bool app_espnow_tx_ensure_broadcast_peer(Stream *out = nullptr) {
#if APP_ESPNOW_TX_ENABLED && APP_ESPNOW_TX_BROADCAST_ENABLED
  if (g_app_espnow_broadcast_peer_ready) return true;

  if (esp_now_is_peer_exist(APP_ESPNOW_BROADCAST_MAC)) {
    g_app_espnow_broadcast_peer_ready = true;
    return true;
  }

  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, APP_ESPNOW_BROADCAST_MAC, sizeof(peerInfo.peer_addr));
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  esp_err_t peerResult = esp_now_add_peer(&peerInfo);
  if (peerResult == ESP_OK) {
    g_app_espnow_broadcast_peer_ready = true;
    g_app_espnow_tx_stats.peerAddOk++;
    if (out != nullptr) out->println("[ESP-NOW] TX broadcast peer: READY");
    return true;
  }

  g_app_espnow_tx_stats.peerAddFailed++;
  if (out != nullptr) {
    out->print("[ESP-NOW] TX broadcast peer add failed: ");
    out->println((int)peerResult);
  }
  return false;
#else
  (void)out;
  return false;
#endif
}

static uint8_t app_espnow_tx_map_command_target(uint8_t appTarget) {
  switch (appTarget) {
    case APP_COMMAND_TARGET_LIGHTS: return ROBCO_TARGET_LIGHTS;
    case APP_COMMAND_TARGET_DOOR: return ROBCO_TARGET_DOOR;
    case APP_COMMAND_TARGET_RADIO: return ROBCO_TARGET_RADIO;
    default: return ROBCO_TARGET_LIGHTS;
  }
}

static bool app_espnow_tx_target_supported(uint8_t appTarget) {
  return appTarget == APP_COMMAND_TARGET_LIGHTS || appTarget == APP_COMMAND_TARGET_DOOR || appTarget == APP_COMMAND_TARGET_RADIO;
}

static void app_espnow_tx_clear_accepted_intent(uint8_t appTarget) {
#if APP_ESPNOW_TX_CLEAR_INTENT_ON_ACCEPT
  if (appTarget == APP_COMMAND_TARGET_LIGHTS) app_state_clear_light_command_intent();
  else if (appTarget == APP_COMMAND_TARGET_DOOR) app_state_clear_door_command_intent();
  else if (appTarget == APP_COMMAND_TARGET_RADIO) app_state_clear_radio_command_intent();
  else app_state_clear_command();
#else
  (void)appTarget;
#endif
}

static void app_espnow_tx_log_command_msg(const CommandMsg &msg) {
#if APP_ESPNOW_TX_COMMAND_LOG_ENABLED
  Serial.print("[ESP-NOW] TX CMD target=");
  Serial.print(msg.target);
  Serial.print(" commandId=");
  Serial.print(msg.commandId);
  Serial.print(" arg0=");
  Serial.print(msg.arg0);
  Serial.print(" arg1=");
  Serial.print(msg.arg1);
  Serial.print(" seq=");
  Serial.println(msg.seq);
#else
  (void)msg;
#endif
}

static bool app_espnow_tx_send_command_msg(const CommandMsg &msg) {
#if APP_ESPNOW_TX_ENABLED && APP_ESPNOW_TX_BROADCAST_ENABLED
  if (!g_app_espnow_runtime_ready || !g_app_espnow_broadcast_peer_ready) {
    g_app_espnow_tx_stats.skippedNotReady++;
    return false;
  }

  g_app_espnow_tx_stats.sendAttempts++;
  app_espnow_tx_log_command_msg(msg);
  esp_err_t sendResult = esp_now_send(APP_ESPNOW_BROADCAST_MAC, (const uint8_t *)&msg, sizeof(msg));
  if (sendResult == ESP_OK) {
    g_app_espnow_tx_stats.sendAccepted++;
    return true;
  }

  g_app_espnow_tx_stats.sendFailed++;
  return false;
#else
  (void)msg;
  return false;
#endif
}

static void app_espnow_tx_process_command_intent() {
#if APP_ESPNOW_TX_ENABLED
  const AppCommandState &command = app_state_get().command;
  if (!command.pending || command.commandId == 0U) return;

  uint32_t nowMs = millis();
  if (nowMs - g_app_espnow_last_tx_attempt_ms < APP_ESPNOW_TX_RETRY_INTERVAL_MS) return;
  g_app_espnow_last_tx_attempt_ms = nowMs;

  if (!app_espnow_tx_target_supported(command.targetModule)) {
    g_app_espnow_tx_stats.unsupportedTarget++;
    return;
  }

  CommandMsg msg = {};
  msg.version = ROBCO_PROTO_VERSION_V2;
  msg.source = ROBCO_SRC_TERMINAL;
  msg.msgType = ROBCO_MSG_COMMAND;
  msg.target = app_espnow_tx_map_command_target(command.targetModule);
  msg.commandId = command.commandId;
  msg.arg0 = command.payloadSize > 0U ? command.payload[0] : 0U;
  msg.arg1 = command.payloadSize > 1U ? command.payload[1] : 0U;

  // Stage P2.1:
  // Use the current sequence value for the pending command intent.
  // Advance the rolling sequence only after esp_now_send() accepts the packet.
  // This prevents local API failures from consuming sequence values and keeps
  // retries for the same pending command intent on the same seq.
  msg.seq = g_app_espnow_tx_seq;

  if (app_espnow_tx_send_command_msg(msg)) {
    g_app_espnow_tx_seq++;
    app_espnow_tx_clear_accepted_intent(command.targetModule);
  }
#endif
}

static bool app_espnow_link_begin(Stream *out = nullptr) {
  if (g_app_espnow_runtime_ready) {
    app_espnow_runtime_print_status(out);
    return true;
  }

  app_espnow_link_reset_runtime_data();

#if APP_ESPNOW_RUNTIME_ENABLED == 0
  g_app_espnow_runtime_status = APP_ESPNOW_RUNTIME_DISABLED;
  app_espnow_runtime_print_status(out);
  return false;
#else
  WiFi.mode(WIFI_STA);

#if APP_ESPNOW_WIFI_SLEEP_DISABLED
  WiFi.setSleep(false);
#endif

  g_app_espnow_runtime_status = APP_ESPNOW_RUNTIME_WIFI_READY;

  esp_err_t initResult = esp_now_init();
  if (initResult != ESP_OK) {
    g_app_espnow_runtime_status = APP_ESPNOW_RUNTIME_INIT_FAILED;
    if (out != nullptr) {
      out->print("[ESP-NOW] esp_now_init failed: ");
      out->println((int)initResult);
      app_espnow_runtime_print_status(out);
    }
    return false;
  }

#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  esp_err_t cbResult = esp_now_register_recv_cb(app_espnow_link_on_data_recv_new);
#else
  esp_err_t cbResult = esp_now_register_recv_cb(app_espnow_link_on_data_recv);
#endif

  if (cbResult != ESP_OK) {
    g_app_espnow_runtime_status = APP_ESPNOW_RUNTIME_CALLBACK_FAILED;
    if (out != nullptr) {
      out->print("[ESP-NOW] recv callback registration failed: ");
      out->println((int)cbResult);
      app_espnow_runtime_print_status(out);
    }
    return false;
  }

#if APP_ESPNOW_TX_ENABLED
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  esp_now_register_send_cb(app_espnow_link_on_data_sent_new);
#else
  esp_now_register_send_cb(app_espnow_link_on_data_sent);
#endif
  app_espnow_tx_ensure_broadcast_peer(out);
#endif

  g_app_espnow_runtime_status = APP_ESPNOW_RUNTIME_READY;
  g_app_espnow_runtime_ready = true;

  if (out != nullptr) {
    app_espnow_print_sta_mac(out);
    app_espnow_runtime_print_status(out);
  }

  return true;
#endif
}

static void app_espnow_link_end(Stream *out = nullptr) {
  bool shouldDeinit = false;

  if (g_app_espnow_runtime_status == APP_ESPNOW_RUNTIME_READY ||
      g_app_espnow_runtime_status == APP_ESPNOW_RUNTIME_WIFI_READY ||
      g_app_espnow_runtime_status == APP_ESPNOW_RUNTIME_CALLBACK_FAILED ||
      g_app_espnow_runtime_status == APP_ESPNOW_RUNTIME_INIT_FAILED) {
    shouldDeinit = true;
  }

#if APP_ESPNOW_RUNTIME_ENABLED
  if (shouldDeinit) {
    esp_now_deinit();
  }
#endif

  app_espnow_link_reset_runtime_data();

#if APP_ESPNOW_APPLY_TO_APP_STATE
  // WIRELESS OFF means that live remote state is no longer valid.
  // These calls preserve each module's last real RX timestamp.
  app_state_set_light_module_online(false);
  app_state_apply_door_no_signal();
  app_state_clear_lamps_doors_power_telemetry();

  app_state_apply_radio_no_signal();
  app_state_set_tripod_light_status(false, false);
#endif

  g_app_espnow_runtime_status = APP_ESPNOW_RUNTIME_DISABLED;
  g_app_espnow_runtime_ready = false;
  g_app_espnow_broadcast_peer_ready = false;

  if (out != nullptr) {
    out->println("[ESP-NOW] runtime requested: DISABLED");
    app_espnow_runtime_print_status(out);
  }
}

static bool app_espnow_link_set_enabled(bool enabled, Stream *out = nullptr) {
  if (enabled) {
    if (out != nullptr) out->println("[ESP-NOW] runtime requested: ENABLED");
    return app_espnow_link_begin(out);
  }

  app_espnow_link_end(out);
  return false;
}

static void app_espnow_decode_power(AppEspNowIna219Decoded &outPower, uint8_t flags, uint8_t batteryPercent, uint16_t busVoltageMv, int16_t currentMa, uint8_t seq, uint32_t nowMs) {
  outPower.known = robco_status_flag_is_set(flags, ROBCO_STATUS_FLAG_INA219_VALID);
  outPower.batteryKnown = robco_status_flag_is_set(flags, ROBCO_STATUS_FLAG_BATTERY_VALID) && batteryPercent <= 100U;
  outPower.batteryPercent = batteryPercent;
  outPower.busVoltageMv = busVoltageMv;
  outPower.currentMa = currentMa;
  outPower.flags = flags;
  outPower.seq = seq;
  outPower.lastPacketMs = nowMs;
}

static void app_espnow_apply_lamps_doors_to_app_state() {
#if APP_ESPNOW_APPLY_TO_APP_STATE
  const AppEspNowLampsDoorsDecoded &decoded = g_app_espnow_decoded.lampsDoors;
  app_state_apply_lamps_doors_status_decoded(decoded.known, decoded.lampMode, decoded.doorState, decoded.power.known, decoded.power.batteryKnown, decoded.power.batteryPercent, decoded.power.busVoltageMv, decoded.power.currentMa, decoded.power.flags, decoded.lastPacketMs);
#endif
}

static void app_espnow_apply_radio_to_app_state() {
#if APP_ESPNOW_APPLY_TO_APP_STATE
  const AppEspNowRadioDecoded &decoded = g_app_espnow_decoded.radio;
  app_state_apply_radio_status_decoded(decoded.known, decoded.radioState, decoded.playing, decoded.sfxActive, decoded.tripodLightKnown, decoded.tripodLightOn, decoded.radioVolume, decoded.trackIndex, decoded.sfxVolume, decoded.power.known, decoded.power.batteryKnown, decoded.power.batteryPercent, decoded.power.busVoltageMv, decoded.power.currentMa, decoded.power.flags, decoded.lastPacketMs);
#endif
}

static void app_espnow_protocol_handle_legacy_event(const WireEventMsg &msg) {
  g_app_espnow_decoded.lastLegacyEvent = msg;
  g_app_espnow_decoded.hasLegacyEvent = true;
  g_app_espnow_decoded.lastLegacyEventMs = millis();
}

static void app_espnow_protocol_handle_lamps_doors_status(const LampsDoorsStatusMsg &msg) {
  uint32_t nowMs = millis();
  g_app_espnow_decoded.lampsDoors.known = true;
  g_app_espnow_decoded.lampsDoors.lampMode = msg.lampMode;
  g_app_espnow_decoded.lampsDoors.doorState = msg.doorState;
  g_app_espnow_decoded.lampsDoors.seq = msg.seq;
  g_app_espnow_decoded.lampsDoors.lastPacketMs = nowMs;
  app_espnow_decode_power(g_app_espnow_decoded.lampsDoors.power, msg.flags, msg.batteryPercent, msg.busVoltageMv, msg.currentMa, msg.seq, nowMs);
  app_espnow_apply_lamps_doors_to_app_state();
}

static void app_espnow_protocol_handle_radio_status(const RadioStatusMsg &msg) {
  uint32_t nowMs = millis();
  g_app_espnow_decoded.radio.known = true;
  g_app_espnow_decoded.radio.radioState = robco_radio_state_from_flags(msg.stateFlags);
  g_app_espnow_decoded.radio.playing = robco_radio_flag_is_set(msg.stateFlags, ROBCO_RADIO_FLAG_PLAYING);
  g_app_espnow_decoded.radio.sfxActive = robco_radio_flag_is_set(msg.stateFlags, ROBCO_RADIO_FLAG_SFX_ACTIVE);
  g_app_espnow_decoded.radio.tripodLightKnown = robco_radio_flag_is_set(msg.stateFlags, ROBCO_RADIO_FLAG_TRIPOD_KNOWN);
  g_app_espnow_decoded.radio.tripodLightOn = robco_radio_flag_is_set(msg.stateFlags, ROBCO_RADIO_FLAG_TRIPOD_ON);
  g_app_espnow_decoded.radio.radioVolume = msg.radioVolume;
  g_app_espnow_decoded.radio.trackIndex = msg.trackIndex;
  for (uint8_t i = 0; i < ROBCO_SFX_SLOT_COUNT; ++i) g_app_espnow_decoded.radio.sfxVolume[i] = msg.sfxVolume[i];
  g_app_espnow_decoded.radio.seq = msg.seq;
  g_app_espnow_decoded.radio.lastPacketMs = nowMs;
  app_espnow_decode_power(g_app_espnow_decoded.radio.power, msg.flags, msg.batteryPercent, msg.busVoltageMv, msg.currentMa, msg.seq, nowMs);
  app_espnow_apply_radio_to_app_state();
}

static void app_espnow_protocol_handle_command(const CommandMsg &msg) {
  // INTENTIONAL:
  // Central Terminal receives STATUS packets from remote modules and sends
  // COMMAND packets to remote modules. Incoming COMMAND packets are parsed for
  // diagnostics/statistics only and are not executed by this firmware in v2.
  // Remote modules should report their state through STATUS packets.
  (void)msg;
}

static void app_espnow_protocol_apply_packet(const uint8_t *data, uint8_t len) {
  if (data == nullptr || len == 0U) { g_app_espnow_protocol_stats.rejectedBadLength++; return; }

  if (len == sizeof(WireEventMsg)) {
    const WireEventMsg *msg = (const WireEventMsg *)data;
    if (msg->version != ROBCO_PROTO_VERSION_LEGACY) { g_app_espnow_protocol_stats.rejectedBadVersion++; return; }
    app_espnow_protocol_handle_legacy_event(*msg);
    g_app_espnow_protocol_stats.legacyEventAccepted++;
    return;
  }

  if (len < 3U) { g_app_espnow_protocol_stats.rejectedBadLength++; return; }
  if (data[0] != ROBCO_PROTO_VERSION_V2) { g_app_espnow_protocol_stats.rejectedBadVersion++; return; }

  uint8_t msgType = data[2];

  if (msgType == ROBCO_MSG_LAMPS_DOORS_STATUS) {
    if (len != sizeof(LampsDoorsStatusMsg)) {
      g_app_espnow_protocol_stats.rejectedBadLength++;
      return;
    }

    const LampsDoorsStatusMsg *msg = (const LampsDoorsStatusMsg *)data;

    if (msg->source != ROBCO_SRC_LAMPS_DOORS) {
      g_app_espnow_protocol_stats.rejectedUnknown++;
      return;
    }

    if (!robco_status_flag_is_set(msg->flags, ROBCO_STATUS_FLAG_VALID)) {
      g_app_espnow_protocol_stats.rejectedUnknown++;
      return;
    }

    app_espnow_protocol_handle_lamps_doors_status(*msg);
    g_app_espnow_protocol_stats.lampsDoorsStatusAccepted++;
    return;
  }

  if (msgType == ROBCO_MSG_RADIO_STATUS) {
    if (len != sizeof(RadioStatusMsg)) {
      g_app_espnow_protocol_stats.rejectedBadLength++;
      return;
    }

    const RadioStatusMsg *msg = (const RadioStatusMsg *)data;

    if (msg->source != ROBCO_SRC_AUDIO_SERVER) {
      g_app_espnow_protocol_stats.rejectedUnknown++;
      return;
    }

    if (!robco_status_flag_is_set(msg->flags, ROBCO_STATUS_FLAG_VALID)) {
      g_app_espnow_protocol_stats.rejectedUnknown++;
      return;
    }

    app_espnow_protocol_handle_radio_status(*msg);
    g_app_espnow_protocol_stats.radioStatusAccepted++;
    return;
  }

  if (msgType == ROBCO_MSG_COMMAND) {
    if (len != sizeof(CommandMsg)) { g_app_espnow_protocol_stats.rejectedBadLength++; return; }
    const CommandMsg *msg = (const CommandMsg *)data;
    if (msg->source != ROBCO_SRC_TERMINAL) { g_app_espnow_protocol_stats.rejectedUnknown++; return; }
    app_espnow_protocol_handle_command(*msg);
    g_app_espnow_protocol_stats.commandAccepted++;
    return;
  }

  g_app_espnow_protocol_stats.rejectedBadType++;
}

static void app_espnow_format_power(char *buffer, size_t bufferSize, const AppEspNowIna219Decoded &power) {
  if (buffer == nullptr || bufferSize == 0U) return;
  snprintf(buffer, bufferSize, "ina=%u batKnown=%u bat=%u voltage=%umV current=%dmA flags=0x%02X seq=%u", power.known ? 1U : 0U, power.batteryKnown ? 1U : 0U, power.batteryPercent, (unsigned int)power.busVoltageMv, (int)power.currentMa, power.flags, power.seq);
}

static void app_espnow_format_lamps_doors(char *buffer, size_t bufferSize) {
  if (buffer == nullptr || bufferSize == 0U) return;
  char powerText[112];
  app_espnow_format_power(powerText, sizeof(powerText), g_app_espnow_decoded.lampsDoors.power);
  snprintf(buffer, bufferSize, "LAMPS_DOORS known=%u lamp=%s(%u) door=%s(%u) %s", g_app_espnow_decoded.lampsDoors.known ? 1U : 0U, robco_lamp_mode_label(g_app_espnow_decoded.lampsDoors.lampMode), g_app_espnow_decoded.lampsDoors.lampMode, robco_door_state_label(g_app_espnow_decoded.lampsDoors.doorState), g_app_espnow_decoded.lampsDoors.doorState, powerText);
}

static void app_espnow_format_radio(char *buffer, size_t bufferSize) {
  if (buffer == nullptr || bufferSize == 0U) return;
  char powerText[112];
  app_espnow_format_power(powerText, sizeof(powerText), g_app_espnow_decoded.radio.power);
  snprintf(buffer, bufferSize, "RADIO known=%u state=%s(%u) playing=%u sfxActive=%u tripodKnown=%u tripodOn=%u vol=%u track=%u sfx=[%u,%u,%u,%u] %s", g_app_espnow_decoded.radio.known ? 1U : 0U, robco_radio_state_label(g_app_espnow_decoded.radio.radioState), g_app_espnow_decoded.radio.radioState, g_app_espnow_decoded.radio.playing ? 1U : 0U, g_app_espnow_decoded.radio.sfxActive ? 1U : 0U, g_app_espnow_decoded.radio.tripodLightKnown ? 1U : 0U, g_app_espnow_decoded.radio.tripodLightOn ? 1U : 0U, g_app_espnow_decoded.radio.radioVolume, g_app_espnow_decoded.radio.trackIndex, g_app_espnow_decoded.radio.sfxVolume[0], g_app_espnow_decoded.radio.sfxVolume[1], g_app_espnow_decoded.radio.sfxVolume[2], g_app_espnow_decoded.radio.sfxVolume[3], powerText);
}

static void app_espnow_debug_print_decoded(Stream &out) {
  char line[APP_ESPNOW_DIAG_LINE_LEN];
  app_espnow_format_lamps_doors(line, sizeof(line));
  out.println(line);
  app_espnow_format_radio(line, sizeof(line));
  out.println(line);

  const AppEspNowProtocolStats &stats = app_espnow_protocol_stats();
  snprintf(line, sizeof(line), "PROTO_STATS legacy=%lu lampsDoors=%lu radio=%lu cmd=%lu badLen=%lu badVer=%lu badType=%lu unknown=%lu apply=%u", (unsigned long)stats.legacyEventAccepted, (unsigned long)stats.lampsDoorsStatusAccepted, (unsigned long)stats.radioStatusAccepted, (unsigned long)stats.commandAccepted, (unsigned long)stats.rejectedBadLength, (unsigned long)stats.rejectedBadVersion, (unsigned long)stats.rejectedBadType, (unsigned long)stats.rejectedUnknown, (uint8_t)APP_ESPNOW_APPLY_TO_APP_STATE);
  out.println(line);

  const AppEspNowTxStats &tx = app_espnow_tx_stats();
  snprintf(line, sizeof(line), "TX_STATS peerOk=%lu peerFail=%lu attempts=%lu accepted=%lu failed=%lu doneOk=%lu doneFail=%lu notReady=%lu badTarget=%lu txSeq=%u", (unsigned long)tx.peerAddOk, (unsigned long)tx.peerAddFailed, (unsigned long)tx.sendAttempts, (unsigned long)tx.sendAccepted, (unsigned long)tx.sendFailed, (unsigned long)tx.sendCompletedOk, (unsigned long)tx.sendCompletedFail, (unsigned long)tx.skippedNotReady, (unsigned long)tx.unsupportedTarget, (unsigned int)g_app_espnow_tx_seq);
  out.println(line);
}

static void app_espnow_debug_inject_packet(const uint8_t *data, uint8_t len) {
  app_espnow_protocol_apply_packet(data, len);
}

static void app_espnow_debug_run_self_test_once(Stream *out = nullptr) {
#if APP_ESPNOW_SELF_TEST_ENABLED
  if (g_app_espnow_self_test_done) return;
  g_app_espnow_self_test_done = true;
  if (out != nullptr) out->println("[ESP-NOW] self-test: injecting synthetic packets");

  WireEventMsg legacy = {};
  legacy.version = ROBCO_PROTO_VERSION_LEGACY;
  legacy.source = ROBCO_SRC_WALLLAMP;
  legacy.action = 1U;
  legacy.payload = ROBCO_LAMP_MODE_WARM;
  legacy.seq = 1U;
  app_espnow_debug_inject_packet((const uint8_t *)&legacy, sizeof(legacy));

  LampsDoorsStatusMsg lampsDoors = {};
  lampsDoors.version = ROBCO_PROTO_VERSION_V2;
  lampsDoors.source = ROBCO_SRC_LAMPS_DOORS;
  lampsDoors.msgType = ROBCO_MSG_LAMPS_DOORS_STATUS;
  lampsDoors.lampMode = ROBCO_LAMP_MODE_WARM;
  lampsDoors.doorState = ROBCO_DOOR_STATE_CLOSED;
  lampsDoors.flags = ROBCO_STATUS_FLAG_VALID | ROBCO_STATUS_FLAG_INA219_VALID | ROBCO_STATUS_FLAG_BATTERY_VALID;
  lampsDoors.batteryPercent = 84U;
  lampsDoors.busVoltageMv = 5020U;
  lampsDoors.currentMa = 210;
  lampsDoors.seq = 2U;
  app_espnow_debug_inject_packet((const uint8_t *)&lampsDoors, sizeof(lampsDoors));

  RadioStatusMsg radio = {};
  radio.version = ROBCO_PROTO_VERSION_V2;
  radio.source = ROBCO_SRC_AUDIO_SERVER;
  radio.msgType = ROBCO_MSG_RADIO_STATUS;
  radio.stateFlags = ROBCO_RADIO_STATE_PLAYING | ROBCO_RADIO_FLAG_PLAYING | ROBCO_RADIO_FLAG_TRIPOD_KNOWN | ROBCO_RADIO_FLAG_TRIPOD_ON;
  radio.radioVolume = 65U;
  radio.trackIndex = 4U;
  radio.sfxVolume[ROBCO_SFX_SLOT_TRIPOD] = 40U;
  radio.sfxVolume[ROBCO_SFX_SLOT_WALL_LAMP] = 55U;
  radio.sfxVolume[ROBCO_SFX_SLOT_DOOR] = 70U;
  radio.sfxVolume[ROBCO_SFX_SLOT_ALARM] = 80U;
  radio.flags = ROBCO_STATUS_FLAG_VALID | ROBCO_STATUS_FLAG_INA219_VALID | ROBCO_STATUS_FLAG_BATTERY_VALID;
  radio.batteryPercent = 91U;
  radio.busVoltageMv = 4990U;
  radio.currentMa = 320;
  radio.seq = 3U;
  app_espnow_debug_inject_packet((const uint8_t *)&radio, sizeof(radio));

  if (out != nullptr) {
    app_espnow_debug_print_decoded(*out);
    const AppState &state = app_state_get();
    out->print("[ESP-NOW] self-test app_state radio trackIndex: ");
    out->println(state.radio.trackIndex);
    out->print("[ESP-NOW] self-test app_state door state: ");
    out->println((uint8_t)state.door.doorState);
    out->println("[ESP-NOW] self-test: done");
  }
#else
  (void)out;
#endif
}

static bool app_espnow_watchdog_lamps_doors_demo_owned() {
  const AppSettingsState &settings = app_state_settings();
  return settings.demoDoorEnabled ||
         settings.demoMainLightEnabled ||
         settings.demoDeskLampEnabled ||
         settings.demoAlarmModeEnabled;
}

static bool app_espnow_watchdog_radio_demo_owned() {
  return app_state_settings().demoRadioEnabled;
}

static bool app_espnow_watchdog_elapsed(uint32_t lastPacketMs, uint32_t timeoutMs, uint32_t nowMs) {
  if (lastPacketMs == 0U) return true;
  return (nowMs - lastPacketMs) >= timeoutMs;
}

static void app_espnow_watchdog_apply_lamps_doors_no_signal() {
  if (g_app_espnow_watchdog_lamps_doors_no_signal) return;

  app_state_set_light_module_online(false);
  app_state_apply_door_no_signal();
  app_state_clear_lamps_doors_power_telemetry();

  g_app_espnow_watchdog_lamps_doors_no_signal = true;
}

static void app_espnow_watchdog_apply_radio_no_signal() {
  if (g_app_espnow_watchdog_radio_no_signal) return;

  app_state_apply_radio_no_signal();
  app_state_set_tripod_light_status(false, false);

  g_app_espnow_watchdog_radio_no_signal = true;
}

static void app_espnow_watchdog_update() {
#if APP_ESPNOW_WATCHDOG_ENABLED
  if (!g_app_espnow_runtime_ready) return;
  if (!app_state_settings().espNowEnabled) return;

  uint32_t nowMs = millis();
  if (nowMs - g_app_espnow_watchdog_last_check_ms < APP_ESPNOW_WATCHDOG_CHECK_MS) return;
  g_app_espnow_watchdog_last_check_ms = nowMs;

  const AppState &state = app_state_get();

  if (!app_espnow_watchdog_lamps_doors_demo_owned()) {
    // Decoded lastPacketMs is written only when a real, accepted
    // LampsDoorsStatusMsg is received.
    uint32_t lampsDoorsLastMs =
      g_app_espnow_decoded.lampsDoors.lastPacketMs;

    if (app_espnow_watchdog_elapsed(
          lampsDoorsLastMs,
          APP_ESPNOW_LAMPS_DOORS_TIMEOUT_MS,
          nowMs
        )) {
      app_espnow_watchdog_apply_lamps_doors_no_signal();
    } else {
      g_app_espnow_watchdog_lamps_doors_no_signal = false;
    }
  }

  if (!app_espnow_watchdog_radio_demo_owned()) {
    // Decoded lastPacketMs is written only when a real, accepted
    // RadioStatusMsg is received.
    uint32_t radioLastMs =
      g_app_espnow_decoded.radio.lastPacketMs;

    if (app_espnow_watchdog_elapsed(
          radioLastMs,
          APP_ESPNOW_RADIO_TIMEOUT_MS,
          nowMs
        )) {
      app_espnow_watchdog_apply_radio_no_signal();
    } else {
      g_app_espnow_watchdog_radio_no_signal = false;
    }
  }

#endif
}

static void app_espnow_link_update() {
  if (!g_app_espnow_runtime_ready) return;

#if APP_ESPNOW_SELF_TEST_ENABLED
  app_espnow_debug_run_self_test_once(&Serial);
#endif

  AppEspNowRxPacket packet;
  while (app_espnow_rx_pop_packet(&packet)) {
    app_espnow_protocol_apply_packet(packet.data, packet.len);
    g_app_espnow_rx_stats.processed++;
  }

  app_espnow_tx_process_command_intent();
  app_espnow_watchdog_update();

#if APP_ESPNOW_SERIAL_DIAG_ENABLED
  uint32_t nowMs = millis();
  if (nowMs - g_app_espnow_runtime_last_diag_ms >= APP_ESPNOW_SERIAL_DIAG_MS) {
    g_app_espnow_runtime_last_diag_ms = nowMs;
    app_espnow_debug_print_decoded(Serial);
  }
#endif
}

#endif // APP_ESPNOW_LINK_H
