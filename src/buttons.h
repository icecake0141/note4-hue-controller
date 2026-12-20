#pragma once
#include <stdbool.h>
#include <stdint.h>

enum { FRONT, UP, DOWN, KEY_COUNT };
enum { POLL_MS = 10, DEBOUNCE_MS = 40, LONG_MS = 800 };
typedef enum { PRESS, SHORT_PRESS, LONG_PRESS, RELEASE_LONG } action_t;

typedef struct {
    bool raw, held, armed, sent_long;
    int64_t changed, started;
} button_key_t;

typedef struct {
    button_key_t keys[KEY_COUNT];
    unsigned held;
} buttons_t;

typedef struct {
    unsigned key, held;
    action_t action;
    int64_t duration;
} event_t;

// Bit i set means pressed. The clock is monotonic, in milliseconds.
void buttons_init(buttons_t *b, unsigned mask, int64_t now);
unsigned buttons_scan(buttons_t *b, unsigned mask, int64_t now, event_t out[KEY_COUNT]);
