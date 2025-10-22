#pragma once

#include <stdint.h>
#include "util/hashmap.h"
#include "tile.h"
#include "pos.h"
#include "constants.h"
#include "player.h"

typedef struct mat_t mat_t;
typedef struct spritebatch_t spritebatch_t;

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

typedef struct world_t {
	struct { // Hashmap: KEYS: being (hashmap_hash_t)pos_t, VALUES: chunk_t
		hashmap_t header;
		chunk_t nodes[32];
	} chunks;

	struct {
		unsigned int player,
					 tiles;
	} oglobjs;

	player_t* player;
} world_t;

bool world_init(world_t** world);
bool world_deinit(world_t** world);
void world_update(world_t* world, const gametime_t* time);
void world_render(world_t* world, spritebatch_t* sb, const mat_t* proj);
chunk_t* world_load_chunk(world_t* world, chunkpos_t chunkpos);
void world_unload_chunk(world_t* world, chunk_t* chunk);
bool world_try_get_tile(const world_t* world, tileposf_t pos, bool fg, tileid_t* out);
bool world_is_solid_tile(const world_t* world, tileposf_t pos);
