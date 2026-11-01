/*
File: app_audio_ui.h
Project: Fallout Central Terminal
Layer: Application / UI Audio Service
Application UI Version: v0.4.3-sfx-stage2-terminal-sfx-doc-header
Status: Terminal UI audio service uses the initialized ES8311/I2S hardware path and embedded PCM beep asset

Purpose:
- Play one embedded boot beep from ui_beep_pcm.h.
- Start the boot beep when the boot splash screen becomes visible.
- Respect SETTINGS -> Boot Beep toggle.
- Reuse the same PCM asset for Terminal SFX.
- Provide request APIs for SETTINGS -> UI Clicks and SETTINGS -> Menu Beep.
- Keep Boot/Splash/Main Menu screen ownership outside this file.
- Reuse already initialized ES8311/I2S hardware path.

PCM asset contract:
- Raw PCM, no WAV/RIFF header.
- Signed 16-bit little-endian.
- Mono.
- 16000 Hz.

Change Log:
v0.4.3-sfx-stage2-terminal-sfx-doc-header - 2026-06-23
- Added formal English-only file header and local Change Log for non-Git Arduino IDE workflow.
- Documented PCM asset contract and integration rules.
- No runtime behavior, I2S write path, boot beep, Terminal SFX, Settings behavior or public helper function changed.
v0.4.3-sfx-stage2-terminal-sfx - 2026-06-19
- Added boot beep scheduling and terminal SFX request/service path.
- Added separate request APIs for UI clicks and menu beep.
- Preserved ownership rule: screens request sounds, audio service plays sounds.
*/

#ifndef APP_AUDIO_UI_H
#define APP_AUDIO_UI_H

#include <Arduino.h>
#include <ESP_I2S.h>
#include "es8311.h"
#include "ui_beep_pcm.h"

// -------------------------------------------------------------
// ROBCO Terminal UI audio layer
// -------------------------------------------------------------
// Stage: v0.4.3-sfx-stage2-terminal-sfx
// Purpose:
// - Play one embedded boot beep from ui_beep_pcm.h.
// - Start the boot beep immediately when the boot logo/splash screen becomes visible.
// - Respect the application SETTINGS -> Boot Beep toggle.
// - Reuse the same PCM asset for Terminal SFX.
// - Provide separate request APIs for SETTINGS -> UI Clicks and SETTINGS -> Menu Beep.
// - Keep Boot/Splash/Main Menu screen logic ownership outside this file.
// - Reuse the already initialized ES8311/I2S hardware path.
//
// PCM asset contract:
// - Raw PCM, no WAV/RIFF header
// - Signed 16-bit little-endian
// - Mono
// - 16000 Hz
//
// Integration rule:
// - Call app_audio_ui_begin(i2s) after hardware audio init succeeds.
// - Call app_audio_ui_set_codec(es8311_handle) after app_audio_ui_begin().
// - Call app_audio_ui_update_boot_beep(splashVisible, bootBeepEnabled) from loop().
// - Call app_audio_ui_service() from loop().
// - Call app_audio_ui_request_ui_click(settings.uiClicksEnabled) on cursor/selection movement.
// - Call app_audio_ui_request_menu_beep(settings.menuBeepEnabled) on menu enter/confirm/back actions.
// -------------------------------------------------------------

#define APP_AUDIO_UI_BOOT_BEEP_DELAY_MS 0UL
#define APP_AUDIO_UI_PCM_CHUNK_BYTES    512U
#define APP_AUDIO_UI_SILENCE_BYTES      256U

// Short debounce for repeated touch/swipe events. This prevents accidental
// double-triggering when one physical gesture generates multiple UI callbacks.
#define APP_AUDIO_UI_TERMINAL_SFX_MIN_GAP_MS 70UL

enum AppAudioUiPlaybackKind : uint8_t {
  APP_AUDIO_UI_PLAYBACK_NONE = 0,
  APP_AUDIO_UI_PLAYBACK_BOOT_BEEP,
  APP_AUDIO_UI_PLAYBACK_TERMINAL_SFX
};

static I2SClass *g_app_audio_ui_i2s = nullptr;
static es8311_handle_t g_app_audio_ui_codec = nullptr;

static bool g_app_audio_ui_ready = false;
static bool g_app_audio_ui_boot_beep_scheduled = false;
static bool g_app_audio_ui_boot_beep_started = false;
static bool g_app_audio_ui_boot_beep_done = false;
static bool g_app_audio_ui_playing = false;
static bool g_app_audio_ui_terminal_sfx_requested = false;

static uint32_t g_app_audio_ui_boot_splash_seen_ms = 0;
static uint32_t g_app_audio_ui_last_terminal_sfx_ms = 0;
static size_t g_app_audio_ui_pcm_offset = 0;
static AppAudioUiPlaybackKind g_app_audio_ui_playback_kind = APP_AUDIO_UI_PLAYBACK_NONE;

static void app_audio_ui_set_codec(es8311_handle_t codec) {
  g_app_audio_ui_codec = codec;
}

static void app_audio_ui_begin(I2SClass &i2s) {
  g_app_audio_ui_i2s = &i2s;
  g_app_audio_ui_ready = true;
  g_app_audio_ui_boot_beep_scheduled = false;
  g_app_audio_ui_boot_beep_started = false;
  g_app_audio_ui_boot_beep_done = false;
  g_app_audio_ui_playing = false;
  g_app_audio_ui_terminal_sfx_requested = false;
  g_app_audio_ui_boot_splash_seen_ms = 0;
  g_app_audio_ui_last_terminal_sfx_ms = 0;
  g_app_audio_ui_pcm_offset = 0;
  g_app_audio_ui_playback_kind = APP_AUDIO_UI_PLAYBACK_NONE;
}

static bool app_audio_ui_is_ready() {
  return g_app_audio_ui_ready && g_app_audio_ui_i2s != nullptr;
}

static bool app_audio_ui_is_playing() {
  return g_app_audio_ui_playing;
}

static bool app_audio_ui_terminal_sfx_allowed_now() {
  uint32_t now = millis();
  if (g_app_audio_ui_last_terminal_sfx_ms == 0) return true;
  return (now - g_app_audio_ui_last_terminal_sfx_ms) >= APP_AUDIO_UI_TERMINAL_SFX_MIN_GAP_MS;
}

static void app_audio_ui_disable_boot_beep_for_this_boot() {
  if (g_app_audio_ui_boot_beep_started || g_app_audio_ui_playing) return;

  g_app_audio_ui_boot_beep_scheduled = false;
  g_app_audio_ui_boot_beep_done = true;
  g_app_audio_ui_boot_splash_seen_ms = 0;
  g_app_audio_ui_pcm_offset = 0;
}

static void app_audio_ui_schedule_boot_beep() {
  if (!app_audio_ui_is_ready()) return;
  if (g_app_audio_ui_boot_beep_scheduled || g_app_audio_ui_boot_beep_started || g_app_audio_ui_boot_beep_done) return;

  g_app_audio_ui_boot_beep_scheduled = true;
  g_app_audio_ui_boot_splash_seen_ms = millis();
}

static void app_audio_ui_start_pcm(AppAudioUiPlaybackKind playbackKind) {
  if (!app_audio_ui_is_ready()) return;
  if (g_app_audio_ui_playing) return;

  if (g_app_audio_ui_codec != nullptr) {
    es8311_voice_mute(g_app_audio_ui_codec, false);
  }

  g_app_audio_ui_playback_kind = playbackKind;
  g_app_audio_ui_playing = true;
  g_app_audio_ui_pcm_offset = 0;

  if (playbackKind == APP_AUDIO_UI_PLAYBACK_BOOT_BEEP) {
    g_app_audio_ui_boot_beep_started = true;
  } else if (playbackKind == APP_AUDIO_UI_PLAYBACK_TERMINAL_SFX) {
    g_app_audio_ui_last_terminal_sfx_ms = millis();
  }
}

static void app_audio_ui_start_boot_beep() {
  if (g_app_audio_ui_boot_beep_started || g_app_audio_ui_boot_beep_done) return;
  app_audio_ui_start_pcm(APP_AUDIO_UI_PLAYBACK_BOOT_BEEP);
}

static void app_audio_ui_request_terminal_sfx(bool enabled) {
  if (!enabled) return;
  if (!app_audio_ui_is_ready()) return;
  if (g_app_audio_ui_playing) return;
  if (!app_audio_ui_terminal_sfx_allowed_now()) return;

  g_app_audio_ui_terminal_sfx_requested = true;
}

static void app_audio_ui_request_ui_click(bool uiClicksEnabled) {
  app_audio_ui_request_terminal_sfx(uiClicksEnabled);
}

static void app_audio_ui_request_menu_beep(bool menuBeepEnabled) {
  app_audio_ui_request_terminal_sfx(menuBeepEnabled);
}

static void app_audio_ui_write_silence() {
  if (!app_audio_ui_is_ready()) return;

  uint8_t silence[APP_AUDIO_UI_SILENCE_BYTES];
  memset(silence, 0, sizeof(silence));
  g_app_audio_ui_i2s->write(silence, sizeof(silence));
}

static void app_audio_ui_stop_playback() {
  if (g_app_audio_ui_playback_kind == APP_AUDIO_UI_PLAYBACK_BOOT_BEEP) {
    g_app_audio_ui_boot_beep_done = true;
  }

  g_app_audio_ui_playing = false;
  g_app_audio_ui_playback_kind = APP_AUDIO_UI_PLAYBACK_NONE;
  g_app_audio_ui_pcm_offset = 0;
  app_audio_ui_write_silence();
}

static void app_audio_ui_update_boot_beep(bool bootSplashVisible, bool bootBeepEnabled) {
  if (!bootSplashVisible) return;
  if (g_app_audio_ui_boot_beep_done) return;

  if (!bootBeepEnabled) {
    app_audio_ui_disable_boot_beep_for_this_boot();
    return;
  }

  app_audio_ui_schedule_boot_beep();
}

static void app_audio_ui_service() {
  if (!app_audio_ui_is_ready()) return;

  if (g_app_audio_ui_boot_beep_scheduled && !g_app_audio_ui_boot_beep_started && !g_app_audio_ui_boot_beep_done) {
    if ((millis() - g_app_audio_ui_boot_splash_seen_ms) >= APP_AUDIO_UI_BOOT_BEEP_DELAY_MS) {
      app_audio_ui_start_boot_beep();
    }
  }

  if (g_app_audio_ui_terminal_sfx_requested && !g_app_audio_ui_playing) {
    g_app_audio_ui_terminal_sfx_requested = false;
    app_audio_ui_start_pcm(APP_AUDIO_UI_PLAYBACK_TERMINAL_SFX);
  }

  if (!g_app_audio_ui_playing) return;

  if (g_app_audio_ui_pcm_offset >= ui_beep_pcm_len) {
    app_audio_ui_stop_playback();
    return;
  }

  size_t remaining = ui_beep_pcm_len - g_app_audio_ui_pcm_offset;
  size_t bytesToWrite = remaining;
  if (bytesToWrite > APP_AUDIO_UI_PCM_CHUNK_BYTES) bytesToWrite = APP_AUDIO_UI_PCM_CHUNK_BYTES;
  if ((bytesToWrite & 1U) != 0U) bytesToWrite--;

  if (bytesToWrite == 0) {
    app_audio_ui_stop_playback();
    return;
  }

  const uint8_t *src = ui_beep_pcm + g_app_audio_ui_pcm_offset;
  size_t written = g_app_audio_ui_i2s->write((uint8_t *)src, bytesToWrite);

  if (written == 0) return;

  g_app_audio_ui_pcm_offset += written;
  if (g_app_audio_ui_pcm_offset >= ui_beep_pcm_len) {
    app_audio_ui_stop_playback();
  }
}

#endif // APP_AUDIO_UI_H
