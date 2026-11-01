// =============================================================
//  robco_hardware_init.h
//  Fallout Central Terminal
//  Hardware Initialization v0.0.1-pdu-fix1-hotfix1
//
//  PROTECTED HARDWARE BASELINE IMPLEMENTATION HEADER.
//  Include only from Fallout_terminal_AMOLED.ino.
//
//Ownership:
//- Initialize serial, I2C, GPIO expander, PMU, display, LVGL, touch, RTC, IMU, optional SD, I2S and ES8311.
//- Own low-level PDU readings and hardware status aggregation.
//- Provide robco_setup(), robco_loop(), robco_hardware_status(), robco_pdu_state() and audio handles.
//- Do not own product boot UI screens; application UI owns user-facing visuals after hardware init.
//  Purpose:
//    This file initializes board hardware, reports compact boot diagnostics
//    over USB CDC Serial, prepares LVGL for the application UI, and exposes
//    machine-readable hardware and PDU power state to the application layer.
//
//  Change Log:
//    v0.0.2-stage9-rtc-pmu-rotation - 2026-10-01
//      - Added <time.h> include.
//      - Added RobcoPduState.batteryConnected and RobcoPduState.batteryPercentPmu (AXP2101 fuel gauge).
//      - robco_pdu_refresh() fills battery presence and gauge percent; clears them when PMU is not ready.
//      - stage_pmu(): system power-down voltage 3.3 V, USB-C charge current 500 mA for the 18650,
//        button (backup) battery charging disabled for the non-rechargeable CR2032.
//      - stage_lvgl(): rotation selected from ROBCO_LVGL_ROTATION_DEG (90 / 270).
//      - Added robco_rtc_read() with 2024..2099 validity check and robco_rtc_write() for PCF85063.
//      - Preserved all init stages, PDU logic, hardware status aggregation and boot logging.

//    v0.0.1-pdu-fix1-hotfix1 - 2026-06-17
//      - Removed fixed delay(5) from robco_loop() to reduce LVGL runtime jitter.
//      - Replaced the blocking runtime delay with yield() after the LVGL pump and handlers.
//      - Preserved hardware initialization stage order and all boot-time delay requirements.
//      - Preserved PDU, display, touch, RTC, IMU, SD, I2S and ES8311 initialization logic.
//      - No pin map changes.
//
//    v0.0.1-pdu-fix1 - 2026-06-15
//      - Added RobcoPduState as a machine-readable power/PDU state source.
//      - Added robco_pdu_refresh() to read AXP2101 VBUS, VSYS, VBAT, charger status and logic flags.
//      - Added robco_pdu_log_snapshot() for boot and runtime diagnostics.
//      - Strengthened PMU ADC setup by keeping all required ADC channels enabled and adding a stabilization delay.
//      - Added PDU validation logging immediately after AXP2101 PMU init.
//      - Preserved the hardware initialization stage order.
//      - No UI rendering changes in this file.
//
//    v0.0.1 - 2026-06-13
//      - First accepted hardware initialization baseline.
//      - USB CDC Serial, I2C, AXP2101 PMU, display, LVGL, touch, RTC, IMU, optional SD, I2S and ES8311 init.
//
//  Hardware stage policy:
//    REQUIRED stages must pass for the hardware baseline to be considered ready.
//    OPTIONAL stages may be skipped by configuration and must not fail boot when explicitly disabled.
//
//  Current technical limitations:
//    - PDU external power detection depends on the AXP2101 hardware reporting valid VBUS/VSYS values.
//    - Firmware can expose and log PMU readings, but it cannot prove physical USB wiring correctness.
//    - RTC may show 2000-01-01 until the application sets real time.
//    - Touch ID may read as 0xFFFFFFFF while coordinate input remains usable.
// =============================================================
#ifndef ROBCO_HARDWARE_INIT_H
#define ROBCO_HARDWARE_INIT_H

#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <FS.h>
#include <SD_MMC.h>
#include <memory>
#include <math.h>
#include <time.h>

#include "HWCDC.h"
#include "pin_config.h"
#include "lv_conf.h"

#include <lvgl.h>
#include "Arduino_GFX_Library.h"
#include "Arduino_DriveBus_Library.h"
#include <Adafruit_XCA9554.h>
#include "XPowersLib.h"
#include "SensorPCF85063.hpp"
#include "SensorQMI8658.hpp"
#include "ESP_I2S.h"
#include "es8311.h"

#define HARDWARE_PRODUCT_NAME "Fallout Central Terminal"
#define HARDWARE_INIT_VERSION "v0.0.3-stage9-sd-autodetect"
#define HARDWARE_INIT_LABEL "Fallout Central Terminal Hardware Initialization v0.0.3-stage9-sd-autodetect"
#define LVGL_TICK_PERIOD_MS 2
#define SERIAL_MONITOR_INTERVAL_MS 5000

#ifndef ROBCO_ENABLE_SCREEN_SELFTEST_LOGS
#define ROBCO_ENABLE_SCREEN_SELFTEST_LOGS 0
#endif
#ifndef ROBCO_ENABLE_SERIAL_LIVE_MONITOR
#define ROBCO_ENABLE_SERIAL_LIVE_MONITOR 0
#endif
#ifndef ROBCO_ENABLE_DISPLAY_COLOR_SELFTEST
#define ROBCO_ENABLE_DISPLAY_COLOR_SELFTEST 0
#endif

#ifndef RGB565_BLACK
#define RGB565_BLACK 0x0000
#endif
#ifndef RGB565_RED
#define RGB565_RED 0xF800
#endif
#ifndef RGB565_GREEN
#define RGB565_GREEN 0x07E0
#endif
#ifndef RGB565_BLUE
#define RGB565_BLUE 0x001F
#endif

#define C_BLACK lv_color_make(0, 0, 0)

#define ES8311_SAMPLE_RATE ROBCO_AUDIO_SAMPLE_RATE_HZ
#define ES8311_VOICE_VOLUME 72
#define ES8311_MIC_GAIN_VALUE (es8311_mic_gain_t)(3)
#define ES8311_I2C_PORT 0
#define ES8311_I2C_ADDR ES8311_ADDRRES_0

#define I2S_MCK_IO 16
#define I2S_BCK_IO 9
#define I2S_DI_IO 10
#define I2S_WS_IO 45
#define I2S_DO_IO 8
#define SELFTEST_SD_PATH "/robco_selftest.txt"
#define SELFTEST_SD_TEXT "ROBCO SELFTEST SD OK"

struct RobcoHardwareStatus {
  const char *productName;
  const char *hardwareInitVersion;
  const char *hardwareInitLabel;
  bool serialOk;
  bool i2cOk;
  bool expanderOk;
  bool expanderReleaseOk;
  bool pmuOk;
  bool displayOk;
  bool lvglOk;
  bool touchOk;
  bool touchIdReliable;
  bool rtcOk;
  bool imuOk;
  bool sdOk;
  bool sdSkipped;
  bool i2sOk;
  bool es8311Ok;
  bool requiredHardwareOk;
  bool optionalHardwareOk;
  bool hardwareReady;
  uint8_t passedOrSkippedStages;
  uint8_t totalStages;
};

struct RobcoPduState {
  bool pmuOk;
  bool adcEnabled;
  bool vbusIn;
  bool vbusGood;
  bool externalPowerPresent;
  bool chargingActive;
  uint32_t vbusMv;
  uint32_t systemMv;
  uint32_t batteryMv;
  int temperatureC;
  uint8_t chargerStatus;
  const char *chargerStatusText;
  bool batteryConnected;
  int batteryPercentPmu;  // AXP2101 fuel gauge 0..100, -1 if unknown
};

static HWCDC USBSerial;
static Adafruit_XCA9554 expander;
static XPowersPMU power;
static SensorPCF85063 rtc;
static SensorQMI8658 qmi;
static I2SClass i2s;
static es8311_handle_t es8311_handle = nullptr;
static IMUdata acc;
static IMUdata gyr;

static Arduino_DataBus *bus = new Arduino_ESP32QSPI(LCD_CS, LCD_SCLK, LCD_SDIO0, LCD_SDIO1, LCD_SDIO2, LCD_SDIO3);
static Arduino_SH8601 *gfx = new Arduino_SH8601(bus, GFX_NOT_DEFINED, 0, LCD_WIDTH, LCD_HEIGHT);
static std::shared_ptr<Arduino_IIC_DriveBus> IIC_Bus = std::make_shared<Arduino_HWIIC>(IIC_SDA, IIC_SCL, &Wire);
static void Arduino_IIC_Touch_Interrupt(void);
static std::unique_ptr<Arduino_IIC> FT3168(new Arduino_FT3x68(IIC_Bus, FT3168_DEVICE_ADDRESS, DRIVEBUS_DEFAULT_VALUE, TP_INT, Arduino_IIC_Touch_Interrupt));

static lv_disp_draw_buf_t draw_buf;
static lv_color_t lv_buf[LCD_WIDTH * LCD_HEIGHT / 12];
static lv_disp_drv_t disp_drv;
static lv_indev_drv_t indev_drv;
static lv_disp_t *display_handle = nullptr;
static esp_timer_handle_t lvgl_tick_timer = nullptr;

static bool test_serial = false;
static bool test_i2c = false;
static bool test_expander = false;
static bool test_expander_release = false;
static bool test_pmu = false;
static bool test_display = false;
static bool test_lvgl = false;
static bool test_touch = false;
static bool test_touch_id_valid = false;
static bool test_rtc = false;
static bool test_imu = false;
static bool test_sd = false;
static bool test_sd_skipped = false;
static bool test_i2s = false;
static bool test_es8311_config = false;
static bool pmu_adc_enabled = false;
static bool backlight_on = true;
static uint32_t last_pmu_irq_poll_ms = 0;
static uint32_t last_touch_id = 0;
static int32_t last_touch_raw_x = -1;
static int32_t last_touch_raw_y = -1;
static int32_t last_touch_x = -1;
static int32_t last_touch_y = -1;
static uint32_t last_serial_monitor_ms = 0;
static const char *audio_mode_text = "driver init only";
static const char *rotation_text = "physical";

static bool backlight_button_initialized = false;
static int backlight_button_last_raw = HIGH;
static int backlight_button_stable_state = HIGH;
static uint32_t backlight_button_last_raw_change_ms = 0;
static uint32_t backlight_button_pressed_since_ms = 0;
static uint32_t backlight_button_last_toggle_ms = 0;
static bool backlight_button_press_armed = false;

static RobcoHardwareStatus hardware_status = {
  HARDWARE_PRODUCT_NAME,
  HARDWARE_INIT_VERSION,
  HARDWARE_INIT_LABEL,
  false, false, false, false, false, false, false, false, false,
  false, false, false, false, false, false,
  false, false, false,
  0, 13
};

static RobcoPduState pdu_state = {
  false, false, false, false, false, false,
  0, 0, 0, 0,
  0, "unknown",
  false, -1
};

static const char * const test_names[13] = {
  "USB CDC Serial", "I2C Bus", "XCA9554 Detect", "XCA9554 Release", "AXP2101 PMU",
  "SH8601 Display", "LVGL v8", "FT3168 Touch", "PCF85063 RTC", "QMI8658 IMU",
  "SD_MMC R/W", "I2S Bus", "ES8311 Codec"
};

const RobcoHardwareStatus &robco_hardware_status() {
  return hardware_status;
}

const RobcoPduState &robco_pdu_state() {
  return pdu_state;
}

static const char *charger_status_text(uint8_t status);

static bool robco_pdu_charger_state_active(uint8_t status) {
  return
    status == XPOWERS_AXP2101_CHG_TRI_STATE ||
    status == XPOWERS_AXP2101_CHG_PRE_STATE ||
    status == XPOWERS_AXP2101_CHG_CC_STATE ||
    status == XPOWERS_AXP2101_CHG_CV_STATE;
}

static bool robco_pdu_charger_state_external(uint8_t status) {
  return robco_pdu_charger_state_active(status) || status == XPOWERS_AXP2101_CHG_DONE_STATE;
}

static uint32_t robco_pdu_safe_mv(uint32_t value, uint32_t maxValidMv) {
  return (value > maxValidMv) ? 0U : value;
}

void robco_pdu_refresh() {
  pdu_state.pmuOk = test_pmu;
  pdu_state.adcEnabled = pmu_adc_enabled;

  if (!test_pmu || !pmu_adc_enabled) {
    pdu_state.vbusIn = false;
    pdu_state.vbusGood = false;
    pdu_state.externalPowerPresent = false;
    pdu_state.chargingActive = false;
    pdu_state.vbusMv = 0;
    pdu_state.systemMv = 0;
    pdu_state.batteryMv = 0;
    pdu_state.temperatureC = 0;
    pdu_state.chargerStatus = 0;
    pdu_state.chargerStatusText = "pmu_not_ready";
    pdu_state.batteryConnected = false;
    pdu_state.batteryPercentPmu = -1;
    return;
  }

  pdu_state.vbusMv = robco_pdu_safe_mv((uint32_t)power.getVbusVoltage(), 7000U);
  pdu_state.systemMv = robco_pdu_safe_mv((uint32_t)power.getSystemVoltage(), 7000U);
  pdu_state.batteryMv = robco_pdu_safe_mv((uint32_t)power.getBattVoltage(), 6000U);
  pdu_state.vbusIn = power.isVbusIn();
  pdu_state.vbusGood = power.isVbusGood();
  pdu_state.chargerStatus = power.getChargerStatus();
  pdu_state.chargerStatusText = charger_status_text(pdu_state.chargerStatus);

  double temp = (double)power.getTemperature();
  pdu_state.temperatureC = (isfinite(temp) && temp >= -40.0 && temp <= 125.0) ? (int)temp : 0;

  pdu_state.chargingActive = robco_pdu_charger_state_active(pdu_state.chargerStatus);
  pdu_state.batteryConnected = power.isBatteryConnect();
  int gaugePercent = power.getBatteryPercent();
  pdu_state.batteryPercentPmu = (pdu_state.batteryConnected && gaugePercent >= 0 && gaugePercent <= 100) ? 
  gaugePercent : -1;

  // VBUS threshold is intentionally 3000 mV because some boards report a lower measured VBUS
  // while still being powered from USB. VSYS >= 4300 mV is a fallback for externally powered state.
  pdu_state.externalPowerPresent =
    pdu_state.vbusIn ||
    pdu_state.vbusGood ||
    (pdu_state.vbusMv >= 3000U) ||
    (pdu_state.systemMv >= 4300U) ||
    robco_pdu_charger_state_external(pdu_state.chargerStatus);
}

void robco_pdu_log_snapshot(const char *prefix) {
  if (prefix == nullptr) prefix = "[PDU]";
  USBSerial.printf("%s PMU:%s ADC:%s VBUS_IN:%s VBUS_GOOD:%s EXT:%s CHG_ACTIVE:%s VBUS:%lumV VSYS:%lumV VBAT:%lumV TEMP:%dC CHG:%s(%u)\n",
                   prefix,
                   pdu_state.pmuOk ? "Y" : "N",
                   pdu_state.adcEnabled ? "Y" : "N",
                   pdu_state.vbusIn ? "Y" : "N",
                   pdu_state.vbusGood ? "Y" : "N",
                   pdu_state.externalPowerPresent ? "Y" : "N",
                   pdu_state.chargingActive ? "Y" : "N",
                   (unsigned long)pdu_state.vbusMv,
                   (unsigned long)pdu_state.systemMv,
                   (unsigned long)pdu_state.batteryMv,
                   pdu_state.temperatureC,
                   pdu_state.chargerStatusText,
                   (unsigned int)pdu_state.chargerStatus);
}

static void Arduino_IIC_Touch_Interrupt(void) {
  FT3168->IIC_Interrupt_Flag = true;
}

static int32_t ui_width() {
#if ROBCO_LVGL_NATIVE_SW_ROTATION
#if (ROBCO_LVGL_ROTATION_DEG == 90) || (ROBCO_LVGL_ROTATION_DEG == 270)
  return LCD_HEIGHT;
#else
  return LCD_WIDTH;
#endif
#else
  return LCD_WIDTH;
#endif
}

static int32_t ui_height() {
#if ROBCO_LVGL_NATIVE_SW_ROTATION
#if (ROBCO_LVGL_ROTATION_DEG == 90) || (ROBCO_LVGL_ROTATION_DEG == 270)
  return LCD_WIDTH;
#else
  return LCD_HEIGHT;
#endif
#else
  return LCD_HEIGHT;
#endif
}

static void serial_stage_result(const char *name, bool ok) {
  USBSerial.print(ok ? "  [OK]   " : "  [FAIL] ");
  USBSerial.println(name);
}

static void serial_stage_skip(const char *name, const char *reason) {
  USBSerial.print("  [SKIP] ");
  USBSerial.print(name);
  USBSerial.print(" - ");
  USBSerial.println(reason);
}

static void serial_detail(const char *label, const char *value) {
  USBSerial.print("         ");
  USBSerial.print(label);
  USBSerial.print(": ");
  USBSerial.println(value);
}

static bool i2c_probe(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

static int pass_count() {
  bool values[13] = {
    test_serial, test_i2c, test_expander, test_expander_release, test_pmu,
    test_display, test_lvgl, test_touch, test_rtc, test_imu,
    (test_sd || test_sd_skipped), test_i2s, test_es8311_config
  };
  int pass = 0;
  for (int i = 0; i < 13; i++) {
    if (values[i]) pass++;
  }
  return pass;
}

static void update_hardware_status() {
  hardware_status.productName = HARDWARE_PRODUCT_NAME;
  hardware_status.hardwareInitVersion = HARDWARE_INIT_VERSION;
  hardware_status.hardwareInitLabel = HARDWARE_INIT_LABEL;
  hardware_status.serialOk = test_serial;
  hardware_status.i2cOk = test_i2c;
  hardware_status.expanderOk = test_expander;
  hardware_status.expanderReleaseOk = test_expander_release;
  hardware_status.pmuOk = test_pmu;
  hardware_status.displayOk = test_display;
  hardware_status.lvglOk = test_lvgl;
  hardware_status.touchOk = test_touch;
  hardware_status.touchIdReliable = test_touch_id_valid;
  hardware_status.rtcOk = test_rtc;
  hardware_status.imuOk = test_imu;
  hardware_status.sdOk = test_sd;
  hardware_status.sdSkipped = test_sd_skipped;
  hardware_status.i2sOk = test_i2s;
  hardware_status.es8311Ok = test_es8311_config;
  hardware_status.requiredHardwareOk =
    test_serial && test_i2c && test_expander && test_expander_release && test_pmu &&
    test_display && test_lvgl && test_touch && test_rtc && test_imu &&
    test_i2s && test_es8311_config;
  hardware_status.optionalHardwareOk = (test_sd || test_sd_skipped);
  hardware_status.passedOrSkippedStages = (uint8_t)pass_count();
  hardware_status.totalStages = 13;
  hardware_status.hardwareReady = hardware_status.requiredHardwareOk && hardware_status.optionalHardwareOk;
}

static const char *charger_status_text(uint8_t status) {
  switch (status) {
    case XPOWERS_AXP2101_CHG_TRI_STATE: return "tri_charge";
    case XPOWERS_AXP2101_CHG_PRE_STATE: return "pre_charge";
    case XPOWERS_AXP2101_CHG_CC_STATE: return "constant charge";
    case XPOWERS_AXP2101_CHG_CV_STATE: return "constant voltage";
    case XPOWERS_AXP2101_CHG_DONE_STATE: return "charge done";
    case XPOWERS_AXP2101_CHG_STOP_STATE: return "not charging";
    default: return "unknown";
  }
}

static int pmu_temperature_c_safe() {
  if (!test_pmu || !pmu_adc_enabled) return 0;
  double value = (double)power.getTemperature();
  if (!isfinite(value) || value < -40.0 || value > 125.0) return 0;
  return (int)value;
}

static uint32_t pmu_vbus_mv_safe() {
  if (!test_pmu || !pmu_adc_enabled) return 0;
  uint32_t value = (uint32_t)power.getVbusVoltage();
  return value > 7000U ? 0 : value;
}

static uint32_t pmu_system_mv_safe() {
  if (!test_pmu || !pmu_adc_enabled) return 0;
  uint32_t value = (uint32_t)power.getSystemVoltage();
  return value > 6000U ? 0 : value;
}

static void lvgl_flush_cb(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p) {
  uint32_t w = area->x2 - area->x1 + 1;
  uint32_t h = area->y2 - area->y1 + 1;
#if (LV_COLOR_16_SWAP != 0)
  gfx->draw16bitBeRGBBitmap(area->x1, area->y1, (uint16_t *)&color_p->full, w, h);
#else
  gfx->draw16bitRGBBitmap(area->x1, area->y1, (uint16_t *)&color_p->full, w, h);
#endif
  lv_disp_flush_ready(disp);
}

static void lvgl_rounder_cb(lv_disp_drv_t *disp, lv_area_t *area) {
  (void)disp;
  area->x1 &= ~1;
  area->x2 |= 1;
  area->y1 &= ~1;
  area->y2 |= 1;
}

static void lvgl_tick_cb(void *arg) {
  (void)arg;
  lv_tick_inc(LVGL_TICK_PERIOD_MS);
}

static void transform_touch_coordinates(int32_t raw_x, int32_t raw_y, int32_t *out_x, int32_t *out_y) {
  *out_x = raw_x;
  *out_y = raw_y;
  if (*out_x < 0) *out_x = 0;
  if (*out_y < 0) *out_y = 0;
  if (*out_x >= LCD_WIDTH) *out_x = LCD_WIDTH - 1;
  if (*out_y >= LCD_HEIGHT) *out_y = LCD_HEIGHT - 1;
}

static void lvgl_touch_read_cb(lv_indev_drv_t *drv, lv_indev_data_t *data) {
  (void)drv;
  if (FT3168->IIC_Interrupt_Flag) {
    FT3168->IIC_Interrupt_Flag = false;
    int32_t raw_x = FT3168->IIC_Read_Device_Value(FT3168->Arduino_IIC_Touch::Value_Information::TOUCH_COORDINATE_X);
    int32_t raw_y = FT3168->IIC_Read_Device_Value(FT3168->Arduino_IIC_Touch::Value_Information::TOUCH_COORDINATE_Y);
    last_touch_raw_x = raw_x;
    last_touch_raw_y = raw_y;
    transform_touch_coordinates(raw_x, raw_y, &last_touch_x, &last_touch_y);
    data->state = LV_INDEV_STATE_PR;
    data->point.x = last_touch_x;
    data->point.y = last_touch_y;
  } else {
    data->state = LV_INDEV_STATE_REL;
  }
}

static void ui_init() {
  lv_obj_t *scr = lv_scr_act();
  lv_obj_set_style_bg_color(scr, C_BLACK, LV_PART_MAIN);
  lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
}

static void ui_pump() {
  if (test_lvgl) lv_timer_handler();
}

static void update_ui_after_stage() {
  ui_pump();
}

static bool stage_serial() {
  USBSerial.begin(115200);
  delay(200);
  test_serial = true;
  update_hardware_status();
  return true;
}

static void serial_boot_header() {
  USBSerial.println();
  USBSerial.println("==================================================");
  USBSerial.println(HARDWARE_PRODUCT_NAME);
  USBSerial.print("Hardware Initialization: ");
  USBSerial.println(HARDWARE_INIT_VERSION);
  USBSerial.print("Boot label: ");
  USBSerial.println(HARDWARE_INIT_LABEL);
  USBSerial.print("Display color self-test: ");
  USBSerial.println(ROBCO_ENABLE_DISPLAY_COLOR_SELFTEST ? "ENABLED" : "DISABLED");
  USBSerial.print("Backlight button handler: ");
  USBSerial.println(ROBCO_ENABLE_BACKLIGHT_BUTTON ? "ENABLED" : "DISABLED");
  USBSerial.println("==================================================");
  USBSerial.println("HARDWARE INITIALIZATION");
}

static bool stage_i2c() {
  Wire.begin(IIC_SDA, IIC_SCL);
  Wire.setClock(400000);
  uint8_t found = 0;
  const uint8_t known[] = {0x18, 0x20, 0x34, 0x38, 0x51, ROBCO_QMI8658_ADDRESS, QMI8658_L_SLAVE_ADDRESS, QMI8658_H_SLAVE_ADDRESS};
  USBSerial.print("         I2C devices:");
  for (uint8_t i = 0; i < sizeof(known); i++) {
    bool duplicate = false;
    for (uint8_t j = 0; j < i; j++) {
      if (known[j] == known[i]) { duplicate = true; break; }
    }
    if (duplicate) continue;
    if (i2c_probe(known[i])) {
      USBSerial.printf(" 0x%02X", known[i]);
      found++;
    }
  }
  USBSerial.println(found > 0 ? "" : " none");
  test_i2c = found > 0;
  update_hardware_status();
  serial_stage_result(test_names[1], test_i2c);
  return test_i2c;
}

static bool stage_expander_detect() {
  test_expander = expander.begin(0x20);
  update_hardware_status();
  serial_stage_result(test_names[2], test_expander);
  return test_expander;
}

static bool stage_pmu() {
  test_pmu = power.begin(Wire, AXP2101_SLAVE_ADDRESS, IIC_SDA, IIC_SCL);
  if (!test_pmu) {
    pmu_adc_enabled = false;
    robco_pdu_refresh();
    update_hardware_status();
    serial_stage_result(test_names[4], false);
    return false;
  }

  power.enableTemperatureMeasure();
  power.enableBattDetection();
  power.enableVbusVoltageMeasure();
  power.enableBattVoltageMeasure();
  power.enableSystemVoltageMeasure();
  delay(50);

  power.disableIRQ(XPOWERS_AXP2101_ALL_IRQ);

  power.setChargeTargetVoltage(3);
  // Stage 9: 18650 power policy.
  power.setSysPowerDownVoltage(3300);                           // PMU powers system off at 3.3 V (deep-discharge guard)
  power.setChargerConstantCurr(XPOWERS_AXP2101_CHG_CUR_500MA);  // USB-C charge current for the 18650
  power.disableButtonBatteryCharge();                           // RTC backup is a non-rechargeable CR2032

  power.clearIrqStatus();
  power.enableIRQ(XPOWERS_AXP2101_PKEY_SHORT_IRQ);

  pmu_adc_enabled = true;
  robco_pdu_refresh();

  update_hardware_status();
  serial_stage_result(test_names[4], true);
  robco_pdu_log_snapshot("[PDU INIT]");

  if (pdu_state.vbusMv == 0 && pdu_state.systemMv == 0) {
    USBSerial.println("[PDU][WARN] ADC readings are zero after PMU init; external power detection cannot be proven by firmware.");
  }

  return true;
}

static bool stage_expander_release() {
  if (!test_expander) { test_expander_release = false; update_hardware_status(); serial_stage_result(test_names[3], false); return false; }
  expander.pinMode(5, INPUT);
  expander.pinMode(ROBCO_BACKLIGHT_BUTTON_PIN, INPUT);
  expander.pinMode(1, OUTPUT);
  expander.pinMode(2, OUTPUT);
#if ROBCO_RELEASE_EXPANDER_P0
  expander.pinMode(0, OUTPUT);
  expander.digitalWrite(0, LOW);
#endif
  expander.digitalWrite(1, LOW);
  expander.digitalWrite(2, LOW);
  delay(20);
#if ROBCO_RELEASE_EXPANDER_P0
  expander.digitalWrite(0, HIGH);
#endif
  expander.digitalWrite(1, HIGH);
  expander.digitalWrite(2, HIGH);
  delay(20);
  test_expander_release = true;
  update_hardware_status();
  serial_stage_result(test_names[3], true);
  USBSerial.print("         PMU IRQ P5: ");
  USBSerial.println(expander.digitalRead(5));
  return true;
}

static bool stage_display() {
  test_display = gfx->begin();
  if (!test_display) { update_hardware_status(); serial_stage_result(test_names[5], false); return false; }
  gfx->setBrightness(220);
  backlight_on = true;
#if ROBCO_ENABLE_DISPLAY_COLOR_SELFTEST
  gfx->fillScreen(RGB565_RED);
  delay(120);
  gfx->fillScreen(RGB565_GREEN);
  delay(120);
  gfx->fillScreen(RGB565_BLUE);
  delay(120);
#endif
  gfx->fillScreen(RGB565_BLACK);
#if ROBCO_ENABLE_SCREEN_SELFTEST_LOGS
  gfx->drawRect(0, 0, LCD_WIDTH, LCD_HEIGHT, RGB565_GREEN);
  gfx->setCursor(16, 20);
  gfx->setTextColor(RGB565_GREEN);
  gfx->setTextSize(2);
  gfx->println("ROBCO DISPLAY TEST");
  delay(350);
#endif
  update_hardware_status();
  serial_stage_result(test_names[5], true);
  return true;
}

static bool stage_lvgl() {
  if (!test_display) { update_hardware_status(); serial_stage_result(test_names[6], false); return false; }
  lv_init();
  lv_disp_draw_buf_init(&draw_buf, lv_buf, NULL, LCD_WIDTH * LCD_HEIGHT / 12);
  lv_disp_drv_init(&disp_drv);
  disp_drv.hor_res = LCD_WIDTH;
  disp_drv.ver_res = LCD_HEIGHT;
  disp_drv.flush_cb = lvgl_flush_cb;
  disp_drv.rounder_cb = lvgl_rounder_cb;
  disp_drv.draw_buf = &draw_buf;
  disp_drv.sw_rotate = 1;
  display_handle = lv_disp_drv_register(&disp_drv);

#if ROBCO_LVGL_ROTATION_DEG == 270
  lv_disp_set_rotation(display_handle, LV_DISP_ROT_270);
  rotation_text = "LVGL native 270";
#else
  lv_disp_set_rotation(display_handle, LV_DISP_ROT_90);
  rotation_text = "LVGL native 90";
#endif

  const esp_timer_create_args_t args = {.callback = &lvgl_tick_cb, .name = "lvgl_tick"};
  esp_err_t ret = esp_timer_create(&args, &lvgl_tick_timer);
  if (ret == ESP_OK) ret = esp_timer_start_periodic(lvgl_tick_timer, LVGL_TICK_PERIOD_MS * 1000);
  test_lvgl = (ret == ESP_OK);
  if (test_lvgl) ui_init();
  update_hardware_status();
  serial_stage_result(test_names[6], test_lvgl);
  USBSerial.print("         Rotation: "); USBSerial.println(rotation_text);
  USBSerial.printf("         Logical UI: %ldx%ld\n", (long)ui_width(), (long)ui_height());
  return test_lvgl;
}

static bool stage_touch() {
  if (!test_lvgl) { update_hardware_status(); serial_stage_result(test_names[7], false); return false; }
  for (int i = 0; i < 20; i++) {
    if (FT3168->begin()) { test_touch = true; break; }
    delay(200);
  }
  if (test_touch) {
    last_touch_id = (uint32_t)FT3168->IIC_Read_Device_ID();
    test_touch_id_valid = (last_touch_id != 0xFFFFFFFFUL && last_touch_id != 0x00000000UL);
    FT3168->IIC_Write_Device_State(FT3168->Arduino_IIC_Touch::Device::TOUCH_POWER_MODE, FT3168->Arduino_IIC_Touch::Device_Mode::TOUCH_POWER_MONITOR);
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = lvgl_touch_read_cb;
    indev_drv.disp = display_handle;
    lv_indev_drv_register(&indev_drv);
  }
  update_hardware_status();
  serial_stage_result(test_names[7], test_touch);
  USBSerial.printf("         Touch ID: 0x%lX %s\n", (unsigned long)last_touch_id, test_touch_id_valid ? "ID_OK" : "ID_UNRELIABLE");
  return test_touch;
}

static bool stage_rtc() {
  test_rtc = rtc.begin(Wire, IIC_SDA, IIC_SCL);
  update_hardware_status();
  serial_stage_result(test_names[8], test_rtc);
  if (test_rtc) {
    RTC_DateTime d = rtc.getDateTime();
    USBSerial.printf("         RTC: %04d-%02d-%02d %02d:%02d:%02d\n", d.getYear(), d.getMonth(), d.getDay(), d.getHour(), d.getMinute(), d.getSecond());
  }
  return test_rtc;
}

// -------------------------------------------------------------
// RTC access helpers (PCF85063, system I2C bus).
// robco_rtc_read() returns false when RTC is not ready or holds a reset/invalid
// date (PCF85063 restarts at 2000-01-01 after full power loss without backup cell).
// -------------------------------------------------------------
#define ROBCO_RTC_VALID_YEAR_MIN 2024
#define ROBCO_RTC_VALID_YEAR_MAX 2099

bool robco_rtc_read(struct tm *out) {
  if (!test_rtc || out == nullptr) return false;
  RTC_DateTime d = rtc.getDateTime();
  int year = d.getYear();
  int month = d.getMonth();
  int day = d.getDay();
  int hour = d.getHour();
  int minute = d.getMinute();
  int second = d.getSecond();
  if (year < ROBCO_RTC_VALID_YEAR_MIN || year > ROBCO_RTC_VALID_YEAR_MAX) return false;
  if (month < 1 || month > 12 || day < 1 || day > 31) return false;
  if (hour > 23 || minute > 59 || second > 59) return false;
  memset(out, 0, sizeof(*out));
  out->tm_year = year - 1900;
  out->tm_mon = month - 1;
  out->tm_mday = day;
  out->tm_hour = hour;
  out->tm_min = minute;
  out->tm_sec = second;
  out->tm_isdst = -1;
  return true;
}

bool robco_rtc_write(const struct tm &t) {
  if (!test_rtc) return false;
  rtc.setDateTime((uint16_t)(t.tm_year + 1900), (uint8_t)(t.tm_mon + 1), (uint8_t)t.tm_mday,
                  (uint8_t)t.tm_hour, (uint8_t)t.tm_min, (uint8_t)t.tm_sec);
  return true;
}

static bool stage_imu() {
  test_imu = false;
  const uint8_t imu_addresses[] = {ROBCO_QMI8658_ADDRESS, QMI8658_L_SLAVE_ADDRESS, QMI8658_H_SLAVE_ADDRESS};
  for (uint8_t i = 0; i < sizeof(imu_addresses); i++) {
    bool duplicate = false;
    for (uint8_t j = 0; j < i; j++) { if (imu_addresses[j] == imu_addresses[i]) { duplicate = true; break; } }
    if (duplicate) continue;
    const uint8_t addr = imu_addresses[i];
    USBSerial.printf("         Trying QMI8658: 0x%02X\n", addr);
    if (qmi.begin(Wire, addr, IIC_SDA, IIC_SCL)) {
      qmi.configAccelerometer(SensorQMI8658::ACC_RANGE_4G, SensorQMI8658::ACC_ODR_1000Hz, SensorQMI8658::LPF_MODE_0);
      qmi.configGyroscope(SensorQMI8658::GYR_RANGE_64DPS, SensorQMI8658::GYR_ODR_896_8Hz, SensorQMI8658::LPF_MODE_3);
      qmi.enableAccelerometer();
      qmi.enableGyroscope();
      test_imu = true;
      USBSerial.printf("         Active IMU address: 0x%02X\n", addr);
      break;
    }
  }
  update_hardware_status();
  serial_stage_result(test_names[9], test_imu);
  return test_imu;
}

static bool stage_sd() {
  test_sd = false;
  test_sd_skipped = false;
  if (test_expander) { expander.pinMode(7, OUTPUT); expander.digitalWrite(7, HIGH); delay(50); }
  SD_MMC.setPins(SDMMC_CLK, SDMMC_CMD, SDMMC_DATA);
  bool mounted = SD_MMC.begin("/sdcard", true);
  if (!mounted || SD_MMC.cardType() == CARD_NONE) {
    if (mounted) SD_MMC.end();
#if ROBCO_EXPECT_SD_CARD
    update_hardware_status(); serial_stage_result("SD_MMC Card", false); return false;
#else
    test_sd_skipped = true;
    update_hardware_status(); serial_stage_skip(test_names[10], "no card detected"); return true;
#endif
  }
  File wf = SD_MMC.open(SELFTEST_SD_PATH, FILE_WRITE);
  if (wf) { wf.print(SELFTEST_SD_TEXT); wf.close(); }
  File rf = SD_MMC.open(SELFTEST_SD_PATH, FILE_READ);
  if (rf) { test_sd = (rf.readString() == SELFTEST_SD_TEXT); rf.close(); }
  update_hardware_status();
  serial_stage_result(test_names[10], test_sd);
  USBSerial.printf("         SD size: %llu MB\n", SD_MMC.cardSize() / (1024ULL * 1024ULL));
  return test_sd;
}



static bool stage_i2s_begin() {
  pinMode(PA, OUTPUT);
  digitalWrite(PA, ROBCO_AUDIO_PA_ACTIVE_LEVEL);
  i2s.setPins(I2S_BCK_IO, I2S_WS_IO, I2S_DO_IO, I2S_DI_IO, I2S_MCK_IO);
  test_i2s = i2s.begin(I2S_MODE_STD, ES8311_SAMPLE_RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH);
  update_hardware_status();
  serial_stage_result(test_names[11], test_i2s);
  USBSerial.print("         PA level: "); USBSerial.println(ROBCO_AUDIO_PA_ACTIVE_LEVEL == HIGH ? "HIGH" : "LOW");
  return test_i2s;
}

static bool stage_es8311_codec() {
  if (!test_i2s) { update_hardware_status(); serial_stage_result(test_names[12], false); return false; }
  es8311_handle = es8311_create(ES8311_I2C_PORT, ES8311_I2C_ADDR);
  if (!es8311_handle) { update_hardware_status(); serial_stage_result("ES8311 Create", false); return false; }
  const es8311_clock_config_t es_clk = {.mclk_inverted = false, .sclk_inverted = false, .mclk_from_mclk_pin = true, .mclk_frequency = ES8311_SAMPLE_RATE * 256, .sample_frequency = ES8311_SAMPLE_RATE};
  esp_err_t ret = es8311_init(es8311_handle, &es_clk, ES8311_RESOLUTION_16, ES8311_RESOLUTION_16);
  if (ret != ESP_OK) { update_hardware_status(); serial_stage_result("ES8311 Init", false); return false; }
  ret = es8311_sample_frequency_config(es8311_handle, es_clk.mclk_frequency, es_clk.sample_frequency);
  if (ret != ESP_OK) { update_hardware_status(); serial_stage_result("ES8311 Sample Rate", false); return false; }
  ret = es8311_microphone_config(es8311_handle, false);
  if (ret != ESP_OK) { update_hardware_status(); serial_stage_result("ES8311 Mic Config", false); return false; }
  ret = es8311_voice_volume_set(es8311_handle, ES8311_VOICE_VOLUME, NULL);
  if (ret != ESP_OK) { update_hardware_status(); serial_stage_result("ES8311 Volume", false); return false; }
  ret = es8311_voice_mute(es8311_handle, false);
  if (ret != ESP_OK) { update_hardware_status(); serial_stage_result("ES8311 Unmute", false); return false; }
  ret = es8311_microphone_gain_set(es8311_handle, ES8311_MIC_GAIN_VALUE);
  if (ret != ESP_OK) { update_hardware_status(); serial_stage_result("ES8311 Mic Gain", false); return false; }
  audio_mode_text = "driver init only";
  test_es8311_config = true;
  update_hardware_status();
  serial_stage_result(test_names[12], true);
  serial_detail("Audio playback", "DISABLED");
  return test_es8311_config;
}

static void set_backlight_state(bool enabled) {
  if (!test_display) return;
  gfx->setBrightness(enabled ? 220 : 0);
  backlight_on = enabled;
}

static void handle_backlight_button() {
#if ROBCO_ENABLE_BACKLIGHT_BUTTON
  if (!test_expander || !test_display) return;
  const uint32_t now = millis();
  const int raw = expander.digitalRead(ROBCO_BACKLIGHT_BUTTON_PIN);
  if (!backlight_button_initialized) {
    backlight_button_initialized = true;
    backlight_button_last_raw = raw;
    backlight_button_stable_state = raw;
    backlight_button_last_raw_change_ms = now;
    backlight_button_pressed_since_ms = 0;
    backlight_button_last_toggle_ms = now;
    backlight_button_press_armed = false;
    return;
  }
  if (raw != backlight_button_last_raw) { backlight_button_last_raw = raw; backlight_button_last_raw_change_ms = now; return; }
  if ((now - backlight_button_last_raw_change_ms) < ROBCO_BACKLIGHT_BUTTON_DEBOUNCE_MS) return;
  if (raw != backlight_button_stable_state) {
    backlight_button_stable_state = raw;
    if (backlight_button_stable_state == ROBCO_BACKLIGHT_BUTTON_ACTIVE_LEVEL) {
      backlight_button_pressed_since_ms = now;
      backlight_button_press_armed = true;
    } else {
      backlight_button_pressed_since_ms = 0;
      backlight_button_press_armed = false;
    }
    return;
  }
  if (backlight_button_stable_state != ROBCO_BACKLIGHT_BUTTON_ACTIVE_LEVEL) return;
  if (!backlight_button_press_armed) return;
  if ((now - backlight_button_pressed_since_ms) < ROBCO_BACKLIGHT_BUTTON_HOLD_MS) return;
  if ((now - backlight_button_last_toggle_ms) < ROBCO_BACKLIGHT_BUTTON_COOLDOWN_MS) return;
  set_backlight_state(!backlight_on);
  backlight_button_last_toggle_ms = now;
  backlight_button_press_armed = false;
  USBSerial.print("[UI] Backlight long-press toggle: ");
  USBSerial.println(backlight_on ? "ON" : "OFF");
#endif
}

static void handle_pmu_irq_poll() {
  (void)last_pmu_irq_poll_ms;
}

static void serial_monitor() {
#if ROBCO_ENABLE_SERIAL_LIVE_MONITOR
  USBSerial.println("HARDWARE LIVE MONITOR");
  USBSerial.printf("  Self-test: %d/13 OK OR SKIP\n", pass_count());
  USBSerial.printf("  PMU: Temp:%dC VBUS:%s Good:%s SYS:%lumV VBUS:%lumV Status:%s\n", pmu_temperature_c_safe(), power.isVbusIn() ? "Y" : "N", power.isVbusGood() ? "Y" : "N", (unsigned long)pmu_system_mv_safe(), (unsigned long)pmu_vbus_mv_safe(), charger_status_text(power.getChargerStatus()));
  robco_pdu_refresh();
  robco_pdu_log_snapshot("[PDU LIVE]");
  USBSerial.printf("  Audio: I2S:%s ES8311:%s Mode:%s PhysicalPlayback:DISABLED\n", test_i2s ? "OK" : "--", test_es8311_config ? "OK" : "--", audio_mode_text);
#endif
}

static void serial_boot_footer() {
  update_hardware_status();
  USBSerial.println("--------------------------------------------------");
  USBSerial.printf("HARDWARE RESULT: %d/13 OK OR SKIP\n", hardware_status.passedOrSkippedStages);
  USBSerial.println(hardware_status.hardwareReady ? "HARDWARE READY: YES" : "HARDWARE READY: NO");
  USBSerial.println("HARDWARE INITIALIZATION COMPLETE");
  USBSerial.println("UI BOOT LOGS CAN START BELOW");
  USBSerial.println("==================================================");
}

void robco_setup() {
  stage_serial();
  serial_boot_header();
  serial_stage_result(test_names[0], test_serial);
  stage_i2c();
  stage_expander_detect();
  stage_pmu();
  stage_expander_release();
  stage_display();
  stage_lvgl();
  update_ui_after_stage();
  stage_touch();
  update_ui_after_stage();
  stage_rtc();
  update_ui_after_stage();
  stage_imu();
  update_ui_after_stage();
  stage_sd();
  update_ui_after_stage();
  stage_i2s_begin();
  update_ui_after_stage();
  stage_es8311_codec();
  update_ui_after_stage();
  serial_boot_footer();
}

void robco_loop() {
  ui_pump();

  handle_backlight_button();
  handle_pmu_irq_poll();

#if ROBCO_ENABLE_SERIAL_LIVE_MONITOR
  uint32_t now = millis();
  if (now - last_serial_monitor_ms >= SERIAL_MONITOR_INTERVAL_MS) {
    last_serial_monitor_ms = now;
    serial_monitor();
  }
#endif

  // Hotfix 1:
  // Do not use delay(5) here.
  // LVGL tick is driven by esp_timer, and ui_pump() calls lv_timer_handler().
  // A fixed blocking delay in the main runtime path can cause visible jitter,
  // delayed touch processing and uneven footer charge animation.
  yield();
}

#endif
