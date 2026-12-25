# HANDOFF - Mini CNC pen plotter (ESP32, 28BYJ-48, G-code over USB)

Read this whole file first. Everything here was decided or measured in the chat.
Items marked PENDING have not been tested yet.

## 1. Goal
Build a 3D-printed mini pen plotter (yellow frame, not the purple tutorial frame)
that draws G-code. Long-term goal: plot the user's handwritten notes (Inkscape
centreline trace -> G-code). Based on the MertArduino / Thingiverse 4607077 design,
but the user runs custom ESP32 firmware, not the original Nano GRBL fork.

## 2. Hardware (as built)
- MCU: 30-pin ESP32 DevKit (NodeMCU-32S style), micro-USB. Blue onboard LED = GPIO 2
  (core does not define LED_BUILTIN, so sketches need #define LED_BUILTIN 2).
- Motors: 3 x 28BYJ-48 5V geared steppers (4096 half-steps per output rev).
- Drivers: 3 x ULN2003 boards (not the Nano PCB; PCB socket does not match ESP32).
- Power: USB power bank 5V 2A into ESP32 micro-USB. ESP32 5V pin -> breadboard +5V
  rail; ESP32 GND -> breadboard GND rail; each ULN2003 + -> +5V rail, - -> GND rail.
  Rail measured 4.9V under load. Optional 100-470 uF across rails (not reported needed).
- Computer connects to ESP32 only for uploads and G-code sending (single micro-USB
  port: do not run bank and computer power together without a data-only cable).

## 3. Pin map (final, tested)
| Axis | IN1 | IN2 | IN3 | IN4 | Physical role |
|---|---|---|---|---|---|
| X | GPIO 13 | GPIO 14 | GPIO 27 | GPIO 26 | Pen left/right (motor at fixed bottom-rail end) |
| Y | GPIO 25 | GPIO 33 | GPIO 32 | GPIO 4 | Pen up/down (motor on top, rolling rail) |
| Z | GPIO 18 | GPIO 19 | GPIO 21 | GPIO 23 | Pen rotation (pen-up / pen-down) |
Avoid on ESP32: GPIO 6-11 (flash), 34-39 (input only), 0, 2, 5, 12, 15 (boot).
Board labels: left column D4, RX2(16), D18, D19, D21, D23 etc. Right: D13, D14, D27, D26, D25, D33, D32.
Second X motor on the rail: NOT wired/assigned yet (options: parallel on X driver, or 4th driver).

## 4. Calibration (measured)
- X: 91.0 steps/mm. (G1 X50 gave 50 mm after earlier 100 gave 55 mm.)
- Y: 86.7 steps/mm. (G1 Y50 at 91 gave ~52.5 mm -> 4550/52.5 = 86.7; then G1 Y50 gave 50 mm.)
- Z: NOT linear. Pen is rotated, so use steps only.
  PEN_UP = 0 (upright, does not write). PEN_DOWN = 110 (writes). Positive Z lowers.
  (An earlier value of 200 was wrong.)
- 20 mm square test: sides measured 20 mm after calibration (verified by user on the
  calibrated firmware, as stated "its 20mm each side").
- Working area: 0..100 mm X and Y in firmware (MAX_X_MM / MAX_Y_MM). Drawing
  page used: 80 x 80 mm.
- Speed: MIN_STEP_US lowered from 2500 to 1500 (max feed ~440 mm/min for X).
  PENDING: 50 mm speed check at F400 to confirm no step skipping.
  If motors skip, set MIN_STEP_US back to 2000 (about 330 mm/min) or 2500 (about 260).

## 5. Firmware (plotter_firmware.ino, current)
- Serial 115200, GRBL-style: replies "ok" per line (UGS needs this), "error:15"
  for out-of-area moves. Startup banner "Grbl 1.1h ['$' for help]". "?" gives status.
- Supports: G0/G1 X Y F, G4, G20 (error), G21, G28 (pen up, go to 0,0), G90/G91,
  G92 X Y (set position), M5 = PEN DOWN (write), M3 = PEN UP, M2/M30 (pen up + release).
  Also G0/G1 with Z: negative Z = pen down, zero or positive = pen up (for JSCut).
- Motion: Bresenham straight lines, constant feed (no acceleration), coils released
  after each move. Pen moves are 2500 us per step, 150 ms settle.
- Position counts steps from power-on. It does not know physical position. If a
  carriage hits a frame end or power is lost, the origin is wrong: re-home by hand and
  send G92 X0 Y0 at the lower-left corner.
- No pause/cancel button. Stop = UGS Stop + M3 (pen up), or cut power.

## 6. Pen convention (settled, do NOT swap)
- M5 = pen down / write. M3 = pen up. All files and firmware use this.
- User reported "M3 pen up, M5 write" works on the machine. If the pen appears reversed,
  first check the board runs the current firmware (send M5 in UGS: pen should lower).

## 7. Software and settings
- Arduino IDE: board ESP32 Dev Module, package "esp32 by Espressif Systems".
- UGS (Universal G-code Sender) 2.1.26: Firmware GRBL, Port COM12, Baud 115200.
  Connect = plug icon left of toolbar. Console at the bottom of the middle panel.
- Inkscape 1.4.4 (first run: Quick Setup, Save). Page 80x80 mm via Ctrl+Shift+D.
  Trace: Path -> Trace Bitmap -> Centerline tracing, Speckles 5, Smooth on, Optimize on.
  Then Object to Path, Save As Plain SVG.
- JSCut (jscut.org): test with "Mohamed Afnnan" showed selection problems and Z
  moves that the firmware now accepts. Preferred route is the Python converter below.
- Python 3 with numpy and matplotlib available in the chat environment (for preview).

## 8. G-code files (what each one is)
- gcode/mohamed_afnnan_19mm_DO_NOT_USE.gcode: text "Mohamed Afnnan" traced from a
  PNG, only 19 x 4.5 mm, near top-left. Wrong content and too small. Do not draw.
- gcode/cursive_hello_UNMIRRORED.gcode: generated cursive "hello", one continuous
  pen-down stroke, 47 mm wide, F200. Plotted MIRRORED left-to-right on the paper.
- gcode/cursive_hello_FIXED_X_F400.gcode: same stroke with X mirrored (x = 80 - x),
  F400. CURRENT TEST FILE. Assumes the mirror is left-right. Check direction first.
  PENDING: confirm after the speed test. If the word is upside down instead, the fix
  is to mirror Y (y = 80 - y) rather than X.
- The "abstract" handwriting file has NOT been produced yet. Route: Inkscape centreline
  trace -> Plain SVG -> scripts/svg_to_gcode.py.

## 9. Direction check (PENDING)
- Earlier X and Y commands: X moves pen left/right, Y moves up/down, but the sign
  of the direction relative to the paper has not been confirmed.
- Test: pen up, carriage at lower-left, send G1 X20 F200. Tell which way it moved.
  Mirrored text => X reversed => use the FIXED file.

## 10. Test status summary
PASSED: blink test; serial; pin test; each axis moves; Y and Z fixed after wiring fault;
G21/G90/G1 X10 move; M5/M3 pen works; line test "acceptably wobbly"; 20 mm square
measured 20 mm; Y 50 mm calibrated; 50 mm X calibrated; cursive file produced.
PENDING: speed test at F400 (MIN_STEP_US 1500); direction check; running the
cursive file; second X motor; pen holder alignment (was not perfect earlier);
abstract handwriting file.

## 11. Remaining work (in order)
1. Upload current plotter_firmware.ino (MIN_STEP_US 1500). Verify M5 down / M3 up.
2. Speed test: G92 X0 Y0 at corner, G1 X50 Y0 F400. Check distance and smoothness.
   If skipping, MIN_STEP_US 2000.
3. Direction test (section 9). Choose FIXED or UNMIRRORED file accordingly.
4. Draw cursive_hello file on paper (pen up at corner, G92 X0 Y0, send).
5. Decide second X motor wiring.
6. Trace the user's handwritten "abstract" notes in Inkscape (centreline), convert with
   svg_to_gcode.py, draw. The user wants a whole-page handwriting result eventually.

## 12. Mistakes already made (do not repeat)
- Gave pins 16/17/21 earlier; now the table in section 3 is final.
- Said GPIO 4 was on the right; it is D4 on the LEFT column.
- Claimed Z was linear (mm). Z is rotation; steps only.
- Gave Z=200 as pen-down; correct value is 110.
- Gave 1000-step = 10 mm as calibration; unreliable (that reading was rough).
- Gave a drawing.gcode that was the wrong content (name text, 19 mm).
- Delivered cursive without first checking the mirror direction.

## 13. How to work with this user
- Step by step, one test at a time. Ask one clear question per message.
- They want full code and full files when asked, and copy-paste-ready output.
- They are not a programmer; name exact buttons and menu items.
- Check photos and measurements against the stated numbers before drawing conclusions.
- Don't claim things were verified unless tested. Say PENDING when not tested.
