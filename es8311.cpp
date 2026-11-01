/*
File: es8311.cpp
Project: Fallout Central Terminal
Layer: Hardware / ES8311 Audio Codec Driver
Driver Version: v0.1.1-i2c-read-check-fix1
Status: ES8311 sample-frequency configuration now fails immediately if the R_CLK2 read fails

Change Log:
v0.1.1-i2c-read-check-fix1 - 2026-06-23
- Added explicit rd() result check before modifying and writing R_CLK2 in es8311_sample_frequency_config().
- Prevents continuing codec configuration with a default zero register value after an I2C read failure.
- Preserved all register values, supported sample rate contract, reset sequence, volume/mute/fade APIs and public function signatures.
v0.1.0-minimal-arduino-es8311-driver - 2026-06-13
- Minimal Arduino-compatible ES8311 implementation for Fallout Central Terminal.
*/
#include <Arduino.h>
#include <Wire.h>
#include "es8311.h"

#ifndef BIT
#define BIT(n) (1U << (n))
#endif

#define R_RESET 0x00
#define R_CLK1 0x01
#define R_CLK2 0x02
#define R_CLK3 0x03
#define R_CLK4 0x04
#define R_CLK5 0x05
#define R_CLK6 0x06
#define R_CLK7 0x07
#define R_CLK8 0x08
#define R_SDPIN 0x09
#define R_SDPOUT 0x0A
#define R_SYS0D 0x0D
#define R_SYS0E 0x0E
#define R_SYS12 0x12
#define R_SYS13 0x13
#define R_SYS14 0x14
#define R_ADC15 0x15
#define R_ADC16 0x16
#define R_ADC17 0x17
#define R_ADC1C 0x1C
#define R_DAC31 0x31
#define R_DAC32 0x32
#define R_DAC37 0x37

struct es8311_dev_t {
  uint8_t port;
  uint16_t dev_addr;
};

static esp_err_t wr(es8311_handle_t dev, uint8_t reg, uint8_t value) {
  if (!dev) return ESP_ERR_INVALID_ARG;
  es8311_dev_t *c = (es8311_dev_t *)dev;
  Wire.beginTransmission((uint8_t)c->dev_addr);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0 ? ESP_OK : ESP_FAIL;
}

static esp_err_t rd(es8311_handle_t dev, uint8_t reg, uint8_t *value) {
  if (!dev || !value) return ESP_ERR_INVALID_ARG;
  es8311_dev_t *c = (es8311_dev_t *)dev;
  Wire.beginTransmission((uint8_t)c->dev_addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return ESP_FAIL;
  if (Wire.requestFrom((uint8_t)c->dev_addr, (uint8_t)1) != 1) return ESP_FAIL;
  *value = Wire.read();
  return ESP_OK;
}

static esp_err_t resolution_bits(uint8_t *reg, es8311_resolution_t res) {
  if (!reg) return ESP_ERR_INVALID_ARG;
  switch (res) {
    case ES8311_RESOLUTION_16: *reg |= (3 << 2); return ESP_OK;
    case ES8311_RESOLUTION_18: *reg |= (2 << 2); return ESP_OK;
    case ES8311_RESOLUTION_20: *reg |= (1 << 2); return ESP_OK;
    case ES8311_RESOLUTION_24: *reg |= (0 << 2); return ESP_OK;
    case ES8311_RESOLUTION_32: *reg |= (4 << 2); return ESP_OK;
    default: return ESP_ERR_INVALID_ARG;
  }
}

extern "C" es8311_handle_t es8311_create(const unsigned int port, const uint16_t dev_addr) {
  es8311_dev_t *c = (es8311_dev_t *)calloc(1, sizeof(es8311_dev_t));
  if (!c) return nullptr;
  c->port = (uint8_t)port;
  c->dev_addr = dev_addr;
  return (es8311_handle_t)c;
}

extern "C" void es8311_delete(es8311_handle_t dev) {
  if (dev) free(dev);
}

extern "C" esp_err_t es8311_sample_frequency_config(es8311_handle_t dev, int mclk_frequency, int sample_frequency) {
  if (!dev) return ESP_ERR_INVALID_ARG;
  if (mclk_frequency != 4096000 || sample_frequency != 16000) return ESP_ERR_INVALID_ARG;
  uint8_t reg02 = 0;
  if (rd(dev, R_CLK2, &reg02) != ESP_OK) return ESP_FAIL;
  reg02 &= 0x07;
  if (wr(dev, R_CLK2, reg02) != ESP_OK) return ESP_FAIL;
  if (wr(dev, R_CLK3, 0x10) != ESP_OK) return ESP_FAIL;
  if (wr(dev, R_CLK4, 0x10) != ESP_OK) return ESP_FAIL;
  if (wr(dev, R_CLK5, 0x00) != ESP_OK) return ESP_FAIL;
  if (wr(dev, R_CLK6, 0x03) != ESP_OK) return ESP_FAIL;
  if (wr(dev, R_CLK7, 0x00) != ESP_OK) return ESP_FAIL;
  if (wr(dev, R_CLK8, 0xFF) != ESP_OK) return ESP_FAIL;
  return ESP_OK;
}

extern "C" esp_err_t es8311_init(es8311_handle_t dev, const es8311_clock_config_t *const clk_cfg, const es8311_resolution_t res_in, const es8311_resolution_t res_out) {
  if (!dev || !clk_cfg) return ESP_ERR_INVALID_ARG;
  if (wr(dev, R_RESET, 0x1F) != ESP_OK) return ESP_FAIL;
  delay(20);
  if (wr(dev, R_RESET, 0x00) != ESP_OK) return ESP_FAIL;
  if (wr(dev, R_RESET, 0x80) != ESP_OK) return ESP_FAIL;
  uint8_t reg01 = 0x3F;
  if (!clk_cfg->mclk_from_mclk_pin) reg01 |= BIT(7);
  if (clk_cfg->mclk_inverted) reg01 |= BIT(6);
  if (wr(dev, R_CLK1, reg01) != ESP_OK) return ESP_FAIL;
  if (es8311_sample_frequency_config(dev, clk_cfg->mclk_frequency, clk_cfg->sample_frequency) != ESP_OK) return ESP_FAIL;
  uint8_t reg09 = 0;
  uint8_t reg0A = 0;
  if (resolution_bits(&reg09, res_in) != ESP_OK) return ESP_ERR_INVALID_ARG;
  if (resolution_bits(&reg0A, res_out) != ESP_OK) return ESP_ERR_INVALID_ARG;
  if (wr(dev, R_SDPIN, reg09) != ESP_OK) return ESP_FAIL;
  if (wr(dev, R_SDPOUT, reg0A) != ESP_OK) return ESP_FAIL;
  if (wr(dev, R_SYS0D, 0x01) != ESP_OK) return ESP_FAIL;
  if (wr(dev, R_SYS0E, 0x02) != ESP_OK) return ESP_FAIL;
  if (wr(dev, R_SYS12, 0x00) != ESP_OK) return ESP_FAIL;
  if (wr(dev, R_SYS13, 0x10) != ESP_OK) return ESP_FAIL;
  if (wr(dev, R_ADC1C, 0x6A) != ESP_OK) return ESP_FAIL;
  if (wr(dev, R_DAC37, 0x08) != ESP_OK) return ESP_FAIL;
  return ESP_OK;
}

extern "C" esp_err_t es8311_microphone_config(es8311_handle_t dev, bool digital_mic) {
  uint8_t reg14 = 0x1A;
  if (digital_mic) reg14 |= BIT(6);
  if (wr(dev, R_ADC17, 0xC8) != ESP_OK) return ESP_FAIL;
  return wr(dev, R_SYS14, reg14);
}

extern "C" esp_err_t es8311_voice_volume_set(es8311_handle_t dev, int volume, int *volume_set) {
  if (volume < 0) volume = 0;
  if (volume > 100) volume = 100;
  int reg_value = volume == 0 ? 0 : ((volume * 256) / 100) - 1;
  if (volume_set) *volume_set = volume;
  return wr(dev, R_DAC32, (uint8_t)reg_value);
}

extern "C" esp_err_t es8311_voice_volume_get(es8311_handle_t dev, int *volume) {
  if (!volume) return ESP_ERR_INVALID_ARG;
  uint8_t v = 0;
  if (rd(dev, R_DAC32, &v) != ESP_OK) return ESP_FAIL;
  *volume = v == 0 ? 0 : ((v * 100) / 256) + 1;
  return ESP_OK;
}

extern "C" esp_err_t es8311_voice_mute(es8311_handle_t dev, bool enable) {
  uint8_t v = 0;
  if (rd(dev, R_DAC31, &v) != ESP_OK) return ESP_FAIL;
  if (enable) v |= BIT(6) | BIT(5);
  else v &= ~(BIT(6) | BIT(5));
  return wr(dev, R_DAC31, v);
}

extern "C" esp_err_t es8311_microphone_gain_set(es8311_handle_t dev, es8311_mic_gain_t gain_db) {
  return wr(dev, R_ADC16, (uint8_t)gain_db);
}

extern "C" esp_err_t es8311_voice_fade(es8311_handle_t dev, const es8311_fade_t fade) {
  uint8_t v = 0;
  if (rd(dev, R_DAC37, &v) != ESP_OK) return ESP_FAIL;
  v &= 0x0F;
  v |= ((uint8_t)fade << 4);
  return wr(dev, R_DAC37, v);
}

extern "C" esp_err_t es8311_microphone_fade(es8311_handle_t dev, const es8311_fade_t fade) {
  uint8_t v = 0;
  if (rd(dev, R_ADC15, &v) != ESP_OK) return ESP_FAIL;
  v &= 0x0F;
  v |= ((uint8_t)fade << 4);
  return wr(dev, R_ADC15, v);
}

extern "C" void es8311_register_dump(es8311_handle_t dev) {
  if (!dev) return;
  for (uint8_t reg = 0; reg < 0x4A; reg++) {
    uint8_t value = 0;
    if (rd(dev, reg, &value) == ESP_OK) {
      Serial.printf("ES8311 REG 0x%02X = 0x%02X\n", reg, value);
    }
  }
}
