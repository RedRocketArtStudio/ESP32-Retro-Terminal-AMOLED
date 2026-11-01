// =============================================================
//  lv_conf.h
//  Fallout Central Terminal
//  Layer: LVGL 8.x Configuration
//  Config Version: v0.1.1-release-minimal-doc-header
//  Status: Minimal release-style LVGL configuration for confirmed AMOLED baseline
//
//  Change Log:
//  v0.1.1-release-minimal-doc-header - 2026-06-23
//    - Added formal English-only file header and local Change Log for non-Git Arduino IDE workflow.
//    - Documented that the current config is a minimal release-style profile.
//    - No LVGL options, color depth, resolution, fonts, asserts, logs or widgets changed.
//  v0.1.0-lvgl-8x-am OLED-baseline - 2026-06-13
//    - Defined LVGL 8.x configuration for Fallout Central Terminal AMOLED baseline.
//    - Set 16-bit color, 448 max resolution values and required widgets/fonts.
//
//  Notes:
//    - Runtime/project currently keeps LVGL logs and asserts disabled.
//    - Do not enable debug asserts in the stable build without hardware regression testing.
// =============================================================

// =============================================================
#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>

#define LV_COLOR_DEPTH 16
#define LV_COLOR_16_SWAP 0
#define LV_HOR_RES_MAX 448
#define LV_VER_RES_MAX 448
#define LV_MEM_CUSTOM 0
#define LV_TICK_CUSTOM 0
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_DEFAULT &lv_font_montserrat_14
#define LV_USE_LOG 0
#define LV_USE_ASSERT_NULL 0
#define LV_USE_ASSERT_MALLOC 0
#define LV_USE_ASSERT_STYLE 0
#define LV_USE_ASSERT_MEM_INTEGRITY 0
#define LV_USE_ASSERT_OBJ 0
#define LV_USE_LABEL 1
#define LV_USE_BTN 1
#define LV_USE_IMG 1
#define LV_USE_TEXTAREA 1
#define LV_LABEL_TEXT_SELECTION 1

#endif
