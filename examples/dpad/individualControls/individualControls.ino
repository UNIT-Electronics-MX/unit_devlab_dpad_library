/**
 * @file individualControls.ino
 * @brief Uses S1 to S4 as four independent controls.
 *
 * Each if block runs on every poll while its button is held, also when other
 * buttons are pressed. Put your action inside the block. The Serial output only
 * reports changes.
 *
 * Compatible with ESP32, RP2040/RP2350, STM32 and AVR.
 *
 * @author Jonathan Mejorado
 * @organization UNIT Electronics MX
 */

#include <Arduino.h>
#include <Wire.h>
#include <DevLab_DPad.h>

#if defined(ARDUINO_ARCH_RP2040) || defined(ARDUINO_ARCH_RP2350)
  #define I2C_BUS Wire
  #if defined(PIN_WIRE1_SDA) && defined(PIN_WIRE1_SCL) && \
      PIN_WIRE1_SDA == 24U && PIN_WIRE1_SCL == 25U
    // Pulsar connector pins.
    constexpr int SDA_PIN = 24;
    constexpr int SCL_PIN = 25;
    constexpr int RST_PIN = 16;  // D3 on the Pulsar
  #else
    // Generic RP2040/RP2350 wiring.
    constexpr int SDA_PIN = 12;
    constexpr int SCL_PIN = 13;
    constexpr int RST_PIN = 16;
  #endif
  constexpr uint32_t I2C_FREQ = 400000UL;
#elif defined(ARDUINO_ARCH_ESP32)
  #define I2C_BUS Wire
  constexpr int SDA_PIN = 6;
  constexpr int SCL_PIN = 7;
  constexpr int RST_PIN = 4;
  constexpr uint32_t I2C_FREQ = 400000UL;
#elif defined(ARDUINO_ARCH_STM32)
  // STM32duino: default I2C pins of the selected board.
  #define I2C_BUS Wire
  constexpr int SDA_PIN = SDA;
  constexpr int SCL_PIN = SCL;
  constexpr int RST_PIN = PB0;
  constexpr uint32_t I2C_FREQ = 400000UL;
#elif defined(ARDUINO_ARCH_AVR)
  // AVR has fixed I2C pins (Uno/Nano: A4/A5, Mega: 20/21, Leonardo: 2/3);
  // SDA/SCL come from the board variant and begin() ignores the pin numbers.
  #define I2C_BUS Wire
  constexpr int SDA_PIN = SDA;
  constexpr int SCL_PIN = SCL;
  constexpr int RST_PIN = 3;
  constexpr uint32_t I2C_FREQ = 100000UL;  // 400 kHz fails through the level shifter on the UNO
#else
#error "Use an ESP32, RP2040, RP2350, STM32, or AVR master"
#endif

constexpr uint32_t POLL_INTERVAL_MS = 25U;

DevLab_DPad dpad(I2C_BUS, DevLab_DPad::DEFAULT_ADDRESS, I2C_FREQ);
uint32_t lastPollMs = 0U;
int lastPrinted = -1;  // Forces the first state (including zero) to be printed.
bool connected = true;

void printPressed(uint8_t buttons) {
  const uint8_t masks[] = {DevLab_DPad::S1, DevLab_DPad::S2, DevLab_DPad::S3, DevLab_DPad::S4};
  const char *const names[] = {"S1", "S2", "S3", "S4"};
  Serial.print("Pressed: ");
  if (buttons == 0U) {
    Serial.println("none");
    return;
  }
  bool separator = false;
  for (uint8_t i = 0U; i < 4U; ++i) {
    if ((buttons & masks[i]) == 0U) continue;
    if (separator) Serial.print('+');
    Serial.print(names[i]);
    separator = true;
  }
  Serial.println();
}

void setup() {
  // RST wire to the module (optional). Release it: an unconfigured pin can hold the module in reset.
  pinMode(RST_PIN, INPUT);
  Serial.begin(115200);
  delay(500);
  dpad.beginRecovered(SDA_PIN, SCL_PIN);
  if (dpad.locate()) dpad.printInfo(Serial);
}

void loop() {
  if (millis() - lastPollMs < POLL_INTERVAL_MS) return;
  lastPollMs = millis();

  uint8_t buttons = 0U;
  if (!dpad.readButtons(buttons)) {
    // Handle unavailable input here, e.g. stop an active action. The library
    // looks for the module again on the following calls.
    if (connected) {
      Serial.println("D-Pad not responding; check wiring, power and firmware");
      connected = false;
    }
    dpad.locate();
    return;
  }
  if (!connected) {
    Serial.println("D-Pad connected");
    connected = true;
    lastPrinted = -1;
  }

  // Independent controls: several blocks may run in the same poll.
  if (buttons & DevLab_DPad::S1) {
    // Your action while S1 is pressed.
  }
  if (buttons & DevLab_DPad::S2) {
    // Your action while S2 is pressed.
  }
  if (buttons & DevLab_DPad::S3) {
    // Your action while S3 is pressed.
  }
  if (buttons & DevLab_DPad::S4) {
    // Your action while S4 is pressed.
  }
  if (buttons == 0U) {
    // All buttons are released.
  }

  if (buttons != lastPrinted) {
    printPressed(buttons);
    lastPrinted = buttons;
  }
}
