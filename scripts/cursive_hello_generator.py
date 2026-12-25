import math, numpy as np

# Cursive "hello" as one continuous stroke. Local units: x-height about 5, ascender 10.
def letter_h():
    return [(0,0),(1.6,10),(1.2,0.8),(1.7,4.8),(3.0,5.4),(4.2,3.0),(4.6,0.2)]
def letter_e():
    return [(0.2,2.6),(1.2,5.3),(2.3,5.0),(3.3,3.8),(3.4,2.6),(2.2,2.1),(0.3,2.3),
            (0.4,0.6),(1.8,-0.3),(3.7,0.4)]
def letter_l():
    return [(0,0),(1.7,10),(1.0,0.4),(1.4,-0.1),(2.7,0.2)]
def letter_o():
    pts = []
    for k in range(0, 15):
        t = -math.pi/2 + 0.5 + k * (2*math.pi - 0.5) / 14
        pts.append((2.0 + 2.0*math.cos(t), 2.5 + 2.5*math.sin(t)))
    return pts

word = [letter_h(), letter_e(), letter_l(), letter_l(), letter_o()]
advance = [4.8, 4.2, 3.0, 3.0, 0]

# Place letters left to right, joining the strokes into one list of control points.
ctrl = []
xoff = 0.0
for L, adv in zip(word, advance):
    for (x, y) in L:
        ctrl.append((x + xoff, y))
    xoff += adv

# Catmull-Rom spline through the control points, so letter joins are smooth.
def catmull(points, steps=12):
    P = [points[0]] + points + [points[-1]]
    out = []
    for i in range(1, len(P) - 2):
        p0, p1, p2, p3 = map(np.array, (P[i-1], P[i], P[i+1], P[i+2]))
        for k in range(steps):
            t = k / steps
            t2, t3 = t*t, t*t*t
            pt = 0.5 * ((2*p1) + (-p0 + p2)*t + (2*p0 - 5*p1 + 4*p2 - p3)*t2 + (-p0 + 3*p1 - 3*p2 + p3)*t3)
            out.append(tuple(pt))
    out.append(points[-1])
    return out

curve = catmull(ctrl)

# Resample to even 0.5 mm spacing so the G-code moves are smooth.
pts = [curve[0]]
for a, b in zip(curve, curve[1:]):
    seg = math.dist(a, b)
    pts_needed = max(1, int(seg / 0.5))
    for k in range(1, pts_needed + 1):
        t = k / pts_needed
        pts.append((a[0] + (b[0]-a[0])*t, a[1] + (b[1]-a[1])*t))

# Scale and place on the 80 mm page: word 50 mm wide, baseline at y=25.
S = 2.5
pts = [(8 + x*S, 25 + y*S) for (x, y) in pts]

xs = [p[0] for p in pts]; ys = [p[1] for p in pts]
print("points:", len(pts))
print("bounds x %.1f..%.1f  y %.1f..%.1f" % (min(xs), max(xs), min(ys), max(ys)))
length = sum(math.dist(a, b) for a, b in zip(pts, pts[1:]))
print("pen-down length: %.1f mm" % length)

# Save preview data for checking.
np.save("/tmp/cursive_pts.npy", np.array(pts))

lines = ["; cursive 'hello' as one continuous pen-down stroke",
         "; pen up = M3, pen down = M5",
         "G21", "G90", "M3",
         "G0 X%.3f Y%.3f F200" % pts[0],
         "M5"]
for p in pts[1:]:
    lines.append("G1 X%.3f Y%.3f F200" % p)
lines += ["M3", "G0 X0 Y0 F200", "M2"]
open("/mnt/user-data/outputs/cursive_hello.gcode", "w").write("\n".join(lines) + "\n")
print("gcode lines:", len(lines))
