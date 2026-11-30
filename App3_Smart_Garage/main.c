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
    int band = 0; // 0: <30, 1: 30-35, 2: >=35
    bool car_present = false;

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

        // Vehicle Distance Hysteresis: Open < 30 cm, Close >= 35 cm
        if (dist_ok) {
            if (!car_present && dist < 30.0) car_present = true;
            else if (car_present && dist >= 35.0) car_present = false;
        }

        // Exhaust Fan Bands with Hysteresis
        if (band == 0 && temp >= 30.0) {
            band = 1;
        } else if (band == 1) {
            if (temp >= 35.0) band = 2;
            else if (temp < 29.5) band = 0; // 30.0 - 0.5
        } else if (band == 2) {
            if (temp < 34.5) band = 1;     // 35.0 - 0.5
        }

        float door_angle = 0.0;
        float fan_speed = 0.0;

        if (mode == MODE_AUTO) {
            if (car_present) door_angle = 90.0; // Open door
            else door_angle = 0.0;              // Close door

            if (band == 0) fan_speed = 0.0;
            else if (band == 1) fan_speed = 50.0;
            else if (band == 2) fan_speed = 100.0;
        } else { // MANUAL Mode
            door_angle = 0.0;
            fan_speed = 60.0;
        }

        // Interlock: Fan 0% while door is open (angle > 0°)
        if (door_angle > 0.0) {
            fan_speed = 0.0;
        }

        PWM_setServoAngle(door_angle);
        PWM_setFanSpeed(fan_speed);
    }
}
