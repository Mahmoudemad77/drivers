#define F_CPU 16000000UL
#include <util/delay.h>
#include "pwm.h"
#include "button.h"
#include "ultrasonic.h"
#include "dht22.h"

#define MODE_AUTO   0
#define MODE_MANUAL 1

int main(void) {
    PWM_init();
    BUTTON_init();
    ULTRASONIC_init();
    DHT22_init();

    int mode = MODE_AUTO;
    int band = 0; // 0: <28, 1: 28-30, 2: 30-33, 3: >=33

    while (1) {
        // Continuous button check for 2 seconds (100 * 20ms)
        for (int i = 0; i < 100; i++) {
            if (BUTTON_isPressed()) {
                if (mode == MODE_AUTO) mode = MODE_MANUAL;
                else mode = MODE_AUTO;
            }
            _delay_ms(20);
        }

        bool temp_ok = false;
        bool dist_ok = false;
        float temp = DHT22_readTemperature(&temp_ok);
        float dist = ULTRASONIC_readDistance(&dist_ok);

        // Hysteresis Band Logic (0.5 C below boundary for downward)
        if (band == 0 && temp >= 28.0) {
            band = 1;
        } else if (band == 1) {
            if (temp >= 30.0) band = 2;
            else if (temp < 27.5) band = 0;
        } else if (band == 2) {
            if (temp >= 33.0) band = 3;
            else if (temp < 29.5) band = 1;
        } else if (band == 3) {
            if (temp < 32.5) band = 2;
        }

        float fan_speed = 0.0;
        float window_angle = 0.0;

        if (mode == MODE_AUTO) {
            if (band == 0)      { fan_speed = 0.0;  window_angle = 0.0;  }
            else if (band == 1) { fan_speed = 30.0; window_angle = 30.0; }
            else if (band == 2) { fan_speed = 60.0; window_angle = 60.0; }
            else if (band == 3) { fan_speed = 90.0; window_angle = 90.0; }
        } else { // MANUAL Mode
            fan_speed = 60.0;
            window_angle = 45.0;
        }

        // Safety Interlock: Clearance < 15 cm -> Fan 0%, Window 0°
        if (dist < 15.0) {
            fan_speed = 0.0;
            window_angle = 0.0;
        }

        PWM_setFanSpeed(fan_speed);
        PWM_setServoAngle(window_angle);
    }
}
