# Ball launcher controller

PlatformIO firmware for an Arduino Nano (ATmega328P), two Skywalker V2 ESCs,
a quadrature rotary encoder, a TM1637 four-digit display, a break-beam sensor,
a JSN-SR04T ultrasonic sensor, and a release servo.

## Connections

| Nano pin | Connection |
| --- | --- |
| D2, D3 | Encoder A and B; encoder common to ground |
| D4 | Break-beam receiver output |
| D6 | Release servo signal |
| D7, D8 | JSN-SR04T TRIG and ECHO |
| D9, D10 | ESC 1 and ESC 2 signal |
| A0, A1 | TM1637 CLK and DIO |

Use a 5 V-compatible TM1637 module and a break-beam receiver with an
open-collector/open-drain output that pulls LOW when the beam is broken.
The firmware enables the Nano's input pull-ups. Power the break-beam emitter
and receiver according to their specifications. Swap D2 and D3 if the encoder
turns in the wrong direction.

## Test the seven-segment display

Connect the TM1637 module's CLK and DIO pins to A0 and A1, respectively, and
upload the standalone display test firmware with `pio run -e display_test -t upload`.
It lights all segments, tests each segment individually (including
the decimal point), then cycles through sample numbers and a value with blank
leading digits. This environment builds only `src/display_test.cpp`; it does
not run the launcher or drive its ESCs or servo. Use `pio run -e nanoatmega328 -t upload`
to restore the normal launcher firmware.

## Test the rotary encoder

Connect encoder A/CLK to D2, B/DT to D3, and its common pin to GND. Connect the
TM1637 display CLK/DIO to A0/A1 as above. Upload with
`pio run -e encoder_test -t upload`. The display starts at 0 and changes in
5% steps from 0 to 100 as you turn the encoder; turn the other way to decrease.
Swap the encoder A and B wires if the direction is reversed. This test builds
only `src/encoder_test.cpp` and does not drive the ESCs or release servo.

Use a properly rated, regulated 5 V supply for the Nano, display, sensor and
servo; the servo's current must not pass through the Nano. Connect their
grounds and both ESC signal grounds together. Do not connect two ESC BEC
outputs together or connect an ESC BEC output to a separate 5 V supply: isolate
the red power wire on each ESC signal connector when using a separate supply.
Wire and fuse the motor power supply according to the ESC instructions.
Connect the JSN-SR04T's VCC and GND to the 5 V supply and common ground.
Use its standard TRIG/ECHO operating mode.

The motors must rotate in opposite directions when viewed from the same end.
With motor power disconnected, swap any two of the three motor phase wires
between one motor and its ESC if its direction needs reversing. Do not swap
the battery or control wires. Check both directions at low throttle with the
mechanism unloaded and guarded. The firmware sends both ESCs the same
throttle; it does not determine or verify motor direction.

## Configuration and operation

1. Disconnect motor power and secure the mechanism. Determine safe closed and
   open servo angles. Set `SERVO_CLOSED_ANGLE` and `SERVO_OPEN_ANGLE` in
   `src/main.cpp`, then set `SERVO_CALIBRATED` to `true`. Until then the
   display shows `----`, the servo is not driven, and both ESCs remain at stop.
   Verify servo motion separately with the mechanism unloaded.
2. Verify both ESCs' calibrated throttle range and direction with the motors
   safely disconnected from the mechanism. The firmware uses 1100 us stop and
   1940 us full throttle, matching the Skywalker V2's documented factory range;
   adjust `ESC_STOP_US` and `ESC_FULL_US` if the ESCs are calibrated differently.
   Follow the [Hobbywing manual](https://www.hobbywing.com/en/uploads/file/20250930/64b726be7a56c9f415385f77683cdc46.pdf)
   for calibration and startup tones. The controller
   sends stop for at least 3 seconds on startup; this timer does not confirm
   that the ESCs have armed. Do not power the ESCs with a high throttle signal.
3. After startup, turn the encoder to set the common throttle from 0 to 100%.
   This is a throttle command, not measured RPM. The setting is locked during
   a cycle. At 0%, breaking the beam does not start a cycle.
4. With the beam clear, break it to start both motors. After a 5-second
   **estimated** spin-up, the ultrasonic sensor checks for an object within
   approximately 1 m. If clear, the servo opens. If blocked, the motors keep
   running while the controller checks for clearance for up to 3 seconds.
   If still blocked, the launch is aborted and the motors receive stop.
   After a successful release, the servo closes and the motors receive stop
   after 1 second. Following either outcome, the system waits 3 seconds to
   rearm. The beam must be clear when ready and then broken to start another
   cycle; a continuously blocked beam does not retrigger.

The ultrasonic sensor is checked approximately every 100 ms while waiting for
clearance. **No echo is treated as clear**, so a disconnected sensor, an
undetectable object, or an object beyond the sensor's range can permit release.
The JSN-SR04T also has a near-field blind zone (typically about 20–25 cm,
depending on the version). Distance varies with temperature and the target's
shape and material. This sensor cannot guarantee detection within 1 m and is
not a safety interlock.

There are no RPM sensors: the 5-second delay does **not** verify that either
motor reached its set speed, and the 3-second rearm delay does not prove that
the motors stopped. Validate timing under actual load and adjust `SPINUP_MS`
as needed. Use guards and an independent emergency power disconnect; never rely
on the firmware or break-beam sensor as a safety interlock.

Build with `pio run` from this directory. Upload only after reviewing the
wiring, configuration, and safety precautions above.
