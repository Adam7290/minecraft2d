#pragma once
#include <stddef.h>

float util_lerp(float a, float b, float t);
float util_fuzzylerp(float a, float b, float t, float epsilon);
float util_deg2rad(float deg);
float util_rad2deg(float rad);
void* util_malloc_zeros(size_t size);
