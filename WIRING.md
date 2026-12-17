# Wiring checklist

This checklist is based on the firmware in `src/main.cpp` and the component
list in `README.md`. It documents the controller and low-voltage interfaces
only. It does not provide instructions for connecting the battery to the ESCs
or the ESCs to the motors.

## Before wiring

- [ ] Disconnect the battery and USB power. Keep the motors disconnected and
  the release mechanism unloaded while assembling or checking the controller.
- [ ] Confirm each module's supply voltage and signal levels from its own
  datasheet. Do not assume that similarly named modules share the same pinout.
- [ ] Do not connect the 24 V battery to the Nano, its 5 V pin, or any sensor,
  display, or servo supply input.
- [ ] The stated 25.2 V battery maximum equals the stated ESC maximum. Confirm
  from the exact manufacturers' documentation that the pack's maximum voltage
  and any voltage transients are within the ESC limits before integrating the
  ESC stage.

## Controller pin checklist

| Controller/component | Connection | Notes |
| --- | --- | --- |
| Arduino Nano (ATmega328P, 5 V / 16 MHz) | Regulated 5 V supply | User-reported board specification. Do not feed it from the 24 V pack. |
| KY-040 CLK / A | D2 | Firmware enables the internal pull-up. |
| KY-040 DT / B | D3 | Firmware enables the internal pull-up. Swap CLK and DT if rotation direction is reversed. |
| KY-040 + / GND | Regulated 5 V / logic GND | Check the labels on the specific module. The push-switch output is unused by this firmware. |
| Break-beam receiver output | D4 | Firmware enables the internal pull-up and treats LOW as blocked. User reports the sensor needs an external pull-up; see the resistor note below. |
| Break-beam emitter/receiver power | Per module datasheet | Check the emitter and receiver separately if they have separate supply requirements. |
| MG995 release-servo signal | D6 | This is a control signal, not a power output. Keep the mechanism unloaded during any isolated servo check. |
| MG995 power and ground | Regulated 5 V BEC / logic GND | User reports a 5 V, 7 A continuous BEC. Verify the exact servo's voltage limits; do not power the servo through the Nano. |
| JSN-SR04T TRIG | D7 | Use the sensor's standard TRIG/ECHO mode. |
| JSN-SR04T ECHO | D8 | Confirm the module's ECHO level is safe for the Nano input. |
| JSN-SR04T VCC/GND | Regulated supply / logic GND | The project README specifies 5 V; verify against the exact sensor revision. |
| TM1637 CLK | A0 | Use a 5 V-compatible module, as specified by the project README. |
| TM1637 DIO | A1 | Use a 5 V-compatible module, as specified by the project README. |
| TM1637 VCC/GND | Regulated supply / logic GND | Verify the exact module's supply requirements. |
| ESC 1 / ESC 2 control inputs | D9 / D10 | Firmware uses these as ESC control outputs. ESC power and motor connections are intentionally not covered here. Follow the exact ESC manual for control-interface requirements before connecting these signals. |

The user reports that the 5 V supply is the continuous 7 A BEC of one
Skywalker 60A V2 ESC. Use only that BEC output for the low-voltage system and
keep the other ESC's BEC positive output isolated. Do not connect two BEC
outputs together or connect a BEC output to a separate 5 V supply. Keep the
low-voltage controller and sensor grounds common. Avoid powering the Nano from
USB and the BEC at the same time unless the board's power-path isolation is
verified.

## Resistors, capacitors, and other parts

- The firmware enables the Nano's internal pull-ups on D2, D3, and D4. The
  project documentation does not specify additional pull-up resistors.
- User reports that the break-beam receiver requires a 1 kOhm pull-up from its
  signal output to regulated 5 V. Use this only if the receiver output is
  open-collector/open-drain (or its datasheet otherwise calls for a pull-up),
  and confirm it can safely pull the signal LOW. The resistor is in addition
  to the Nano's internal pull-up.
- No external resistor or capacitor values can be confirmed from the firmware
  alone beyond the user-reported break-beam pull-up. Add components only when
  required by the exact module datasheets or the supply design; do not guess
  values or put a capacitor across an unknown signal.
- The MG995 can draw substantial current, especially when stalled. Verify the
  exact servo and BEC specifications and size the supply wiring accordingly.
  The available information is not enough to prescribe a capacitor value or
  to confirm that the BEC can support every connected load under all
  conditions.
- The project documentation calls for a properly rated motor-power fuse and
  wiring, but selecting ratings requires the exact battery, ESC, motor, and
  wire specifications. This document does not specify those ratings or their
  installation.

## Checks before applying low-voltage power

- [ ] Check for shorts between supply and ground and verify polarity at each
  module.
- [ ] Verify all Nano input signals stay within the board's allowed voltage
  range.
- [ ] Verify the servo has a separate, adequately rated supply and that no
  module is being powered through an unintended signal pin.
- [ ] Keep the battery, ESC power stage, and motors disconnected during
  controller/sensor checks.

## Firmware behavior relevant to wiring

- Both ESC control outputs are initialized to a stop pulse; the firmware then
  waits three seconds before entering its ready state. This is not proof that
  either ESC has armed or that a motor has stopped.
- The firmware's configured ESC pulse range is 1100–1940 microseconds. Confirm
  compatibility with the exact ESCs; do not assume calibration or arming
  behavior from the pin map.
- The beam sensor and ultrasonic sensor are not safety interlocks. In
  particular, the firmware treats no ultrasonic echo as clear. Use physical
  guarding and an independent emergency power disconnect; do not rely on the
  firmware to prevent injury.

## Information needed to finalize component-specific details

The user identified the Nano, KY-040 encoder, MG995 servo, one 5 V / 7 A
continuous ESC BEC, and a 1 kOhm break-beam pull-up. The exact break-beam
sensor, JSN-SR04T revision, and TM1637 module are still unverified. Confirm
their exact model/revision details before finalizing signal-level and
passive-component requirements. Do not infer these requirements from a
product family name alone.
