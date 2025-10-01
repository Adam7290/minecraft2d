#pragma once
#include <stdint.h>

typedef struct gametime_t {
	double last, now, delta;
} gametime_t;

void gametime_update(gametime_t* gametime);
