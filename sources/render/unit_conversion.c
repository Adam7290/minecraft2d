#include "unit_conversion.h"
#include "world/constants.h"

SDL_FPoint tilepos_to_fpoint(tilepos_t pos) {
	return (SDL_FPoint){
		pos.x * TILE_SIZE_IN_POINTS,
		pos.y * -TILE_SIZE_IN_POINTS,
	};
}

tilepos_t fpoint_to_tile_pos(SDL_FPoint point) {
	return (pos_t){
		(uint32_t)(point.x / TILE_SIZE_IN_POINTS),
		(uint32_t)(point.y / -TILE_SIZE_IN_POINTS),
	};
}

