#ifndef DHT22_H_
#define DHT22_H_
#include <stdbool.h>

void DHT22_init(void);
float DHT22_readTemperature(bool *success);

#endif
