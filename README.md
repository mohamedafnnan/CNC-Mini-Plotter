# ESP32 CNC Mini Plotter

Firmware, Python G-code generation scripts, sample toolpaths, 3D-printable pen-holder STLs, LaTeX report source, and compiled documentation for an **ESP32 + 3× ULN2003 + 28BYJ-48** CNC mini pen plotter.

![ESP32](https://img.shields.io/badge/MCU-ESP32-000?logo=espressif) ![Firmware](https://img.shields.io/badge/firmware-Arduino%20C%2B%2B-00979D?logo=arduino) ![Python](https://img.shields.io/badge/scripts-Python%203-3776AB?logo=python) ![LaTeX](https://img.shields.io/badge/report-LaTeX-008080?logo=latex)

---

## ✨ Features

**Firmware (`plotter_firmware.ino`)**
- Drives 3× **28BYJ-48** stepper motors via **ULN2003** drivers in full-step mode at **115200 baud**
- Calibrated axes: **X = 45.5 steps/mm**, **Y = 43.35 steps/mm**, **Z = step rotation** (`PEN_UP = 0`, `PEN_DOWN = 110`)
- Non-blocking serial parser designed for **Universal Gcode Sender (UGS)** in GRBL mode (blank lines return no extra `ok`)
- Supports both Z-height pen control (`Z<0` / `Z>=0` for JSCut) and `M3`/`M5` pen commands

**Software & Toolpaths**
- Python scripts to generate cursive text G-code and convert SVG files to G-code
- Tested sample `.gcode` files ready to stream over UGS

**Hardware & Documentation**
- 3D-printable pen-holder STLs for **8 mm**, **9 mm**, and **10 mm** barrels (with renders & attribution)
- Full Overleaf **LaTeX** source, figures, and compiled **PDF project report**

---

## 🚀 Quick Start

1. Open [`firmware/plotter_firmware/plotter_firmware.ino`](firmware/plotter_firmware/plotter_firmware.ino) in the Arduino IDE and flash to your **ESP32**.
2. Connect using [Universal Gcode Sender (UGS)](https://winder.github.io/ugs_website/) at **115200 baud** with firmware set to **GRBL**.
3. Position the pen **UP** at the lower-left origin of the drawing area (or send `G92 X0 Y0`).
4. Stream any `.gcode` file from [`gcode/`](gcode/).

Generate new G-code from Python scripts:

```bash
python scripts/svg_to_gcode.py
python scripts/cursive_hello_generator.py
```

---

## 📁 Folder Structure

```text
CNC-Mini-Plotter/
├── docs/
│   ├── ESP32_Pen_Plotter_Project_Report.pdf   # Latest compiled project report
│   ├── HANDOFF_LATEST.md                      # Latest build & pipeline notes
│   └── handoff_older.md                       # Earlier handoff notes
├── report-latex/
│   ├── main.tex                               # Overleaf LaTeX entry point
│   ├── sections/                              # Modular report sections & appendices
│   ├── figures/                               # Assembled build, JSCut & UGS photos
│   └── firmware/                              # Firmware snapshot bundled with report
├── firmware/
│   ├── plotter_firmware/plotter_firmware.ino  # Latest calibrated ESP32 firmware
│   ├── axis_test/axis_test.ino                # Axis verification sketch
│   └── legacy_cnc/cnc.ino                     # Earlier CNC sketch
├── scripts/
│   ├── cursive_hello_generator.py             # Cursive text G-code generator
│   └── svg_to_gcode.py                        # SVG → G-code converter
├── gcode/                                     # Sample G-code toolpaths
├── hardware/pen-holder/
│   ├── files/                                 # 8 mm, 9 mm & 10 mm STL models
│   ├── images/                                # CAD preview renders
│   ├── LICENSE.txt                            # Third-party license
│   └── README.txt                             # Attribution notes
└── assets/                                    # Sample SVG and handwritten note image
```

---

## 🎮 Supported G-Code

| Command | Action |
| :--- | :--- |
| `G0` / `G1 X Y F` | Linear move (`F` in mm/min) |
| `G21` / `G20` | Millimetres (default) / inches (error) |
| `G28` | Pen up, then return to `X0 Y0` |
| `G90` / `G91` | Absolute / relative positioning |
| `G92 X Y` | Set current position (defaults to `0,0`) |
| `G0/G1 Z<0` / `Z>=0` | Pen down / pen up (JSCut style) |
| `M5` / `M3` | Pen down / pen up |
| `M2` / `M30` | Pen up and release motors |
| `?` | Status report |

---

## 📚 Documentation

- **Latest Report (PDF):** [`docs/ESP32_Pen_Plotter_Project_Report.pdf`](docs/ESP32_Pen_Plotter_Project_Report.pdf)
- **LaTeX Source:** [`report-latex/main.tex`](report-latex/main.tex)
- **Handoff Notes:** [`docs/HANDOFF_LATEST.md`](docs/HANDOFF_LATEST.md)
