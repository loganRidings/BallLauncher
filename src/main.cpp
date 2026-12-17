#include <Arduino.h>
#include <Servo.h>
#include <TM1637Display.h>

namespace {
constexpr uint8_t ENCODER_A_PIN = 2;
constexpr uint8_t ENCODER_B_PIN = 3;
constexpr uint8_t BEAM_PIN = 4;
constexpr uint8_t RELEASE_SERVO_PIN = 6;
constexpr uint8_t ULTRASONIC_TRIG_PIN = 7;
constexpr uint8_t ULTRASONIC_ECHO_PIN = 8;
constexpr uint8_t ESC_1_PIN = 9;
constexpr uint8_t ESC_2_PIN = 10;
constexpr uint8_t DISPLAY_CLK_PIN = A0;
constexpr uint8_t DISPLAY_DIO_PIN = A1;

// Set these only after measuring the mechanism's safe travel.
constexpr bool SERVO_CALIBRATED = true;
constexpr int SERVO_CLOSED_ANGLE = 0;
constexpr int SERVO_OPEN_ANGLE = 90;
static_assert(!SERVO_CALIBRATED ||
                  (SERVO_CLOSED_ANGLE >= 0 && SERVO_CLOSED_ANGLE <= 180 &&
                   SERVO_OPEN_ANGLE >= 0 && SERVO_OPEN_ANGLE <= 180 &&
                   SERVO_CLOSED_ANGLE != SERVO_OPEN_ANGLE),
              "Configure distinct servo angles between 0 and 180 degrees");

constexpr int ESC_STOP_US = 1100;
constexpr int ESC_FULL_US = 1940;
constexpr unsigned long ESC_ARM_MS = 3000;
constexpr unsigned long SPINUP_MS = 5000;
constexpr unsigned long RELEASE_MS = 1000;
constexpr unsigned long REARM_MS = 3000;
constexpr unsigned long BEAM_DEBOUNCE_MS = 30;
constexpr unsigned long CLEARANCE_WAIT_MS = 3000;
constexpr unsigned long ULTRASONIC_INTERVAL_MS = 100;
constexpr unsigned long ULTRASONIC_TIMEOUT_US = 25000;
constexpr unsigned long ONE_METER_ECHO_US = 5831;

enum class State { Arming, Ready, SpinningUp, CheckingClearance, Releasing, Rearming };

Servo esc1;
Servo esc2;
Servo releaseServo;
TM1637Display display(DISPLAY_CLK_PIN, DISPLAY_DIO_PIN);

State state = State::Arming;
unsigned long stateStarted = 0;
unsigned long beamChanged = 0;
unsigned long lastUltrasonicPing = 0;
bool beamRawBlocked = false;
bool beamBlocked = false;
bool beamArmed = false;
uint8_t speedPercent = 0;
uint8_t encoderPrevious = 0;
int8_t encoderSteps = 0;

void setMotorSpeed(uint8_t percent) {
  const int pulse = ESC_STOP_US +
                    (static_cast<long>(ESC_FULL_US - ESC_STOP_US) * percent) / 100;
  esc1.writeMicroseconds(pulse);
  esc2.writeMicroseconds(pulse);
}

void enterState(State next, unsigned long now) {
  state = next;
  stateStarted = now;
}

void updateEncoder() {
  static const int8_t transitions[] = {
      0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
  const uint8_t current = (digitalRead(ENCODER_A_PIN) << 1) |
                          digitalRead(ENCODER_B_PIN);
  const int8_t step = transitions[(encoderPrevious << 2) | current];
  encoderPrevious = current;

  if (state != State::Ready) {
    encoderSteps = 0;
    return;
  }
  encoderSteps += step;
  if (encoderSteps >= 4 || encoderSteps <= -4) {
    const int next = static_cast<int>(speedPercent) + (encoderSteps > 0 ? 1 : -1);
    encoderSteps = 0;
    if (next >= 0 && next <= 100) {
      speedPercent = static_cast<uint8_t>(next);
      display.showNumberDec(speedPercent);
    }
  }
}

void updateBeam(unsigned long now) {
  const bool blocked = digitalRead(BEAM_PIN) == LOW;
  if (blocked != beamRawBlocked) {
    beamRawBlocked = blocked;
    beamChanged = now;
  }
  if (now - beamChanged >= BEAM_DEBOUNCE_MS) {
    beamBlocked = beamRawBlocked;
  }
}

bool obstructionDetected() {
  digitalWrite(ULTRASONIC_TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(ULTRASONIC_TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(ULTRASONIC_TRIG_PIN, LOW);
  const unsigned long echo = pulseIn(ULTRASONIC_ECHO_PIN, HIGH, ULTRASONIC_TIMEOUT_US);
  return echo > 0 && echo <= ONE_METER_ECHO_US;
}
}  // namespace

void setup() {
  pinMode(ENCODER_A_PIN, INPUT_PULLUP);
  pinMode(ENCODER_B_PIN, INPUT_PULLUP);
  pinMode(BEAM_PIN, INPUT_PULLUP);
  pinMode(ULTRASONIC_TRIG_PIN, OUTPUT);
  digitalWrite(ULTRASONIC_TRIG_PIN, LOW);
  pinMode(ULTRASONIC_ECHO_PIN, INPUT);
  encoderPrevious = (digitalRead(ENCODER_A_PIN) << 1) |
                    digitalRead(ENCODER_B_PIN);
  beamRawBlocked = beamBlocked = digitalRead(BEAM_PIN) == LOW;
  beamChanged = millis();

  esc1.writeMicroseconds(ESC_STOP_US);
  esc2.writeMicroseconds(ESC_STOP_US);
  esc1.attach(ESC_1_PIN);
  esc2.attach(ESC_2_PIN);

  display.setBrightness(5);
  if (!SERVO_CALIBRATED) {
    const uint8_t dashes[] = {SEG_G, SEG_G, SEG_G, SEG_G};
    display.setSegments(dashes);
    return;
  }

  releaseServo.write(SERVO_CLOSED_ANGLE);
  releaseServo.attach(RELEASE_SERVO_PIN);
  display.showNumberDec(speedPercent);
  enterState(State::Arming, millis());
}

void loop() {
  if (!SERVO_CALIBRATED) {
    return;
  }

  const unsigned long now = millis();
  updateEncoder();
  updateBeam(now);

  switch (state) {
    case State::Arming:
      if (now - stateStarted >= ESC_ARM_MS) {
        enterState(State::Ready, now);
      }
      break;

    case State::Ready:
      if (!beamBlocked) {
        beamArmed = true;
      } else if (beamArmed) {
        beamArmed = false;
        if (speedPercent > 0) {
          setMotorSpeed(speedPercent);
          enterState(State::SpinningUp, now);
        }
      }
      break;

    case State::SpinningUp:
      if (now - stateStarted >= SPINUP_MS) {
        lastUltrasonicPing = now - ULTRASONIC_INTERVAL_MS;
        enterState(State::CheckingClearance, now);
      }
      break;

    case State::CheckingClearance:
      if (now - stateStarted >= CLEARANCE_WAIT_MS) {
        setMotorSpeed(0);
        enterState(State::Rearming, now);
      } else if (now - lastUltrasonicPing >= ULTRASONIC_INTERVAL_MS) {
        lastUltrasonicPing = now;
        const bool blocked = obstructionDetected();
        const unsigned long measuredAt = millis();
        if (measuredAt - stateStarted >= CLEARANCE_WAIT_MS) {
          setMotorSpeed(0);
          enterState(State::Rearming, measuredAt);
        } else if (!blocked) {
          releaseServo.write(SERVO_OPEN_ANGLE);
          enterState(State::Releasing, measuredAt);
        }
      }
      break;

    case State::Releasing:
      if (now - stateStarted >= RELEASE_MS) {
        releaseServo.write(SERVO_CLOSED_ANGLE);
        setMotorSpeed(0);
        enterState(State::Rearming, now);
      }
      break;

    case State::Rearming:
      if (now - stateStarted >= REARM_MS) {
        enterState(State::Ready, now);
      }
      break;
  }
}
