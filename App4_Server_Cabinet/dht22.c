#include "dht22.h"
#include <avr/io.h>
#include <util/delay.h>

#define DHT_PIN     PC2
#define LED_PIN     PD3

static float last_valid_temp = 25.0;
static float temp_history[4] = {25.0, 25.0, 25.0, 25.0};
static int history_idx = 0;

void DHT22_init(void) {
    DDRD |= (1 << LED_PIN);   // Output
    PORTD &= ~(1 << LED_PIN); // LED initially OFF
}

static bool single_dht_read(float *temp) {
    uint8_t data[5] = {0};

    // Start signal
    DDRC |= (1 << DHT_PIN);
    PORTC &= ~(1 << DHT_PIN);
    _delay_ms(2);
    PORTC |= (1 << DHT_PIN);
    _delay_us(30);
    DDRC &= ~(1 << DHT_PIN);

    uint16_t timeout = 0;
    while (PINC & (1 << DHT_PIN)) if (++timeout > 200) return false;
    timeout = 0;
    while (!(PINC & (1 << DHT_PIN))) if (++timeout > 200) return false;
    timeout = 0;
    while (PINC & (1 << DHT_PIN)) if (++timeout > 200) return false;

    // Read 40 data bits
    for (int i = 0; i < 40; i++) {
        timeout = 0;
        while (!(PINC & (1 << DHT_PIN))) if (++timeout > 200) return false;
        _delay_us(35);
        if (PINC & (1 << DHT_PIN)) {
            data[i / 8] |= (1 << (7 - (i % 8)));
        }
        timeout = 0;
        while (PINC & (1 << DHT_PIN)) if (++timeout > 200) return false;
    }

    // Checksum verification
    if ((uint8_t)(data[0] + data[1] + data[2] + data[3]) != data[4]) return false;

    int16_t raw = ((data[2] & 0x7F) << 8) | data[3];
    if (data[2] & 0x80) raw = -raw;

    float t = raw * 0.1;
    if (t < -40.0 || t > 80.0) return false;

    *temp = t;
    return true;
}

float DHT22_readTemperature(bool *success) {
    float raw;
    if (!single_dht_read(&raw)) {
        *success = false;
        PORTD |= (1 << LED_PIN); // Turn LED ON for invalid read
        return last_valid_temp;   // Hold last valid value
    }

    *success = true;
    PORTD &= ~(1 << LED_PIN); // LED OFF

    // 4-value moving average
    temp_history[history_idx] = raw;
    history_idx = (history_idx + 1) % 4;

    float sum = 0.0;
    for (int i = 0; i < 4; i++) sum += temp_history[i];
    float avg = sum / 4.0;

    last_valid_temp = avg + 1.5; // Calibration offset: filtered + 1.5 C
    return last_valid_temp;
}
