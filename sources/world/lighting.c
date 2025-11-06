#include "lighting.h"
#include "chunkmap.h"
#include "constants.h"
#include "pos.h"
#include "tile.h"

#include <SDL3/SDL_assert.h>
#include <SDL3/SDL_stdinc.h>

static void _lighting_floodfill(chunkmap_t* chunkmap, chunk_t* chunk, chunk_t* neighbours[DIRECTION_COUNT], localtilepos_t pos, uint8_t level) {
	SDL_assert_paranoid(chunk != NULL);
	SDL_assert_paranoid(level <= LIGHTING_MAX_LEVEL);
	SDL_assert_paranoid(pos.x > 0 && pos.x < CHUNK_SIZE);
	SDL_assert_paranoid(pos.y > 0 && pos.y < CHUNK_SIZE);

	if (level == 0) {
		return;
	}

	uint8_t prev_level = chunk->light_levels[pos.x + pos.y * CHUNK_SIZE];
	if (level > prev_level) {
		uint8_t next;
		if (chunk->fg_tiles[pos.x + pos.y * CHUNK_SIZE] == TILEID_NONE) {
			next = SDL_max(0, level - LIGHTING_DAMP_NOFG);
		} else {
			next = SDL_max(0, level - LIGHTING_DAMP_FG);
		}

		chunk->light_levels[pos.x + pos.y * CHUNK_SIZE] = level;
		if (pos.x > 0) {
			_lighting_floodfill(chunkmap, chunk, neighbours, (localtilepos_t){ pos.x-1, pos.y }, next);
		} else {
			if (neighbours[DIRECTION_LEFT] != NULL) {
				neighbours[DIRECTION_LEFT]->flags.dirty_lighting = true;
			}
		}
		if (pos.x < CHUNK_SIZE-1) {
			_lighting_floodfill(chunkmap, chunk, neighbours, (localtilepos_t){ pos.x+1, pos.y }, next);
		} else {
			if (neighbours[DIRECTION_RIGHT] != NULL) {
				neighbours[DIRECTION_RIGHT]->flags.dirty_lighting = true;
			}
		}
		if (pos.y > 0) {
			_lighting_floodfill(chunkmap, chunk, neighbours, (localtilepos_t){ pos.x, pos.y-1 }, next);
		} else {
			if (neighbours[DIRECTION_DOWN] != NULL) {
				neighbours[DIRECTION_DOWN]->flags.dirty_lighting = true;
			}
		}
		if (pos.y < CHUNK_SIZE-1) {
			_lighting_floodfill(chunkmap, chunk, neighbours, (localtilepos_t){ pos.x, pos.y+1 }, next);
		} else {
			if (neighbours[DIRECTION_UP] != NULL) {
				neighbours[DIRECTION_UP]->flags.dirty_lighting = true;
			}
		}
	}
}

void lighting_calculate(chunkmap_t* chunkmap, chunk_t* chunk, chunk_t* neighbours[DIRECTION_COUNT]) {
	SDL_assert_paranoid(chunkmap != NULL);
	SDL_assert_paranoid(chunk != NULL);

	memset(chunk->light_levels, 0, sizeof(chunk->light_levels));

	for (int x = 0; x < CHUNK_SIZE; x++) {
	for (int y = 0; y < CHUNK_SIZE; y++) {
		int i = x + y * CHUNK_SIZE;
		tileid_t fg_tileid = chunk->fg_tiles[i];
		tileid_t bg_tileid = chunk->bg_tiles[i];

		uint8_t level = 0;
		if (fg_tileid == TILEID_NONE && bg_tileid == TILEID_NONE) {
			level = LIGHTING_MAX_LEVEL;
		} else {
			if (fg_tileid != TILEID_NONE) {
				level = TILE_LIGHTLEVELS[fg_tileid];
			} else if (bg_tileid != TILEID_NONE) {
				level = TILE_LIGHTLEVELS[bg_tileid];
			}
		}

		if (level > 0) {
			_lighting_floodfill(chunkmap, chunk, neighbours, (localtilepos_t){ x, y }, level);
		}
	}}
}

void lighting_calculate_dirty(chunkmap_t* chunkmap) {
	SDL_assert_paranoid(chunkmap != NULL);

	for (hashmap_node_t* node = hashmap_iter_begin(&chunkmap->header); node != NULL; node = hashmap_iter_next(&chunkmap->header, node)) {
		chunk_t* chunk = (chunk_t*)node;
		if (chunk->flags.dirty_lighting == true) {
			chunk_t* neighbours[DIRECTION_COUNT];
			for (direction_t dir = 0; dir < DIRECTION_COUNT; dir++) {
				hashmap_hash_t hash = pos_to_hash(pos_add(chunk->pos, DIRECTIONS[dir])); 
				neighbours[dir] = (chunk_t*)hashmap_get(&chunkmap->header, hash);
			}
			for (int i = 0; i < CHUNK_SIZE; i++) {
				if (neighbours[DIRECTION_DOWN] != NULL) {
					localtilepos_t this_localpos = { i, 0 };
					localtilepos_t neighbour_localpos = { i, CHUNK_SIZE-1 };
					_lighting_floodfill(chunkmap, chunk, neighbours, this_localpos, SDL_max(0, neighbours[DIRECTION_DOWN]->light_levels[neighbour_localpos.x + neighbour_localpos.y * CHUNK_SIZE] - 1));
				}
				if (neighbours[DIRECTION_UP] != NULL) {
					localtilepos_t this_localpos = { i, CHUNK_SIZE-1 };
					localtilepos_t neighbour_localpos = { i, 0 };
					_lighting_floodfill(chunkmap, chunk, neighbours, this_localpos, SDL_max(0, neighbours[DIRECTION_UP]->light_levels[neighbour_localpos.x + neighbour_localpos.y * CHUNK_SIZE] - 1));
				}
				if (neighbours[DIRECTION_LEFT] != NULL) {
					localtilepos_t this_localpos = { 0, i };
					localtilepos_t neighbour_localpos = { CHUNK_SIZE-1, i };
					_lighting_floodfill(chunkmap, chunk, neighbours, this_localpos, SDL_max(0, neighbours[DIRECTION_LEFT]->light_levels[neighbour_localpos.x + neighbour_localpos.y * CHUNK_SIZE] - 1));
				}
				if (neighbours[DIRECTION_RIGHT] != NULL) {
					localtilepos_t this_localpos = { CHUNK_SIZE-1, i };
					localtilepos_t neighbour_localpos = { 0, i };
					_lighting_floodfill(chunkmap, chunk, neighbours, this_localpos, SDL_max(0, neighbours[DIRECTION_RIGHT]->light_levels[neighbour_localpos.x + neighbour_localpos.y * CHUNK_SIZE] - 1));
				}
			}
		}
	}
}

/*
void lighting_calculate_borders(chunkmap_t* chunkmap, chunk_t* chunk) {
	for (int i = 0; i < CHUNK_SIZE; i++) {
		_lighting_floodfill(chunkmap, chunk, (localtilepos_t){i, 0}, chunk->border_light_levels[DIRECTION_DOWN][i]);
		_lighting_floodfill(chunkmap, chunk, (localtilepos_t){i, CHUNK_SIZE}, chunk->border_light_levels[DIRECTION_UP][i]);
		_lighting_floodfill(chunkmap, chunk, (localtilepos_t){0, i}, chunk->border_light_levels[DIRECTION_LEFT][i]);
		_lighting_floodfill(chunkmap, chunk, (localtilepos_t){CHUNK_SIZE, i}, chunk->border_light_levels[DIRECTION_RIGHT][i]);
	}
}
*/
