#ifndef ULTRASONIC_H_
#define ULTRASONIC_H_
#include <stdbool.h>

void ULTRASONIC_init(void);
float ULTRASONIC_readDistance(bool *success);

#endif
