import re, math, sys

SRC = "/mnt/user-data/uploads/drawing.svg"
OUT = "/mnt/user-data/outputs/drawing.gcode"
PAGE_MM = 80.0          # viewBox is 0 0 80 80, so 1 unit = 1 mm
FEED = 200              # mm/min
BEZ_STEPS = 16          # samples per curve
MAX_MM = 100.0          # firmware limit

svg = open(SRC).read()
ds = re.findall(r'\sd="([^"]*)"', svg)

TOK = re.compile(r'[A-Za-z]|[-+]?(?:\d*\.\d+|\d+\.?)(?:[eE][-+]?\d+)?')

def parse_path(d):
    toks = TOK.findall(d)
    i = 0; cmd = None
    x = y = 0.0; sx = sy = 0.0
    lc = None          # last control point for smooth curves
    subpaths = []; cur = None

    def num():
        nonlocal i
        v = float(toks[i]); i += 1
        return v

    def has_num():
        return i < len(toks) and not re.match(r'[A-Za-z]', toks[i])

    while i < len(toks):
        t = toks[i]
        if re.match(r'[A-Za-z]', t):
            cmd = t; i += 1
            if cmd in 'Zz':
                if cur is not None and (x, y) != (sx, sy):
                    cur.append((sx, sy))
                x, y = sx, sy
                lc = None
                continue
        rel = cmd.islower()
        first = True
        if cmd in 'Mm':
            while has_num():
                nx, ny = num(), num()
                if rel: nx += x; ny += y
                x, y = nx, ny
                if first:
                    sx, sy = x, y
                    cur = [(x, y)]
                    subpaths.append(cur)
                    first = False
                else:
                    cur.append((x, y))
                # subsequent pairs after M are implicit L
                cmd = 'L' if not rel else 'l'
            lc = None
        elif cmd in 'Ll':
            while has_num():
                nx, ny = num(), num()
                if rel: nx += x; ny += y
                x, y = nx, ny
                cur.append((x, y))
            lc = None
        elif cmd in 'Vv':
            while has_num():
                ny = num()
                y = y + ny if rel else ny
                cur.append((x, y))
            lc = None
        elif cmd in 'Hh':
            while has_num():
                nx = num()
                x = x + nx if rel else nx
                cur.append((x, y))
            lc = None
        elif cmd in 'Cc':
            while has_num():
                a = [num() for _ in range(6)]
                if rel:
                    a = [a[0]+x, a[1]+y, a[2]+x, a[3]+y, a[4]+x, a[5]+y]
                x0, y0 = x, y
                for k in range(1, BEZ_STEPS + 1):
                    u = k / BEZ_STEPS; v = 1 - u
                    px = v**3*x0 + 3*v*v*u*a[0] + 3*v*u*u*a[2] + u**3*a[4]
                    py = v**3*y0 + 3*v*v*u*a[1] + 3*v*u*u*a[3] + u**3*a[5]
                    cur.append((px, py))
                x, y = a[4], a[5]
                lc = (a[2], a[3])
        else:
            raise ValueError("unsupported path command: " + cmd)

    return subpaths

def clean(pts):
    out = []
    for p in pts:
        if not out or math.hypot(p[0]-out[-1][0], p[1]-out[-1][1]) > 0.02:
            out.append(p)
    return out

paths = []
for d in ds:
    for sp in parse_path(d):
        sp = clean(sp)
        if len(sp) >= 2:
            paths.append(sp)

# SVG y grows downward; plotter y grows upward. Flip inside the 80 mm page.
def to_plot(p):
    return (p[0], PAGE_MM - p[1])

paths = [[to_plot(p) for p in sp] for sp in paths]

allpts = [p for sp in paths for p in sp]
minx = min(p[0] for p in allpts); maxx = max(p[0] for p in allpts)
miny = min(p[1] for p in allpts); maxy = max(p[1] for p in allpts)

if minx < 0 or miny < 0 or maxx > MAX_MM or maxy > MAX_MM:
    sys.exit("ERROR: drawing outside the plotter area: x %.2f..%.2f, y %.2f..%.2f" % (minx, maxx, miny, maxy))

pen_len = 0.0; travel = 0.0; cur = (0.0, 0.0)
for sp in paths:
    travel += math.hypot(sp[0][0]-cur[0], sp[0][1]-cur[1])
    for a, b in zip(sp, sp[1:]):
        pen_len += math.hypot(b[0]-a[0], b[1]-a[1])
    cur = sp[-1]
travel += math.hypot(cur[0], cur[1])

lines = []
lines.append("; drawing.svg converted for ESP32 plotter firmware")
lines.append("; pen up = M3, pen down (write) = M5")
lines.append("G21")
lines.append("G90")
lines.append("M3")
lines.append("G0 X0 Y0 F%d" % FEED)
for sp in paths:
    lines.append("G0 X%.3f Y%.3f F%d" % (sp[0][0], sp[0][1], FEED))
    lines.append("M5")
    for p in sp[1:]:
        lines.append("G1 X%.3f Y%.3f F%d" % (p[0], p[1], FEED))
    lines.append("M3")
lines.append("G0 X0 Y0 F%d" % FEED)
lines.append("M2")

open(OUT, "w").write("\n".join(lines) + "\n")

est_min = (pen_len + travel) / FEED
print("paths:", len(paths))
print("bounds x: %.2f to %.2f mm, y: %.2f to %.2f mm" % (minx, maxx, miny, maxy))
print("pen-down length: %.1f mm, travel: %.1f mm" % (pen_len, travel))
print("estimated time at %d mm/min: about %.0f minutes" % (FEED, est_min))
print("lines written:", len(lines))
