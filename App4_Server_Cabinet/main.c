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
    int band = 0; // 0: <26, 1: 26-30, 2: >=30
    bool cabinet_door_open = false;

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

        // Cabinet Door Hysteresis: Closed < 15 cm, Open >= 20 cm
        if (dist_ok) {
            if (cabinet_door_open && dist < 15.0) cabinet_door_open = false;
            else if (!cabinet_door_open && dist >= 20.0) cabinet_door_open = true;
        }

        // Temperature Bands with Hysteresis
        if (band == 0 && temp >= 26.0) {
            band = 1;
        } else if (band == 1) {
            if (temp >= 30.0) band = 2;
            else if (temp < 25.5) band = 0; // 26.0 - 0.5
        } else if (band == 2) {
            if (temp < 29.5) band = 1;     // 30.0 - 0.5
        }

        float fan_speed = 20.0;
        float louver_angle = 30.0;

        if (mode == MODE_AUTO) {
            if (band == 0)      { fan_speed = 20.0;  louver_angle = 30.0; }
            else if (band == 1) { fan_speed = 50.0;  louver_angle = 60.0; }
            else if (band == 2) { fan_speed = 100.0; louver_angle = 90.0; }
        } else { // MANUAL Mode
            fan_speed = 60.0;
            louver_angle = 45.0;
        }

        // Interlock: Door open stops fan (0%), but louver continues to follow temperature
        if (cabinet_door_open) {
            fan_speed = 0.0;
        }

        PWM_setServoAngle(louver_angle);
        PWM_setFanSpeed(fan_speed);
    }
}
