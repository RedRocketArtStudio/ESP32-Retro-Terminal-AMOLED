/*
  File: app_ui_theme.h
  Project: Fallout Central Terminal
  Layer: Application/UI Theme
Application UI Version: v0.4.3-font-scale-14-32-42-regenerated-range
Status: Added regenerated ShareTech font scale and shared tiny/huge/giant styles

  Ownership:
- Own shared LVGL styles, terminal palette adapters, header/footer objects and common UI creation helpers.
- Do not read PMU hardware directly here.
- Do not own screen-specific state or device telemetry.
- Do not perform recursive object recolor unless explicitly planned and regression-tested.

Change Log:
  v-next-stage9-footer-clock-app-state - 2026-10-01
    - Footer date reads app_state.clock instead of time()/localtime_r().
    - Layout, fonts and colors unchanged.
    
v0.4.3-font-scale-14-32-42-regenerated-range - 2026-06-24
- Registered regenerated ShareTech_14, ShareTech_18, ShareTech_20, ShareTech_26, ShareTech_32 and ShareTech_42 LVGL fonts.
- Documented shared glyph range: ASCII 0x20-0x7E plus °, ±, µ, ×, ÷, μ, …, ≈, ≠, ≤ and ≥.
- Added APP_UI_FONT_TINY, APP_UI_FONT_HUGE and APP_UI_FONT_GIANT semantic aliases.
- Added g_style_tiny_label, g_style_huge_label and g_style_giant_label shared UI styles.
- Added runtime palette refresh for tiny, huge and giant styles.
- Existing header/body/title/menu/footer font semantics remain compatible.
- No screen routing, header/footer geometry, color palette logic, app_state, ESP-NOW, Settings, Demo mode or hardware behavior changed.
All regenerated ShareTech font files use this range:
0x20-0x7E, 0xB0, 0xB1, 0xB5, 0xD7, 0xF7, 0x03BC, 0x2026, 0x2248, 0x2260, 0x2264, 0x2265
0x20-0x7E   Basic printable ASCII
             space
             ! " # $ % & ' ( ) * + , - . /
             0-9
             : ; < = > ? @
             A-Z
             [ \ ] ^ _ `
             a-z
             { | } ~

0xB0        °   degree sign
0xB1        ±   plus-minus sign
0xB5        µ   micro sign
0xD7        ×   multiplication sign
0xF7        ÷   division sign
0x03BC      μ   Greek small letter mu
0x2026      …   ellipsis
0x2248      ≈   approximately equal
0x2260      ≠   not equal
0x2264      ≤   less-than or equal
0x2265      ≥   greater-than or equal
    v0.4.2-color-arch-step2 - 2026-06-18
      - Added AppState RGB to LVGL color adapter functions.
      - Converted APP_UI_COLOR_GREEN, APP_UI_COLOR_DIM_GREEN and APP_UI_COLOR_SELECT to runtime compatibility macros.
      - Added app_ui_theme_apply_runtime_palette() for style-only runtime palette refresh.
      - Preserved all geometry constants and UI creation/navigation helpers.
      - No recursive object recolor is performed, so explicit error/status colors remain owned by their screens.

    v0.1.0-step1-freeze-ui3 - 2026-06-15
      - Freezes the accepted RobCo/Fallout terminal visual language for the first three screens.
      - Keeps the CRT stripe background without Hum Bar, glitch, jitter or other rejected visual effects.
      - Keeps the footer renderer stable and independent from the PMU power-unit fix.
      - Documents all visual tuning constants that are likely to be adjusted during future UI work.
      - No hardware initialization changes.

    v0.1.0-step1-fix30 - 2026-06-14
      - Kept accepted pre-effects visual baseline.
      - Added separate boot header helper with three lines including -Server 1-.
      - Fixed typewriter helper so normal header and boot header use their own text source.
      - Footer helper remains available for Main Menu.
      - No Hum Bar, glitch, micro-jitter or visual-effect timers.

  Notes:
    - English-only comments and technical documentation.
    - This file is a pure UI/theme layer. Do not read PMU hardware directly here.
    - Power-unit animation/detection belongs to a separate PMU patch.
*/

#ifndef APP_UI_THEME_H
#define APP_UI_THEME_H

#include <Arduino.h>
#include <time.h>
#include <lvgl.h>

LV_FONT_DECLARE(ShareTech_14);
LV_FONT_DECLARE(ShareTech_18);
LV_FONT_DECLARE(ShareTech_20);
LV_FONT_DECLARE(ShareTech_26);
LV_FONT_DECLARE(ShareTech_32);
LV_FONT_DECLARE(ShareTech_42);

// -------------------------------------------------------------
// Font mapping
// -------------------------------------------------------------
#define APP_UI_FONT_TINY   (&ShareTech_14)
#define APP_UI_FONT_HEADER (&ShareTech_18)
#define APP_UI_FONT_BODY   (&ShareTech_20)
#define APP_UI_FONT_TITLE  (&ShareTech_26)
#define APP_UI_FONT_HUGE   (&ShareTech_32)
#define APP_UI_FONT_GIANT  (&ShareTech_42)
#define APP_UI_FONT_MENU   (&ShareTech_20)
#define APP_UI_FONT_FOOTER (&ShareTech_18)
/*
TINY   = ShareTech_14   tiny technical notes / micro labels
HEADER = ShareTech_18   standard terminal header
FOOTER = ShareTech_18   footer/date/battery labels
BODY   = ShareTech_20   normal screen text
MENU   = ShareTech_20   menu rows
TITLE  = ShareTech_26   screen titles / medium-large labels
HUGE   = ShareTech_32   large telemetry values
GIANT  = ShareTech_42   very large warning/status values
*/

// -------------------------------------------------------------
// Logical display geometry
// The hardware baseline uses LVGL native 90-degree rotation.
// The accepted logical UI size is 448x368.
// -------------------------------------------------------------
#define APP_UI_WIDTH 448
#define APP_UI_HEIGHT 368

// Header/footer vertical placement.
// APP_UI_HEADER_Y was previously tuned manually on hardware.
#define APP_UI_HEADER_Y 17
#define APP_UI_CONTENT_Y 76
#define APP_UI_FOOTER_Y 338

// -------------------------------------------------------------
// RobCo terminal palette
// -------------------------------------------------------------
#define APP_UI_COLOR_BG          lv_color_make(0, 4, 1)
#define APP_UI_COLOR_BG_STRIPE_1 lv_color_make(0, 6, 2)
#define APP_UI_COLOR_BG_STRIPE_2 lv_color_make(0, 13, 5)
#define APP_UI_COLOR_PANEL       lv_color_make(0, 18, 7)
#define APP_UI_COLOR_DARK        lv_color_make(0, 10, 4)
#define APP_UI_COLOR_BLACK       lv_color_make(0, 0, 0)

// -------------------------------------------------------------
// Runtime terminal palette adapters
// -------------------------------------------------------------
// Existing screens keep using APP_UI_COLOR_GREEN, APP_UI_COLOR_DIM_GREEN
// and APP_UI_COLOR_SELECT. These macros are now compatibility aliases over
// the AppState-owned terminal RGB color model.
static lv_color_t app_ui_color_from_rgb(const AppRgbColor &color) {
  return lv_color_make(color.r, color.g, color.b);
}

static lv_color_t app_ui_color_primary() {
  return app_ui_color_from_rgb(app_state_terminal_primary_color());
}

static lv_color_t app_ui_color_secondary() {
  return app_ui_color_from_rgb(app_state_terminal_secondary_color());
}

static lv_color_t app_ui_color_select_bg() {
  return app_ui_color_from_rgb(app_state_terminal_select_bg_color());
}

static lv_color_t app_ui_color_panel_runtime() {
  return app_ui_color_from_rgb(app_state_terminal_panel_color());
}

static lv_color_t app_ui_color_error() {
  return app_ui_color_from_rgb(app_state_terminal_error_color());
}

#define APP_UI_COLOR_GREEN       app_ui_color_primary()
#define APP_UI_COLOR_DIM_GREEN   app_ui_color_secondary()
#define APP_UI_COLOR_SELECT      app_ui_color_select_bg()

// -------------------------------------------------------------
// Header typewriter settings
// Increase APP_UI_HEADER_TYPE_MS for slower header typing.
// Decrease it for faster header typing.
// -------------------------------------------------------------
#define APP_UI_HEADER_TYPE_MS 24UL

// -------------------------------------------------------------
// CRT stripe background settings
// APP_UI_CRT_BAND_HEIGHT_PX = 3 was accepted on device.
// Higher value: fewer/thicker horizontal stripes.
// Lower value: denser stripes.
// -------------------------------------------------------------
#define APP_UI_CRT_BAND_HEIGHT_PX 3
#define APP_UI_CRT_BAND_OPACITY LV_OPA_COVER

// -------------------------------------------------------------
// Footer battery block settings
// These are visual-only settings. PMU-driven charging animation is intentionally
// not implemented in this frozen UI package because the power-unit fix is handled separately.
// -------------------------------------------------------------
#define APP_UI_POWER_BAR_SEGMENTS 5
#define APP_UI_POWER_BLOCK_WIDTH 6
#define APP_UI_POWER_BLOCK_HEIGHT 13
#define APP_UI_POWER_BLOCK_GAP 3

#define APP_UI_BAT_GROUP_RIGHT_X 428
#define APP_UI_BAT_LABEL_X 260
#define APP_UI_BAT_OPEN_BRACKET_X 305
#define APP_UI_POWER_BLOCK_X 318
#define APP_UI_POWER_BLOCK_Y 343
#define APP_UI_BAT_CLOSE_BRACKET_X 364
#define APP_UI_BAT_COMMA_X 380
#define APP_UI_BAT_PERCENT_X 388
#define APP_UI_BAT_PERCENT_W (APP_UI_BAT_GROUP_RIGHT_X - APP_UI_BAT_PERCENT_X)

static lv_style_t g_style_screen;
static lv_style_t g_style_header_label;
static lv_style_t g_style_tiny_label;
static lv_style_t g_style_body_label;
static lv_style_t g_style_title_label;
static lv_style_t g_style_huge_label;
static lv_style_t g_style_giant_label;
static lv_style_t g_style_dim_label;
static lv_style_t g_style_menu_button;
static lv_style_t g_style_menu_button_selected;
static lv_style_t g_style_menu_label;
static lv_style_t g_style_panel;
static lv_style_t g_style_footer;
static lv_style_t g_style_line;
static bool g_theme_ready = false;

static lv_obj_t *g_footer_left_label = nullptr;
static lv_obj_t *g_footer_bat_label = nullptr;
static lv_obj_t *g_footer_bat_open_bracket_label = nullptr;
static lv_obj_t *g_footer_bat_close_bracket_label = nullptr;
static lv_obj_t *g_footer_bat_comma_label = nullptr;
static lv_obj_t *g_footer_bat_percent_label = nullptr;
static lv_obj_t *g_footer_power_blocks[APP_UI_POWER_BAR_SEGMENTS] = { nullptr };

static lv_obj_t *g_header_label = nullptr;
static const char *g_header_typewriter_text = nullptr;
static bool g_header_typewriter_enabled = false;
static bool g_header_typewriter_completed_once = false;
static uint32_t g_header_typewriter_started_ms = 0;

static void app_ui_update_footer();

static void app_ui_theme_apply_runtime_palette() {
  if (!g_theme_ready) return;

  lv_color_t primaryColor = app_ui_color_primary();
  lv_color_t secondaryColor = app_ui_color_secondary();
  lv_color_t selectColor = app_ui_color_select_bg();

lv_style_set_text_color(&g_style_header_label, primaryColor);
lv_style_set_text_color(&g_style_tiny_label, primaryColor);
lv_style_set_text_color(&g_style_body_label, primaryColor);
lv_style_set_text_color(&g_style_title_label, primaryColor);
lv_style_set_text_color(&g_style_huge_label, primaryColor);
lv_style_set_text_color(&g_style_giant_label, primaryColor);
lv_style_set_text_color(&g_style_menu_label, primaryColor);
lv_style_set_text_color(&g_style_footer, primaryColor);
lv_style_set_text_color(&g_style_dim_label, secondaryColor);

  lv_style_set_bg_color(&g_style_menu_button_selected, selectColor);
  lv_style_set_border_color(&g_style_panel, secondaryColor);
  lv_style_set_line_color(&g_style_line, primaryColor);

  lv_obj_t *screen = lv_scr_act();
  if (screen != nullptr) lv_obj_invalidate(screen);

  app_ui_update_footer();
}


static const char *APP_UI_HEADER_FULL_TEXT =
  "ROBCO IND. UNIFIED OPERATING SYSTEM\n"
  "COPYRIGHT 2075-2077 ROBCO INDUSTRIES";

static const char *APP_UI_BOOT_HEADER_FULL_TEXT =
  "ROBCO IND. UNIFIED OPERATING SYSTEM\n"
  "COPYRIGHT 2075-2077 ROBCO INDUSTRIES\n"
  "-Server 1-";

static const char *APP_UI_MONTH_NAMES[12] = {
  "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
  "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"
};

static void app_ui_theme_init() {
  if (g_theme_ready) return;

  lv_style_init(&g_style_screen);
  lv_style_set_bg_color(&g_style_screen, APP_UI_COLOR_BG);
  lv_style_set_bg_opa(&g_style_screen, LV_OPA_COVER);
  lv_style_set_pad_all(&g_style_screen, 0);
  lv_style_set_border_width(&g_style_screen, 0);
  lv_style_set_radius(&g_style_screen, 0);

  lv_style_init(&g_style_header_label);
  lv_style_set_text_color(&g_style_header_label, APP_UI_COLOR_GREEN);
  lv_style_set_text_font(&g_style_header_label, APP_UI_FONT_HEADER);
  lv_style_set_text_letter_space(&g_style_header_label, 1);
  lv_style_set_text_line_space(&g_style_header_label, 0);
  lv_style_init(&g_style_tiny_label);

lv_style_set_text_color(&g_style_tiny_label, APP_UI_COLOR_GREEN);
lv_style_set_text_font(&g_style_tiny_label, APP_UI_FONT_TINY);
lv_style_set_text_letter_space(&g_style_tiny_label, 1);
lv_style_set_text_line_space(&g_style_tiny_label, 1);

  lv_style_init(&g_style_body_label);
  lv_style_set_text_color(&g_style_body_label, APP_UI_COLOR_GREEN);
  lv_style_set_text_font(&g_style_body_label, APP_UI_FONT_BODY);
  lv_style_set_text_letter_space(&g_style_body_label, 1);
  lv_style_set_text_line_space(&g_style_body_label, 1);

  lv_style_init(&g_style_title_label);
  lv_style_set_text_color(&g_style_title_label, APP_UI_COLOR_GREEN);
  lv_style_set_text_font(&g_style_title_label, APP_UI_FONT_TITLE);
  lv_style_set_text_letter_space(&g_style_title_label, 1);
  lv_style_set_text_line_space(&g_style_title_label, 1);
  
lv_style_init(&g_style_huge_label);
lv_style_set_text_color(&g_style_huge_label, APP_UI_COLOR_GREEN);
lv_style_set_text_font(&g_style_huge_label, APP_UI_FONT_HUGE);
lv_style_set_text_letter_space(&g_style_huge_label, 1);
lv_style_set_text_line_space(&g_style_huge_label, 1);

lv_style_init(&g_style_giant_label);
lv_style_set_text_color(&g_style_giant_label, APP_UI_COLOR_GREEN);
lv_style_set_text_font(&g_style_giant_label, APP_UI_FONT_GIANT);
lv_style_set_text_letter_space(&g_style_giant_label, 1);
lv_style_set_text_line_space(&g_style_giant_label, 1);

  lv_style_init(&g_style_dim_label);
  lv_style_set_text_color(&g_style_dim_label, APP_UI_COLOR_DIM_GREEN);
  lv_style_set_text_font(&g_style_dim_label, APP_UI_FONT_BODY);
  lv_style_set_text_letter_space(&g_style_dim_label, 1);
  lv_style_set_text_line_space(&g_style_dim_label, 1);

  lv_style_init(&g_style_menu_button);
  lv_style_set_bg_color(&g_style_menu_button, APP_UI_COLOR_BG);
  lv_style_set_bg_opa(&g_style_menu_button, LV_OPA_0);
  lv_style_set_border_width(&g_style_menu_button, 0);
  lv_style_set_radius(&g_style_menu_button, 0);
  lv_style_set_pad_left(&g_style_menu_button, 8);
  lv_style_set_pad_right(&g_style_menu_button, 8);
  lv_style_set_pad_top(&g_style_menu_button, 1);
  lv_style_set_pad_bottom(&g_style_menu_button, 1);
  lv_style_set_shadow_width(&g_style_menu_button, 0);

  lv_style_init(&g_style_menu_button_selected);
  lv_style_set_bg_color(&g_style_menu_button_selected, APP_UI_COLOR_SELECT);
  lv_style_set_bg_opa(&g_style_menu_button_selected, LV_OPA_70);
  lv_style_set_border_width(&g_style_menu_button_selected, 0);
  lv_style_set_radius(&g_style_menu_button_selected, 0);
  lv_style_set_pad_left(&g_style_menu_button_selected, 8);
  lv_style_set_pad_right(&g_style_menu_button_selected, 8);
  lv_style_set_pad_top(&g_style_menu_button_selected, 1);
  lv_style_set_pad_bottom(&g_style_menu_button_selected, 1);
  lv_style_set_shadow_width(&g_style_menu_button_selected, 0);

  lv_style_init(&g_style_menu_label);
  lv_style_set_text_color(&g_style_menu_label, APP_UI_COLOR_GREEN);
  lv_style_set_text_font(&g_style_menu_label, APP_UI_FONT_MENU);
  lv_style_set_text_letter_space(&g_style_menu_label, 1);

  lv_style_init(&g_style_panel);
  lv_style_set_bg_color(&g_style_panel, APP_UI_COLOR_DARK);
  lv_style_set_bg_opa(&g_style_panel, LV_OPA_40);
  lv_style_set_border_color(&g_style_panel, APP_UI_COLOR_DIM_GREEN);
  lv_style_set_border_width(&g_style_panel, 1);
  lv_style_set_radius(&g_style_panel, 0);
  lv_style_set_pad_all(&g_style_panel, 8);

  lv_style_init(&g_style_footer);
  lv_style_set_text_color(&g_style_footer, APP_UI_COLOR_GREEN);
  lv_style_set_text_font(&g_style_footer, APP_UI_FONT_FOOTER);
  lv_style_set_text_letter_space(&g_style_footer, 1);

  lv_style_init(&g_style_line);
  lv_style_set_line_color(&g_style_line, APP_UI_COLOR_GREEN);
  lv_style_set_line_width(&g_style_line, 1);
  lv_style_set_line_opa(&g_style_line, LV_OPA_80);

  g_theme_ready = true;
}

static void app_ui_create_crt_background(lv_obj_t *parent) {
  for (int16_t y = 0; y < APP_UI_HEIGHT; y += APP_UI_CRT_BAND_HEIGHT_PX) {
    lv_obj_t *band = lv_obj_create(parent);
    lv_obj_remove_style_all(band);
    lv_obj_set_pos(band, 0, y);
    lv_obj_set_size(band, APP_UI_WIDTH, APP_UI_CRT_BAND_HEIGHT_PX);
    lv_obj_set_style_bg_color(band, ((y / APP_UI_CRT_BAND_HEIGHT_PX) % 2 == 0) ? APP_UI_COLOR_BG_STRIPE_1 : APP_UI_COLOR_BG_STRIPE_2, 0);
    lv_obj_set_style_bg_opa(band, APP_UI_CRT_BAND_OPACITY, 0);
    lv_obj_set_style_border_width(band, 0, 0);
    lv_obj_set_style_radius(band, 0, 0);
    lv_obj_clear_flag(band, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(band, LV_OBJ_FLAG_SCROLLABLE);
  }
}

static lv_obj_t *app_ui_create_root() {
  app_ui_theme_init();
  lv_obj_t *root = lv_scr_act();
  lv_obj_clean(root);
  lv_obj_add_style(root, &g_style_screen, 0);
  lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);

  g_footer_left_label = nullptr;
  g_footer_bat_label = nullptr;
  g_footer_bat_open_bracket_label = nullptr;
  g_footer_bat_close_bracket_label = nullptr;
  g_footer_bat_comma_label = nullptr;
  g_footer_bat_percent_label = nullptr;
  for (uint8_t i = 0; i < APP_UI_POWER_BAR_SEGMENTS; ++i) g_footer_power_blocks[i] = nullptr;

  g_header_label = nullptr;
  g_header_typewriter_enabled = false;
  g_header_typewriter_text = nullptr;

  app_ui_create_crt_background(root);
  return root;
}

static lv_obj_t *app_ui_create_label(lv_obj_t *parent, const char *text, int16_t x, int16_t y, int16_t w, lv_style_t *style) {
  lv_obj_t *label = lv_label_create(parent);
  lv_obj_add_style(label, style, 0);
  lv_obj_set_pos(label, x, y);
  lv_obj_set_width(label, w);
  lv_label_set_long_mode(label, LV_LABEL_LONG_CLIP);
  lv_label_set_text(label, text);
  return label;
}

static void app_ui_create_separator(lv_obj_t *parent, int16_t y) {
  static lv_point_t points[] = { {0, 0}, {408, 0} };
  lv_obj_t *line = lv_line_create(parent);
  lv_obj_add_style(line, &g_style_line, 0);
  lv_line_set_points(line, points, 2);
  lv_obj_set_pos(line, 20, y);
}

static void app_ui_create_header_internal(lv_obj_t *parent, const char *fullText, bool typewriterEnabled, int16_t separatorY) {
  g_header_label = lv_label_create(parent);
  lv_obj_add_style(g_header_label, &g_style_header_label, 0);
  lv_obj_set_pos(g_header_label, 0, APP_UI_HEADER_Y);
  lv_obj_set_width(g_header_label, APP_UI_WIDTH);
  lv_obj_set_style_text_align(g_header_label, LV_TEXT_ALIGN_CENTER, 0);

  g_header_typewriter_text = fullText;
  if (typewriterEnabled && !g_header_typewriter_completed_once) {
    g_header_typewriter_enabled = true;
    g_header_typewriter_started_ms = millis();
    lv_label_set_text(g_header_label, "");
  } else {
    g_header_typewriter_enabled = false;
    lv_label_set_text(g_header_label, fullText);
  }

  app_ui_create_separator(parent, separatorY);
}

static void app_ui_create_header(lv_obj_t *parent, bool typewriterEnabled) {
  app_ui_create_header_internal(parent, APP_UI_HEADER_FULL_TEXT, typewriterEnabled, APP_UI_HEADER_Y + 52);
}

static void app_ui_create_boot_header(lv_obj_t *parent, bool typewriterEnabled) {
  app_ui_create_header_internal(parent, APP_UI_BOOT_HEADER_FULL_TEXT, typewriterEnabled, APP_UI_HEADER_Y + 70);
}

static void app_ui_update_header_typewriter() {
  if (g_header_label == nullptr || !g_header_typewriter_enabled || g_header_typewriter_text == nullptr) return;

  size_t fullLen = strlen(g_header_typewriter_text);
  uint32_t elapsed = millis() - g_header_typewriter_started_ms;
  size_t visibleLen = elapsed / APP_UI_HEADER_TYPE_MS;

  if (visibleLen >= fullLen) {
    lv_label_set_text(g_header_label, g_header_typewriter_text);
    g_header_typewriter_enabled = false;
    g_header_typewriter_completed_once = true;
    return;
  }

  char buffer[160];
  if (visibleLen >= sizeof(buffer)) visibleLen = sizeof(buffer) - 1;
  memcpy(buffer, g_header_typewriter_text, visibleLen);
  buffer[visibleLen] = '\0';
  lv_label_set_text(g_header_label, buffer);
}

static bool app_ui_header_typewriter_is_done() {
  return !g_header_typewriter_enabled;
}

static void app_ui_format_footer_left(char *buffer, size_t bufferSize) {
  const AppState &state = app_state_get();
  uint8_t displayDay = 1;
  uint8_t displayMonthIndex = 0;

  const AppClockState &clock = app_state_clock();
  if (clock.valid && clock.month >= 1 && clock.month <= 12) {
    displayDay = clock.day;
    displayMonthIndex = (uint8_t)(clock.month - 1);
  }

  snprintf(buffer, bufferSize, "%02u %s 2077, %s", displayDay, APP_UI_MONTH_NAMES[displayMonthIndex], state.terminal.timeText);
}

static void app_ui_format_battery_percent(char *buffer, size_t bufferSize) {
  int batteryPercent = app_state_get().terminal.batteryPercent;
  if (batteryPercent >= 0) {
    if (batteryPercent > 100) batteryPercent = 100;
    snprintf(buffer, bufferSize, "%d%%", batteryPercent);
  } else {
    snprintf(buffer, bufferSize, "--%%");
  }
}

static uint8_t app_ui_power_filled_segments() {
  int batteryPercent = app_state_get().terminal.batteryPercent;
  if (batteryPercent < 0) return APP_UI_POWER_BAR_SEGMENTS;
  if (batteryPercent > 100) batteryPercent = 100;

  uint8_t filledSegments = (uint8_t)((batteryPercent + 19) / 20);
  if (filledSegments > APP_UI_POWER_BAR_SEGMENTS) filledSegments = APP_UI_POWER_BAR_SEGMENTS;
  return filledSegments;
}

static void app_ui_create_power_blocks(lv_obj_t *parent) {
  for (uint8_t i = 0; i < APP_UI_POWER_BAR_SEGMENTS; ++i) {
    lv_obj_t *block = lv_obj_create(parent);
    lv_obj_remove_style_all(block);
    lv_obj_set_pos(block, APP_UI_POWER_BLOCK_X + (i * (APP_UI_POWER_BLOCK_WIDTH + APP_UI_POWER_BLOCK_GAP)), APP_UI_POWER_BLOCK_Y);
    lv_obj_set_size(block, APP_UI_POWER_BLOCK_WIDTH, APP_UI_POWER_BLOCK_HEIGHT);
    lv_obj_set_style_bg_color(block, APP_UI_COLOR_GREEN, 0);
    lv_obj_set_style_bg_opa(block, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(block, 0, 0);
    lv_obj_set_style_radius(block, 0, 0);
    lv_obj_clear_flag(block, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(block, LV_OBJ_FLAG_SCROLLABLE);
    g_footer_power_blocks[i] = block;
  }
}

static void app_ui_update_power_blocks() {
  uint8_t filledSegments = app_ui_power_filled_segments();
  for (uint8_t i = 0; i < APP_UI_POWER_BAR_SEGMENTS; ++i) {
    if (g_footer_power_blocks[i] == nullptr) continue;
    if (i < filledSegments) {
      lv_obj_set_style_bg_color(g_footer_power_blocks[i], APP_UI_COLOR_GREEN, 0);
      lv_obj_set_style_bg_opa(g_footer_power_blocks[i], LV_OPA_COVER, 0);
    } else {
      lv_obj_set_style_bg_color(g_footer_power_blocks[i], APP_UI_COLOR_DIM_GREEN, 0);
      lv_obj_set_style_bg_opa(g_footer_power_blocks[i], LV_OPA_40, 0);
    }
  }
}

static void app_ui_create_footer(lv_obj_t *parent) {
  app_ui_create_separator(parent, APP_UI_FOOTER_Y - 8);

  g_footer_left_label = lv_label_create(parent);
  lv_obj_add_style(g_footer_left_label, &g_style_footer, 0);
  lv_obj_set_pos(g_footer_left_label, 18, APP_UI_FOOTER_Y);
  lv_obj_set_width(g_footer_left_label, 206);
  lv_obj_set_style_text_align(g_footer_left_label, LV_TEXT_ALIGN_LEFT, 0);

  g_footer_bat_label = lv_label_create(parent);
  lv_obj_add_style(g_footer_bat_label, &g_style_footer, 0);
  lv_obj_set_pos(g_footer_bat_label, APP_UI_BAT_LABEL_X, APP_UI_FOOTER_Y);
  lv_obj_set_width(g_footer_bat_label, 44);
  lv_obj_set_style_text_align(g_footer_bat_label, LV_TEXT_ALIGN_LEFT, 0);
  lv_label_set_text(g_footer_bat_label, "BAT:");

  g_footer_bat_open_bracket_label = lv_label_create(parent);
  lv_obj_add_style(g_footer_bat_open_bracket_label, &g_style_footer, 0);
  lv_obj_set_pos(g_footer_bat_open_bracket_label, APP_UI_BAT_OPEN_BRACKET_X, APP_UI_FOOTER_Y);
  lv_obj_set_width(g_footer_bat_open_bracket_label, 14);
  lv_label_set_text(g_footer_bat_open_bracket_label, "[");

  app_ui_create_power_blocks(parent);

  g_footer_bat_close_bracket_label = lv_label_create(parent);
  lv_obj_add_style(g_footer_bat_close_bracket_label, &g_style_footer, 0);
  lv_obj_set_pos(g_footer_bat_close_bracket_label, APP_UI_BAT_CLOSE_BRACKET_X, APP_UI_FOOTER_Y);
  lv_obj_set_width(g_footer_bat_close_bracket_label, 16);
  lv_label_set_text(g_footer_bat_close_bracket_label, "]");

  g_footer_bat_comma_label = lv_label_create(parent);
  lv_obj_add_style(g_footer_bat_comma_label, &g_style_footer, 0);
  lv_obj_set_pos(g_footer_bat_comma_label, APP_UI_BAT_COMMA_X, APP_UI_FOOTER_Y);
  lv_obj_set_width(g_footer_bat_comma_label, 12);
  lv_label_set_text(g_footer_bat_comma_label, ",");

  g_footer_bat_percent_label = lv_label_create(parent);
  lv_obj_add_style(g_footer_bat_percent_label, &g_style_footer, 0);
  lv_obj_set_pos(g_footer_bat_percent_label, APP_UI_BAT_PERCENT_X, APP_UI_FOOTER_Y);
  lv_obj_set_width(g_footer_bat_percent_label, APP_UI_BAT_PERCENT_W);
  lv_obj_set_style_text_align(g_footer_bat_percent_label, LV_TEXT_ALIGN_RIGHT, 0);

  app_ui_update_footer();
}

static void app_ui_update_footer() {
  if (g_footer_left_label == nullptr) return;

  char leftText[40];
  char batteryText[16];
  app_ui_format_footer_left(leftText, sizeof(leftText));
  app_ui_format_battery_percent(batteryText, sizeof(batteryText));

  lv_label_set_text(g_footer_left_label, leftText);
  if (g_footer_bat_percent_label != nullptr) lv_label_set_text(g_footer_bat_percent_label, batteryText);
  app_ui_update_power_blocks();
}

static lv_obj_t *app_ui_create_panel(lv_obj_t *parent, int16_t x, int16_t y, int16_t w, int16_t h) {
  lv_obj_t *panel = lv_obj_create(parent);
  lv_obj_add_style(panel, &g_style_panel, 0);
  lv_obj_set_pos(panel, x, y);
  lv_obj_set_size(panel, w, h);
  lv_obj_clear_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
  return panel;
}

static lv_obj_t *app_ui_create_title_box(lv_obj_t *parent, const char *title) {
  lv_obj_t *panel = app_ui_create_panel(parent, 40, APP_UI_CONTENT_Y, 368, 34);
  lv_obj_t *label = lv_label_create(panel);
  lv_obj_add_style(label, &g_style_title_label, 0);
  lv_obj_set_width(label, 348);
  lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(label, title);
  lv_obj_center(label);
  return panel;
}

static lv_obj_t *app_ui_create_menu_button(lv_obj_t *parent, const char *text, int16_t x, int16_t y, int16_t w, int16_t h, bool selected, lv_event_cb_t callback, void *userData) {
  lv_obj_t *button = lv_btn_create(parent);
  lv_obj_remove_style_all(button);
  lv_obj_add_style(button, selected ? &g_style_menu_button_selected : &g_style_menu_button, 0);
  lv_obj_set_pos(button, x, y);
  lv_obj_set_size(button, w, h);
  lv_obj_add_flag(button, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(button, callback, LV_EVENT_CLICKED, userData);

  lv_obj_t *label = lv_label_create(button);
  lv_obj_add_style(label, &g_style_menu_label, 0);
  lv_label_set_text(label, text);
  lv_obj_align(label, LV_ALIGN_LEFT_MID, 0, 0);
  return button;
}

#endif
