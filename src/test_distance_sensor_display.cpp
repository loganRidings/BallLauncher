#include <Arduino.h>
#include <TM1637Display.h>

constexpr uint8_t ULTRASONIC_TRIG_PIN = 7;
constexpr uint8_t ULTRASONIC_ECHO_PIN = 8;
constexpr uint8_t DISPLAY_CLK_PIN = A3;
constexpr uint8_t DISPLAY_DIO_PIN = A4;

constexpr unsigned long ULTRASONIC_TIMEOUT_US = 25000;
constexpr unsigned long ONE_METER_ECHO_US = 5831;

TM1637Display display(DISPLAY_CLK_PIN, DISPLAY_DIO_PIN);

void setup() {
  pinMode(ULTRASONIC_TRIG_PIN, OUTPUT);
  digitalWrite(ULTRASONIC_TRIG_PIN, LOW);
  pinMode(ULTRASONIC_ECHO_PIN, INPUT);

  display.setBrightness(5);
}

void loop() {
  // Trigger the ultrasonic sensor
  digitalWrite(ULTRASONIC_TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(ULTRASONIC_TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(ULTRASONIC_TRIG_PIN, LOW);

  // Measure the echo time
  const unsigned long echoTime = pulseIn(ULTRASONIC_ECHO_PIN, HIGH, ULTRASONIC_TIMEOUT_US);

  // Calculate the distance in centimeters
  int distance = 0;
  if (echoTime > 0) {
    distance = static_cast<int>((echoTime / 2.0) / 29.1);  // Speed of sound: 343 m/s
  }

  // Display the distance on the TM1637 display
  display.showNumberDec(distance);

  // Wait before the next measurement
  delay(100);
}
