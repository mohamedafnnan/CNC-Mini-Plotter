// Single-axis test for ESP32 + ULN2003 + 28BYJ-48
// Commands (Serial Monitor, 115200 baud, line ending = Newline):
//   X 256   -> move X axis 256 half-steps (negative for reverse)
//   Y 256   -> move Y axis
//   Z 256   -> move Z axis (pen lift)
//   P       -> pin test: lights each coil pin one at a time
//   R       -> release all coils
//   H       -> show help

const int AXIS_PINS[3][4] = {
  {13, 14, 27, 26},   // X
  {25, 33, 32, 4},    // Y
  {18, 19, 21, 23}    // Z
};
const char AXIS_NAME[3] = {'X', 'Y', 'Z'};

// 8-phase half-step sequence
const uint8_t SEQ[8][4] = {
  {1,0,0,0}, {1,1,0,0}, {0,1,0,0}, {0,1,1,0},
  {0,0,1,0}, {0,0,1,1}, {0,0,0,1}, {1,0,0,1}
};

const int STEP_DELAY_US = 2500;  // slow and safe
const long MAX_STEPS = 1024;     // limit each command

int phaseNow[3] = {0, 0, 0};

void setCoils(int axis, int p) {
  for (int i = 0; i < 4; i++) {
    digitalWrite(AXIS_PINS[axis][i], SEQ[p][i]);
  }
}

void releaseAxis(int axis) {
  for (int i = 0; i < 4; i++) {
    digitalWrite(AXIS_PINS[axis][i], LOW);
  }
}

void releaseAll() {
  for (int a = 0; a < 3; a++) releaseAxis(a);
}

void moveAxis(int axis, long steps) {
  if (labs(steps) > MAX_STEPS) {
    Serial.println("Too many steps. Max is 1024.");
    return;
  }
  int dir = (steps >= 0) ? 1 : -1;
  long n = labs(steps);
  Serial.print("Moving "); Serial.print(AXIS_NAME[axis]);
  Serial.print(" by "); Serial.println(steps);

  for (long i = 0; i < n; i++) {
    phaseNow[axis] = (phaseNow[axis] + dir + 8) % 8;
    setCoils(axis, phaseNow[axis]);
    delayMicroseconds(STEP_DELAY_US);
  }
  releaseAxis(axis);
  Serial.println("Done");
}

void pinTest() {
  Serial.println("Pin test: each pin HIGH for 0.5 s");
  for (int a = 0; a < 3; a++) {
    for (int i = 0; i < 4; i++) {
      int pin = AXIS_PINS[a][i];
      Serial.print(AXIS_NAME[a]); Serial.print(" IN"); Serial.print(i + 1);
      Serial.print(" = GPIO "); Serial.println(pin);
      digitalWrite(pin, HIGH);
      delay(500);
      digitalWrite(pin, LOW);
    }
  }
  Serial.println("Pin test done");
}

void showHelp() {
  Serial.println("Commands: X/Y/Z <steps>, P (pin test), R (release), H (help)");
}

void setup() {
  Serial.begin(115200);
  for (int a = 0; a < 3; a++) {
    for (int i = 0; i < 4; i++) {
      pinMode(AXIS_PINS[a][i], OUTPUT);
      digitalWrite(AXIS_PINS[a][i], LOW);
    }
  }
  Serial.println("Ready");
  showHelp();
}

void loop() {
  if (!Serial.available()) return;

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;

  char c = toupper(cmd.charAt(0));
  long val = cmd.substring(1).toInt();

  if (c == 'X' || c == 'Y' || c == 'Z') {
    int axis = (c == 'X') ? 0 : (c == 'Y') ? 1 : 2;
    moveAxis(axis, val);
  } else if (c == 'P') {
    pinTest();
  } else if (c == 'R') {
    releaseAll();
    Serial.println("All coils released");
  } else if (c == 'H') {
    showHelp();
  } else {
    Serial.println("Unknown command");
    showHelp();
  }
}
