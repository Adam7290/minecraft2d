#include "misc.h"

float util_lerp(float a, float b, float t) {
	return a + t * (b - a);
}
