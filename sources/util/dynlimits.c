#include "dynlimits.h"

#include <SDL3/SDL_assert.h>

bool ADMdynlimits_grow(dynlimits_t* dynlimits, size_t amount) {
	SDL_assert(dynlimits != NULL);

	// For readability
	size_t* const length = &dynlimits->length;
	size_t* const capacity = &dynlimits->capacity;

	// Capacity should never be less than length
	SDL_assert_always(*length <= *capacity);
	
	*length += amount;

	// If capacity is 0 then we simply make capacity the length and signal we need to realloc
	if (*capacity == 0) {
		*capacity = *length;
		return true;
	}

	// If length exceeds capacity we signal to realloc
	if (*length > *capacity) {
		*capacity *= 2;
		return true;
	}

	// Capacity and length passed checks, we won't signal to realloc
	return false;
}

bool dynlimits_shrink(dynlimits_t* dynlimits, size_t min_capacity, size_t amount) {
	SDL_assert(dynlimits != NULL);
	SDL_assert_always(min_capacity > 0);

	// For readability
	size_t* const length = &dynlimits->length;
	size_t* const capacity = &dynlimits->capacity;

	// Capacity should never be less than length
	SDL_assert_always(*length <= *capacity);

	// Check we can actually decrement the length the desired amount
	SDL_assert_always(((ptrdiff_t)length) - amount >= 0);

	*length -= amount;

	// If the capacity is more than the min and the length is now under half of it, then half it and signal realloc
	if (*capacity > min_capacity && *length < (*capacity / 2)) {
		*capacity /= 2;
		return true;
	}

	// Capacity and length passed checked, we won't signal to realloc
	return false;
}
