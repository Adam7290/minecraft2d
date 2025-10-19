#include "misc.h"

float util_lerp(float a, float b, float t) {
	return a + t * (b - a);
}

float util_deg2rad(float deg) {
	return deg * 0.017453292519943295;
}

float util_rad2deg(float rad) {
	return rad * 57.29577951308232;
}
