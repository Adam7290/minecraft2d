#pragma once

#include <SDL3/SDL_rect.h>
#include "world/pos.h"

typedef struct SDL_Renderer SDL_Renderer;

typedef struct view_t {
	tileposf_t pos;
	tileposf_t origin;
	float zoom;
} view_t;

// Transforms tileposf based on position and origin of view
// IGNORES ZOOM
SDL_FPoint view_transform(SDL_Renderer* renderer, const view_t* view, tileposf_t tileposf);
