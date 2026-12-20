#include <Arduino.h>
#include <TM1637Display.h>

constexpr uint8_t BREAK_BEAM_SIGNAL_PIN = 4; // Adjust this pin as needed
constexpr uint8_t DISPLAY_CLK_PIN = A3;
constexpr uint8_t DISPLAY_DIO_PIN = A4;

TM1637Display display(DISPLAY_CLK_PIN, DISPLAY_DIO_PIN);

void setup() {
  // Set the break beam sensor pin to input with pull-up
  pinMode(BREAK_BEAM_SIGNAL_PIN, INPUT_PULLUP);

  // Initialize the TM1637 display
  display.setBrightness(5);
}

void loop() {
  // Read the state of the break beam sensor
  bool isBeamBroken = digitalRead(BREAK_BEAM_SIGNAL_PIN) == LOW;

  // Display 'C' for Closed (beam broken) or 'O' for Open (beam intact)
  if (isBeamBroken) {
    display.showNumberDecEx(0xC, 0, true); // 'C'
  } else {
    display.showNumberDecEx(0x0, 0, true); // 'O'
  }

  // Small delay to avoid rapid updates
  delay(100);
}