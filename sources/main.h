#pragma once

#include <stdint.h>
#include "tile/tileid.h"
#include "util/gametime.h"

typedef struct SDL_Window SDL_Window;
typedef struct SDL_Renderer SDL_Renderer;
typedef struct SDL_Texture SDL_Texture;
typedef struct world_t world_t;

typedef struct game_t {
	SDL_Window* window;
	SDL_Renderer* renderer;

	SDL_Texture* tile_textures[TILEID_COUNT];

	gametime_t time;

	// Nullable
	world_t* world;
} game_t;
