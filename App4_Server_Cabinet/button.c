#include "button.h"
#include <avr/io.h>
#include <util/delay.h>

#define BUTTON_PIN  PD2

void BUTTON_init(void) {
    DDRD &= ~(1 << BUTTON_PIN); // Input
    PORTD |= (1 << BUTTON_PIN); // Internal Pull-up enabled
}

bool BUTTON_isPressed(void) {
    // Active-LOW (0 when pressed)
    if (!(PIND & (1 << BUTTON_PIN))) {
        _delay_ms(20); // 20 ms stable debounce time
        if (!(PIND & (1 << BUTTON_PIN))) {
            while (!(PIND & (1 << BUTTON_PIN))); // Wait until release
            return true;
        }
    }
    return false;
}
