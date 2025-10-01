#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

// Similar concept to C++'s std::vector, but this does not handle memory, it only handles the length and capacity aspect of it.
// This makes it very versitile and extremely portable.
typedef struct dynlimits_t { size_t length, capacity; } dynlimits_t;

// Grow limits, add amount to length, and increase capacity if needed
bool dynlimits_grow(dynlimits_t* dynlimits, size_t amount);
// Shrink limits, subtract amount to length, and decrease capacity if needed
bool dynlimits_shrink(dynlimits_t* dynlimits, size_t min_capacity, size_t amount);
