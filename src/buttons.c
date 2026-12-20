#include "buttons.h"

void buttons_init(buttons_t *b, unsigned mask, int64_t now) {
    *b = (buttons_t){0};
    for (unsigned i = 0; i < KEY_COUNT; ++i) {
        b->keys[i].raw = (mask & (1u << i)) != 0;
        b->keys[i].changed = now;
    }
}

unsigned buttons_scan(buttons_t *b, unsigned mask, int64_t now, event_t out[KEY_COUNT]) {
    unsigned count = 0;
    for (unsigned i = 0; i < KEY_COUNT; ++i) {
        button_key_t *k = &b->keys[i];
        bool pressed = (mask & (1u << i)) != 0;
        if (pressed != k->raw) {
            k->raw = pressed;
            k->changed = now;
        }
        bool stable = now - k->changed >= DEBOUNCE_MS;
        if (!k->armed) {
            // Ignore a key held during reset until its first stable release.
            if (!pressed && stable) k->armed = true;
            continue;
        }
        event_t e = {.key = i};
        if (stable && pressed != k->held) {
            k->held = pressed;
            if (pressed) {
                k->started = k->changed;
                k->sent_long = false;
                b->held |= 1u << i;
                e.action = PRESS;
            } else {
                b->held &= ~(1u << i);
                e.duration = k->changed - k->started;
                // A scan may land exactly on release at the threshold.
                e.action = k->sent_long ? RELEASE_LONG :
                           (e.duration >= LONG_MS ? LONG_PRESS : SHORT_PRESS);
            }
        } else if (pressed && k->held && !k->sent_long && now - k->started >= LONG_MS) {
            k->sent_long = true;
            e.action = LONG_PRESS;
            e.duration = now - k->started;
        } else {
            continue;
        }
        out[count++] = e;
    }
    // All transitions within a scan share one final mask, independent of order.
    for (unsigned i = 0; i < count; ++i) out[i].held = b->held;
    return count;
}
