#pragma once

#include "tile/tileid.h"
#include "world/pos.h"
#include "view.h"

typedef struct SDL_Renderer SDL_Renderer;
typedef struct SDL_Texture SDL_Texture;
typedef struct chunk_t chunk_t;

void render_chunk(SDL_Renderer* renderer, SDL_Texture* tile_textures[TILEID_COUNT], const view_t* view, const chunk_t* chunk);
