#pragma once

#include <MeshCore.h>
#include <Arduino.h>
#include <helpers/NRF52Board.h>

#define  PIN_VBAT_READ 17
#define  ADC_MULTIPLIER   (1.815f) // dependent on voltage divider resistors. TODO: more accurate battery tracking

class PromicroBoard : public NRF52BoardDCDC {
protected:
  uint8_t btn_prev_state;
  float adc_mult = ADC_MULTIPLIER;

public:
  PromicroBoard() : NRF52Board("ProMicro_OTA") {}
  void begin();

  #define BATTERY_SAMPLES 8

  uint16_t getBattMilliVolts() override {
    uint32_t raw_sum = 0;
    
    // Read using the built-in core function, which enables the correct VDDH registers in the background
    for (int i = 0; i < BATTERY_SAMPLES; i++) {
      raw_sum += analogReadVDDHDIV5();
      delayMicroseconds(10);
    }
    uint32_t raw_avg = raw_sum / BATTERY_SAMPLES;

    // analogReadVDDHDIV5 returns a 10-bit value (0-1023) by default
    // nRF52 internal circuit: 0.6V reference * gain 6 * divider 5 = 18V range (18000 mV)
    // Formula: (raw * 18000) / 1024
    uint32_t voltage_mv = (raw_avg * 18000) / 1024;

    // Return 0 if the voltage is unreasonably low (e.g., node is not running directly from VDDH)
    if (voltage_mv < 2000) return 0;

    // Compensate for voltage drop / ADC offset on nice!nano v2 (calibrated +60 mV against INA219)
    return (uint16_t)(voltage_mv + 60);
  }


  bool setAdcMultiplier(float multiplier) override {
    if (multiplier == 0.0f) {
      adc_mult = ADC_MULTIPLIER;}
    else {
      adc_mult = multiplier;
    }
    return true;
  }
  float getAdcMultiplier() const override {
    if (adc_mult == 0.0f) {
      return ADC_MULTIPLIER;
    } else {
      return adc_mult;
    }
  }

  const char* getManufacturerName() const override {
    return "ProMicro DIY";
  }

  int buttonStateChanged() {
    #ifdef BUTTON_PIN
      uint8_t v = digitalRead(BUTTON_PIN);
      if (v != btn_prev_state) {
        btn_prev_state = v;
        return (v == LOW) ? 1 : -1;
      }
    #endif
      return 0;
  }
};
