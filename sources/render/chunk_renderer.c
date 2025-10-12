#include "chunk_renderer.h"
#include "world/pos.h"
#include "world/world.h"
#include "world/constants.h"
#include "util/spritebatch.h"
#include "tile/settings.h"

#include <SDL3/SDL_assert.h>

static void render_tile(tileid_t tile, spritebatch_t* sb, tilepos_t pos, float light_level, bool bg) {
	SDL_Rect tile_uv = TILE_SPRITERECTS[tile];

	if (tile_uv.w == 0) {
		return;
	}

	if (bg == true) {
		light_level *= 0.75;
	}
	
	spritebatch_add(sb, &(sprite_t){
		.pos = &(SDL_FPoint){ pos.x * 16, pos.y * 16 },
		.size = &(SDL_FPoint){ 16, 16 },
		.src = &tile_uv,
		.color = &(SDL_FColor){ light_level, light_level, light_level, 1 },
	});
}

void render_chunk(const chunk_t* chunk, spritebatch_t* sb, GLuint tile_spritesheet, const mat_t* mat) {
	tilepos_t chunk_tilepos = chunkpos_to_tilepos(chunk->pos);

	spritebatch_begin(sb, &(spritebatch_params_t){
		.mat = *mat,
		.tex = tile_spritesheet,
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
			render_tile(bg_tile, sb, pos, light_level, true);
		}
		render_tile(fg_tile, sb, pos, light_level, false);
	}}
	spritebatch_end(sb);
}
