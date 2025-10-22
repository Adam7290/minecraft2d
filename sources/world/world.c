#include "world.h"
#include "pos.h"
#include "direction.h"
#include "lighting.h"
#include "worldgen/basic.h"
#include "chunkloader.h"
#include "util/mat.h"
#include "util/spritebatch.h"
#include "util/glutil.h"
#include "assets.h"

#include <SDL3/SDL_assert.h>
#include <SDL3/SDL_keyboard.h>
#include <stdlib.h>

bool world_init(world_t** worldptr) {
	SDL_assert_always(worldptr != NULL);
	SDL_assert_always(*worldptr == NULL);

	
	// Malloc memory
	*worldptr = malloc(sizeof(world_t));
	world_t* world = *worldptr;

	memset(world, 0, sizeof(world_t));

	// Load OpenGL objects
	world->oglobjs.tiles = glutil_create_texture_png(ASSET_TILES_PNG_SIZE, ASSET_TILES_PNG, GL_NEAREST);
	world->oglobjs.player = glutil_create_texture_png(ASSET_PLAYER_PNG_SIZE, ASSET_PLAYER_PNG, GL_NEAREST);

	// Init chunks hashmap
	hashmap_init(&world->chunks.header, sizeof(chunk_t), sizeof(world->chunks.nodes), world->chunks.nodes);

	// Load player
	world->player = malloc(sizeof(player_t));
	*world->player = (player_t){
		.pos = { 0, 5 },
		.hitbox_size = { 0.5, 2 },
		.origin = { 0.5, 0 },
		.walkspeed = 6,
		.jumppower = 25, 
	};

	return true;
}

bool world_deinit(world_t** worldptr) {
	SDL_assert_always(worldptr != NULL);
	SDL_assert_always(*worldptr != NULL);

	world_t* world = *worldptr;

	// Free OpenGL objects
	glDeleteTextures(2, (GLuint[]){
		world->oglobjs.player,
		world->oglobjs.tiles,
	});
	
	// Free mallocs 
	free(world->player);
	free(world);
	*worldptr = NULL;	

	return true;
}

void world_update(world_t* world, const gametime_t* time) {
	SDL_assert_always(world != NULL);
	SDL_assert_always(time != NULL);

	inputframe_t inputframe; inputframe_get(&inputframe, SDL_GetKeyboardState(NULL));
	player_update(world->player, world, time, &inputframe);

	chunkloader_update(world, tilepos_to_chunkpos((tilepos_t){ world->player->pos.x, world->player->pos.y }), 2);
	lighting_calculate_dirty(world);
}

static void _render_tile(tileid_t tile, spritebatch_t* sb, tilepos_t pos, float light_level, bool bg) {
	SDL_Rect tile_uv = TILE_SPRITERECTS[tile];

	// If the src rect has no area than it wasn't defined in the array, so we skip rendering this tile
	if (tile_uv.w == 0) {
		return;
	}

	if (bg == true) {
		light_level *= 0.75;
	}
	
	spritebatch_add(sb, &(sprite_t){
		.pos = &(SDL_FPoint){ pos.x, pos.y },
		.size = &(SDL_FPoint){ 1, 1 },
		.src = &tile_uv,
		.color = &(SDL_FColor){ light_level, light_level, light_level, 1.0 },
	});
}

static void _render_chunk(const world_t* world, const chunk_t* chunk, spritebatch_t* sb, const mat_t* mat) {
	tilepos_t chunk_tilepos = chunkpos_to_tilepos(chunk->pos);

	spritebatch_begin(sb, &(spritebatch_params_t){
		.mat = *mat,
		.tex = world->oglobjs.tiles,
	});
	for (int x = 0; x < CHUNK_SIZE; x++) {
	for (int y = 0; y < CHUNK_SIZE; y++) {
		int index = x + y * CHUNK_SIZE;

		tileid_t fg_tile = chunk->fg_tiles[index];
		SDL_assert_paranoid(fg_tile < TILEID_COUNT);
		tileid_t bg_tile = chunk->bg_tiles[index];
		SDL_assert_paranoid(bg_tile < TILEID_COUNT);

		SDL_assert_paranoid(chunk->light_levels[index] <= LIGHTING_MAX_LEVEL);
		float light_level = (float)chunk->light_levels[index] / LIGHTING_MAX_LEVEL;
		tilepos_t pos = pos_add(chunk_tilepos, (localtilepos_t){ x, y });

		if (fg_tile == TILEID_NONE) {
			_render_tile(bg_tile, sb, pos, light_level, true);
		}
		_render_tile(fg_tile, sb, pos, light_level, false);
	}}
	spritebatch_end(sb);
}

void world_render(world_t* world, spritebatch_t* sb, const mat_t* proj) {
	SDL_assert_always(world != NULL);
	SDL_assert_always(sb != NULL);
	SDL_assert_always(proj != NULL);

	mat_t view = MAT_IDENTITY; {
		tileposf_t pos = { 0, 0 };
		if (world->player != NULL) {
			pos = world->player->pos;
		}
		mat_trans(&view, -pos.x - 0.5, -pos.y - 0.5);
	}
	mat_t mat; {
		mat = view;
		mat_mul(&mat, proj);
	}

	// Render chunks
	for (hashmap_node_t* node = hashmap_iter_begin(&world->chunks.header); node != NULL; node = hashmap_iter_next(&world->chunks.header, node)) {
		chunk_t* chunk = (chunk_t*)node;
		_render_chunk(world, chunk, sb, &mat);
	}

	// Render player
	if (world->player != NULL) {
		player_render(world->player, sb, world->oglobjs.player, &mat);
	}
}

chunk_t* world_load_chunk(world_t* world, chunkpos_t chunkpos) {
	hashmap_hash_t chunkpos_hash = pos_to_hash(chunkpos);

	{ // Check if chunk is already loaded and if so return
		chunk_t* loaded_chunk = (chunk_t*)hashmap_get(&world->chunks.header, chunkpos_hash);
		if (loaded_chunk != NULL) {
			// Already loaded
			return loaded_chunk;
		}
	}

	chunk_t* chunk = (chunk_t*)hashmap_insert(&world->chunks.header, chunkpos_hash); 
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
		neighbours[dir] = (chunk_t*)hashmap_get(&world->chunks.header, pos_to_hash(pos_add(chunk->pos, DIRECTIONS[dir])));
	}
	lighting_calculate(world, chunk, neighbours);

	return chunk;
}

void world_unload_chunk(world_t* world, chunk_t* chunk) {
	SDL_assert_always(hashmap_remove(&world->chunks.header, pos_to_hash(chunk->pos)) == true);
}

bool world_try_get_tile(const world_t* world, tileposf_t pos, bool fg, tileid_t* out) {
	chunkpos_t chunkpos = tileposf_to_chunkpos(pos);
	chunk_t* chunk = (chunk_t*)hashmap_get(&world->chunks.header, pos_to_hash(chunkpos));
	if (chunk == NULL) {
		return false;
	}

	localtilepos_t localpos = tilepos_to_localtilepos(tileposf_to_tilepos(pos), chunkpos);
	if (fg == true) {
		*out = chunk->fg_tiles[localpos.x + localpos.y * CHUNK_SIZE];
	} else {
		*out = chunk->bg_tiles[localpos.x + localpos.y * CHUNK_SIZE];
	}

	return true;
}

bool world_is_solid_tile(const world_t* world, tileposf_t pos) {
	tileid_t tile;
	if (world_try_get_tile(world, pos, true, &tile) == false) {
		return true;
	}
	if (tile != TILEID_NONE) {
		return true;
	}
	return false;
}
