#include "chunk_renderer.h"
#include "util/glutil.h"
#include "world/pos.h"
#include "world/world.h"
#include "world/constants.h"
#include "util/spritebatch.h"
#include "util/hashmap.h"
#include "tile/settings.h"

#include <SDL3/SDL_assert.h>

static const uint8_t _ASSET_TILE_SPRITESHEET[] = {
#include "assets/tiles.png.inc"
};

void chunk_renderer_init(chunk_renderer_t* data) {
	data->tile_spritesheet = glutil_create_texture_png(sizeof(_ASSET_TILE_SPRITESHEET), _ASSET_TILE_SPRITESHEET, GL_NEAREST);
}

void chunk_renderer_destroy(chunk_renderer_t* data) {
	glDeleteTextures(1, &data->tile_spritesheet);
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

static void _render_chunk(const chunk_renderer_t* renderer, const chunk_t* chunk, spritebatch_t* sb, const mat_t* mat) {
	tilepos_t chunk_tilepos = chunkpos_to_tilepos(chunk->pos);

	spritebatch_begin(sb, &(spritebatch_params_t){
		.mat = *mat,
		.tex = renderer->tile_spritesheet,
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

void chunk_renderer_render(const chunk_renderer_t* renderer, const world_t* world, spritebatch_t* sb, const mat_t* mat) {
		for (hashmap_node_t* node = hashmap_iter_begin(&world->chunks.header); node != NULL; node = hashmap_iter_next(&world->chunks.header, node)) {
			chunk_t* chunk = (chunk_t*)node;
			_render_chunk(renderer, chunk, sb, mat);
		}
}
