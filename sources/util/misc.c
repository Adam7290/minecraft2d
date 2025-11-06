#include "misc.h"
#include <SDL3/SDL_stdinc.h>
#include <stdlib.h>

float util_lerp(float a, float b, float t) {
	return a + t * (b - a);
}

float util_fuzzylerp(float a, float b, float t, float epsilon) {
	float result = util_lerp(a, b, t);
	if (SDL_fabsf(result - b) < epsilon) { result = b; }
	return result;
}

float util_deg2rad(float deg) {
	return deg * 0.017453292519943295;
}

float util_rad2deg(float rad) {
	return rad * 57.29577951308232;
}

void* util_malloc_zeros(size_t size) {
	void* ptr = malloc(size);
	memset(ptr, 0, size);
	return ptr;
}
