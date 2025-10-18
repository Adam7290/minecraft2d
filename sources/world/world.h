#pragma once

#include <stdint.h>
#include "tile/tileid.h"
#include "util/hashmap.h"
#include "pos.h"
#include "constants.h"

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
} world_t;

chunk_t* world_load_chunk(world_t* world, chunkpos_t chunkpos);
void world_unload_chunk(world_t* world, chunk_t* chunk);
bool world_try_get_tile(const world_t* world, tileposf_t pos, bool fg, tileid_t* out);
bool world_is_solid_tile(const world_t* world, tileposf_t pos);
