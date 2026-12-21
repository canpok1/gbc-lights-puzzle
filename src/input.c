#include <gb/gb.h>
#include "input.h"

#define REPEAT_DELAY 16
#define REPEAT_INTERVAL 6
#define DPAD (J_UP | J_DOWN | J_LEFT | J_RIGHT)

uint8_t input_held = 0;
static uint8_t repeat_timer = 0;

uint8_t input_update(void)
{
    uint8_t now = joypad();
    uint8_t pressed = now & (uint8_t)~input_held;
    if ((now & DPAD) == 0 || (pressed & DPAD) != 0) {
        repeat_timer = REPEAT_DELAY;
    } else if (--repeat_timer == 0) {
        repeat_timer = REPEAT_INTERVAL;
        pressed |= now & DPAD;
    }
    input_held = now;
    return pressed;
}

void input_reset(void)
{
    input_held = joypad();
    repeat_timer = REPEAT_DELAY;
}
