#pragma once
#include <stdint.h>
//getters
uint16_t counter_get_contador();
//setters
void counter_set_contador(uint16_t value);

//task
void counter_task(void *arg);