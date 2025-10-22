#pragma once

#include <SDL3/SDL_rect.h>

typedef enum tileid_t {
	TILEID_NONE,
	TILEID_STONE,
	TILEID_DIRT,
	TILEID_GRASS,
	TILEID_GLOWSTONE,
	TILEID_COUNT,
} tileid_t;

extern const char* TILE_DISPLAY_NAMES[TILEID_COUNT];
extern const uint8_t TILE_LIGHTLEVELS[TILEID_COUNT];
extern const SDL_Rect TILE_SPRITERECTS[TILEID_COUNT];
