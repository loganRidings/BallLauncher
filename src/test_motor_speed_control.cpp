#include <Arduino.h>
#include <Servo.h>
#include <TM1637Display.h>

namespace {
constexpr uint8_t ENCODER_A_PIN = 2;
constexpr uint8_t ENCODER_B_PIN = 3;
constexpr uint8_t DISPLAY_CLK_PIN = A3;
constexpr uint8_t DISPLAY_DIO_PIN = A4;
constexpr uint8_t ESC_1_PIN = 9;
// constexpr uint8_t ESC_2_PIN = 10;

constexpr uint8_t DISPLAY_BRIGHTNESS = 5;
constexpr int SPEED_STEP = 1;  // 1% step
constexpr int MAX_SPEED_PERCENT = 100;  // Limit to 20% of top speed
constexpr int ESC_STOP_US = 1100;
constexpr int ESC_FULL_US = 1940;

TM1637Display display(DISPLAY_CLK_PIN, DISPLAY_DIO_PIN);
Servo esc1;
// Servo esc2;

uint8_t speedPercent = 0;
uint8_t encoderPrevious = 0;
int8_t encoderSteps = 0;

void setMotorSpeed(uint8_t percent) {
  const int pulse = ESC_STOP_US +
                    (static_cast<long>(ESC_FULL_US - ESC_STOP_US) * percent) / 100;
  esc1.writeMicroseconds(pulse);
//   esc2.writeMicroseconds(pulse);
}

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
    if (next >= 0 && next <= MAX_SPEED_PERCENT) {
      speedPercent = static_cast<uint8_t>(next);
      display.showNumberDec(speedPercent);
      setMotorSpeed(speedPercent);
    }
  }
}
}  // namespace

void setup() {
  pinMode(ENCODER_A_PIN, INPUT_PULLUP);
  pinMode(ENCODER_B_PIN, INPUT_PULLUP);
  encoderPrevious = (digitalRead(ENCODER_A_PIN) << 1) |
                    digitalRead(ENCODER_B_PIN);

  esc1.attach(ESC_1_PIN);
  setMotorSpeed(0);

  display.setBrightness(DISPLAY_BRIGHTNESS);
  display.showNumberDec(speedPercent);
}

void loop() {
  updateEncoder();
}
