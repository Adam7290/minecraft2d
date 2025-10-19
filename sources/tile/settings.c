#include "settings.h"
#include "world/constants.h"

#include <SDL3/SDL_rect.h>

const char* TILE_DISPLAY_NAMES[TILEID_COUNT] = {
	[TILEID_NONE]		= "Air",
	[TILEID_STONE]		= "Stone",
	[TILEID_DIRT]		= "Dirt",
	[TILEID_GRASS]		= "Grass",
	[TILEID_GLOWSTONE]	= "Glowstone",
};

const uint8_t TILE_LIGHTLEVELS[TILEID_COUNT] = {
	[TILEID_GLOWSTONE] = LIGHTING_MAX_LEVEL, 
};

const SDL_Rect TILE_SPRITERECTS[TILEID_COUNT] = {
	[TILEID_STONE]		= { 0, 0, 16, 16 },
	[TILEID_DIRT]		= { 16, 0, 16, 16 },
	[TILEID_GRASS]		= { 32, 0, 16, 16 },
	[TILEID_GLOWSTONE]	= { 48, 0, 16, 16},
};
