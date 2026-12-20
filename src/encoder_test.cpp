#include <Arduino.h>
#include <TM1637Display.h>

namespace {
constexpr uint8_t ENCODER_A_PIN = 2;
constexpr uint8_t ENCODER_B_PIN = 3;
constexpr uint8_t DISPLAY_CLK_PIN = A3;
constexpr uint8_t DISPLAY_DIO_PIN = A4;
constexpr uint8_t DISPLAY_BRIGHTNESS = 5;
constexpr int SPEED_STEP = 5;

TM1637Display display(DISPLAY_CLK_PIN, DISPLAY_DIO_PIN);
uint8_t speedPercent = 0;
uint8_t encoderPrevious = 0;
int8_t encoderSteps = 0;

void updateEncoder() {
  static const int8_t transitions[] = {
      0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
  const uint8_t current = (digitalRead(ENCODER_A_PIN) << 1) |
                          digitalRead(ENCODER_B_PIN);
  encoderSteps += transitions[(encoderPrevious << 2) | current];
  encoderPrevious = current;

  // A complete quadrature cycle represents one encoder detent.
  if (encoderSteps >= 4 || encoderSteps <= -4) {
    const int next = static_cast<int>(speedPercent) +
                     (encoderSteps > 0 ? SPEED_STEP : -SPEED_STEP);
    encoderSteps = 0;
    if (next >= 0 && next <= 100) {
      speedPercent = static_cast<uint8_t>(next);
      display.showNumberDec(speedPercent);
    }
  }
}
}  // namespace

void setup() {
  pinMode(ENCODER_A_PIN, INPUT_PULLUP);
  pinMode(ENCODER_B_PIN, INPUT_PULLUP);
  encoderPrevious = (digitalRead(ENCODER_A_PIN) << 1) |
                    digitalRead(ENCODER_B_PIN);

  display.setBrightness(DISPLAY_BRIGHTNESS);
  display.showNumberDec(speedPercent);
}

void loop() {
  updateEncoder();
}
