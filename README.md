# ESP32 CNC Mini Plotter

Firmware, Python G-code generation scripts, sample toolpaths, 3D-printable pen-holder STLs, and project documentation for the ESP32 CNC Mini Pen Plotter.

## Repository Structure

```text
CNC-Mini-Plotter/
├── docs/
│   ├── ESP32_Pen_Plotter_Project_Report.pdf   # Latest compiled project report
│   ├── HANDOFF_LATEST.md                      # Latest project handoff notes
│   └── handoff_older.md                       # Earlier handoff notes
├── report-latex/                              # Overleaf LaTeX report source & figures
├── firmware/
│   ├── plotter_firmware/plotter_firmware.ino  # Latest plotter firmware
│   ├── axis_test/axis_test.ino                # Axis verification sketch
│   └── legacy_cnc/cnc.ino                     # Earlier CNC sketch
├── scripts/
│   ├── cursive_hello_generator.py             # Cursive text G-code generator
│   └── svg_to_gcode.py                        # SVG to G-code converter
├── gcode/                                     # Sample G-code toolpaths
├── hardware/
│   └── pen-holder/                            # 3D-printable pen holder STLs (8/9/10mm) & license
└── assets/                                    # Sample SVG and reference image
```

## Documentation

- **Latest Report (PDF):** [`docs/ESP32_Pen_Plotter_Project_Report.pdf`](docs/ESP32_Pen_Plotter_Project_Report.pdf)
- **LaTeX Source:** [`report-latex/main.tex`](report-latex/main.tex)
- **Build/Pipeline Notes:** [`docs/HANDOFF_LATEST.md`](docs/HANDOFF_LATEST.md)

## Quick Notes

- **Host Sender:** Stream the `.gcode` files in `gcode/` to the plotter using [Universal Gcode Sender (UGS)](https://winder.github.io/ugs_website/) (not vendored in this repo due to binary size).
- **Pen Holder Hardware:** 3D-printable pen holders for 8 mm, 9 mm, and 10 mm barrels are in `hardware/pen-holder/files/` (see `hardware/pen-holder/LICENSE.txt` and `README.txt` for attribution).
