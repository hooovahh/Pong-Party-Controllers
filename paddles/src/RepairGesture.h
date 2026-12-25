// The re-pair gesture: both paddles turned to OPPOSITE ends (one all the way
// clockwise, the other all the way counter-clockwise, either way round) with
// both fire buttons held, for 5 s. Unlikely to happen by accident in a game.
//
// Plain logic with no Arduino calls, so it can be tested on a PC.
#pragma once
#include <stdint.h>

struct RepairGesture {
    static constexpr uint32_t HOLD_MS  = 5000;   // how long it must be held
    static constexpr uint32_t GLITCH_MS = 250;   // a noisy pot may read wrong this long
    static constexpr float    END_ZONE = 0.10f;  // this close to an end counts as the end

    bool     armed   = false;   // the buttons have been let go since power-up or a restart
    bool     holding = false;
    uint32_t since = 0, lastGood = 0;

    // knobA, knobB: 0..1 across each paddle's travel. True once, when it's been held long enough.
    bool step(uint32_t now, bool fireA, bool fireB, float knobA, float knobB) {
        if (!(fireA && fireB)) {                 // a button let go: start over
            armed = true;
            holding = false;
            return false;
        }
        bool opposite = (knobA <= END_ZONE && knobB >= 1 - END_ZONE)
                     || (knobB <= END_ZONE && knobA >= 1 - END_ZONE);
        if (opposite) {
            if (!holding) { holding = true; since = now; }
            lastGood = now;
        } else if (holding && now - lastGood > GLITCH_MS) {
            holding = false;                     // a paddle really was turned away
        }
        if (!armed || !holding || !opposite || now - since < HOLD_MS)
            return false;
        armed = holding = false;
        return true;
    }
};
