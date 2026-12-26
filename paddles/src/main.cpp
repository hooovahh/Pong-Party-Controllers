// ============================================================================
//  Two Atari 2600 paddles  ->  Bluetooth gamepad
//  Made for Pong Party Pack, but any game that reads a joystick can use it.
//
//  Presents to Windows as a standard Bluetooth game controller named
//  "Pong-Paddles-P12".  To pair it again: turn one paddle all
//  the way clockwise and the other all the way counter-clockwise, hold BOTH
//  fire buttons for 5 s, then use Windows "Add a device".  It has two
//  absolute axes and two buttons:
//      X axis  = Player 1 paddle position   (POT A)
//      Y axis  = Player 2 paddle position   (POT B)
//      Button1 = Player 1 fire              (FIRE A, active-low)
//      Button2 = Player 2 fire              (FIRE B, active-low)
//
//  The firmware is deliberately simple: it reports where each knob is, and
//  leaves it to the game to decide what that means.
// ============================================================================

#include <Arduino.h>
#include <BleGamepad.h>
#include <NimBLEDevice.h>
#include "RepairGesture.h"

// ---- Pins (ESP-WROOM-32) ---------------------------------------------------
// Pots MUST feed ADC1 (ADC2 is unusable while the radio is on). 34/35 are
// input-only, no internal pull-ups — use an op-amp buffer in front of the
// high-impedance Atari pot (see README.md).
constexpr int PIN_POT_A  = 34;   // Player 1 wiper  (ADC1_CH6)
constexpr int PIN_POT_B  = 35;   // Player 2 wiper  (ADC1_CH7)
constexpr int PIN_FIRE_A = 25;   // Player 1 fire, active-low
constexpr int PIN_FIRE_B = 26;   // Player 2 fire, active-low
constexpr int PIN_LED    = 2;    // On-board LED: pairing/connection status

// ---- Tuning ----------------------------------------------------------------
constexpr int   MEDIAN_SAMPLES   = 11;      // raw reads per sample; median rejects spikes
constexpr float SMOOTH_ALPHA     = 0.25f;   // EMA factor (0..1, higher = snappier)
constexpr int   REPORT_INTERVAL  = 5;       // ms between HID reports (~200 Hz)
constexpr int   AXIS_DEADBAND    = 300;     // min axis change to report (anti-jitter hold)

// Set true during bring-up/calibration to stream raw ADC over USB serial.
constexpr bool  DEBUG_SERIAL     = true;
constexpr uint32_t DEBUG_MS      = 150;     // ms between debug prints

// Raw ADC span each knob produces end-to-end. A pot wired as in README.md swings
// the whole 0..4095; the small guard makes sure the axis reaches both ends.
constexpr int POT_RAW_MIN_A = 40;
constexpr int POT_RAW_MAX_A = 4055;
constexpr int POT_RAW_MIN_B = 40;
constexpr int POT_RAW_MAX_B = 4055;

// HID gamepad axis range (signed 16-bit), matching BleGamepadConfiguration.
constexpr int16_t AXIS_MIN = -32767;
constexpr int16_t AXIS_MAX =  32767;

BleGamepad bleGamepad("Pong-Paddles-P12", "Hooovahh", 100);
BleGamepadConfiguration cfg;

float smoothA = 0, smoothB = 0;              // smoothed raw ADC values
int16_t lastAxisA = 0, lastAxisB = 0;        // last reported axis (deadband hold)
uint32_t lastReport = 0;
RepairGesture repairGesture;

// Median-of-N raw read: rejects the dropout spikes a dirty pot throws, which a
// plain average would smear into the signal instead of discarding.
static int readPotMedian(int pin) {
    int s[MEDIAN_SAMPLES];
    for (int i = 0; i < MEDIAN_SAMPLES; i++) s[i] = analogRead(pin);
    for (int i = 1; i < MEDIAN_SAMPLES; i++) {      // insertion sort
        int key = s[i], j = i - 1;
        while (j >= 0 && s[j] > key) { s[j + 1] = s[j]; j--; }
        s[j + 1] = key;
    }
    return s[MEDIAN_SAMPLES / 2];
}

// Map a smoothed raw ADC value to the signed HID axis range (per-channel cal).
static int16_t toAxis(float raw, int rawMin, int rawMax) {
    float t = (raw - rawMin) / (float)(rawMax - rawMin);
    t = constrain(t, 0.0f, 1.0f);
    return (int16_t)(AXIS_MIN + t * (AXIS_MAX - AXIS_MIN));
}

// Hold the last reported value unless the axis moved more than the deadband.
// Kills the resting twitch from pot noise without a dead zone mid-travel.
static int16_t applyDeadband(int16_t newAxis, int16_t &lastAxis) {
    if (abs((int)newAxis - (int)lastAxis) >= AXIS_DEADBAND) lastAxis = newAxis;
    return lastAxis;
}

static float knobTravel(int pin, int rawMin, int rawMax) {
    return constrain((readPotMedian(pin) - rawMin) / (float)(rawMax - rawMin), 0.0f, 1.0f);
}

// Re-pair gesture: paddles at opposite ends + both fire buttons, held 5 s (see
// RepairGesture.h). Works connected or not, so it reads the pots itself, and
// only while both buttons are down.
static void handleRepairGesture() {
    static uint32_t lastCheck = 0;
    if (millis() - lastCheck < 20) return;
    lastCheck = millis();

    bool fireA = digitalRead(PIN_FIRE_A) == LOW, fireB = digitalRead(PIN_FIRE_B) == LOW;
    float knobA = 0.5f, knobB = 0.5f;
    if (fireA && fireB) {
        knobA = knobTravel(PIN_POT_A, POT_RAW_MIN_A, POT_RAW_MAX_A);
        knobB = knobTravel(PIN_POT_B, POT_RAW_MIN_B, POT_RAW_MAX_B);
    }
    if (repairGesture.step(millis(), fireA, fireB, knobA, knobB)) {
        // Forget all bonds and restart; the board comes back up advertising
        // fresh, so Windows "Add device" can find it again.
        for (int i = 0; i < 6; i++) { digitalWrite(PIN_LED, !digitalRead(PIN_LED)); delay(80); }
        NimBLEDevice::deleteAllBonds();
        delay(100);
        ESP.restart();
    }
}

void setup() {
    pinMode(PIN_FIRE_A, INPUT_PULLUP);
    pinMode(PIN_FIRE_B, INPUT_PULLUP);
    pinMode(PIN_LED,    OUTPUT);
    digitalWrite(PIN_LED, LOW);

    analogReadResolution(12);
    analogSetPinAttenuation(PIN_POT_A, ADC_11db);   // ~full 0..3.3 V range
    analogSetPinAttenuation(PIN_POT_B, ADC_11db);
    smoothA = readPotMedian(PIN_POT_A);
    smoothB = readPotMedian(PIN_POT_B);
    lastAxisA = toAxis(smoothA, POT_RAW_MIN_A, POT_RAW_MAX_A);
    lastAxisB = toAxis(smoothB, POT_RAW_MIN_B, POT_RAW_MAX_B);

    cfg.setControllerType(CONTROLLER_TYPE_GAMEPAD);
    cfg.setAutoReport(false);                       // we batch axes+buttons per report
    // Windows shows games the maker and model number, not the Bluetooth name. Left alone,
    // it says "1.0.0".
    static char model[] = "Pong-Paddles-P12";
    cfg.setModelNumber(model);
    cfg.setButtonCount(2);
    cfg.setHatSwitchCount(0);
    // Enable only X and Y; disable the rest.
    cfg.setWhichAxes(true, true, false, false, false, false, false, false);
    cfg.setAxesMin(AXIS_MIN);
    cfg.setAxesMax(AXIS_MAX);
    // Don't send Windows an identity key (IRK) when pairing. NimBLE gives every board the same
    // one, and Windows refuses a second controller whose key it already has. The key is only for
    // boards that change their address, and this one doesn't. init() resets this setting, so it
    // runs here first; begin() then leaves it alone.
    NimBLEDevice::init("Pong-Paddles-P12");
    NimBLEDevice::setSecurityInitKey(BLE_SM_PAIR_KEY_DIST_ENC);
    bleGamepad.begin(&cfg);

    if (DEBUG_SERIAL) {
        Serial.begin(115200);
        delay(200);
        Serial.println("\n[Pong-Paddles-P12] debug: raw ADC stream");
    }
}

// Stream raw ADC + button/connection state over USB serial for bring-up.
static void debugStream() {
    if (!DEBUG_SERIAL) return;
    static uint32_t lastDbg = 0;
    if (millis() - lastDbg < DEBUG_MS) return;
    lastDbg = millis();
    int ra = readPotMedian(PIN_POT_A);
    int rb = readPotMedian(PIN_POT_B);
    Serial.printf("A raw=%4d  B raw=%4d  | fireA=%d fireB=%d  conn=%d\n",
                  ra, rb,
                  digitalRead(PIN_FIRE_A) == LOW,
                  digitalRead(PIN_FIRE_B) == LOW,
                  bleGamepad.isConnected());
}

void loop() {
    handleRepairGesture();
    debugStream();

    if (!bleGamepad.isConnected()) {
        // Slow blink while waiting for a connection / in pairing mode.
        digitalWrite(PIN_LED, (millis() / 400) & 1);
        delay(10);
        return;
    }
    digitalWrite(PIN_LED, HIGH);                     // solid when connected

    if (millis() - lastReport < REPORT_INTERVAL)
        return;
    lastReport = millis();

    smoothA += SMOOTH_ALPHA * (readPotMedian(PIN_POT_A) - smoothA);
    smoothB += SMOOTH_ALPHA * (readPotMedian(PIN_POT_B) - smoothB);

    bleGamepad.setX(applyDeadband(toAxis(smoothA, POT_RAW_MIN_A, POT_RAW_MAX_A), lastAxisA)); // P1
    bleGamepad.setY(applyDeadband(toAxis(smoothB, POT_RAW_MIN_B, POT_RAW_MAX_B), lastAxisB)); // P2

    if (digitalRead(PIN_FIRE_A) == LOW) bleGamepad.press(BUTTON_1); else bleGamepad.release(BUTTON_1);
    if (digitalRead(PIN_FIRE_B) == LOW) bleGamepad.press(BUTTON_2); else bleGamepad.release(BUTTON_2);

    bleGamepad.sendReport();
}
