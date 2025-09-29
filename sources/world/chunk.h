#pragma once

#include <stdint.h>
#include "tile/tileid.h"
#include "util/hashmap.h"
#include "pos.h"

#define CHUNK_SIZE 16
#define CHUNK_SIZE_SQ CHUNK_SIZE * CHUNK_SIZE

typedef struct chunk_t {
	hashmap_node_t node_header;
	chunkpos_t pos;
	tileid_t tiles[CHUNK_SIZE_SQ];
} chunk_t;

typedef struct world_t {
	struct { // Hashmap: KEYS: being (hashmap_hash_t)pos_t, VALUES: chunk_t
		hashmap_t header;
		chunk_t nodes[32];
	} chunks;
} world_t;

hashmap_hash_t pos_to_hash(pos_t pos);
