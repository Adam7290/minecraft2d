#pragma once
#include <stddef.h>

// Passed the array length and array as two arguments.
// Used to avoid mismatch between array length and actual length
#define UTIL_CONSTARR(T, ...) \
	sizeof((const T[])__VA_ARGS__) / sizeof(T), \
	(const T[])__VA_ARGS__

float util_lerp(float a, float b, float t);
float util_fuzzylerp(float a, float b, float t, float epsilon);
float util_deg2rad(float deg);
float util_rad2deg(float rad);
void* util_malloc_zeros(size_t size);
