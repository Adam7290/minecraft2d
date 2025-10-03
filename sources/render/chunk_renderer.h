#pragma once

#include <SDL3/SDL_rect.h>
#include "tile/tileid.h"
#include "world/pos.h"

typedef struct SDL_Renderer SDL_Renderer;
typedef struct SDL_Texture SDL_Texture;
typedef struct chunk_t chunk_t;

SDL_FPoint tilepos_to_fpoint(tilepos_t pos);
tilepos_t fpoint_to_tile_pos(SDL_FPoint point);
tilepos_t chunkpos_to_tilepos(chunkpos_t pos);
void render_chunk(SDL_Renderer* renderer, SDL_Texture* tile_textures[TILEID_COUNT], SDL_FPoint camera_pos, const chunk_t* chunk);
