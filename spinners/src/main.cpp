// ============================================================================
//  Two endless rotary encoders  ->  Bluetooth gamepad
//  Made for Pong Party Pack. In the game these are usually players 3 and 4.
//
//  Presents to Windows as a Bluetooth game controller named
//  "Pong-Encoders-P34":
//      X axis  = Player 3 knob        Y axis  = Player 4 knob
//      Button1 = Player 3 Action      Button2 = Player 4 Action   (microswitch)
//      Button3 = Player 3 Back        Button4 = Player 4 Back     (knob pressed in)
//
//  To pair again: hold BOTH KNOBS pressed in for ~3 s, then use Windows
//  "Add a device".
//
//  Each axis is the knob's angle, and it wraps: turning past the top comes
//  round to the bottom. One trip through the axis is COUNTS_PER_SWEEP steps.
//  The game's "Endless" axis mode follows the turning, wrap and all, so the
//  knob works like a mouse. Because the angle is sent (not "moved by 3"), a
//  Bluetooth report that gets lost costs nothing: the next one catches up.
// ============================================================================

#include <Arduino.h>
#include <BleGamepad.h>
#include <NimBLEDevice.h>
#include <driver/pcnt.h>

// ---- Pins (none are strapping, flash or input-only pins) --------------------
constexpr int PIN_LED = 2;                   // on-board LED: pairing/connection status

struct Knob {
    pcnt_unit_t unit;                        // the hardware pulse counter it uses
    int pinA, pinB;
    bool reverse;                            // true if clockwise would count down (as README.md wires them)
    int lastRaw;                             // the counter at the last read
    int angle;                               // 0 .. COUNTS_PER_SWEEP-1
};

Knob knobs[2] = {
    { PCNT_UNIT_0, 32, 33, true, 0, 0 },    // Player 3
    { PCNT_UNIT_1, 18, 19, true, 0, 0 },    // Player 4
};

struct Button {
    int pin;
    uint8_t hid;
    bool down;
    uint32_t changedAt;
};

Button buttons[4] = {
    { 25, BUTTON_1, false, 0 },              // Player 3 Action (microswitch)
    { 21, BUTTON_2, false, 0 },              // Player 4 Action (microswitch)
    { 26, BUTTON_3, false, 0 },              // Player 3 Back   (knob pressed in)
    { 22, BUTTON_4, false, 0 },              // Player 4 Back   (knob pressed in)
};
constexpr int BACK_P3 = 2, BACK_P4 = 3;      // indexes into buttons[]

// ---- Tuning ----------------------------------------------------------------
// The PEC11R-4020F-S0024 gives 24 pulses = 96 counts per turn, so a trip through
// the axis is 1 1/2 turns. How far that moves a paddle is up to the game, so tune the
// feel there (Move Scale in Pong Party Pack), not here.
constexpr int COUNTS_PER_TURN    = 96;
constexpr int COUNTS_PER_SWEEP   = COUNTS_PER_TURN * 3 / 2;

constexpr uint32_t DEBOUNCE_MS   = 10;       // a press counts at once, then chatter is ignored this long
constexpr uint32_t REPORT_MS     = 5;        // at most one report per this long (~200 Hz)
constexpr uint32_t REFRESH_MS    = 50;       // repeat the state this often even if nothing changed
constexpr uint32_t SYNC_HOLD_MS  = 3000;     // hold both knobs in this long to pair again

constexpr bool     DEBUG_SERIAL  = true;     // stream the state over USB at 115200
constexpr uint32_t DEBUG_MS      = 150;

constexpr int16_t AXIS_MIN = -32767;
constexpr int16_t AXIS_MAX =  32767;

// The counter goes back to 0 when it reaches either limit.
constexpr int16_t PCNT_LIMIT = 30000;

BleGamepad bleGamepad("Pong-Encoders-P34", "Hooovahh", 100);
BleGamepadConfiguration cfg;

// ---- Knobs -----------------------------------------------------------------

// The ESP32's pulse counter decodes the encoder in hardware, counting all four
// edges per pulse, so no turn is missed while Bluetooth is busy. A contact that
// bounces counts one up and one down again.
static void startKnob(Knob &k) {
    pcnt_config_t c = {};
    c.unit = k.unit;
    c.counter_h_lim = PCNT_LIMIT;
    c.counter_l_lim = -PCNT_LIMIT;
    c.lctrl_mode = PCNT_MODE_REVERSE;
    c.hctrl_mode = PCNT_MODE_KEEP;

    c.channel = PCNT_CHANNEL_0;              // edges of A, direction from B
    c.pulse_gpio_num = k.pinA;
    c.ctrl_gpio_num = k.pinB;
    c.pos_mode = PCNT_COUNT_DEC;
    c.neg_mode = PCNT_COUNT_INC;
    ESP_ERROR_CHECK(pcnt_unit_config(&c));

    c.channel = PCNT_CHANNEL_1;              // edges of B, direction from A
    c.pulse_gpio_num = k.pinB;
    c.ctrl_gpio_num = k.pinA;
    c.pos_mode = PCNT_COUNT_INC;
    c.neg_mode = PCNT_COUNT_DEC;
    ESP_ERROR_CHECK(pcnt_unit_config(&c));

    // The board's own weak pull-ups: enough to test a knob on the bench without
    // the resistors in README.md.
    pinMode(k.pinA, INPUT_PULLUP);
    pinMode(k.pinB, INPUT_PULLUP);

    pcnt_set_filter_value(k.unit, 1023);     // ignore glitches under ~12.8 us
    pcnt_filter_enable(k.unit);
    pcnt_counter_pause(k.unit);
    pcnt_counter_clear(k.unit);
    pcnt_counter_resume(k.unit);
}

static void readKnob(Knob &k) {
    int16_t raw = 0;
    pcnt_get_counter_value(k.unit, &raw);
    int moved = raw - k.lastRaw;
    k.lastRaw = raw;
    // It went back to 0 at a limit since the last read.
    if (moved >  PCNT_LIMIT / 2) moved -= PCNT_LIMIT;
    if (moved < -PCNT_LIMIT / 2) moved += PCNT_LIMIT;
    if (k.reverse) moved = -moved;
    k.angle = (k.angle + moved) % COUNTS_PER_SWEEP;
    if (k.angle < 0) k.angle += COUNTS_PER_SWEEP;
}

// COUNTS_PER_SWEEP equal steps round the axis: the step from the last angle back
// to the first is the same size as every other.
static int16_t toAxis(int angle) {
    return (int16_t)(AXIS_MIN + (int32_t)angle * (AXIS_MAX - AXIS_MIN) / COUNTS_PER_SWEEP);
}

// ---- Buttons ---------------------------------------------------------------

static void readButton(Button &b) {
    bool down = digitalRead(b.pin) == LOW;
    if (down != b.down && millis() - b.changedAt >= DEBOUNCE_MS) {
        b.down = down;
        b.changedAt = millis();
    }
}

static void handleSyncCombo() {
    static uint32_t heldSince = 0;
    if (!buttons[BACK_P3].down || !buttons[BACK_P4].down) {
        heldSince = 0;
    } else if (heldSince == 0) {
        heldSince = millis();
    } else if (millis() - heldSince >= SYNC_HOLD_MS) {
        // Forget every pairing and restart, so Windows "Add a device" finds it.
        for (int i = 0; i < 6; i++) { digitalWrite(PIN_LED, !digitalRead(PIN_LED)); delay(80); }
        NimBLEDevice::deleteAllBonds();
        delay(100);
        ESP.restart();
    }
}

// ---- Main ------------------------------------------------------------------

static void debugStream() {
    static uint32_t last = 0;
    if (!DEBUG_SERIAL || millis() - last < DEBUG_MS) return;
    last = millis();
    Serial.printf("P3 angle=%3d action=%d back=%d  |  P4 angle=%3d action=%d back=%d  |  conn=%d\n",
                  knobs[0].angle, buttons[0].down, buttons[2].down,
                  knobs[1].angle, buttons[1].down, buttons[3].down,
                  bleGamepad.isConnected());
}

void setup() {
    pinMode(PIN_LED, OUTPUT);
    digitalWrite(PIN_LED, LOW);
    for (auto &b : buttons) pinMode(b.pin, INPUT_PULLUP);
    for (auto &k : knobs) startKnob(k);

    if (DEBUG_SERIAL) {
        Serial.begin(115200);
        Serial.println("\n[Pong-Encoders-P34] starting");
    }

    cfg.setControllerType(CONTROLLER_TYPE_GAMEPAD);
    cfg.setAutoReport(false);
    // The paddle controller uses the library's product id (0xBBAB). Windows remembers
    // controllers by id, so this one needs its own.
    cfg.setPid(0xBBAC);
    // Windows shows games the maker and model number, not the Bluetooth name. Left alone,
    // it says "1.0.0".
    static char model[] = "Pong-Encoders-P34";
    cfg.setModelNumber(model);
    cfg.setButtonCount(4);
    cfg.setHatSwitchCount(0);
    cfg.setWhichAxes(true, true, false, false, false, false, false, false);
    cfg.setAxesMin(AXIS_MIN);
    cfg.setAxesMax(AXIS_MAX);
    // Don't send Windows an identity key (IRK) when pairing. NimBLE gives every board the same
    // one, and Windows refuses a second controller whose key it already has. The key is only for
    // boards that change their address, and this one doesn't. init() resets this setting, so it
    // runs here first; begin() then leaves it alone.
    NimBLEDevice::init("Pong-Encoders-P34");
    NimBLEDevice::setSecurityInitKey(BLE_SM_PAIR_KEY_DIST_ENC);
    bleGamepad.begin(&cfg);
}

void loop() {
    for (auto &k : knobs) readKnob(k);
    for (auto &b : buttons) readButton(b);
    handleSyncCombo();
    debugStream();

    if (!bleGamepad.isConnected()) {
        digitalWrite(PIN_LED, (millis() / 400) & 1);     // slow blink: waiting for a PC
        delay(2);
        return;
    }
    digitalWrite(PIN_LED, HIGH);                         // solid: connected

    // Send when something changed, and now and then anyway.
    static uint32_t lastSent = 0;
    static int sentAngle[2] = { -1, -1 };
    static uint8_t sentButtons = 0xFF;
    uint8_t held = 0;
    for (int i = 0; i < 4; i++) if (buttons[i].down) held |= 1 << i;
    bool changed = knobs[0].angle != sentAngle[0] || knobs[1].angle != sentAngle[1] || held != sentButtons;
    uint32_t since = millis() - lastSent;
    if (since >= REFRESH_MS || (changed && since >= REPORT_MS)) {
        lastSent = millis();
        bleGamepad.setX(toAxis(knobs[0].angle));
        bleGamepad.setY(toAxis(knobs[1].angle));
        for (const auto &b : buttons) {
            if (b.down) bleGamepad.press(b.hid); else bleGamepad.release(b.hid);
        }
        bleGamepad.sendReport();
        sentAngle[0] = knobs[0].angle;
        sentAngle[1] = knobs[1].angle;
        sentButtons = held;
    }
    delay(1);
}
