#include "ultrasonic.h"
#include <avr/io.h>
#include <util/delay.h>

#define TRIG_PIN    PC0
#define ECHO_PIN    PC1

static float last_valid_distance = 30.0;

void ULTRASONIC_init(void) {
    DDRC |= (1 << TRIG_PIN);   // Output
    DDRC &= ~(1 << ECHO_PIN);  // Input
    PORTC &= ~(1 << TRIG_PIN);
}

static bool single_echo_read(float *dist) {
    PORTC &= ~(1 << TRIG_PIN);
    _delay_us(2);
    PORTC |= (1 << TRIG_PIN);
    _delay_us(10); // 10 us trigger pulse
    PORTC &= ~(1 << TRIG_PIN);

    uint32_t t = 0;
    while (!(PINC & (1 << ECHO_PIN))) {
        if (++t > 30000) return false;
        _delay_us(1);
    }

    uint32_t width = 0;
    while (PINC & (1 << ECHO_PIN)) {
        if (++width > 30000) return false; // 30 ms timeout = INVALID
        _delay_us(1);
    }

    *dist = (float)width / 58.0;
    return true;
}

float ULTRASONIC_readDistance(bool *success) {
    float samples[5];
    int count = 0;

    for (int i = 0; i < 5; i++) {
        float val;
        if (single_echo_read(&val)) {
            samples[count++] = val;
        }
        _delay_ms(10);
    }

    if (count < 3) {
        *success = false;
        return last_valid_distance; // Hold last valid
    }

    *success = true;
    // 5-sample median sort
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            if (samples[j] > samples[j + 1]) {
                float tmp = samples[j];
                samples[j] = samples[j + 1];
                samples[j + 1] = tmp;
            }
        }
    }

    float median = samples[count / 2];
    last_valid_distance = median - 1.5; // Calibration offset: raw - 1.5 cm
    return last_valid_distance;
}
