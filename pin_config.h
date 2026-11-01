// =============================================================
//  pin_config.h

//  Fallout Central Terminal
//  Layer: Hardware Pin Map and Feature Flags
//  Hardware Initialization Version: v0.0.1-pinmap-doc-header
//  Status: Confirmed board pin map and hardware policy flags for Waveshare ESP32-S3 Touch AMOLED 1.8 baseline
//
//  Change Log:
// v-next-stage9-rotation270 - 2026-10-01   - Changed ROBCO_LVGL_ROTATION_DEG from 90 to 270 (display mounted rotated by 180 deg).
//    - Documented local peripheral pads: GPIO17 BTN UP, GPIO18 BTN DOWN, GPIO40 DESK LAMP LED,
//    - GPIO41 SENSOR SDA, GPIO42 SENSOR SCL (Wire1). Pin defines live in app_local_hw.h.
//  v0.0.1-pinmap-doc-header - 2026-06-23
//    - Added formal English-only file header and local Change Log for non-Git Arduino IDE workflow.
//    - Documented that pin map, LVGL rotation, optional SD policy and audio policy are hardware baseline settings.
//    - No pin assignments, feature flags, power policy, display geometry or audio constants changed.
//
//  Hardware policy:
//    - Do not change pin assignments without hardware regression testing.
//    - Do not change LVGL rotation constants without visual regression testing.
//    - Do not change SD optional policy without boot/integrity regression testing.
//    - Do not change audio PA/sample-rate constants without ES8311/I2S regression testing.
// =============================================================

// =============================================================
#ifndef PIN_CONFIG_H
#define PIN_CONFIG_H

// =============================================================
//  Power-management library selection
// =============================================================
#define XPOWERS_CHIP_AXP2101

// =============================================================
//  Hardware control feature flags
// =============================================================
// P0 release is intentionally disabled. P1 and P2 are used by the current
// hardware release sequence and must remain unchanged without regression test.
#define ROBCO_RELEASE_EXPANDER_P0 0

// PMU IRQ workflow is not active in the v0.0.1 hardware baseline. The PMU is
// initialized and telemetry is readable, but no runtime PMU event workflow is
// attached yet.
#define ROBCO_ENABLE_PMU_IRQ_WORKFLOW 0

// Screen ownership policy:
// - Hardware initialization may initialize the display and LVGL.
// - Hardware initialization must not own the product boot screen.
// - The application UI owns all user-facing visuals after hardware init.
#define ROBCO_ENABLE_SCREEN_SELFTEST_LOGS 0

// Serial live monitor is disabled by default so hardware diagnostics do not
// mix with future application/UI boot logs. Set to 1 only for hardware debug.
#define ROBCO_ENABLE_SERIAL_LIVE_MONITOR 0

// Display color self-test is disabled by default for the product baseline.
// Set to 1 only when a visible red/green/blue hardware diagnostic flash is
// explicitly required. Default 0 means no RGB flash during normal boot.
#define ROBCO_ENABLE_DISPLAY_COLOR_SELFTEST 0

// =============================================================
//  Backlight button policy
// =============================================================
// The backlight button is intentionally disabled in Hardware Initialization
// v0.0.1. Earlier hardware tests showed that XCA9554 P4 can produce noisy
// transitions before the final UI is available. The guarded handler remains in
// robco_hardware_init.h and can be re-enabled later by setting this flag to 1.
#define ROBCO_ENABLE_BACKLIGHT_BUTTON 0

// Backlight button electrical model, used only if ROBCO_ENABLE_BACKLIGHT_BUTTON
// is enabled. XCA9554-family inputs use weak pull-up behavior, so the stable
// model is active-low: released = HIGH, pressed = LOW.
#define ROBCO_BACKLIGHT_BUTTON_PIN 4
#define ROBCO_BACKLIGHT_BUTTON_ACTIVE_LEVEL LOW
#define ROBCO_BACKLIGHT_BUTTON_DEBOUNCE_MS 80
#define ROBCO_BACKLIGHT_BUTTON_HOLD_MS 700
#define ROBCO_BACKLIGHT_BUTTON_COOLDOWN_MS 1000

// =============================================================
//  Display geometry and LVGL rotation
// =============================================================
// The display controller is initialized with hardware rotation 0. The product
// landscape orientation is produced by LVGL software rotation. This preserves
// the confirmed working path: LVGL native 90, logical UI size 448x368.
#define ROBCO_LVGL_NATIVE_SW_ROTATION 1
// Stage 9: display mounted rotated by 180 deg relative to the previous build (90 + 180 = 270).
#define ROBCO_LVGL_ROTATION_DEG 270

// =============================================================
//  Optional peripheral policy
// =============================================================
// SD card is optional for this baseline. When ROBCO_EXPECT_SD_CARD is 0,
// hardware initialization reports SD_MMC as SKIP instead of FAIL and does not
// mount SD_MMC. This allows UI development without an inserted card.
#define ROBCO_EXPECT_SD_CARD 0

// =============================================================
//  Audio initialization policy
// =============================================================
// I2S and ES8311 codec initialization are kept in the hardware baseline.
// Startup PCM playback is intentionally not used in this product baseline, so
// physical speaker output is not proven by hardware initialization alone.
#define ROBCO_AUDIO_SAMPLE_RATE_HZ 16000
#define ROBCO_AUDIO_PA_ACTIVE_LEVEL HIGH

// =============================================================
//  Board pin map
// =============================================================
#define LCD_WIDTH 368
#define LCD_HEIGHT 448
#define LCD_CS 12
#define LCD_SCLK 11
#define LCD_SDIO0 4
#define LCD_SDIO1 5
#define LCD_SDIO2 6
#define LCD_SDIO3 7

#define IIC_SDA 15
#define IIC_SCL 14
#define TP_INT 21
#define FT3168_DEVICE_ADDRESS 0x38
#define AXP2101_SLAVE_ADDRESS 0x34

// Do not define QMI8658_L_SLAVE_ADDRESS or QMI8658_H_SLAVE_ADDRESS here.
// SensorLib defines those names. The confirmed active IMU address on this
// board is 0x6B, and the initialization code probes this address first.
#define ROBCO_QMI8658_ADDRESS 0x6B

#define SDMMC_CLK 2
#define SDMMC_CMD 1
#define SDMMC_DATA 3
#define PA 46

#endif
