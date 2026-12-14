// Built-in USB serial terminal at 9600 baud. Keep D0/RX and D1/TX free.

#include <Wire.h>
#include <SoftwareSerial.h>

SoftwareSerial bluetooth(6, 7);  // RX from HC-05 TX, TX through divider to HC-05 RX.
bool statusRequested = false;
const char *btByte = nullptr;

// Two SPDT relays per motor. Motor leads go to the two COM terminals.
// For each relay, NC goes to motor supply negative and NO to fused motor positive.
// Use COM and NC on each limit switch, between the Arduino input and GND.
// An open switch (or disconnected wire) blocks motion toward that end.

constexpr uint8_t relayOn = LOW;  // Change to HIGH for an active-high board.
constexpr uint8_t relayOff = relayOn == LOW ? HIGH : LOW;
constexpr unsigned long motorPulseMs = 100;
constexpr unsigned long arrowRepeatTimeoutMs = 220;
constexpr unsigned long settleMs = 150;  // Also provides time before a reversal.
constexpr unsigned long startupDurationMs = 5000;
constexpr unsigned long startupSettleMs = 650;
unsigned long startupAt;
bool starting = true;

struct TerminalState {
  uint8_t escapeState;
  unsigned long lastByte;
};
TerminalState usbState = {}, bluetoothState = {};

enum Direction { Stopped, Negative, Positive };

struct Axis {
  uint8_t negativeRelay;
  uint8_t positiveRelay;
  uint8_t negativeLimit;
  uint8_t positiveLimit;
  bool reverseTracking;
  Direction running;
  unsigned long changedAt;
  bool automatic;
  Direction jog;
  unsigned long jogRefreshedAt;
  bool jogRepeating;
};

// Negative means right/down. Positive means left/up.
// Match each relay to the physical limit it moves toward before enabling motors.
// These flags reverse the light-tracking response while keeping limit assignments.
Axis horizontal = {5, 4, 9, 8, false, Stopped, 0, true, Stopped, 0, false};
Axis vertical = {3, 2, 11, 10, false, Stopped, 0, true, Stopped, 0, false};

const uint8_t ldrlt = A0;
const uint8_t ldrrt = A1;
const uint8_t ldrld = A2;
const uint8_t ldrrd = A3;

void setupAxis(Axis &axis)
{
  digitalWrite(axis.negativeRelay, relayOff);
  digitalWrite(axis.positiveRelay, relayOff);
  pinMode(axis.negativeRelay, OUTPUT);
  pinMode(axis.positiveRelay, OUTPUT);
  pinMode(axis.negativeLimit, INPUT_PULLUP);
  pinMode(axis.positiveLimit, INPUT_PULLUP);
  axis.changedAt = millis();
}

bool canMove(const Axis &axis, Direction direction)
{
  return digitalRead(direction == Positive ? axis.positiveLimit : axis.negativeLimit) == LOW;
}

void serviceAxis(Axis &axis)
{
  if (axis.running == Stopped) {
    return;
  }
  bool limitReached = !canMove(axis, axis.running);
  unsigned long now = millis();
  bool pulseEnded = axis.jogRepeating
      ? now - axis.jogRefreshedAt >= arrowRepeatTimeoutMs
      : now - axis.changedAt >= motorPulseMs;
  if (limitReached || pulseEnded) {
    digitalWrite(axis.negativeRelay, relayOff);
    digitalWrite(axis.positiveRelay, relayOff);
    axis.running = Stopped;
    axis.changedAt = now;
    axis.jogRepeating = false;
    if (limitReached) {
      axis.jog = Stopped;
    }
  }
}

void startPulse(Axis &axis, Direction direction)
{
  unsigned long pauseMs = starting ? startupSettleMs : settleMs;
  if (direction == Stopped || axis.running != Stopped ||
      millis() - axis.changedAt < pauseMs) {
    return;
  }

  axis.jog = Stopped;
  if (canMove(axis, direction)) {
    digitalWrite(direction == Positive ? axis.positiveRelay : axis.negativeRelay, relayOn);
    axis.running = direction;
    axis.changedAt = millis();
  }
}

void stopAxis(Axis &axis)
{
  if (axis.running != Stopped) {
    digitalWrite(axis.negativeRelay, relayOff);
    digitalWrite(axis.positiveRelay, relayOff);
    axis.changedAt = millis();
  }
  axis.running = Stopped;
  axis.jog = Stopped;
  axis.jogRepeating = false;
  axis.automatic = false;
}

void jogAxis(Axis &axis, Direction direction)
{
  if (axis.automatic || (axis.running != Stopped && axis.running != direction)) {
    stopAxis(axis);
  }
  axis.automatic = false;
  if (!canMove(axis, direction)) {
    axis.jog = Stopped;
    return;
  }
  if (!starting && axis.running == direction) {
    // Serial terminals send repeat events while held, but no key-up event.
    axis.jogRefreshedAt = millis();
    axis.jogRepeating = true;
    axis.jog = Stopped;
    return;
  }
  axis.jog = direction;
}

constexpr uint8_t menuPin = 12;
enum Page { Tracking, Paused, Sensors, Limits };
Page page = Tracking;
bool buttonDown = false;
bool cancelRelease = false;

void serviceButton()
{
  static bool raw = false;
  static unsigned long changedAt = 0, pressedAt = 0;
  unsigned long now = millis();
  bool pressed = digitalRead(menuPin) == LOW;
  if (pressed != raw) {
    raw = pressed;
    changedAt = now;
  }
  if (raw == buttonDown || now - changedAt < 30) return;
  buttonDown = raw;
  if (buttonDown) {
    stopAxis(horizontal);
    stopAxis(vertical);
    pressedAt = now;
    // The opening press can only stop, even if held through startup.
    cancelRelease = page == Tracking;
    if (cancelRelease) page = Paused;
  } else if (!cancelRelease) {
    if (now - pressedAt >= 1500) {
      page = Tracking;
      horizontal.automatic = vertical.automatic = true;
    } else {
      page = page == Paused ? Sensors : page == Sensors ? Limits : Paused;
    }
  }
}

void readTerminal(Stream &port, TerminalState &state)
{
  uint8_t &escapeState = state.escapeState;
  unsigned long &lastByte = state.lastByte;
  if (millis() - lastByte > 100) {
    escapeState = 0;
  }
  for (uint8_t count = 0; count < 8 && port.available(); ++count) {
    int key = port.read();
    lastByte = millis();
    if (key == ' ' || key == 's') {
      cancelRelease = true;
      page = Tracking;
      escapeState = 0;
      stopAxis(horizontal);
      stopAxis(vertical);
    } else if (buttonDown || page != Tracking) {
      escapeState = 0;
      if (key == '?' && &port == &bluetooth) statusRequested = true;
    } else if (key == 27) {
      escapeState = 1;
    } else if (escapeState == 1 && (key == '[' || key == 'O')) {
      escapeState = 2;
    } else if (escapeState == 2) {
      escapeState = 0;
      switch (key) {
        case 'A': jogAxis(vertical, Positive); break;
        case 'B': jogAxis(vertical, Negative); break;
        case 'C': jogAxis(horizontal, Negative); break;
        case 'D': jogAxis(horizontal, Positive); break;
      }
    } else {
      escapeState = 0;
      switch (key) {
        case 'l': jogAxis(horizontal, Positive); break;
        case 'r': jogAxis(horizontal, Negative); break;
        case 'u': jogAxis(vertical, Positive); break;
        case 'd': jogAxis(vertical, Negative); break;
        case '?': if (&port == &bluetooth) statusRequested = true; break;
        case 'h': stopAxis(horizontal); horizontal.automatic = true; break;
        case 'v': stopAxis(vertical); vertical.automatic = true; break;
      }
    }
  }
}

void trackAxis(Axis &axis, int difference, int tolerance)
{
  if (axis.automatic && abs(difference) > tolerance) {
    bool positive = (difference > 0) != axis.reverseTracking;
    startPulse(axis, positive ? Positive : Negative);
  }
}

const char *limitStatus(const Axis &axis, Direction direction)
{
  return canMove(axis, direction) ? "closed" : "open/blocked";
}

const char *motionStatus(const Axis &axis, const char *positive, const char *negative)
{
  switch (axis.running) {
    case Positive: return positive;
    case Negative: return negative;
    default: return "stopped";
  }
}

char report[320];
char btReport[sizeof(report)];
const char *reportByte = report;

// Common 1602 backpack wiring: P0=RS, P1=RW, P2=E, P3=backlight, P4-P7=D4-D7.
// On an Uno, connect SDA to A4 and SCL to A5, leaving A0-A3 for the LDRs.
constexpr uint8_t lcdAddresses[] = {0x27, 0x3F};
constexpr uint8_t lcdColumns = 16;
constexpr uint8_t lcdEnable = 0x04;
constexpr uint8_t lcdBacklight = 0x08;
constexpr uint8_t lcdData = 0x01;
uint8_t lcdAddress = 0;
char lcdRows[2][lcdColumns + 1];
char lcdShown[2][lcdColumns];

void queueLcdNibble(uint8_t pins)
{
  pins |= lcdBacklight;
  Wire.write(pins);
  Wire.write(pins | lcdEnable);
  Wire.write(pins);
}

void queueLcdByte(uint8_t value, uint8_t mode)
{
  queueLcdNibble((value & 0xF0) | mode);
  queueLcdNibble((value << 4) | mode);
}

bool finishLcdWrite()
{
  if (Wire.endTransmission() == 0) {
    return true;
  }
  lcdAddress = 0;
  return false;
}

void setupLcd()
{
  Wire.begin();
#if defined(ARDUINO_ARCH_AVR) || defined(WIRE_HAS_TIMEOUT)
  Wire.setWireTimeout(2000, true);
#endif
  for (uint8_t address : lcdAddresses) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) {
      lcdAddress = address;
      break;
    }
  }
  if (!lcdAddress) {
    return;
  }

  // Reset the HD44780 interface before switching it to 4-bit mode.
  delay(50);
  const uint8_t resetNibbles[] = {0x30, 0x30, 0x30, 0x20};
  for (uint8_t pins : resetNibbles) {
    Wire.beginTransmission(lcdAddress);
    queueLcdNibble(pins);
    if (!finishLcdWrite()) {
      return;
    }
    delay(5);
  }
  // Two lines, display off, clear, increment cursor, then display on.
  const uint8_t commands[] = {0x28, 0x08, 0x01, 0x06, 0x0C};
  for (uint8_t command : commands) {
    Wire.beginTransmission(lcdAddress);
    queueLcdByte(command, 0);
    if (!finishLcdWrite()) {
      return;
    }
    delay(2);
  }
  memset(lcdShown, ' ', sizeof(lcdShown));
}

void serviceLcd()
{
  if (!lcdAddress || !lcdRows[0][0]) {
    return;
  }
  // Write at most one changed character before returning to motor service.
  for (uint8_t row = 0; row < 2; ++row) {
    for (uint8_t column = 0; column < lcdColumns; ++column) {
      char character = lcdRows[row][column];
      if (character == lcdShown[row][column]) {
        continue;
      }
      Wire.beginTransmission(lcdAddress);
      queueLcdByte(0x80 | (row << 6) | column, 0);
      queueLcdByte(character, lcdData);
      if (finishLcdWrite()) {
        lcdShown[row][column] = character;
      }
      return;
    }
  }
}

void setup()
{
  pinMode(menuPin, INPUT_PULLUP);
  setupAxis(horizontal);
  setupAxis(vertical);
  setupLcd();
  startupAt = millis();
  Serial.begin(9600);
  bluetooth.begin(9600);
  Serial.println(F("Tap arrows to jog, hold to aim | Space: stop both | h/v: resume tracking"));
}

void loop()
{
  if (starting && millis() - startupAt >= startupDurationMs) {
    starting = false;
  }
  serviceAxis(horizontal);
  serviceAxis(vertical);
  serviceButton();
  readTerminal(Serial, usbState);
  readTerminal(bluetooth, bluetoothState);
  startPulse(horizontal, horizontal.jog);
  startPulse(vertical, vertical.jog);

  // Queue telemetry without waiting for the UART to finish transmitting.
  if (*reportByte && Serial.availableForWrite() > 0) {
    Serial.write(*reportByte++);
  }
  serviceLcd();

  // Pause software TX during motion so the radio can receive stop commands.
  if (btByte && horizontal.running == Stopped && vertical.running == Stopped &&
      !bluetooth.available()) {
    bluetooth.write(*btByte++);
    if (!*btByte) btByte = nullptr;
  }

  static unsigned long lastSample = 0;
  static unsigned long sampleInterval = 50;
  unsigned long now = millis();
  if (now - lastSample < sampleInterval) {
    return;
  }
  lastSample = now;

  int lt = analogRead(ldrlt);
  int rt = analogRead(ldrrt);
  int ld = analogRead(ldrld);
  int rd = analogRead(ldrrd);
  int top = (lt + rt) / 2;
  int bottom = (ld + rd) / 2;
  int left = (lt + ld) / 2;
  int right = (rt + rd) / 2;
  int average = (top + bottom + left + right) / 4;

  // Retain the light-dependent sensitivity of the original tracker.
  int tolerance = 50;
  sampleInterval = 50;
  if (average > 0 && average < 300) {
    int light = max(average, 10);
    tolerance = map(light, 10, 300, 5, 100);
    sampleInterval = map(light, 10, 300, 100, 50);
  }

  trackAxis(horizontal, left - right, tolerance);
  trackAxis(vertical, top - bottom, tolerance);

  static unsigned long lastLcdUpdate = 0;
  static Page shownPage = Tracking;
  if (lcdAddress && (page != shownPage || !lcdRows[0][0] || now - lastLcdUpdate >= 500)) {
    shownPage = page;
    lastLcdUpdate = now;
    if (page == Paused) {
      strcpy_P(lcdRows[0], PSTR("Paused: tap menu"));
      strcpy_P(lcdRows[1], PSTR("Hold 1.5s: auto "));
    } else if (page == Sensors) {
      snprintf_P(lcdRows[0], sizeof(lcdRows[0]), PSTR("TL%4d  TR%4d  "), lt, rt);
      snprintf_P(lcdRows[1], sizeof(lcdRows[1]), PSTR("BL%4d  BR%4d  "), ld, rd);
    } else if (page == Limits) {
      strcpy_P(lcdRows[0], PSTR("Limits X=blocked"));
      snprintf_P(lcdRows[1], sizeof(lcdRows[1]), PSTR("L:%c R:%c U:%c D:%c "),
                 canMove(horizontal, Positive) ? '-' : 'X',
                 canMove(horizontal, Negative) ? '-' : 'X',
                 canMove(vertical, Positive) ? '-' : 'X',
                 canMove(vertical, Negative) ? '-' : 'X');
    } else {
      snprintf_P(lcdRows[0], sizeof(lcdRows[0]), PSTR("Avg%4d Tol%3d  "),
                 average, tolerance);
      snprintf_P(lcdRows[1], sizeof(lcdRows[1]), PSTR("H%+5d V%+5d %c%c"),
                 left - right, top - bottom,
                 horizontal.automatic ? 'A' : 'M', vertical.automatic ? 'A' : 'M');
    }
  }

  static unsigned long lastReport = 0;
  if (!*reportByte && now - lastReport >= 500) {
    lastReport = now;
    snprintf_P(report, sizeof(report),
               PSTR("%lus %s | Light TL=%d TR=%d BL=%d BR=%d avg=%d dH=%d dV=%d tol=%d\r\n"
                    "  Horizontal %s/%s | D8 left=%s | D9 right=%s\r\n"
                    "  Vertical   %s/%s | D10 up=%s | D11 down=%s\r\n\r\n\r\n"),
               (now - startupAt) / 1000, page != Tracking ? "menu" : starting ? "startup" : "normal",
               lt, rt, ld, rd, average, left - right, top - bottom, tolerance,
               horizontal.automatic ? "auto" : "manual",
               motionStatus(horizontal, "left", "right"),
               limitStatus(horizontal, Positive), limitStatus(horizontal, Negative),
               vertical.automatic ? "auto" : "manual",
               motionStatus(vertical, "up", "down"),
               limitStatus(vertical, Positive), limitStatus(vertical, Negative));
    reportByte = report;
    if (statusRequested && !btByte) {
      btByte = strcpy(btReport, report);
      statusRequested = false;
    }
  }
}
