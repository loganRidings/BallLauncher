#include <Arduino.h>
#include <TM1637Display.h>

namespace {
constexpr uint8_t DISPLAY_CLK_PIN = A0;
constexpr uint8_t DISPLAY_DIO_PIN = A1;
constexpr uint8_t DISPLAY_BRIGHTNESS = 5;
constexpr unsigned long PATTERN_MS = 1000;

TM1637Display display(DISPLAY_CLK_PIN, DISPLAY_DIO_PIN);

void showAllSegments() {
  const uint8_t segments[] = {0xFF, 0xFF, 0xFF, 0xFF};
  display.setSegments(segments);
  delay(PATTERN_MS);
}

void testIndividualSegments() {
  const uint8_t segments[] = {
      SEG_A, SEG_B, SEG_C, SEG_D, SEG_E, SEG_F, SEG_G, SEG_DP};
  for (const uint8_t segment : segments) {
    const uint8_t pattern[] = {segment, segment, segment, segment};
    display.setSegments(pattern);
    delay(400);
  }
}

void showNumber(int number, bool leadingZero = true) {
  display.showNumberDec(number, leadingZero);
  delay(PATTERN_MS);
}
}  // namespace

void setup() {
  display.setBrightness(DISPLAY_BRIGHTNESS);
  display.clear();
}

void loop() {
  showAllSegments();
  testIndividualSegments();

  showNumber(1234);
  showNumber(5678);
  showNumber(9012);
  showNumber(42, false);
  showNumber(0);
}
