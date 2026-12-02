/*

  This is the code for my custom RP2040 dev board named FORGE (https://github.com/Gusus169/FORGE-V1.0)
  In this test Forge RP2040 is performing the role of MCP3008 in my asic design however rotating fixed values.

LOCAL numbering (not standard Pico physical pins):
    GP16 / J3-20 : input  from FPGA MOSI
    GP17 / J3-19 : input  from FPGA CS_n
    GP18 / J3-17 : input  from FPGA SCLK
    GP19 / J3-16 : output to   FPGA MISO
    GND  / J3-18 : common ground
    GP25        : onboard Forge GRB NeoPixel flame animation (It looks cool lol)
*/

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <atomic>
#include "hardware/pio.h"
#include "hardware/pio_instructions.h"
#include "hardware/gpio.h"

constexpr uint PIN_DIN = 16;
constexpr uint PIN_CS = 17;
constexpr uint PIN_SCLK = 18;
constexpr uint PIN_DOUT = 19;
constexpr uint8_t FORGE_RGB_PIN = 25;
constexpr uint16_t FLAME_REFRESH_MS = 25;
constexpr uint COMPLETE_IRQ = 7;
// starting adc reading 
std::atomic<uint32_t> readings[3] = {{0}, {512}, {1023}};
Adafruit_NeoPixel forge(1, FORGE_RGB_PIN, NEO_GRB + NEO_KHZ800);
float heat = 20.0f, targetHeat = 20.0f;
uint32_t nextHeatEvent = 0, lastFlame = 0;

PIO adcPio = pio1;
uint adcSm = 0, adcOffset = 0;
std::atomic<bool> ready{false};
std::atomic<uint32_t> requests[3]{};
std::atomic<uint32_t> badCommands{0};
std::atomic<uint32_t> lastCommand{0};
std::atomic<uint32_t> lastRawWord{0};
std::atomic<uint32_t> completeFrames{0};
std::atomic<uint32_t> abortedFrames{0};
bool core1_separate_stack = true;

// Instruction addresses below are relative to the program's load offset.
// Command input: first 12 rising edges. B9 output: just after falling edge 14.
static const uint16_t adcInstructions[] = {
  static_cast<uint16_t>(pio_encode_wait_gpio(false, PIN_CS)),       // 0  wait until selected
  static_cast<uint16_t>(pio_encode_set(pio_pins, 0)),               // 1  default/null response
  static_cast<uint16_t>(pio_encode_set(pio_x, 11)),                 // 2  receive 12 bits
  static_cast<uint16_t>(pio_encode_wait_gpio(true, PIN_SCLK)),      // 3
  static_cast<uint16_t>(pio_encode_in(pio_pins, 1)),                // 4
  static_cast<uint16_t>(pio_encode_wait_gpio(false, PIN_SCLK)),     // 5
  static_cast<uint16_t>(pio_encode_jmp_x_dec(3)),                   // 6
  static_cast<uint16_t>(pio_encode_push(false, true)),             // 7  command to core 1
  static_cast<uint16_t>(pio_encode_pull(false, true)),             // 8  response from core 1
  static_cast<uint16_t>(pio_encode_wait_gpio(true, PIN_SCLK)),      // 9  rising edge 13
  static_cast<uint16_t>(pio_encode_wait_gpio(false, PIN_SCLK)),     // 10 falling edge 13
  static_cast<uint16_t>(pio_encode_wait_gpio(true, PIN_SCLK)),      // 11 rising edge 14
  static_cast<uint16_t>(pio_encode_wait_gpio(false, PIN_SCLK)),     // 12 falling edge 14
  static_cast<uint16_t>(pio_encode_set(pio_x, 9)),                  // 13 send ten response bits
  static_cast<uint16_t>(pio_encode_out(pio_pins, 1)),               // 14 B9 first, B0 last
  static_cast<uint16_t>(pio_encode_wait_gpio(true, PIN_SCLK)),      // 15 FPGA samples the bit
  static_cast<uint16_t>(pio_encode_wait_gpio(false, PIN_SCLK)),     // 16
  static_cast<uint16_t>(pio_encode_jmp_x_dec(14)),                  // 17
  static_cast<uint16_t>(pio_encode_irq_set(false, COMPLETE_IRQ)),   // 18 last falling edge completed
  static_cast<uint16_t>(pio_encode_set(pio_pins, 0)),               // 19 return to zero
  static_cast<uint16_t>(pio_encode_wait_gpio(true, PIN_CS))         // 20 wait for deselection
};
static const pio_program adcProgram = {
  adcInstructions,
  static_cast<uint8_t>(sizeof(adcInstructions) / sizeof(adcInstructions[0])),
  -1
};

void rearmAdc() {
  pio_sm_set_enabled(adcPio, adcSm, false);
  pio_sm_clear_fifos(adcPio, adcSm);
  pio_sm_restart(adcPio, adcSm);
  pio_interrupt_clear(adcPio, COMPLETE_IRQ);
  pio_sm_exec(adcPio, adcSm, pio_encode_mov(pio_isr, pio_null));
  pio_sm_set_pins_with_mask(adcPio, adcSm, 0, 1u << PIN_DOUT);
  pio_sm_exec(adcPio, adcSm, pio_encode_jmp(adcOffset));
  pio_sm_set_enabled(adcPio, adcSm, true);
}

void initAdc() {
  gpio_init(PIN_DIN);  gpio_set_dir(PIN_DIN, GPIO_IN);  gpio_pull_down(PIN_DIN);
  gpio_init(PIN_SCLK);gpio_set_dir(PIN_SCLK, GPIO_IN);gpio_pull_down(PIN_SCLK);
  gpio_init(PIN_CS);   gpio_set_dir(PIN_CS, GPIO_IN);   gpio_pull_up(PIN_CS);
  adcSm = pio_claim_unused_sm(adcPio, true);
  adcOffset = pio_add_program(adcPio, &adcProgram);
  pio_gpio_init(adcPio, PIN_DOUT);
  pio_sm_config config = pio_get_default_sm_config();
  sm_config_set_wrap(&config, adcOffset, adcOffset + adcProgram.length - 1);
  sm_config_set_in_pins(&config, PIN_DIN);
  sm_config_set_out_pins(&config, PIN_DOUT, 1);
  sm_config_set_set_pins(&config, PIN_DOUT, 1);
  sm_config_set_in_shift(&config, false, false, 32);  // shift left, explicit PUSH
  sm_config_set_out_shift(&config, false, false, 32); // shift left, explicit PULL
  sm_config_set_clkdiv(&config, 1.0f);
  pio_sm_init(adcPio, adcSm, adcOffset, &config);
  pio_sm_set_consecutive_pindirs(adcPio, adcSm, PIN_DOUT, 1, true);
  pio_sm_set_pins_with_mask(adcPio, adcSm, 0, 1u << PIN_DOUT);
  // Remain disabled until core 1 has observed CS high: sync to a fresh frame.
}

void setup1() {
  while (!ready.load(std::memory_order_acquire)) tight_loop_contents();
}

void loop1() {
  static bool synchronized = false, active = false, finished = false;
  const bool deselected = gpio_get(PIN_CS);
  if (!synchronized) {
    if (deselected) {
      rearmAdc();
      synchronized = true;
    }
    return;
  }
  if (pio_interrupt_get(adcPio, COMPLETE_IRQ)) {
    pio_interrupt_clear(adcPio, COMPLETE_IRQ);
    completeFrames.store(completeFrames.load(std::memory_order_relaxed) + 1,
                         std::memory_order_relaxed);
    finished = true;
  }
  if (deselected) {
    if (active) {
      if (!finished)
        abortedFrames.store(abortedFrames.load(std::memory_order_relaxed) + 1,
                            std::memory_order_relaxed);
      rearmAdc();
      active = false;
      finished = false;
    }
    return;
  }
  active = true;
  if (!pio_sm_is_rx_fifo_empty(adcPio, adcSm)) {
    const uint32_t rawWord = pio_sm_get(adcPio, adcSm);
    const uint32_t command = rawWord & 0xfffu;
    lastRawWord.store(rawWord, std::memory_order_relaxed);
    lastCommand.store(command, std::memory_order_relaxed);
    const uint channel = command & 7u;
    uint32_t value = 0;
    if ((command & 0xff8u) == 0x018u && channel < 3) {
      value = readings[channel].load();
            requests[channel].store(requests[channel].load(std::memory_order_relaxed) + 1,
                              std::memory_order_relaxed);
    } else {
      badCommands.store(badCommands.load(std::memory_order_relaxed) + 1,
                        std::memory_order_relaxed);
    }
    // OUT shifts bit 31 first. Put the ten-bit value in bits 31..22.
    pio_sm_put(adcPio, adcSm, value << 22);
  }
}

void forgeColor(float h) {
  h = constrain(h, 0.0f, 100.0f);
  uint8_t red, green, blue;
  if (h < 25) {
    const float t = h / 25.0f;
    red = 15 + t * 45; green = t * 3; blue = 0;
  } else if (h < 50) {
    const float t = (h - 25) / 25.0f;
    red = 60 + t * 80; green = 3 + t * 10; blue = 0;
  } else if (h < 70) {
    const float t = (h - 50) / 20.0f;
    red = 140 + t * 70; green = 13 + t * 35; blue = 0;
  } else if (h < 88) {
    const float t = (h - 70) / 18.0f;
    red = 210 + t * 35; green = 48 + t * 55; blue = 0;
  } else if (h < 97) {
    const float t = (h - 88) / 9.0f;
    red = 245; green = 100 + t * 100; blue = t * 10;
  } else {
    const float t = (h - 97) / 3.0f;
    red = 255; green = 200 + t * 55; blue = 10 + t * 30;
  }
  forge.setPixelColor(0, forge.Color(red, green, blue));
  forge.show();
}

void updateForge(uint32_t now) {
  if ((int32_t)(now - nextHeatEvent) >= 0) {
    const int roll = random(100);
    if (roll < 55) { targetHeat = random(20, 55); nextHeatEvent = now + random(700, 1800); }
    else if (roll < 85) { targetHeat = random(50, 78); nextHeatEvent = now + random(500, 1400); }
    else if (roll < 97) { targetHeat = random(75, 94); nextHeatEvent = now + random(300, 900); }
    else { targetHeat = random(96, 100); nextHeatEvent = now + random(150, 400); }
  }
  const float desired = targetHeat;
  heat += (desired - heat) * (desired > heat ? 0.018f : 0.008f);
  forgeColor(heat + random(-10, 11) / 10.0f);
}

// Changea the ADC values sent for the three channels
void setReadings(int red, int green, int blue) {
  readings[0].store(red);
  readings[1].store(green);
  readings[2].store(blue);
}

void setup() {
  Serial.begin(115200);
  initAdc();
  forge.begin();
  forge.setBrightness(100);
  forge.clear();
  forge.show();
  randomSeed(micros());
  nextHeatEvent = millis() + 500;
  ready.store(true, std::memory_order_release);
}

void loop() {
  const uint32_t now = millis();
    //
  static uint32_t lastChange = 0;
  static int test = 0;

  if (now - lastChange >= 5000) {
    lastChange = now;
    test++;

    if (test == 3) {
      test = 0;
    }

    //
    if (test == 0) {
      setReadings(0, 512, 1023);
    }

    if (test == 1) {
      setReadings(1023, 0, 512);
    }

    if (test == 2) {
      setReadings(128, 400, 1023);
    }

    Serial.print("Test ");
    Serial.println(test);
  }
  if ((uint32_t)(now - lastFlame) >= FLAME_REFRESH_MS) {
    lastFlame = now;
    updateForge(now);
  }
  static uint32_t lastReport = 0;
  if (Serial && (uint32_t)(now - lastReport) >= 1000) {
    lastReport = now;
    Serial.print("Red=");
    Serial.print(readings[0].load());

    Serial.print(" Green=");
    Serial.print(readings[1].load());

    Serial.print(" Blue=");
    Serial.print(readings[2].load());

    Serial.print(" Complete=");
    Serial.print(completeFrames.load());

    Serial.print(" Bad=");
    Serial.print(badCommands.load());

    Serial.print(" Aborted=");
    Serial.println(abortedFrames.load());
  }
}
