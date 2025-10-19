#pragma once

#include "tileid.h"
#include <stdint.h>
#include <SDL3/SDL_rect.h>

extern const char* TILE_DISPLAY_NAMES[TILEID_COUNT];
extern const uint8_t TILE_LIGHTLEVELS[TILEID_COUNT];
extern const SDL_Rect TILE_SPRITERECTS[TILEID_COUNT];
