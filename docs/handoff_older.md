# Handoff: Mini CNC Plotter (ESP32 + 28BYJ-48)

Read this first. It covers everything decided so far, including the latest test results. Verify anything marked UNVERIFIED with the user before relying on it.

## 1. Project goal

The user is building a 3D-printed mini pen plotter that draws from G-code. It has three axes driven by 28BYJ-48 stepper motors. The design is based on:
- Thingiverse thing:4607077 (original 3D parts)
- PCBWay / Instructables project by MertArduino (updated parts 3_V2.stl and A_V2.stl, GRBL fork, JSCut settings file, multi-ULN2003 Nano PCB)

The user's frame is yellow 3D-printed, not the purple one from the tutorial.

## 2. Key decision: ESP32 instead of Arduino Nano

The original design targets an Arduino Nano running a GRBL fork (github.com/TGit-Tech/GRBL-28byj-48). The user is using a **30-pin ESP32 DevKit (NodeMCU-32S style, micro-USB)** instead.

Consequences:
- The Nano PCB cannot be used as-is. Its header pinout doesn't match the ESP32. The user wires the ULN2003 boards with jumper wires instead.
- The Nano GRBL fork won't run on the ESP32 (AVR timers). The user agreed to **Option A: custom ESP32 firmware** that accepts G-code over serial, drives the motors with the 8-phase half-step sequence, and replies `ok` per line (UGS needs this).
- Option B (grbl-ESP32 plus A4988/DRV8825 drivers) was offered and not chosen.

## 3. Hardware

- MCU: 30-pin ESP32 DevKit. Pin labels were checked against the user's photo.
  - Left column (top to bottom): 3V3, GND, D15, D2, D4, RX2 (16), TX2 (17), D5, D18, D19, D21, RX0, TX0, D22, D23
  - Right column (top to bottom): VIN, GND, D13, D12, D14, D27, D26, D25, D33, D32, D35, D34, VN, VP, EN
  - Onboard blue LED is GPIO 2. The board package does not define `LED_BUILTIN`, so sketches need `#define LED_BUILTIN 2`.
- Motors: 3 × 28BYJ-48 5V geared stepper (5.625° per half-step, 64:1 gearbox, 4096 half-steps per output revolution).
- Drivers: 3 × ULN2003 driver boards (green, JST-XH output connector). These are the boards on the user's frame, not the Nano PCB.
- Breadboard: used for power distribution (+5V rail and GND rail).
- Power: USB power bank, 5V 2A, stable. Output goes into the ESP32 micro-USB port. Output measured at 5V. Breadboard +5V rail measured at 4.9V with the bank connected.
- Optional: 100 to 470 µF electrolytic across the +5V and GND rails, close to the drivers. Recommended if the ESP32 resets when motors start (not reported yet).
- Pen: grey pen in a black 3D-printed clamp.
- Paper: sheet on a green base board.

## 4. Power and ground wiring (as wired by the user)

- Power bank USB output → ESP32 micro-USB port (power only)
- ESP32 5V pin → breadboard +5V rail
- ESP32 GND pin → breadboard GND rail
- Each ULN2003 "+" → +5V rail
- Each ULN2003 "−" → GND rail

Warnings already given:
- The ESP32 micro-USB is a single port. Plugging the computer in at the same time as the bank can conflict. The computer should be connected only for uploads and G-code sending, or use a data-only (power-cut) cable.
- Some power banks auto-shut off under low load. If the bank cuts out mid-motion, use a "low current / always on" setting or add a small load.

## 5. Pin mapping (current, confirmed working)

| Axis | IN1 | IN2 | IN3 | IN4 | Board labels | Physical role |
|---|---|---|---|---|---|---|
| X | GPIO 13 | GPIO 14 | GPIO 27 | GPIO 26 | D13, D14, D27, D26 | Pen moves left and right (motor at the fixed bottom rail end) |
| Y | GPIO 25 | GPIO 33 | GPIO 32 | GPIO 4 | D25, D33, D32, D4 | Pen moves up and down (motor on top, on the rolling rail) |
| Z | GPIO 18 | GPIO 19 | GPIO 21 | GPIO 23 | D18, D19, D21, D23 | Pen lift |

Pins to avoid on ESP32: GPIO 6 to 11 (flash), 34 to 39 (input only), and 0, 2, 5, 12, 15 (boot straps). GPIO 16 and 17 are RX2/TX2 (usable, not used).

C array form:
```cpp
const int AXIS_PINS[3][4] = {
  {13, 14, 27, 26},   // X
  {25, 33, 32, 4},    // Y
  {18, 19, 21, 23}    // Z
};
```

## 6. Motor identification (confirmed)

- X motor: moves the pen left and right. Confirmed by the user.
- Y motor: moves the pen up and down. Sits on top of the frame on the rolling rail. Confirmed by the user.
- Z motor: lifts and lowers the pen. Confirmed by the user.
- Pin arrays do NOT need swapping. The labels match the drawing directions (G-code X = left/right, Y = up/down).

**Open question:** The frame has two motors on the long rail (one at each end). Only one is wired so far. The second X motor is not yet assigned. Options: (a) wire it in parallel with the first X motor on the same driver (same four GPIOs), or (b) give it a fourth driver and new pins. The user hasn't decided.

## 7. Software and tools

- Arduino IDE. Board: ESP32 Dev Module. Board package: "esp32 by Espressif Systems". Version not confirmed.
- Universal G-code Sender (UGS) 2.1.8 for sending G-code.
- Inkscape 1.0.1 for vector art (import, convert to vector, save).
- JSCut (jscut.org) to convert SVG to G-code. The PCBWay settings file `settings.jscut` must be loaded in JSCut. Settings: return to zero at end, set pen tip width.
- Author's UGS calibration reference (not verified for this build): machine size 100, 100, 50 mm; steps-per-mm values 0.991, 0.991, 15.113. Do NOT use these. Measure real travel instead.

## 8. Test status

**Done and confirmed:**
- All wiring is in place per the connections list (power, rails, three drivers, twelve signal wires, motors plugged in).
- ESP32 runs code. Blink test works. Serial Monitor works at 115200 baud, Newline.
- Driver LEDs did not light at first. The cause was a breadboard wiring fault, now fixed.
- X motor works (minimal single-motor sketch).
- Y motor works after a wiring fault was fixed (Y-only sketch).
- Z motor works (Z-only sketch, 512 half-steps forward and back).
- Axis identification confirmed (section 6).
- Full alternate test (pin stage and motor stage for all three axes) ran successfully.

**Not done yet:**
- Pen holder alignment was not right when last checked. Needs adjusting before drawing tests.
- Second X motor not wired or assigned.
- Steps-per-mm: X = 91 steps/mm (calibrated with the firmware: G1 X50 moved 50 mm, measured 5 cm, after an earlier value of 100 gave 55 mm). Y = 86.7 steps/mm (G1 Y50 at 91 gave about 52.5 mm; 4550 steps / 52.5 mm = 86.7). Firmware now uses separate STEPS_PER_MM_X (91.0) and STEPS_PER_MM_Y (86.7). Y confirmed: G1 Y50 gave 50 mm. An earlier reading of 1000 steps = 10 mm was rough and is not reliable.
- Z is NOT a linear axis. The Z motor rotates the pen arm, so there is no mm conversion for Z. Use steps only.
- Pen positions (measured, latest): PEN_UP = 0 (pen upright, does not write). PEN_DOWN = 110 (pen writes). Positive Z lowers the pen. An earlier reading of 200 was wrong and has been replaced by 110.
- G-code firmware written: `plotter_firmware.ino` (in outputs). Uploaded and tested: UGS connects (COM12, 115200), G21/G90/G1 move, M5/M3 pen works, line and 20 mm square measured correctly. Supports G0/G1/G21/G28/G90/G91/G92, M5 (pen down / write, Z=110), M3 (pen up, Z=0), M2/M30, `$`, and `?`. Replies `ok` per line. Feed default 200 mm/min (max about 240). Assumes power-on with pen up at lower-left origin.

## 9. Test sketches

The sketches in use:
- `axis_test.ino` (in outputs): command-driven over Serial, one axis at a time. Commands at 115200 baud, Newline: `X <steps>`, `Y <steps>`, `Z <steps>`, `P` (pin test), `R` (release), `H` (help). Max 1024 steps per command. Step delay 2500 µs.
- Alternate test (no Serial): pin stage then motor stage for X, Y, Z. Uses `#define LED_BUILTIN 2`. Confirmed working.
- Identification sketch (no Serial): blinks 1, 2, 3 before X, Y, Z respectively. Used to confirm mapping.
- Single-motor sketches (X, Y, Z separately): confirmed working.

Timing used everywhere so far: 2500 µs per half-step (slow and safe, about 10 RPM). Coils are released after moves.

## 10. Known limits to keep in mind

- 28BYJ-48 is slow and low-torque at 5V. Keep feed rates low and the frame light. Expect about 10 to 15 RPM.
- ULN2003 has no microstepping. Motion will be rougher than with A4988/DRV8825.
- Steps-per-mm must be calibrated from measured travel, not copied from the tutorial.
- The 8-phase sequence order (IN1 to IN4) is working for all three axes. Keep it.
- The power bank may auto-shut off under low load. Watch for this during long runs.

## 11. Remaining work (in order)

1. Adjust the pen holder so the pen is level and perpendicular, and check pen-up clearance (about 2 to 5 mm) and pen-down contact (light touch).
2. Decide how to handle the second X motor (parallel on X driver, or a fourth driver).
3. Measure steps-per-mm for X and Y by moving a known number of steps and measuring the travel. Measure Z pen-lift travel as well.
4. Write the G-code parser firmware: handle G0, G1, G90, G21, and pen up/down (Z). Send `ok` after each line. Add basic acceleration. Use the measured steps-per-mm values.
5. Test in UGS with a simple line or square before running a JSCut file.
6. Draw a test image: Inkscape → JSCut (with settings.jscut) → UGS.

## 12. Corrections already made (do not repeat)

- The first pinout suggestion (GPIO 16, 17, 21 to 23 for Y and Z) was replaced because it used pins that were unsafe or unused. The current mapping is in section 5.
- GPIO 4 was first described as being on the right column. The correct label is **D4 on the left column**.
- The Nano PCB socket does not match the ESP32. The problem is pin layout, not space.
- The ESP32 onboard LED is GPIO 2 and `LED_BUILTIN` must be defined manually.
- The first "driver LEDs don't light" problem was a breadboard wiring fault, not the code.

## 13. How to respond in future sessions

- Stay consistent with the pin mapping in section 5 unless the user changes it.
- Check the user's photos against the board labels before making claims about pins.
- Don't claim to have seen a video or page the user shares unless its text was actually fetched.
- Ask one clear question at a time. Keep steps short. The user prefers one test at a time, and wants full code when asked.
- Don't assume calibration values. Ask the user to measure them.
- Read section 8 to know what has already been tested, and don't repeat tests that passed.
