#ifndef PWM_H_
#define PWM_H_

void PWM_init(void);
void PWM_setFanSpeed(float percent);
void PWM_setServoAngle(float angle);

#endif
