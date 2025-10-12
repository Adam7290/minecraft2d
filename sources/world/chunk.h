#pragma once

#include "constants.h"
#include "pos.h"
#include "tile/tileid.h"
#include "util/hashmap.h"

typedef struct SDL_Renderer SDL_Renderer;
typedef struct SDL_Texture SDL_Texture;
typedef struct view_t view_t;

typedef struct chunk_t {
	hashmap_node_t node_header;
	chunkpos_t pos;
	tileid_t fg_tiles[CHUNK_SIZE_SQ];
	tileid_t bg_tiles[CHUNK_SIZE_SQ];
	uint8_t light_levels[CHUNK_SIZE_SQ];
	struct {
		bool dirty_lighting : 1;
	} flags;
} chunk_t;

void chunk_render(SDL_Renderer* renderer, SDL_Texture* tile_textures[TILEID_COUNT], const view_t* view, const chunk_t* chunk);
