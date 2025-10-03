#pragma once

#include <SDL3/SDL_rect.h>
#include "world/pos.h"

typedef struct SDL_Renderer SDL_Renderer;

SDL_FPoint tilepos_to_fpoint(tilepos_t tilepos);
tilepos_t fpoint_to_tile_pos(SDL_FPoint point);

SDL_FRect tilefrect_to_frect(tilefrect_t tilefrect);
