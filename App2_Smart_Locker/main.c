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
    int band = 0; // 0: <20, 1: 20-24, 2: 24-28, 3: >=28
    bool item_inside = false;

    while (1) {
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

        // Item Detection Hysteresis: Present < 12 cm, Absent >= 15 cm
        if (dist_ok) {
            if (!item_inside && dist < 12.0) item_inside = true;
            else if (item_inside && dist >= 15.0) item_inside = false;
        }

        // Cooling Temperature Bands with Hysteresis
        if (band == 0 && temp >= 20.0) {
            band = 1;
        } else if (band == 1) {
            if (temp >= 24.0) band = 2;
            else if (temp < 19.5) band = 0; // 20.0 - 0.5
        } else if (band == 2) {
            if (temp >= 28.0) band = 3;
            else if (temp < 23.5) band = 1; // 24.0 - 0.5
        } else if (band == 3) {
            if (temp < 27.5) band = 2;     // 28.0 - 0.5
        }

        float lock_angle = 90.0; // 0 = Locked, 90 = Unlocked
        float fan_speed = 0.0;

        if (mode == MODE_AUTO) {
            if (item_inside) lock_angle = 0.0;
            else lock_angle = 90.0;

            if (band == 0) fan_speed = 0.0;
            else if (band == 1) fan_speed = 40.0;
            else if (band == 2) fan_speed = 70.0;
            else if (band == 3) fan_speed = 100.0;
        } else { // MANUAL Mode
            lock_angle = 0.0;
            fan_speed = 60.0;
        }

        // Interlock: Fan must be 0% while lock is 90° (unlocked)
        if (lock_angle >= 90.0) {
            fan_speed = 0.0;
        }

        PWM_setServoAngle(lock_angle);
        PWM_setFanSpeed(fan_speed);
    }
}
