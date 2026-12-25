// plotter_firmware.ino
// G-code firmware for ESP32 + 3x ULN2003 + 28BYJ-48 pen plotter.
// Serial 115200 baud. Use UGS with firmware set to GRBL.
//
// Axes:
//   X: 45.5 steps per mm (full-step mode, calibrated from 91.0 half-step)
//   Y: 43.35 steps per mm (full-step mode, calibrated from 86.7 half-step)
//   Z: pen rotation in steps (PEN_UP = 0, PEN_DOWN = 110). No mm conversion.
//
// Supported G-code:
//   G0, G1 X Y F      linear move (feed in mm/min)
//   G4                dwell (ignored)
//   G20               inches (not supported, returns error)
//   G21               millimetres (default)
//   G28               pen up, then move to X0 Y0
//   G90 / G91         absolute / relative mode
//   G92 X Y           set current position (defaults to 0,0)
//   G0/G1 Z<0         pen down (write), used by JSCut
//   G0/G1 Z>=0        pen up, used by JSCut
//   M5                pen down (write)
//   M3                pen up
//   M2 / M30          pen up, release motors
//   $ ...             accepted, returns ok
//   ?                 status report
//
// Origin: power on with the pen UP at the lower-left corner of the drawing area,
// or send "G92 X0 Y0" there before drawing.
//
// Serial handling: lines are read without blocking, and blank lines get no "ok",
// so UGS never receives an extra "ok" (which caused "unexpected command completed").

#define STEPS_PER_MM_X  45.5    // full-step mode: half of the old half-step value (91.0). Verify with a 50 mm test
#define STEPS_PER_MM_Y  43.35   // full-step mode: half of the old half-step value (86.7). Verify with a 50 mm test
#define PEN_UP_STEPS    0
#define PEN_DOWN_STEPS  110
#define PEN_STEP_US     2500    // pen rotation speed
#define MIN_STEP_US     1000    // fastest XY step gap in full-step mode. Lower = faster, but motors can skip steps
#define MAX_STEP_US     20000   // slowest allowed XY step gap
#define DEFAULT_FEED    400.0   // mm/min
#define MAX_X_MM        100.0   // drawing area limits, adjust to your frame
#define MAX_Y_MM        100.0

// Driver input pins, IN1 to IN4 per axis
const int PINS[3][4] = {
  {13, 14, 27, 26},   // X
  {25, 33, 32, 4},    // Y
  {18, 19, 21, 23}    // Z (pen)
};

// 8-phase half-step sequence (used for Z pen rotation)
const uint8_t SEQ[8][4] = {
  {1,0,0,0}, {1,1,0,0}, {0,1,0,0}, {0,1,1,0},
  {0,0,1,0}, {0,0,1,1}, {0,0,0,1}, {1,0,0,1}
};

// 4-phase full-step sequence (used for X and Y, twice as fast per step)
const uint8_t FULL[4][4] = {
  {1,1,0,0}, {0,1,1,0}, {0,0,1,1}, {1,0,0,1}
};

long pos[3]   = {0, 0, PEN_UP_STEPS};  // current position in steps
int  phase[3] = {0, 0, 0};             // coil phase, kept separate from pos
double feed = DEFAULT_FEED;
bool absoluteMode = true;
String lineBuf = "";                   // incoming serial line, built up without blocking

// ---------- low level motor control ----------

void setCoils(int axis, int p) {
  for (int i = 0; i < 4; i++) {
    uint8_t v = (axis == 2) ? SEQ[p][i] : FULL[p][i];
    digitalWrite(PINS[axis][i], v);
  }
}

void releaseAxis(int axis) {
  for (int i = 0; i < 4; i++) digitalWrite(PINS[axis][i], LOW);
}

void releaseAll() {
  for (int a = 0; a < 3; a++) releaseAxis(a);
}

void stepAxis(int axis, int dir) {
  int period = (axis == 2) ? 8 : 4;      // Z: half-step (8 states), X/Y: full-step (4 states)
  phase[axis] = (phase[axis] + dir + period) % period;
  pos[axis] += dir;
  setCoils(axis, phase[axis]);
}

// Straight-line move in X and Y using Bresenham, at the current feed rate.
void moveLine(long tx, long ty) {
  long dx = tx - pos[0];
  long dy = ty - pos[1];
  long n = max(labs(dx), labs(dy));
  if (n == 0) return;

  int sx = (dx >= 0) ? 1 : -1;
  int sy = (dy >= 0) ? 1 : -1;

  double lenMM = sqrt(pow(dx / STEPS_PER_MM_X, 2) + pow(dy / STEPS_PER_MM_Y, 2));
  double totalUs = lenMM / feed * 60000000.0;
  double stepUs = totalUs / n;
  if (stepUs < MIN_STEP_US) stepUs = MIN_STEP_US;
  if (stepUs > MAX_STEP_US) stepUs = MAX_STEP_US;

  long errX = 0, errY = 0;
  for (long i = 0; i < n; i++) {
    errX += labs(dx);
    if (errX >= n) { errX -= n; stepAxis(0, sx); }
    errY += labs(dy);
    if (errY >= n) { errY -= n; stepAxis(1, sy); }
    delayMicroseconds((unsigned int)stepUs);
  }
  releaseAxis(0);
  releaseAxis(1);
}

// Rotate the pen to a target step position (Z axis).
void movePen(long target) {
  while (pos[2] != target) {
    int dir = (target > pos[2]) ? 1 : -1;
    stepAxis(2, dir);
    delayMicroseconds(PEN_STEP_US);
  }
  releaseAxis(2);
  delay(150);  // let the pen settle
}

// ---------- G-code parsing ----------

// Strip spaces, comments (; and parentheses), and make uppercase.
String clean(const String &raw) {
  String out = "";
  bool inParen = false;
  for (unsigned int i = 0; i < raw.length(); i++) {
    char c = raw.charAt(i);
    if (c == ';') break;
    if (c == '(') { inParen = true; continue; }
    if (c == ')') { inParen = false; continue; }
    if (inParen) continue;
    if (c == ' ' || c == '\t' || c == '\r') continue;
    out += (char)toupper(c);
  }
  return out;
}

// Read the number after a letter, e.g. "X10.5" -> 10.5
bool getWord(const String &s, char letter, double &val) {
  int idx = s.indexOf(letter);
  if (idx < 0) return false;
  int end = idx + 1;
  while (end < (int)s.length()) {
    char c = s.charAt(end);
    if (isDigit(c) || c == '.' || c == '-' || c == '+') end++;
    else break;
  }
  if (end == idx + 1) return false;
  val = s.substring(idx + 1, end).toDouble();
  return true;
}

void reply(bool good, int errCode) {
  if (good) Serial.println("ok");
  else { Serial.print("error:"); Serial.println(errCode); }
}

bool doMove(const String &u) {
  double x = 0, y = 0;
  bool hasX = getWord(u, 'X', x);
  bool hasY = getWord(u, 'Y', y);

  double curX = pos[0] / STEPS_PER_MM_X;
  double curY = pos[1] / STEPS_PER_MM_Y;
  double tx = curX, ty = curY;

  if (absoluteMode) {
    if (hasX) tx = x;
    if (hasY) ty = y;
  } else {
    if (hasX) tx = curX + x;
    if (hasY) ty = curY + y;
  }

  if (tx < 0 || tx > MAX_X_MM || ty < 0 || ty > MAX_Y_MM) return false;

  moveLine(lround(tx * STEPS_PER_MM_X), lround(ty * STEPS_PER_MM_Y));
  return true;
}

void sendStatus() {
  Serial.print("<Idle|MPos:");
  Serial.print(pos[0] / STEPS_PER_MM_X, 3);
  Serial.print(",");
  Serial.print(pos[1] / STEPS_PER_MM_Y, 3);
  Serial.print(",0.000|FS:0,0>");
  Serial.println();
}

void processLine(const String &u) {
  if (u.length() == 0) return;                 // blank line: no reply, so UGS never gets an extra "ok"
  if (u.charAt(0) == '$') { reply(true, 0); return; }

  double v;
  bool hasG = getWord(u, 'G', v);
  int g = hasG ? (int)v : -1;
  bool hasM = getWord(u, 'M', v);
  int m = hasM ? (int)v : -1;

  double f;
  if (getWord(u, 'F', f) && f > 0) feed = f;

  bool good = true;
  int err = 0;

  // JSCut sends pen moves as Z: negative Z = pen down (write), zero or positive = pen up.
  double zv;
  if ((g == 0 || g == 1) && getWord(u, 'Z', zv)) {
    if (zv < 0) movePen(PEN_DOWN_STEPS);
    else        movePen(PEN_UP_STEPS);
  }

  switch (g) {
    case 0:
    case 1:
      good = doMove(u);
      if (!good) err = 15;   // target outside drawing area
      break;
    case 4:
      break;                  // dwell: ignored
    case 20:
      good = false; err = 20; // inches not supported
      break;
    case 21:
      break;
    case 28:
      movePen(PEN_UP_STEPS);
      moveLine(0, 0);
      break;
    case 90:
      absoluteMode = true;
      break;
    case 91:
      absoluteMode = false;
      break;
    case 92: {
      double x = 0, y = 0;
      if (getWord(u, 'X', x)) pos[0] = lround(x * STEPS_PER_MM_X);
      else if (!getWord(u, 'Y', y)) pos[0] = 0;
      if (getWord(u, 'Y', y)) pos[1] = lround(y * STEPS_PER_MM_Y);
      else if (!getWord(u, 'X', x)) pos[1] = 0;
      break;
    }
    default:
      break;
  }

  switch (m) {
    case 5:
      movePen(PEN_DOWN_STEPS);   // M5 = write (pen down)
      break;
    case 3:
      movePen(PEN_UP_STEPS);     // M3 = pen up
      break;
    case 2:
    case 30:
      movePen(PEN_UP_STEPS);
      releaseAll();
      break;
    default:
      break;
  }

  reply(good, err);
}

// ---------- Arduino entry points ----------

void setup() {
  Serial.begin(115200);
  for (int a = 0; a < 3; a++)
    for (int i = 0; i < 4; i++) {
      pinMode(PINS[a][i], OUTPUT);
      digitalWrite(PINS[a][i], LOW);
    }
  Serial.println("Grbl 1.1h ['$' for help]");
}

// Non-blocking serial reader: '?' is answered immediately wherever it appears,
// a line is processed only when its '\n' arrives, and empty lines are ignored.
void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '?') { sendStatus(); continue; }
    if (c == '\n') {
      String u = clean(lineBuf);
      lineBuf = "";
      if (u.length() > 0) processLine(u);
      continue;
    }
    if (c != '\r') lineBuf += c;
  }
}
