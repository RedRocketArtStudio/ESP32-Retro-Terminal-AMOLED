/*
  File: app_local_hw.h
  Project: Fallout Central Terminal
  Layer: Local Peripheral Service
  Local HW Version: v0.6.0-scd41-stage1-serial-r2
  Status: Physical buttons, DESK LAMP LED, AHT21/ENS160 + BMP280 climate fusion,
          SCD41 true CO2 diagnostic service, footer battery percent
  Ownership:
  - Own the two external push buttons (active-low, internal pull-up) and debounce/long-press detection.
  - Own the local DESK LAMP LED GPIO (PWM via analogWrite).
  - Own the external sensor bus Wire1 and all devices on it:
      AHT21  0x38       temperature / humidity (on the ENS160 combo board, heated by ENS160)
      ENS160 0x52/0x53  TVOC / eCO2 / AQI
      BMP280 0x76/0x77  pressure / temperature (separate board, placed in the cold intake zone)
      SCD41  0x62       true CO2 / internal temperature / internal humidity (diagnostic Stage 1)

  - Own footer battery percent derivation from RobcoPduState.
  Architecture rules:
  - Hardware -> this service -> app_state setters -> screens read app_state only.
  - This service does not call LVGL and does not know screens.
  - Buttons only publish semantic input events through app_state_push_input().
  - DESK LAMP UI action is a command intent in app_state.localDevices; this service executes it.
  - The flicker effect is a pure output effect: app_state keeps reporting the lamp as ON.
  - UI telemetry is written only through app_state_apply_local_telemetry_sample().
  - AHT21/BMP280 raw channels are written through app_state_set_local_env_raw().
  - SCD41 raw channels are written through app_state_apply_scd41_sample().
  - Battery percent is written only through app_state_set_battery_percent().
  - The system I2C bus (Wire: touch, PMU, RTC, IMU, codec, expander) is never touched here.
  Bus separation rule:
  - AHT21 has a fixed I2C address 0x38; FT3168 touch on the system bus also uses 0x38.
  - Therefore all external sensors use Wire1 on GPIO41 (SDA) / GPIO42 (SCL).
  Climate data policy (validated 2026-10-04 / 2026-10-09):
  - UI temperature: BMP280 + APP_LOCAL_BMP280_TEMP_OFFSET_CX100 (0 by validation), fallback AHT21 raw.
  - UI humidity: AHT21 raw RH recalculated to the BMP280 temperature (Magnus formula).
  - ENS160 compensation: AHT21 raw temperature + AHT21 raw humidity (same heated spot, consistent pair).
  - Gas values: invalid samples rejected, TVOC / eCO2 / AQI smoothed over APP_ENS160_SMOOTH_SAMPLES.
  ENS160 robustness policy (v0.5.0):
  - Init: RESET (0xF0) -> IDLE -> PART_ID check -> STANDARD -> OPMODE read-back verify (3 tries).
  - Mode watchdog: OPMODE re-checked every APP_ENS160_MODE_CHECK_MS, STANDARD re-applied if lost.
  - Freshness watchdog: if no valid gas sample for APP_ENS160_STALE_MS, gas values are published as
    unknown (UI must not show frozen numbers) and the chip is fully re-initialized.
  Wire1 robustness policy (v0.5.0):
  - Bus recovery (9 SCL clocks + STOP) before Wire1.begin() releases a slave that holds SDA low.
  - Wire1 transaction timeout limited to APP_SENSOR_I2C_TIMEOUT_MS so a stuck bus cannot block loop().
  DESK LAMP effects (v0.5.2):
  - Every flicker step has a base level, a duration and a "buzz" depth.
  - buzz = 0: steady level. buzz > 0: the level is re-randomized every
    APP_DESK_LAMP_BUZZ_MIN_MS..APP_DESK_LAMP_BUZZ_MAX_MS between (level - buzz) and level,
    with short dropouts to 0 (APP_DESK_LAMP_BUZZ_DROPOUT_PCT). This gives the high-frequency
    "loose contact / bad wiring" crackle instead of a clean on/off blink.
  - Startup ignition on every switch-on (APP_DESK_LAMP_STARTUP_FLICKER_ENABLED).
  - Random runtime bursts while ON (APP_DESK_LAMP_FLICKER_MIN_MS .. APP_DESK_LAMP_FLICKER_MAX_MS).
  - APP_DESK_LAMP_FLICKER_ENABLED = 0 disables all effects.
  Diagnostic flags:
  - APP_ENS160_TEST_DEEP_SLEEP = 1 keeps ENS160 in DEEP SLEEP (heater off, no gas data). Normal = 0.
  - APP_LOCAL_CLIMATE_LOG_ENABLED = 1 prints one multi-line [CLIMATE] calibration block every APP_LOCAL_CLIMATE_LOG_PERIOD_MS.
  - APP_SCD41_LOG_ENABLED = 1 keeps SCD41 init/error/recovery messages enabled; measurements are included in [CLIMATE].
  Button mapping (semantic events):
  - UP short   -> APP_INPUT_UP     (same as swipe TOP)
  - DOWN short -> APP_INPUT_DOWN   (same as swipe BOTTOM)
  - DOWN long  -> APP_INPUT_ENTER  (same as swipe RIGHT)
  - UP long    -> APP_INPUT_BACK   (same as swipe LEFT)
  Integration rules:
  - Include after robco_hardware_init.h and app_state.h. Requires SCD41 raw fields/helpers in app_state.h.
  - Call app_local_hw_begin() once in setup() after robco_setup().
  - Call app_local_hw_update() once per loop(), after app_demo_update().
  Change Log:
    v0.6.0-scd41-stage1-serial-r2 - 2026-10-27
    - Added native SCD41 driver on existing Wire1 at fixed address 0x62.
    - Added non-blocking STOP -> REINIT -> START sequence, safe after ESP32-only resets.
    - Added data-ready polling, Sensirion CRC-8 validation and fresh CO2/T/RH Serial logs.
    - SCD41 values remain diagnostic-only; app_state and LOCAL TELEMETRY are unchanged.
    - Preserved AHT21/ENS160/BMP280 fusion, buttons, lamp, battery, NVS and UI behavior.
  v0.5.2-lamp-hf-buzz - 2026-10-11
    - Added high-frequency "bad wiring" buzz to DESK LAMP flicker (per-step jitter depth + random dropouts).
    - Startup ignition rebuilt: dark start, 2..4 buzzing flashes, buzzing dim sag, short settle buzz, steady.
    - Runtime bursts rebuilt: 1..3 buzzing crackles, optional buzzing brown-out sag.
    - Added APP_DESK_LAMP_BUZZ_MIN_MS / MAX_MS / DROPOUT_PCT; flicker buffer raised to 16 steps.
    - Fixed: APP_DESK_LAMP_STARTUP_FLICKER_ENABLED is now defined in the config section.
    - Added [LAMP] ON / OFF Serial log.
  v0.5.1-lamp-startup-flicker - 2026-10-11
    - DESK LAMP starts with a short ignition flicker (flashes, dim sag, full brightness).
    - Added APP_DESK_LAMP_STARTUP_FLICKER_ENABLED. Random runtime flicker unchanged.
  v0.5.0-lamp-flicker-gas-watchdog - 2026-10-11
    - Added DESK LAMP "bad power" flicker effect (random bursts, non-blocking, PWM via analogWrite).
    - Added ENS160 freshness watchdog: stale gas data is no longer shown as current; chip is re-initialized.
    - Added Wire1 bus recovery before begin() and a short Wire1 transaction timeout.
    - Added reset reason line at boot ([LOCAL HW] last reset: ...) for unexpected-reboot diagnostics.
    - [CLIMATE] log prints RH=NO DATA instead of 0.0 % when humidity is unknown; adds gas age.
  v0.4.0-climate-fusion - 2026-10-04
    - UI humidity is AHT21 RH recalculated to BMP280 temperature (Magnus), clamped 0..100 %.
    - ENS160 init with reset + verified OPMODE, runtime mode watchdog, invalid sample rejection,
      TVOC / eCO2 / AQI moving average.
  v0.3.0-bmp280-env-diag - 2026-10-02
    - Added BMP280 driver on Wire1, forced mode, raw environment publishing, [CLIMATE] log.
  v0.2.0-local-peripherals-app-state - 2026-10-01
    - Buttons publish semantic input events to app_state; DESK LAMP intent via app_state.localDevices.
    - Battery percent prefers the AXP2101 fuel gauge and falls back to a resting-voltage curve.
  v0.1.0-local-peripherals - 2026-09-30
    - First draft: buttons, DESK LAMP LED, AHT21/ENS160 drivers on Wire1, battery percent.
*/
#ifndef APP_LOCAL_HW_H
#define APP_LOCAL_HW_H

#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include <esp_system.h>
#include "app_state.h"

// -------------------------------------------------------------
// Pin map (external pads of ESP32-S3-Touch-AMOLED-1.8)
// -------------------------------------------------------------
#ifndef APP_PIN_BUTTON_UP
#define APP_PIN_BUTTON_UP 17
#endif
#ifndef APP_PIN_BUTTON_DOWN
#define APP_PIN_BUTTON_DOWN 18
#endif
#ifndef APP_PIN_DESK_LAMP_LED
#define APP_PIN_DESK_LAMP_LED 40
#endif
#ifndef APP_PIN_SENSOR_SDA
#define APP_PIN_SENSOR_SDA 41
#endif
#ifndef APP_PIN_SENSOR_SCL
#define APP_PIN_SENSOR_SCL 42
#endif
#define APP_SENSOR_I2C_HZ          100000UL
#define APP_SENSOR_I2C_TIMEOUT_MS  20U

// -------------------------------------------------------------
// Feature / diagnostic flags
// -------------------------------------------------------------
#ifndef APP_LOCAL_UI_TEMP_PREFER_BMP280
#define APP_LOCAL_UI_TEMP_PREFER_BMP280 1
#endif
#ifndef APP_LOCAL_RH_FUSION_ENABLED
#define APP_LOCAL_RH_FUSION_ENABLED 1
#endif
#ifndef APP_ENS160_TEST_DEEP_SLEEP
#define APP_ENS160_TEST_DEEP_SLEEP 0
#endif
#ifndef APP_LOCAL_CLIMATE_LOG_ENABLED
#define APP_LOCAL_CLIMATE_LOG_ENABLED 1
#endif
#define APP_LOCAL_CLIMATE_LOG_PERIOD_MS 10000UL
#ifndef APP_SCD41_LOG_ENABLED
#define APP_SCD41_LOG_ENABLED 1
#endif
#ifndef APP_LOCAL_SCD41_STALE_MS
#define APP_LOCAL_SCD41_STALE_MS 15000UL
#endif

// -------------------------------------------------------------
// DESK LAMP flicker effect
// -------------------------------------------------------------
#ifndef APP_DESK_LAMP_FLICKER_ENABLED
#define APP_DESK_LAMP_FLICKER_ENABLED 1
#endif
#ifndef APP_DESK_LAMP_STARTUP_FLICKER_ENABLED
#define APP_DESK_LAMP_STARTUP_FLICKER_ENABLED 1
#endif
#define APP_DESK_LAMP_LEVEL_ON          255U      // PWM 0..255
#define APP_DESK_LAMP_FLICKER_MIN_MS    40000UL   // shortest pause between runtime bursts
#define APP_DESK_LAMP_FLICKER_MAX_MS    150000UL  // longest pause between runtime bursts
#define APP_DESK_LAMP_FLICKER_MAX_STEPS 16U
#define APP_DESK_LAMP_BUZZ_MIN_MS       6L        // fastest re-randomize interval during buzz
#define APP_DESK_LAMP_BUZZ_MAX_MS       22L       // slowest re-randomize interval during buzz
#define APP_DESK_LAMP_BUZZ_DROPOUT_PCT  18U       // chance of a full dropout per buzz tick

// -------------------------------------------------------------
// Climate calibration
// -------------------------------------------------------------
#define APP_LOCAL_BMP280_TEMP_OFFSET_CX100 0
#define APP_LOCAL_RH_FUSION_MAX_DT_CX10    80

// -------------------------------------------------------------
// Button timing
// -------------------------------------------------------------
#define APP_BUTTON_DEBOUNCE_MS   30UL
#define APP_BUTTON_LONG_PRESS_MS 600UL

// -------------------------------------------------------------
// AHT21 / ENS160 constants
// -------------------------------------------------------------
#define APP_AHT21_ADDRESS            0x38U
#define APP_ENS160_ADDRESS_LOW       0x52U
#define APP_ENS160_ADDRESS_HIGH      0x53U
#define APP_ENS160_PART_ID           0x0160U
#define APP_ENS160_REG_PART_ID       0x00U
#define APP_ENS160_REG_OPMODE        0x10U
#define APP_ENS160_REG_TEMP_IN       0x13U
#define APP_ENS160_REG_STATUS        0x20U
#define APP_ENS160_REG_DATA_AQI      0x21U
#define APP_ENS160_OPMODE_DEEP_SLEEP 0x00U
#define APP_ENS160_OPMODE_IDLE       0x01U
#define APP_ENS160_OPMODE_STANDARD   0x02U
#define APP_ENS160_OPMODE_RESET      0xF0U
#define APP_ENS160_STATUS_NEWDAT     0x02U
#define APP_ENS160_VALIDITY_NORMAL   0U
#define APP_ENS160_VALIDITY_WARMUP   1U
#define APP_ENS160_VALIDITY_INITIAL  2U
#define APP_ENS160_VALIDITY_INVALID  3U
#define APP_ENS160_ECO2_MIN_PPM      400U
#define APP_ENS160_MODE_RETRIES      3U
#define APP_ENS160_MODE_CHECK_MS     60000UL
#define APP_ENS160_SMOOTH_SAMPLES    30U
#define APP_ENS160_STALE_MS          30000UL   // no valid sample for this long -> stale
#define APP_ENS160_STALE_GRACE_MS    240000UL  // ignore staleness during first 4 min after init (warm-up)

// -------------------------------------------------------------
// BMP280 constants
// -------------------------------------------------------------
#define APP_BMP280_ADDRESS_PRIMARY   0x76U
#define APP_BMP280_ADDRESS_SECONDARY 0x77U
#define APP_BMP280_REG_CALIB         0x88U
#define APP_BMP280_REG_CHIP_ID       0xD0U
#define APP_BMP280_REG_RESET         0xE0U
#define APP_BMP280_REG_CTRL_MEAS     0xF4U
#define APP_BMP280_REG_CONFIG        0xF5U
#define APP_BMP280_REG_DATA          0xF7U
#define APP_BMP280_RESET_CMD         0xB6U
#define APP_BMP280_CHIP_ID           0x58U
#define APP_BME280_CHIP_ID           0x60U
#define APP_BMP280_CTRL_SLEEP        0x54U
#define APP_BMP280_CTRL_FORCED       0x55U
#define APP_BMP280_CONFIG_VALUE      0x08U
#define APP_BMP280_PRESSURE_MIN_PA   30000UL
#define APP_BMP280_PRESSURE_MAX_PA   110000UL

// -------------------------------------------------------------
// SCD41 true CO2 sensor - native SCD4x protocol
// -------------------------------------------------------------
#define APP_SCD41_ADDRESS                    0x62U
#define APP_SCD41_CMD_START_PERIODIC         0x21B1U
#define APP_SCD41_CMD_STOP_PERIODIC          0x3F86U
#define APP_SCD41_CMD_REINIT                 0x3646U
#define APP_SCD41_CMD_GET_DATA_READY         0xE4B8U
#define APP_SCD41_CMD_READ_MEASUREMENT       0xEC05U
#define APP_SCD41_STOP_WAIT_MS               500UL
#define APP_SCD41_REINIT_WAIT_MS             20UL
#define APP_SCD41_COMMAND_WAIT_MS            2UL
#define APP_SCD41_POLL_MS                    1000UL
#define APP_SCD41_MAX_FAILS                  3U

// -------------------------------------------------------------
// Sensor cycle timing
// -------------------------------------------------------------


#define APP_LOCAL_SENSOR_PERIOD_MS 1000UL
#define APP_LOCAL_MEASURE_WAIT_MS  90UL
#define APP_LOCAL_SENSOR_RETRY_MS  10000UL
#define APP_LOCAL_SENSOR_MAX_FAILS 3U

// -------------------------------------------------------------
// Battery percent
// -------------------------------------------------------------
#ifndef APP_BATTERY_USE_PMU_GAUGE
#define APP_BATTERY_USE_PMU_GAUGE 1
#endif
#define APP_BATTERY_REFRESH_MS     1000UL
#define APP_BATTERY_PRESENT_MIN_MV 2500U

// =============================================================
// Buttons
// =============================================================
struct AppLocalButton {
  uint8_t pin;
  bool rawPressed;
  bool stablePressed;
  uint32_t rawChangeMs;
  uint32_t pressStartMs;
  bool longFired;
  bool ignoreUntilRelease;
  AppInputEvent shortEvent;
  AppInputEvent longEvent;
};

static AppLocalButton g_local_button_up = { APP_PIN_BUTTON_UP, false, false, 0, 0, false, false, APP_INPUT_UP, APP_INPUT_BACK };
static AppLocalButton g_local_button_down = { APP_PIN_BUTTON_DOWN, false, false, 0, 0, false, false, APP_INPUT_DOWN, APP_INPUT_ENTER };

static void app_local_button_begin(AppLocalButton &button) {
  pinMode(button.pin, INPUT_PULLUP);
  bool pressed = digitalRead(button.pin) == LOW;
  button.rawPressed = pressed;
  button.stablePressed = pressed;
  button.rawChangeMs = millis();
  button.pressStartMs = millis();
  button.longFired = false;
  button.ignoreUntilRelease = pressed;
}

static void app_local_button_update(AppLocalButton &button, uint32_t now) {
  bool raw = digitalRead(button.pin) == LOW;
  if (raw != button.rawPressed) {
    button.rawPressed = raw;
    button.rawChangeMs = now;
    return;
  }
  if (now - button.rawChangeMs < APP_BUTTON_DEBOUNCE_MS) return;

  if (raw != button.stablePressed) {
    button.stablePressed = raw;
    if (raw) {
      button.pressStartMs = now;
      button.longFired = false;
    } else {
      if (!button.ignoreUntilRelease && !button.longFired) app_state_push_input(button.shortEvent);
      button.ignoreUntilRelease = false;
    }
    return;
  }

  if (button.stablePressed && !button.longFired && !button.ignoreUntilRelease &&
      (now - button.pressStartMs) >= APP_BUTTON_LONG_PRESS_MS) {
    button.longFired = true;
    app_state_push_input(button.longEvent);
  }
}

// =============================================================
// Local DESK LAMP LED (ignition + random "bad wiring" flicker with high-frequency buzz)
// =============================================================
static bool g_local_desk_lamp_on = false;
static int16_t g_local_desk_lamp_written_level = -1;

// level: base brightness; durationMs: step length; buzz: high-frequency jitter depth (0 = steady).
struct AppLampFlickerStep { uint8_t level; uint16_t durationMs; uint8_t buzz; };
static AppLampFlickerStep g_lamp_flicker_steps[APP_DESK_LAMP_FLICKER_MAX_STEPS];
static uint8_t g_lamp_flicker_count = 0;
static uint8_t g_lamp_flicker_index = 0;
static bool g_lamp_flicker_active = false;
static uint32_t g_lamp_flicker_step_start_ms = 0;
static uint32_t g_lamp_flicker_next_ms = 0;
static uint32_t g_lamp_buzz_next_ms = 0;

static void app_local_lamp_write(uint8_t level) {
  if ((int16_t)level == g_local_desk_lamp_written_level) return;
  analogWrite(APP_PIN_DESK_LAMP_LED, level);
  g_local_desk_lamp_written_level = level;
}

static void app_local_lamp_schedule_next(uint32_t now) {
  g_lamp_flicker_next_ms = now + (uint32_t)random((long)APP_DESK_LAMP_FLICKER_MIN_MS, (long)APP_DESK_LAMP_FLICKER_MAX_MS);
}

static void app_local_lamp_add_step(uint8_t level, uint16_t durationMs, uint8_t buzz) {
  if (g_lamp_flicker_count >= APP_DESK_LAMP_FLICKER_MAX_STEPS) return;
  g_lamp_flicker_steps[g_lamp_flicker_count++] = { level, durationMs, buzz };
}

// High-frequency crackle: random level inside [level - buzz .. level] with short dropouts to 0.
static void app_local_lamp_buzz_tick(const AppLampFlickerStep &step, uint32_t now) {
  if (step.buzz == 0U) return;
  if ((int32_t)(now - g_lamp_buzz_next_ms) < 0) return;
  g_lamp_buzz_next_ms = now + (uint32_t)random(APP_DESK_LAMP_BUZZ_MIN_MS, APP_DESK_LAMP_BUZZ_MAX_MS + 1L);
  uint8_t level;
  if ((uint8_t)random(0, 100) < APP_DESK_LAMP_BUZZ_DROPOUT_PCT) {
    level = 0;
  } else {
    int16_t low = (int16_t)step.level - (int16_t)step.buzz;
    if (low < 0) low = 0;
    level = (uint8_t)random((long)low, (long)step.level + 1L);
  }
  app_local_lamp_write(level);
}

// Runtime burst: 1..3 buzzing crackles, optional buzzing brown-out sag, always ends at full brightness.
static void app_local_lamp_build_burst() {
  g_lamp_flicker_count = 0;
  uint8_t crackles = (uint8_t)random(1, 4);
  for (uint8_t i = 0; i < crackles; ++i) {
    app_local_lamp_add_step(APP_DESK_LAMP_LEVEL_ON, (uint16_t)random(40, 220), (uint8_t)random(120, 256));
    app_local_lamp_add_step(APP_DESK_LAMP_LEVEL_ON, (uint16_t)random(60, 400), 0);
  }
  if (random(0, 100) < 30) {
    app_local_lamp_add_step((uint8_t)random(80, 170), (uint16_t)random(250, 700), 50);
  }
  app_local_lamp_add_step(APP_DESK_LAMP_LEVEL_ON, 0, 0);
  g_lamp_flicker_index = 0;
}

// Startup ignition: dark start, 2..4 buzzing flashes with dark gaps, buzzing dim sag, short settle buzz, steady.
static void app_local_lamp_build_startup_burst() {
  g_lamp_flicker_count = 0;
  app_local_lamp_add_step(0, (uint16_t)random(150, 350), 0);
  uint8_t flashes = (uint8_t)random(2, 5);
  for (uint8_t i = 0; i < flashes; ++i) {
    app_local_lamp_add_step(APP_DESK_LAMP_LEVEL_ON, (uint16_t)random(60, 220), 255);
    app_local_lamp_add_step(0, (uint16_t)random(80, 300), 0);
  }
  app_local_lamp_add_step((uint8_t)random(90, 170), (uint16_t)random(300, 700), 60);
  app_local_lamp_add_step(APP_DESK_LAMP_LEVEL_ON, (uint16_t)random(150, 300), 40);
  app_local_lamp_add_step(APP_DESK_LAMP_LEVEL_ON, 0, 0);
  g_lamp_flicker_index = 0;
}

static void app_local_lamp_start_burst(uint32_t now) {
  g_lamp_flicker_active = true;
  g_lamp_flicker_step_start_ms = now;
  g_lamp_buzz_next_ms = now;
  app_local_lamp_write(g_lamp_flicker_steps[0].level);
}

static void app_local_desk_lamp_update(uint32_t now) {
  if (app_state_take_local_desk_lamp_toggle()) {
    g_local_desk_lamp_on = !g_local_desk_lamp_on;
    g_lamp_flicker_active = false;
    if (g_local_desk_lamp_on) {
      app_local_lamp_schedule_next(now);
#if APP_DESK_LAMP_FLICKER_ENABLED && APP_DESK_LAMP_STARTUP_FLICKER_ENABLED
      app_local_lamp_build_startup_burst();
      app_local_lamp_start_burst(now);
      USBSerial.printf("[LAMP] ON -> startup flicker, %u steps\n", (unsigned int)g_lamp_flicker_count);
#else
      USBSerial.println("[LAMP] ON");
#endif
    } else {
      USBSerial.println("[LAMP] OFF");
    }
  }

  if (!app_state_settings().demoDeskLampEnabled) {
    const AppLightState &lights = app_state_get().lights;
    if (!lights.deskLampKnown || lights.deskLampOn != g_local_desk_lamp_on) {
      app_state_set_desk_lamp_status(true, g_local_desk_lamp_on);
    }
  }

  if (!g_local_desk_lamp_on) {
    app_local_lamp_write(0);
    return;
  }

#if APP_DESK_LAMP_FLICKER_ENABLED
  if (!g_lamp_flicker_active && (int32_t)(now - g_lamp_flicker_next_ms) >= 0) {
    app_local_lamp_build_burst();
    app_local_lamp_start_burst(now);
  }
  if (g_lamp_flicker_active) {
    const AppLampFlickerStep &step = g_lamp_flicker_steps[g_lamp_flicker_index];
    if ((now - g_lamp_flicker_step_start_ms) >= step.durationMs) {
      g_lamp_flicker_index++;
      g_lamp_flicker_step_start_ms = now;
      g_lamp_buzz_next_ms = now;
      if (g_lamp_flicker_index >= g_lamp_flicker_count) {
        g_lamp_flicker_active = false;
        app_local_lamp_write(APP_DESK_LAMP_LEVEL_ON);
        app_local_lamp_schedule_next(now);
        return;
      }
      app_local_lamp_write(g_lamp_flicker_steps[g_lamp_flicker_index].level);
    } else {
      app_local_lamp_buzz_tick(step, now);
    }
    return;
  }
#endif
  app_local_lamp_write(APP_DESK_LAMP_LEVEL_ON);
}

// =============================================================
// Sensor I2C helpers (Wire1 only)
// =============================================================
static bool g_local_sensor_bus_ready = false;

// Releases a slave that holds SDA low after an interrupted transfer (9 clocks + STOP).
static void app_local_sensor_bus_recover() {
  pinMode(APP_PIN_SENSOR_SDA, INPUT_PULLUP);
  pinMode(APP_PIN_SENSOR_SCL, OUTPUT_OPEN_DRAIN);
  digitalWrite(APP_PIN_SENSOR_SCL, HIGH);
  delayMicroseconds(10);
  for (uint8_t i = 0; i < 9 && digitalRead(APP_PIN_SENSOR_SDA) == LOW; ++i) {
    digitalWrite(APP_PIN_SENSOR_SCL, LOW);
    delayMicroseconds(10);
    digitalWrite(APP_PIN_SENSOR_SCL, HIGH);
    delayMicroseconds(10);
  }
  pinMode(APP_PIN_SENSOR_SDA, OUTPUT_OPEN_DRAIN);
  digitalWrite(APP_PIN_SENSOR_SDA, LOW);
  delayMicroseconds(10);
  digitalWrite(APP_PIN_SENSOR_SDA, HIGH);  // STOP condition
  delayMicroseconds(10);
  pinMode(APP_PIN_SENSOR_SDA, INPUT);
  pinMode(APP_PIN_SENSOR_SCL, INPUT);
}

static bool app_local_sensor_probe(uint8_t address) {
  Wire1.beginTransmission(address);
  return Wire1.endTransmission() == 0;
}

static bool app_local_sensor_write(uint8_t address, const uint8_t *data, uint8_t length) {
  Wire1.beginTransmission(address);
  Wire1.write(data, length);
  return Wire1.endTransmission() == 0;
}

static bool app_local_sensor_write_reg(uint8_t address, uint8_t reg, uint8_t value) {
  const uint8_t buffer[2] = { reg, value };
  return app_local_sensor_write(address, buffer, sizeof(buffer));
}

static bool app_local_sensor_read(uint8_t address, uint8_t *out, uint8_t length) {
  if (Wire1.requestFrom((uint8_t)address, (uint8_t)length) != length) {
    while (Wire1.available()) Wire1.read();
    return false;
  }
  for (uint8_t i = 0; i < length; ++i) out[i] = (uint8_t)Wire1.read();
  return true;
}

static bool app_local_sensor_read_reg(uint8_t address, uint8_t reg, uint8_t *out, uint8_t length) {
  Wire1.beginTransmission(address);
  Wire1.write(reg);
  if (Wire1.endTransmission(false) != 0) return false;
  return app_local_sensor_read(address, out, length);
}

// =============================================================
// SCD41 true CO2 / internal temperature / internal humidity
// Stage 1: diagnostic values and Serial logs only; no app_state write yet.
// =============================================================
enum AppScd41Phase : uint8_t {
  APP_SCD41_PHASE_OFFLINE = 0,
  APP_SCD41_PHASE_WAIT_STOP,
  APP_SCD41_PHASE_WAIT_REINIT,
  APP_SCD41_PHASE_IDLE,
  APP_SCD41_PHASE_WAIT_READY_STATUS,
  APP_SCD41_PHASE_WAIT_MEASUREMENT
};

static bool g_scd41_present = false;
static bool g_scd41_running = false;
static uint8_t g_scd41_fail_count = 0U;
static AppScd41Phase g_scd41_phase = APP_SCD41_PHASE_OFFLINE;
static uint32_t g_scd41_phase_ms = 0U;
static uint32_t g_scd41_last_poll_ms = 0U;
static uint16_t g_scd41_co2_ppm = 0U;
static int16_t g_scd41_temp_cx100 = 0;
static uint16_t g_scd41_hum_rh_x100 = 0U;

static uint8_t app_scd41_crc8(const uint8_t *data, uint8_t length) {
  uint8_t crc = 0xFFU;
  for (uint8_t i = 0U; i < length; ++i) {
    crc ^= data[i];
    for (uint8_t bit = 0U; bit < 8U; ++bit) {
      crc = (crc & 0x80U) ? (uint8_t)((crc << 1U) ^ 0x31U) : (uint8_t)(crc << 1U);
    }
  }
  return crc;
}

static bool app_scd41_word_valid(const uint8_t *data) {
  return data != nullptr && app_scd41_crc8(data, 2U) == data[2];
}

static uint16_t app_scd41_word(const uint8_t *data) {
  return ((uint16_t)data[0] << 8U) | (uint16_t)data[1];
}

static bool app_scd41_write_command(uint16_t command) {
  const uint8_t bytes[2] = {
    (uint8_t)(command >> 8U),
    (uint8_t)(command & 0xFFU)
  };
  return app_local_sensor_write(APP_SCD41_ADDRESS, bytes, sizeof(bytes));
}

static void app_scd41_register_failure(const char *operation) {
  if (g_scd41_fail_count < 255U) g_scd41_fail_count++;
#if APP_SCD41_LOG_ENABLED
  USBSerial.printf("[SCD41] %s failed (consecutive=%u)\n",
                   operation != nullptr ? operation : "I2C",
                   (unsigned int)g_scd41_fail_count);
#endif
  if (g_scd41_fail_count >= APP_SCD41_MAX_FAILS) {
    g_scd41_present = false;
    g_scd41_running = false;
    g_scd41_phase = APP_SCD41_PHASE_OFFLINE;
    app_state_invalidate_scd41();
#if APP_SCD41_LOG_ENABLED
    USBSerial.println("[SCD41] OFFLINE; existing 10 s sensor retry will re-detect 0x62");
#endif
  }
}

static bool app_scd41_init() {
  g_scd41_running = false;
  g_scd41_fail_count = 0U;
  g_scd41_phase = APP_SCD41_PHASE_OFFLINE;

  if (!app_local_sensor_probe(APP_SCD41_ADDRESS)) {
    g_scd41_present = false;
    app_state_invalidate_scd41();
#if APP_SCD41_LOG_ENABLED
    USBSerial.println("[SCD41 INIT] address=0x62 bus=Wire1 status=NOT FOUND");
#endif
    return false;
  }

  g_scd41_present = true;

  // STOP is acknowledged when the sensor is already measuring. It may NACK in IDLE;
  // that is acceptable because REINIT after the mandatory wait establishes a known state.
  (void)app_scd41_write_command(APP_SCD41_CMD_STOP_PERIODIC);
  g_scd41_phase = APP_SCD41_PHASE_WAIT_STOP;
  g_scd41_phase_ms = millis();
#if APP_SCD41_LOG_ENABLED
  USBSerial.println("[SCD41 INIT] address=0x62 bus=Wire1 status=DETECTED initializing");
#endif
  return true;
}

static void app_scd41_log_measurement() {
  // Fresh SCD41 values are printed by the periodic [CLIMATE][SCD41] calibration line.
  // Keep this hook so the driver flow remains unchanged and easy to re-enable for debugging.
}


static void app_scd41_update(uint32_t now) {
  if (!g_scd41_present) return;

  if (g_scd41_phase == APP_SCD41_PHASE_WAIT_STOP) {
    if ((now - g_scd41_phase_ms) < APP_SCD41_STOP_WAIT_MS) return;
    if (!app_scd41_write_command(APP_SCD41_CMD_REINIT)) {
      app_scd41_register_failure("REINIT command");
      return;
    }
    g_scd41_phase = APP_SCD41_PHASE_WAIT_REINIT;
    g_scd41_phase_ms = now;
    return;
  }

  if (g_scd41_phase == APP_SCD41_PHASE_WAIT_REINIT) {
    if ((now - g_scd41_phase_ms) < APP_SCD41_REINIT_WAIT_MS) return;
    if (!app_scd41_write_command(APP_SCD41_CMD_START_PERIODIC)) {
      app_scd41_register_failure("START PERIODIC command");
      return;
    }
    g_scd41_running = true;
    g_scd41_fail_count = 0U;
    g_scd41_phase = APP_SCD41_PHASE_IDLE;
    g_scd41_last_poll_ms = now;
#if APP_SCD41_LOG_ENABLED
    USBSerial.println("[SCD41 INIT] address=0x62 bus=Wire1 status=OK mode=PERIODIC first_sample~5s");
#endif
    return;
  }

  if (!g_scd41_running) return;

  if (g_scd41_phase == APP_SCD41_PHASE_WAIT_READY_STATUS) {
    if ((now - g_scd41_phase_ms) < APP_SCD41_COMMAND_WAIT_MS) return;
    uint8_t data[3] = { 0U, 0U, 0U };
    g_scd41_phase = APP_SCD41_PHASE_IDLE;
    if (!app_local_sensor_read(APP_SCD41_ADDRESS, data, sizeof(data)) || !app_scd41_word_valid(data)) {
      app_scd41_register_failure("DATA READY read/CRC");
      return;
    }
    g_scd41_fail_count = 0U;
    if ((app_scd41_word(data) & 0x07FFU) == 0U) return;
    if (!app_scd41_write_command(APP_SCD41_CMD_READ_MEASUREMENT)) {
      app_scd41_register_failure("READ MEASUREMENT command");
      return;
    }
    g_scd41_phase = APP_SCD41_PHASE_WAIT_MEASUREMENT;
    g_scd41_phase_ms = now;
    return;
  }

  if (g_scd41_phase == APP_SCD41_PHASE_WAIT_MEASUREMENT) {
    if ((now - g_scd41_phase_ms) < APP_SCD41_COMMAND_WAIT_MS) return;
    uint8_t data[9] = { 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U };
    g_scd41_phase = APP_SCD41_PHASE_IDLE;
    if (!app_local_sensor_read(APP_SCD41_ADDRESS, data, sizeof(data)) ||
        !app_scd41_word_valid(&data[0]) ||
        !app_scd41_word_valid(&data[3]) ||
        !app_scd41_word_valid(&data[6])) {
      app_scd41_register_failure("MEASUREMENT read/CRC");
      return;
    }

    const uint16_t co2 = app_scd41_word(&data[0]);
    const uint16_t rawTemp = app_scd41_word(&data[3]);
    const uint16_t rawHum = app_scd41_word(&data[6]);
    const int32_t tempCx100 = -4500L +
      (int32_t)(((uint32_t)17500UL * rawTemp + 32767UL) / 65535UL);
    uint32_t humX100 = ((uint32_t)10000UL * rawHum + 32767UL) / 65535UL;
    if (humX100 > 10000UL) humX100 = 10000UL;

    if (co2 == 0U || tempCx100 < -4500L || tempCx100 > 13000L) {
      app_scd41_register_failure("MEASUREMENT range");
      return;
    }

    g_scd41_co2_ppm = co2;
    g_scd41_temp_cx100 = (int16_t)tempCx100;
    g_scd41_hum_rh_x100 = (uint16_t)humX100;
    g_scd41_fail_count = 0U;

    app_state_apply_scd41_sample(
      g_scd41_co2_ppm,
      g_scd41_temp_cx100,
      g_scd41_hum_rh_x100,
      now
    );

    app_scd41_log_measurement();
    return;
  }

  if ((now - g_scd41_last_poll_ms) < APP_SCD41_POLL_MS) return;
  g_scd41_last_poll_ms = now;
  if (!app_scd41_write_command(APP_SCD41_CMD_GET_DATA_READY)) {
    app_scd41_register_failure("DATA READY command");
    return;
  }
  g_scd41_phase = APP_SCD41_PHASE_WAIT_READY_STATUS;
  g_scd41_phase_ms = now;
}

static void app_scd41_stale_watchdog(uint32_t now) {
  const AppLocalEnvRawState &env = app_state_local_env();
  if (!env.scd41Known) return;
  if (env.scd41LastSampleMs == 0U) {
    app_state_invalidate_scd41();
    return;
  }
  if ((now - env.scd41LastSampleMs) < APP_LOCAL_SCD41_STALE_MS) return;

  app_state_invalidate_scd41();
#if APP_SCD41_LOG_ENABLED
  USBSerial.printf("[SCD41] status=STALE age=%lus app_state invalidated\n",
                   (unsigned long)((now - env.scd41LastSampleMs) / 1000UL));
#endif
}

// =============================================================
// AHT21 temperature / humidity (raw, heated by ENS160)
// =============================================================
static bool g_aht21_present = false;
static uint8_t g_aht21_fail_count = 0;
static bool g_local_temp_known = false;
static bool g_local_hum_known = false;
static int16_t g_local_temp_cx10 = 0;
static uint16_t g_local_hum_x10 = 0;

static bool app_aht21_init() {
  if (!app_local_sensor_probe(APP_AHT21_ADDRESS)) return false;
  uint8_t status = 0;
  if (!app_local_sensor_read(APP_AHT21_ADDRESS, &status, 1)) return false;
  if ((status & 0x08U) == 0U) {
    const uint8_t initCmd[3] = { 0xBE, 0x08, 0x00 };
    if (!app_local_sensor_write(APP_AHT21_ADDRESS, initCmd, sizeof(initCmd))) return false;
    delay(10);
  }
  return true;
}

static bool app_aht21_trigger() {
  const uint8_t measureCmd[3] = { 0xAC, 0x33, 0x00 };
  return app_local_sensor_write(APP_AHT21_ADDRESS, measureCmd, sizeof(measureCmd));
}

static bool app_aht21_read(int16_t *temperatureCx10, uint16_t *humidityRhX10) {
  uint8_t data[6];
  if (!app_local_sensor_read(APP_AHT21_ADDRESS, data, sizeof(data))) return false;
  if ((data[0] & 0x80U) != 0U) return false;
  uint32_t rawHum = ((uint32_t)data[1] << 12) | ((uint32_t)data[2] << 4) | ((uint32_t)data[3] >> 4);
  uint32_t rawTemp = (((uint32_t)data[3] & 0x0FU) << 16) | ((uint32_t)data[4] << 8) | (uint32_t)data[5];
  int32_t tempCx10 = (int32_t)(((uint64_t)rawTemp * 2000ULL) >> 20) - 500;
  uint32_t humX10 = (uint32_t)(((uint64_t)rawHum * 1000ULL) >> 20);
  if (humX10 > 1000U) humX10 = 1000U;
  *temperatureCx10 = (int16_t)tempCx10;
  *humidityRhX10 = (uint16_t)humX10;
  return true;
}

static void app_aht21_register_failure() {
  if (++g_aht21_fail_count >= APP_LOCAL_SENSOR_MAX_FAILS) {
    g_aht21_present = false;
    g_local_temp_known = false;
    g_local_hum_known = false;
  }
}

// =============================================================
// BMP280 pressure / temperature
// =============================================================
struct AppBmp280Calib {
  uint16_t t1; int16_t t2; int16_t t3;
  uint16_t p1; int16_t p2; int16_t p3; int16_t p4; int16_t p5; int16_t p6; int16_t p7; int16_t p8; int16_t p9;
};

static bool g_bmp280_present = false;
static uint8_t g_bmp280_address = 0;
static uint8_t g_bmp280_chip_id = 0;
static uint8_t g_bmp280_fail_count = 0;
static AppBmp280Calib g_bmp280_calib;
static bool g_bmp280_known = false;
static int16_t g_bmp280_temp_cx100 = 0;
static uint32_t g_bmp280_pressure_pa = 0;

static uint16_t app_bmp280_u16(const uint8_t *p) { return (uint16_t)p[0] | ((uint16_t)p[1] << 8); }
static int16_t app_bmp280_s16(const uint8_t *p) { return (int16_t)app_bmp280_u16(p); }

static bool app_bmp280_init_at(uint8_t address) {
  if (!app_local_sensor_probe(address)) return false;
  uint8_t chipId = 0;
  if (!app_local_sensor_read_reg(address, APP_BMP280_REG_CHIP_ID, &chipId, 1)) return false;
  bool isBmp = chipId == APP_BMP280_CHIP_ID || chipId == 0x56U || chipId == 0x57U;
  bool isBme = chipId == APP_BME280_CHIP_ID;
  if (!isBmp && !isBme) return false;

  if (!app_local_sensor_write_reg(address, APP_BMP280_REG_RESET, APP_BMP280_RESET_CMD)) return false;
  delay(5);

  uint8_t calib[24];
  if (!app_local_sensor_read_reg(address, APP_BMP280_REG_CALIB, calib, sizeof(calib))) return false;
  g_bmp280_calib.t1 = app_bmp280_u16(&calib[0]);
  g_bmp280_calib.t2 = app_bmp280_s16(&calib[2]);
  g_bmp280_calib.t3 = app_bmp280_s16(&calib[4]);
  g_bmp280_calib.p1 = app_bmp280_u16(&calib[6]);
  g_bmp280_calib.p2 = app_bmp280_s16(&calib[8]);
  g_bmp280_calib.p3 = app_bmp280_s16(&calib[10]);
  g_bmp280_calib.p4 = app_bmp280_s16(&calib[12]);
  g_bmp280_calib.p5 = app_bmp280_s16(&calib[14]);
  g_bmp280_calib.p6 = app_bmp280_s16(&calib[16]);
  g_bmp280_calib.p7 = app_bmp280_s16(&calib[18]);
  g_bmp280_calib.p8 = app_bmp280_s16(&calib[20]);
  g_bmp280_calib.p9 = app_bmp280_s16(&calib[22]);
  if (g_bmp280_calib.t1 == 0U || g_bmp280_calib.p1 == 0U) return false;

  if (!app_local_sensor_write_reg(address, APP_BMP280_REG_CTRL_MEAS, APP_BMP280_CTRL_SLEEP)) return false;
  if (!app_local_sensor_write_reg(address, APP_BMP280_REG_CONFIG, APP_BMP280_CONFIG_VALUE)) return false;

  g_bmp280_address = address;
  g_bmp280_chip_id = chipId;
  return true;
}

static bool app_bmp280_init() {
  if (app_bmp280_init_at(APP_BMP280_ADDRESS_PRIMARY)) return true;
  return app_bmp280_init_at(APP_BMP280_ADDRESS_SECONDARY);
}

static bool app_bmp280_trigger() {
  return app_local_sensor_write_reg(g_bmp280_address, APP_BMP280_REG_CTRL_MEAS, APP_BMP280_CTRL_FORCED);
}

static bool app_bmp280_read(int16_t *temperatureCx100, uint32_t *pressurePa) {
  uint8_t data[6];
  if (!app_local_sensor_read_reg(g_bmp280_address, APP_BMP280_REG_DATA, data, sizeof(data))) return false;
  int32_t adcP = ((int32_t)data[0] << 12) | ((int32_t)data[1] << 4) | ((int32_t)data[2] >> 4);
  int32_t adcT = ((int32_t)data[3] << 12) | ((int32_t)data[4] << 4) | ((int32_t)data[5] >> 4);
  if (adcT == 0x80000 || adcP == 0x80000) return false;

  const AppBmp280Calib &c = g_bmp280_calib;
  int32_t var1 = ((((adcT >> 3) - ((int32_t)c.t1 << 1))) * ((int32_t)c.t2)) >> 11;
  int32_t var2 = (((((adcT >> 4) - ((int32_t)c.t1)) * ((adcT >> 4) - ((int32_t)c.t1))) >> 12) * ((int32_t)c.t3)) >> 14;
  int32_t tFine = var1 + var2;
  int32_t tCx100 = (tFine * 5 + 128) >> 8;

  int64_t p1 = ((int64_t)tFine) - 128000;
  int64_t p2 = p1 * p1 * (int64_t)c.p6;
  p2 = p2 + ((p1 * (int64_t)c.p5) << 17);
  p2 = p2 + (((int64_t)c.p4) << 35);
  p1 = ((p1 * p1 * (int64_t)c.p3) >> 8) + ((p1 * (int64_t)c.p2) << 12);
  p1 = (((((int64_t)1) << 47) + p1)) * ((int64_t)c.p1) >> 33;
  if (p1 == 0) return false;
  int64_t p = 1048576 - adcP;
  p = (((p << 31) - p2) * 3125) / p1;
  p1 = (((int64_t)c.p9) * (p >> 13) * (p >> 13)) >> 25;
  p2 = (((int64_t)c.p8) * p) >> 19;
  p = ((p + p1 + p2) >> 8) + (((int64_t)c.p7) << 4);
  uint32_t pa = (uint32_t)(p / 256);

  if (tCx100 < -4000 || tCx100 > 8500) return false;
  if (pa < APP_BMP280_PRESSURE_MIN_PA || pa > APP_BMP280_PRESSURE_MAX_PA) return false;
  *temperatureCx100 = (int16_t)tCx100;
  *pressurePa = pa;
  return true;
}

static void app_bmp280_register_failure() {
  if (++g_bmp280_fail_count >= APP_LOCAL_SENSOR_MAX_FAILS) {
    g_bmp280_present = false;
    g_bmp280_known = false;
  }
}

// =============================================================
// ENS160 air quality
// =============================================================
static bool g_ens160_present = false;
static uint8_t g_ens160_address = 0;
static uint8_t g_ens160_fail_count = 0;
static uint8_t g_ens160_last_validity = APP_ENS160_VALIDITY_INVALID;
static uint32_t g_ens160_last_mode_check_ms = 0;
static uint16_t g_ens160_mode_recoveries = 0;
static uint16_t g_ens160_stale_recoveries = 0;
static uint32_t g_ens160_init_ms = 0;
static uint32_t g_ens160_last_valid_ms = 0;
static bool g_ens160_fresh = false;

static bool g_ens160_raw_known = false;
static uint16_t g_ens160_eco2_ppm = 0;
static uint16_t g_ens160_tvoc_ppb = 0;
static uint8_t g_ens160_aqi = 0;

static uint16_t g_ens160_ring_eco2[APP_ENS160_SMOOTH_SAMPLES];
static uint16_t g_ens160_ring_tvoc[APP_ENS160_SMOOTH_SAMPLES];
static uint8_t g_ens160_ring_aqi[APP_ENS160_SMOOTH_SAMPLES];
static uint8_t g_ens160_ring_count = 0;
static uint8_t g_ens160_ring_head = 0;
static uint16_t g_ens160_avg_eco2 = 0;
static uint16_t g_ens160_avg_tvoc = 0;
static uint8_t g_ens160_avg_aqi = 0;

static void app_ens160_smoothing_reset() {
  g_ens160_ring_count = 0;
  g_ens160_ring_head = 0;
  g_ens160_raw_known = false;
  g_ens160_fresh = false;
}

static void app_ens160_smoothing_push(uint16_t eco2, uint16_t tvoc, uint8_t aqi) {
  g_ens160_ring_eco2[g_ens160_ring_head] = eco2;
  g_ens160_ring_tvoc[g_ens160_ring_head] = tvoc;
  g_ens160_ring_aqi[g_ens160_ring_head] = aqi;
  g_ens160_ring_head = (uint8_t)((g_ens160_ring_head + 1U) % APP_ENS160_SMOOTH_SAMPLES);
  if (g_ens160_ring_count < APP_ENS160_SMOOTH_SAMPLES) g_ens160_ring_count++;

  uint32_t sumEco2 = 0, sumTvoc = 0, sumAqi = 0;
  for (uint8_t i = 0; i < g_ens160_ring_count; ++i) {
    sumEco2 += g_ens160_ring_eco2[i];
    sumTvoc += g_ens160_ring_tvoc[i];
    sumAqi += g_ens160_ring_aqi[i];
  }
  g_ens160_avg_eco2 = (uint16_t)((sumEco2 + g_ens160_ring_count / 2U) / g_ens160_ring_count);
  g_ens160_avg_tvoc = (uint16_t)((sumTvoc + g_ens160_ring_count / 2U) / g_ens160_ring_count);
  g_ens160_avg_aqi = (uint8_t)((sumAqi + g_ens160_ring_count / 2U) / g_ens160_ring_count);
}

static bool app_ens160_read_opmode(uint8_t address, uint8_t *mode) {
  return app_local_sensor_read_reg(address, APP_ENS160_REG_OPMODE, mode, 1);
}

static bool app_ens160_set_mode_verified(uint8_t address, uint8_t mode) {
  for (uint8_t attempt = 0; attempt < APP_ENS160_MODE_RETRIES; ++attempt) {
    if (app_local_sensor_write_reg(address, APP_ENS160_REG_OPMODE, mode)) {
      delay(20);
      uint8_t readBack = 0xFF;
      if (app_ens160_read_opmode(address, &readBack) && readBack == mode) return true;
    }
    delay(20);
  }
  return false;
}

static bool app_ens160_init_at(uint8_t address) {
  if (!app_local_sensor_probe(address)) return false;
  app_local_sensor_write_reg(address, APP_ENS160_REG_OPMODE, APP_ENS160_OPMODE_RESET);
  delay(20);
  if (!app_ens160_set_mode_verified(address, APP_ENS160_OPMODE_IDLE)) {
    USBSerial.printf("[LOCAL HW][ENS160] 0x%02X IDLE not confirmed\n", (unsigned int)address);
    return false;
  }
  uint8_t id[2] = { 0, 0 };
  if (!app_local_sensor_read_reg(address, APP_ENS160_REG_PART_ID, id, 2)) return false;
  uint16_t partId = (uint16_t)id[0] | ((uint16_t)id[1] << 8);
  if (partId != APP_ENS160_PART_ID) return false;
#if APP_ENS160_TEST_DEEP_SLEEP
  if (!app_ens160_set_mode_verified(address, APP_ENS160_OPMODE_DEEP_SLEEP)) return false;
#else
  if (!app_ens160_set_mode_verified(address, APP_ENS160_OPMODE_STANDARD)) {
    USBSerial.printf("[LOCAL HW][ENS160] 0x%02X STANDARD not confirmed\n", (unsigned int)address);
    return false;
  }
#endif
  g_ens160_address = address;
  app_ens160_smoothing_reset();
  g_ens160_last_validity = APP_ENS160_VALIDITY_INVALID;
  g_ens160_init_ms = millis();
  g_ens160_last_valid_ms = g_ens160_init_ms;
  return true;
}

static bool app_ens160_init() {
  if (app_ens160_init_at(APP_ENS160_ADDRESS_LOW)) return true;
  return app_ens160_init_at(APP_ENS160_ADDRESS_HIGH);
}

static void app_ens160_mode_watchdog(uint32_t now) {
#if !APP_ENS160_TEST_DEEP_SLEEP
  if (!g_ens160_present) return;
  if ((now - g_ens160_last_mode_check_ms) < APP_ENS160_MODE_CHECK_MS) return;
  g_ens160_last_mode_check_ms = now;
  uint8_t mode = 0xFF;
  if (!app_ens160_read_opmode(g_ens160_address, &mode)) return;
  if (mode == APP_ENS160_OPMODE_STANDARD) return;
  g_ens160_mode_recoveries++;
  bool ok = app_ens160_set_mode_verified(g_ens160_address, APP_ENS160_OPMODE_STANDARD);
  app_ens160_smoothing_reset();
  USBSerial.printf("[LOCAL HW][ENS160] OPMODE was 0x%02X, STANDARD re-applied: %s (recoveries=%u)\n",
                   (unsigned int)mode, ok ? "OK" : "FAIL", (unsigned int)g_ens160_mode_recoveries);
#else
  (void)now;
#endif
}

// Freshness watchdog: frozen gas data must never be shown as current.
static void app_ens160_stale_watchdog(uint32_t now) {
#if !APP_ENS160_TEST_DEEP_SLEEP
  if (!g_ens160_present) return;
  g_ens160_fresh = g_ens160_ring_count > 0U && (now - g_ens160_last_valid_ms) < APP_ENS160_STALE_MS;
  if ((now - g_ens160_init_ms) < APP_ENS160_STALE_GRACE_MS) return;
  if ((now - g_ens160_last_valid_ms) < APP_ENS160_STALE_MS) return;
  g_ens160_stale_recoveries++;
  uint8_t mode = 0xFF;
  bool modeOk = app_ens160_read_opmode(g_ens160_address, &mode);
  USBSerial.printf("[LOCAL HW][ENS160] no valid sample for %lus (OPMODE %s0x%02X, validity %u) -> re-init (stale recoveries=%u)\n",
                   (unsigned long)((now - g_ens160_last_valid_ms) / 1000UL), modeOk ? "" : "read FAIL ",
                   (unsigned int)mode, (unsigned int)g_ens160_last_validity, (unsigned int)g_ens160_stale_recoveries);
  bool ok = app_ens160_init_at(g_ens160_address);
  USBSerial.printf("[LOCAL HW][ENS160] re-init: %s\n", ok ? "OK" : "FAIL");
  if (!ok) {
    g_ens160_present = false;  // the 10 s retry path will search the chip again
    app_ens160_smoothing_reset();
  }
#else
  (void)now;
#endif
}

static void app_ens160_write_compensation(int16_t temperatureCx10, uint16_t humidityRhX10) {
  int32_t tempIn = ((int32_t)temperatureCx10 * 64L + 174816L) / 10L;
  uint32_t rhIn = ((uint32_t)humidityRhX10 * 512UL) / 10UL;
  if (tempIn < 0) tempIn = 0;
  uint8_t buffer[5] = {
    APP_ENS160_REG_TEMP_IN,
    (uint8_t)(tempIn & 0xFF), (uint8_t)((tempIn >> 8) & 0xFF),
    (uint8_t)(rhIn & 0xFF), (uint8_t)((rhIn >> 8) & 0xFF)
  };
  app_local_sensor_write(g_ens160_address, buffer, sizeof(buffer));
}

static bool app_ens160_read(uint8_t *validity, uint32_t now) {
  uint8_t status = 0;
  if (!app_local_sensor_read_reg(g_ens160_address, APP_ENS160_REG_STATUS, &status, 1)) return false;
  *validity = (uint8_t)((status >> 2) & 0x03U);
  if ((status & APP_ENS160_STATUS_NEWDAT) != 0U) {
    uint8_t data[5];
    if (!app_local_sensor_read_reg(g_ens160_address, APP_ENS160_REG_DATA_AQI, data, sizeof(data))) return false;
    uint8_t aqi = (uint8_t)(data[0] & 0x07U);
    uint16_t tvoc = (uint16_t)data[1] | ((uint16_t)data[2] << 8);
    uint16_t eco2 = (uint16_t)data[3] | ((uint16_t)data[4] << 8);
    bool sampleValid = *validity != APP_ENS160_VALIDITY_INVALID && aqi >= 1U && aqi <= 5U && eco2 >= APP_ENS160_ECO2_MIN_PPM;
    if (sampleValid) {
      g_ens160_aqi = aqi;
      g_ens160_tvoc_ppb = tvoc;
      g_ens160_eco2_ppm = eco2;
      g_ens160_raw_known = true;
      g_ens160_last_valid_ms = now;
      g_ens160_fresh = true;
      app_ens160_smoothing_push(eco2, tvoc, aqi);
    }
  }
  return true;
}

static const char *app_ens160_validity_label(uint8_t validity) {
  switch (validity) {
    case APP_ENS160_VALIDITY_NORMAL: return "NORMAL";
    case APP_ENS160_VALIDITY_WARMUP: return "WARMUP";
    case APP_ENS160_VALIDITY_INITIAL: return "INITIAL";
    default: return "INVALID";
  }
}

// =============================================================
// Climate fusion
// =============================================================
static float app_local_saturation_hpa(float temperatureC) {
  return 6.112f * expf((17.62f * temperatureC) / (243.12f + temperatureC));
}

struct AppLocalClimateFused {
  bool tempKnown;
  int16_t tempCx10;
  AppTemperatureSource tempSource;
  bool humKnown;
  uint16_t humX10;
  bool humFused;
  bool humApproximate;
  int16_t deltaCx10;
};

static AppLocalClimateFused app_local_climate_fuse() {
  AppLocalClimateFused out = { false, 0, APP_TEMP_SOURCE_NONE, false, 0, false, false, 0 };

  bool bmpUsable = false;
  int32_t bmpCorrectedCx100 = 0;
  if (g_bmp280_known) {
    bmpCorrectedCx100 = (int32_t)g_bmp280_temp_cx100 + APP_LOCAL_BMP280_TEMP_OFFSET_CX100;
    bmpUsable = true;
  }

#if APP_LOCAL_UI_TEMP_PREFER_BMP280
  if (bmpUsable) {
    out.tempKnown = true;
    out.tempSource = APP_TEMP_SOURCE_BMP280;
    out.tempCx10 = (int16_t)((bmpCorrectedCx100 + (bmpCorrectedCx100 >= 0 ? 5 : -5)) / 10);
  } else
#endif
  if (g_local_temp_known) {
    out.tempKnown = true;
    out.tempSource = APP_TEMP_SOURCE_AHT21;
    out.tempCx10 = g_local_temp_cx10;
  }

  if (g_local_hum_known) {
    out.humKnown = true;
    out.humX10 = g_local_hum_x10;
#if APP_LOCAL_RH_FUSION_ENABLED
    if (bmpUsable && g_local_temp_known) {
      float ahtT = g_local_temp_cx10 / 10.0f;
      float ambT = bmpCorrectedCx100 / 100.0f;
      float rh = (g_local_hum_x10 / 10.0f) * app_local_saturation_hpa(ahtT) / app_local_saturation_hpa(ambT);
      if (rh < 0.0f) rh = 0.0f;
      if (rh > 100.0f) rh = 100.0f;
      out.humX10 = (uint16_t)(rh * 10.0f + 0.5f);
      out.humFused = true;
      int32_t delta = (int32_t)g_local_temp_cx10 - (bmpCorrectedCx100 + (bmpCorrectedCx100 >= 0 ? 5 : -5)) / 10;
      out.deltaCx10 = (int16_t)delta;
      out.humApproximate = delta > APP_LOCAL_RH_FUSION_MAX_DT_CX10;
    }
#endif
  }
  return out;
}

// =============================================================
// Serial climate log
// =============================================================
static uint32_t g_local_climate_last_log_ms = 0;
static bool g_local_climate_log_started = false;

static void app_local_climate_log(uint32_t now, const AppLocalClimateFused &fused) {
#if APP_LOCAL_CLIMATE_LOG_ENABLED
  if (g_local_climate_log_started &&
      (now - g_local_climate_last_log_ms) < APP_LOCAL_CLIMATE_LOG_PERIOD_MS) return;
  g_local_climate_log_started = true;
  g_local_climate_last_log_ms = now;

  const AppLocalEnvRawState &env = app_state_local_env();

  USBSerial.printf("[CLIMATE] snapshot t=%lus\n", (unsigned long)(now / 1000UL));

  if (g_local_temp_known && g_local_hum_known) {
    USBSerial.printf("[CLIMATE][AHT21] status=OK T=%.1fC RH=%.1f%%\n",
                     g_local_temp_cx10 / 10.0f,
                     g_local_hum_x10 / 10.0f);
  } else {
    USBSerial.printf("[CLIMATE][AHT21] status=%s\n",
                     g_aht21_present ? "NO DATA" : "NOT FOUND");
  }

  if (g_bmp280_known) {
    USBSerial.printf("[CLIMATE][BMP280] status=OK T=%.2fC P=%.2fhPa\n",
                     g_bmp280_temp_cx100 / 100.0f,
                     g_bmp280_pressure_pa / 100.0f);
  } else {
    USBSerial.printf("[CLIMATE][BMP280] status=%s\n",
                     g_bmp280_present ? "NO DATA" : "NOT FOUND");
  }

  if (env.scd41Known && env.scd41Co2Known &&
      env.scd41TemperatureKnown && env.scd41HumidityKnown) {
    USBSerial.printf("[CLIMATE][SCD41] status=OK T=%.2fC RH=%.2f%% CO2=%uppm age=%lus\n",
                     env.scd41TempCx100 / 100.0f,
                     env.scd41HumRhX100 / 100.0f,
                     (unsigned int)env.scd41Co2Ppm,
                     (unsigned long)((now - env.scd41LastSampleMs) / 1000UL));
  } else {
    USBSerial.printf("[CLIMATE][SCD41] status=%s\n",
                     g_scd41_present ? "NO DATA" : "NOT FOUND");
  }

#if APP_ENS160_TEST_DEEP_SLEEP
  USBSerial.printf("[CLIMATE][ENS160] status=%s\n",
                   g_ens160_present ? "DEEP SLEEP TEST" : "NOT FOUND");
#else
  if (!g_ens160_present) {
    USBSerial.println("[CLIMATE][ENS160] status=NOT FOUND");
  } else if (g_ens160_ring_count == 0U) {
    USBSerial.printf("[CLIMATE][ENS160] status=%s AQI=NO DATA TVOC=NO DATA eCO2=NO DATA\n",
                     app_ens160_validity_label(g_ens160_last_validity));
  } else {
    USBSerial.printf(
      "[CLIMATE][ENS160] status=%s AQI=%u TVOC=%uppb eCO2=%uppm avgN=%u rawAQI=%u rawTVOC=%uppb rawECO2=%uppm age=%lus%s\n",
      app_ens160_validity_label(g_ens160_last_validity),
      (unsigned int)g_ens160_avg_aqi,
      (unsigned int)g_ens160_avg_tvoc,
      (unsigned int)g_ens160_avg_eco2,
      (unsigned int)g_ens160_ring_count,
      (unsigned int)g_ens160_aqi,
      (unsigned int)g_ens160_tvoc_ppb,
      (unsigned int)g_ens160_eco2_ppm,
      (unsigned long)((now - g_ens160_last_valid_ms) / 1000UL),
      g_ens160_fresh ? "" : " STALE"
    );
  }
#endif

  const char *tempSource =
    fused.tempSource == APP_TEMP_SOURCE_BMP280 ? "BMP280" :
    fused.tempSource == APP_TEMP_SOURCE_AHT21 ? "AHT21" :
    fused.tempSource == APP_TEMP_SOURCE_SCD41 ? "SCD41" : "NONE";

  if (fused.tempKnown && fused.humKnown) {
    USBSerial.printf("[CLIMATE][UI] T=%.1fC source=%s RH=%.1f%% source=%s%s\n",
                     fused.tempCx10 / 10.0f,
                     tempSource,
                     fused.humX10 / 10.0f,
                     fused.humFused ? "AHT21->BMP280 FUSED" : "AHT21 RAW",
                     fused.humApproximate ? " APPROX" : "");
  } else {
    USBSerial.println("[CLIMATE][UI] status=NO DATA");
  }
#else
  (void)now;
  (void)fused;
#endif
}

// =============================================================
// Local environment cycle
// =============================================================
static uint32_t g_local_sensor_last_cycle_ms = 0;
static uint32_t g_local_sensor_last_retry_ms = 0;
static bool g_local_sensor_retry_started = false;
static bool g_local_sensor_published = false;
static bool g_local_measuring = false;
static bool g_local_aht_triggered = false;
static bool g_local_bmp_triggered = false;
static uint32_t g_local_trigger_ms = 0;

static void app_local_sensors_try_init(uint32_t now) {
  if (g_aht21_present && g_ens160_present && g_bmp280_present && g_scd41_present) return;

  if (g_local_sensor_retry_started && (now - g_local_sensor_last_retry_ms) < APP_LOCAL_SENSOR_RETRY_MS) return;
  g_local_sensor_retry_started = true;
  g_local_sensor_last_retry_ms = now;
  if (!g_aht21_present) {
    g_aht21_present = app_aht21_init();
    g_aht21_fail_count = 0;
  }
  if (!g_ens160_present) {
    g_ens160_present = app_ens160_init();
    g_ens160_fail_count = 0;
    g_ens160_last_mode_check_ms = now;
  }
  if (!g_bmp280_present) {
    g_bmp280_present = app_bmp280_init();
    g_bmp280_fail_count = 0;
    g_bmp280_known = false;
  }
  if (!g_scd41_present) {
    g_scd41_present = app_scd41_init();
  }
}

static void app_local_sensors_finish_cycle(uint32_t now) {
  uint8_t validity = APP_ENS160_VALIDITY_INVALID;
  bool ensOk = false;

#if !APP_ENS160_TEST_DEEP_SLEEP
  if (g_ens160_present) {
    if (g_local_temp_known && g_local_hum_known) app_ens160_write_compensation(g_local_temp_cx10, g_local_hum_x10);
    if (app_ens160_read(&validity, now)) {
      ensOk = true;
      g_ens160_fail_count = 0;
      g_ens160_last_validity = validity;
    } else if (++g_ens160_fail_count >= APP_LOCAL_SENSOR_MAX_FAILS) {
      g_ens160_present = false;
      app_ens160_smoothing_reset();
    }
  }
#endif

  // Gas values are published only while fresh; stale (frozen) data becomes "unknown".
  bool gasKnown = ensOk && g_ens160_fresh && g_ens160_ring_count > 0U && validity != APP_ENS160_VALIDITY_INVALID;
  bool warmingUp = ensOk && validity == APP_ENS160_VALIDITY_WARMUP;
  bool aqiKnown = gasKnown && g_ens160_avg_aqi >= 1U && g_ens160_avg_aqi <= 5U;

  AppLocalClimateFused fused = app_local_climate_fuse();

  app_state_set_local_env_raw(
    g_local_temp_known, g_local_temp_cx10, g_local_hum_x10,
    g_bmp280_known, g_bmp280_temp_cx100, g_bmp280_pressure_pa,
    APP_ENS160_TEST_DEEP_SLEEP != 0, fused.tempSource
  );

  app_local_climate_log(now, fused);

  if (!fused.tempKnown && !fused.humKnown && !gasKnown && !warmingUp) {
    if (g_local_sensor_published) {
      app_state_apply_local_telemetry_no_signal();
      g_local_sensor_published = false;
    }
    return;
  }

  app_state_apply_local_telemetry_sample(
    fused.tempKnown, fused.tempCx10,
    fused.humKnown, fused.humX10,
    gasKnown, g_ens160_avg_eco2,
    gasKnown, g_ens160_avg_tvoc,
    aqiKnown, g_ens160_avg_aqi,
    warmingUp,
    now
  );
  g_local_sensor_published = true;
}

static void app_local_sensors_update(uint32_t now) {
  if (!g_local_sensor_bus_ready) return;
  app_local_sensors_try_init(now);
  app_scd41_update(now);
  app_scd41_stale_watchdog(now);
  app_ens160_mode_watchdog(now);
  app_ens160_stale_watchdog(now);

  if (g_local_measuring) {
    if ((now - g_local_trigger_ms) < APP_LOCAL_MEASURE_WAIT_MS) return;
    g_local_measuring = false;

    if (g_local_aht_triggered) {
      int16_t temperatureCx10 = 0;
      uint16_t humidityRhX10 = 0;
      if (app_aht21_read(&temperatureCx10, &humidityRhX10)) {
        g_local_temp_cx10 = temperatureCx10;
        g_local_hum_x10 = humidityRhX10;
        g_local_temp_known = true;
        g_local_hum_known = true;
        g_aht21_fail_count = 0;
      } else {
        app_aht21_register_failure();
      }
    }

    if (g_local_bmp_triggered) {
      int16_t temperatureCx100 = 0;
      uint32_t pressurePa = 0;
      if (app_bmp280_read(&temperatureCx100, &pressurePa)) {
        g_bmp280_temp_cx100 = temperatureCx100;
        g_bmp280_pressure_pa = pressurePa;
        g_bmp280_known = true;
        g_bmp280_fail_count = 0;
      } else {
        app_bmp280_register_failure();
      }
    }

    app_local_sensors_finish_cycle(now);
    return;
  }

  if ((now - g_local_sensor_last_cycle_ms) < APP_LOCAL_SENSOR_PERIOD_MS) return;
  g_local_sensor_last_cycle_ms = now;

  g_local_aht_triggered = false;
  g_local_bmp_triggered = false;
  if (g_aht21_present) {
    if (app_aht21_trigger()) g_local_aht_triggered = true;
    else app_aht21_register_failure();
  }
  if (g_bmp280_present) {
    if (app_bmp280_trigger()) g_local_bmp_triggered = true;
    else app_bmp280_register_failure();
  }

  if (g_local_aht_triggered || g_local_bmp_triggered) {
    g_local_measuring = true;
    g_local_trigger_ms = now;
    return;
  }
  app_local_sensors_finish_cycle(now);
}

// =============================================================
// Footer battery percent
// =============================================================
static const uint16_t APP_BATTERY_CURVE_MV[] = { 3300, 3400, 3500, 3600, 3700, 3800, 3900, 4000, 4100, 4200 };
static const uint8_t APP_BATTERY_CURVE_PCT[] = { 0, 5, 10, 20, 35, 50, 65, 80, 90, 100 };
static const uint8_t APP_BATTERY_CURVE_COUNT = sizeof(APP_BATTERY_CURVE_MV) / sizeof(APP_BATTERY_CURVE_MV[0]);
static uint32_t g_local_battery_last_ms = 0;

static int app_local_battery_percent_from_mv(uint32_t mv) {
  if (mv < APP_BATTERY_PRESENT_MIN_MV) return -1;
  if (mv <= APP_BATTERY_CURVE_MV[0]) return 0;
  if (mv >= APP_BATTERY_CURVE_MV[APP_BATTERY_CURVE_COUNT - 1]) return 100;
  for (uint8_t i = 1; i < APP_BATTERY_CURVE_COUNT; ++i) {
    if (mv <= APP_BATTERY_CURVE_MV[i]) {
      uint32_t spanMv = APP_BATTERY_CURVE_MV[i] - APP_BATTERY_CURVE_MV[i - 1];
      uint32_t spanPct = APP_BATTERY_CURVE_PCT[i] - APP_BATTERY_CURVE_PCT[i - 1];
      return (int)(APP_BATTERY_CURVE_PCT[i - 1] + ((mv - APP_BATTERY_CURVE_MV[i - 1]) * spanPct) / spanMv);
    }
  }
  return 100;
}

static void app_local_battery_update(uint32_t now) {
  if (g_local_battery_last_ms != 0 && (now - g_local_battery_last_ms) < APP_BATTERY_REFRESH_MS) return;
  g_local_battery_last_ms = now;
  const RobcoPduState &pdu = robco_pdu_state();
  int percent = -1;
  if (pdu.pmuOk && pdu.adcEnabled && pdu.batteryConnected) {
    bool gaugeValid = APP_BATTERY_USE_PMU_GAUGE && pdu.batteryPercentPmu >= 0 && pdu.batteryPercentPmu <= 100;
    percent = gaugeValid ? pdu.batteryPercentPmu : app_local_battery_percent_from_mv(pdu.batteryMv);
  }
  app_state_set_battery_percent(percent);
}

// =============================================================
// Reset reason (diagnostics for unexpected reboots)
// =============================================================
static const char *app_local_reset_reason_label(esp_reset_reason_t reason) {
  switch (reason) {
    case ESP_RST_POWERON:   return "POWER ON";
    case ESP_RST_EXT:       return "EXTERNAL PIN";
    case ESP_RST_SW:        return "SOFTWARE";
    case ESP_RST_PANIC:     return "PANIC / EXCEPTION";
    case ESP_RST_INT_WDT:   return "INTERRUPT WATCHDOG";
    case ESP_RST_TASK_WDT:  return "TASK WATCHDOG";
    case ESP_RST_WDT:       return "OTHER WATCHDOG";
    case ESP_RST_DEEPSLEEP: return "DEEP SLEEP WAKE";
    case ESP_RST_BROWNOUT:  return "BROWNOUT (supply dip)";
    case ESP_RST_SDIO:      return "SDIO";
    default:                return "UNKNOWN";
  }
}

// =============================================================
// Public API
// =============================================================
static void app_local_hw_begin() {
  USBSerial.printf("[LOCAL HW] last reset: %s\n", app_local_reset_reason_label(esp_reset_reason()));

  app_local_button_begin(g_local_button_up);
  app_local_button_begin(g_local_button_down);

  pinMode(APP_PIN_DESK_LAMP_LED, OUTPUT);
  analogWrite(APP_PIN_DESK_LAMP_LED, 0);
  g_local_desk_lamp_written_level = 0;

  randomSeed((uint32_t)esp_random());

  // Lamp is ON by default after every device startup.
  g_local_desk_lamp_on = true;
  g_lamp_flicker_active = false;

  const uint32_t lampNow = millis();
  app_local_lamp_schedule_next(lampNow);

#if APP_DESK_LAMP_FLICKER_ENABLED && APP_DESK_LAMP_STARTUP_FLICKER_ENABLED
  app_local_lamp_build_startup_burst();
  app_local_lamp_start_burst(lampNow);
  USBSerial.printf(
    "[LAMP] Boot ON -> startup flicker, %u steps\n",
    (unsigned int)g_lamp_flicker_count
  );
#else
  app_local_lamp_write(APP_DESK_LAMP_LEVEL_ON);
  USBSerial.println("[LAMP] Boot ON");
#endif

  if (!app_state_settings().demoDeskLampEnabled) {
    app_state_set_desk_lamp_status(true, g_local_desk_lamp_on);
  }

  app_local_sensor_bus_recover();
  g_local_sensor_bus_ready = Wire1.begin(APP_PIN_SENSOR_SDA, APP_PIN_SENSOR_SCL, APP_SENSOR_I2C_HZ);
  if (g_local_sensor_bus_ready) {
    Wire1.setTimeOut(APP_SENSOR_I2C_TIMEOUT_MS);
    app_local_sensors_try_init(millis());
  }

  USBSerial.printf("[LOCAL HW] buttons UP=%u DOWN=%u, LED=%u (flicker %s, startup %s, buzz), sensor bus %s (SDA=%u SCL=%u)\n",
                   (unsigned int)APP_PIN_BUTTON_UP, (unsigned int)APP_PIN_BUTTON_DOWN,
                   (unsigned int)APP_PIN_DESK_LAMP_LED, APP_DESK_LAMP_FLICKER_ENABLED ? "ON" : "OFF",
                   APP_DESK_LAMP_STARTUP_FLICKER_ENABLED ? "ON" : "OFF",
                   g_local_sensor_bus_ready ? "OK" : "FAIL",
                   (unsigned int)APP_PIN_SENSOR_SDA, (unsigned int)APP_PIN_SENSOR_SCL);
  USBSerial.printf("[LOCAL HW] AHT21:%s", g_aht21_present ? "OK (0x38)" : "NOT FOUND");
  if (g_ens160_present) USBSerial.printf(" ENS160:OK (0x%02X, mode verified)", (unsigned int)g_ens160_address);
  else USBSerial.print(" ENS160:NOT FOUND");
  if (g_bmp280_present) {
    USBSerial.printf(" BMP280:OK (0x%02X, id=0x%02X%s)", (unsigned int)g_bmp280_address, (unsigned int)g_bmp280_chip_id,
                     g_bmp280_chip_id == APP_BME280_CHIP_ID ? " BME280, humidity unused" : "");
  } else {
    USBSerial.print(" BMP280:NOT FOUND");
  }
  if (g_scd41_running) USBSerial.print(" SCD41:OK (0x62, periodic)");
  else if (g_scd41_present) USBSerial.print(" SCD41:DETECTED (initializing)");
  else USBSerial.print(" SCD41:NOT FOUND");
  USBSerial.println();

  USBSerial.printf("[LOCAL HW] UI T: %s, offset %+.2fC | UI RH: %s (approx above dT %.1fC) | gas avg %u samples, stale after %lus\n",
                   APP_LOCAL_UI_TEMP_PREFER_BMP280 ? "BMP280 (fallback AHT21)" : "AHT21",
                   APP_LOCAL_BMP280_TEMP_OFFSET_CX100 / 100.0f,
                   APP_LOCAL_RH_FUSION_ENABLED ? "AHT21 recalculated to BMP280 T" : "AHT21 raw",
                   APP_LOCAL_RH_FUSION_MAX_DT_CX10 / 10.0f,
                   (unsigned int)APP_ENS160_SMOOTH_SAMPLES,
                   (unsigned long)(APP_ENS160_STALE_MS / 1000UL));
#if APP_ENS160_TEST_DEEP_SLEEP
  USBSerial.println("[LOCAL HW][TEST] ENS160 DEEP SLEEP: heater off, gas data disabled. Set APP_ENS160_TEST_DEEP_SLEEP 0 for normal operation.");
#endif
}

static void app_local_hw_update() {
  uint32_t now = millis();
  app_local_button_update(g_local_button_up, now);
  app_local_button_update(g_local_button_down, now);
  app_local_desk_lamp_update(now);
  app_local_sensors_update(now);
  app_local_battery_update(now);
}

#endif // APP_LOCAL_HW_H
