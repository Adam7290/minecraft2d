#pragma once

#include <stdint.h>
#include "util/hashmap.h"
#include "tile.h"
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

typedef struct chunkmap_t { // Hashmap: KEYS: being (hashmap_hash_t)pos_t, VALUES: chunk_t
	hashmap_t header;
	chunk_t nodes[32];
} chunkmap_t;

void chunkmap_init(chunkmap_t* chunkmap);
void chunkmap_destroy(chunkmap_t* chunkmap);
chunk_t* chunkmap_load_chunk(chunkmap_t* chunkmap, chunkpos_t chunkpos);
void chunkmap_unload_chunk(chunkmap_t* chunkmap, chunk_t* chunk);
bool chunkmap_try_get_tile(const chunkmap_t* chunkmap, tileposf_t pos, bool fg, tileid_t* out);
bool chunkmap_is_solid_tile(const chunkmap_t* chunkmap, tileposf_t pos);
