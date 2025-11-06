#include "chunkmap.h"
#include "pos.h"
#include "direction.h"
#include "lighting.h"
#include "util/gametime.h"
#include "worldgen/basic.h"

#include <SDL3/SDL_assert.h>
#include <SDL3/SDL_keyboard.h>
#include <stdlib.h>

void chunkmap_init(chunkmap_t* chunkmap) {
	SDL_assert_always(chunkmap != NULL);
	hashmap_init(&chunkmap->header, sizeof(chunk_t), sizeof(chunkmap->nodes), chunkmap->nodes);
}

void chunkmap_destroy(chunkmap_t* chunkmap) {
	SDL_assert_always(chunkmap != NULL);
	hashmap_destroy(&chunkmap->header);
}

void chunkmap_update(chunkmap_t* chunkmap, const gametime_t* time) {
	SDL_assert_always(chunkmap != NULL);
	SDL_assert_always(time != NULL);

	lighting_calculate_dirty(chunkmap);
}

chunk_t* chunkmap_load_chunk(chunkmap_t* chunkmap, chunkpos_t chunkpos) {
	hashmap_hash_t chunkpos_hash = pos_to_hash(chunkpos);

	{ // Check if chunk is already loaded and if so return
		chunk_t* loaded_chunk = (chunk_t*)hashmap_get(&chunkmap->header, chunkpos_hash);
		if (loaded_chunk != NULL) {
			// Already loaded
			return loaded_chunk;
		}
	}

	chunk_t* chunk = (chunk_t*)hashmap_insert(&chunkmap->header, chunkpos_hash); 
	chunk->pos = chunkpos;
	chunk->flags.dirty_lighting = true;
	SDL_assert_always(chunk != NULL);

	tilepos_t chunk_tilepos = chunkpos_to_tilepos(chunkpos);

	for (int x = 0; x < CHUNK_SIZE; x++) {
	for (int y = 0; y < CHUNK_SIZE; y++) {
		tilepos_t tilepos = pos_add(chunk_tilepos, (localtilepos_t){ x, y });
		int i = x + y * CHUNK_SIZE;
		worldgen_result_t gen = worldgen_basic(tilepos);

		chunk->fg_tiles[i] = gen.fg;
		chunk->bg_tiles[i] = gen.bg;
		chunk->light_levels[i] = 0;
	}}

	chunk_t* neighbours[DIRECTION_COUNT];
	for (direction_t dir = 0; dir < DIRECTION_COUNT; dir++) {
		neighbours[dir] = (chunk_t*)hashmap_get(&chunkmap->header, pos_to_hash(pos_add(chunk->pos, DIRECTIONS[dir])));
	}
	lighting_calculate(chunkmap, chunk, neighbours);

	return chunk;
}

void chunkmap_unload_chunk(chunkmap_t* chunkmap, chunk_t* chunk) {
	SDL_assert_always(hashmap_remove(&chunkmap->header, pos_to_hash(chunk->pos)) == true);
}

bool chunkmap_try_get_tile(const chunkmap_t* chunkmap, tileposf_t pos, bool fg, tileid_t* out) {
	chunkpos_t chunkpos = tileposf_to_chunkpos(pos);
	chunk_t* chunk = (chunk_t*)hashmap_get(&chunkmap->header, pos_to_hash(chunkpos));
	if (chunk == NULL) {
		return false;
	}

	localtilepos_t localpos = tilepos_to_localtilepos(tileposf_to_tilepos(pos));
	if (fg == true) {
		*out = chunk->fg_tiles[localpos.x + localpos.y * CHUNK_SIZE];
	} else {
		*out = chunk->bg_tiles[localpos.x + localpos.y * CHUNK_SIZE];
	}

	return true;
}

bool chunkmap_is_solid_tile(const chunkmap_t* chunkmap, tileposf_t pos) {
	tileid_t tile;
	if (chunkmap_try_get_tile(chunkmap, pos, true, &tile) == false) {
		return true;
	}
	if (tile != TILEID_NONE) {
		return true;
	}
	return false;
}
