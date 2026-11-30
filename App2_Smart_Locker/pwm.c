#include "pwm.h"
#include <avr/io.h>

#define FAN_ENA_PIN     PD6  // OC0A -> L298 ENA (Speed Control via Timer0 PWM)
#define FAN_IN1_PIN     PD4  // Direction Pin 1 -> L298 IN1
#define FAN_IN2_PIN     PD5  // Direction Pin 2 -> L298 IN2
#define SERVO_PIN       PB1  // OC1A -> Servo Signal (50 Hz via Timer1 PWM)

void PWM_init(void) {
    // 1. Setup L298 H-Bridge Pins as Outputs
    DDRD |= (1 << FAN_ENA_PIN) | (1 << FAN_IN1_PIN) | (1 << FAN_IN2_PIN);

    // Forward Direction: IN1 = 1, IN2 = 0
    PORTD |= (1 << FAN_IN1_PIN);
    PORTD &= ~(1 << FAN_IN2_PIN);

    // Timer0: Fast PWM on PD6 (OC0A), Prescaler 64 (~976.5 Hz)
    TCCR0A = (1 << WGM00) | (1 << WGM01) | (1 << COM0A1);
    TCCR0B = (1 << CS01) | (1 << CS00);
    OCR0A = 0; // Motor initially OFF

    // 2. Setup Servo PWM: Timer1 Mode 14 (Fast PWM, TOP = ICR1), Prescaler 8 -> 50 Hz (20 ms period)
    DDRB |= (1 << SERVO_PIN);
    TCCR1A = (1 << COM1A1) | (1 << WGM11);
    TCCR1B = (1 << WGM13) | (1 << WGM12) | (1 << CS11);
    ICR1 = 39999;
    OCR1A = 2000; // 0 degrees = 1.0 ms
}

void PWM_setFanSpeed(float percent) {
    if (percent < 0.0) percent = 0.0;
    if (percent > 100.0) percent = 100.0;
    OCR0A = (uint8_t)((percent * 255.0) / 100.0);
}

void PWM_setServoAngle(float angle) {
    if (angle < 0.0) angle = 0.0;
    if (angle > 90.0) angle = 90.0; // Limited to 0-90 degrees
    // 0 deg = 1.0 ms (2000 ticks), 90 deg = 1.5 ms (3000 ticks)
    OCR1A = (uint16_t)(2000 + (angle / 90.0) * 1000.0);
}
