#include "main.h"
#include "chunk_renderer.h"
#include "world/pos.h"
#include "world/world.h"
#include "world/constants.h"

#include <SDL3/SDL_render.h>
#include <SDL3/SDL_assert.h>

static void render_tile(SDL_Renderer* renderer, SDL_Texture* tile_textures[TILEID_COUNT], const view_t* view, tilepos_t pos, tileid_t tile, float light_level, bool bg) {
	SDL_Texture* texture = tile_textures[tile];
	if (texture == NULL) { return; }

	if (bg == true) {
		light_level *= 0.75;
	}

	SDL_SetTextureColorModFloat(texture, light_level, light_level, light_level);
	
	SDL_FPoint transformed = view_transform(renderer, view, tilepos_to_tileposf(pos));
	SDL_RenderTexture(renderer, texture, NULL, &(SDL_FRect){
		transformed.x, transformed.y,
		1, -1	
	});
}

void render_chunk(SDL_Renderer* renderer, SDL_Texture* tile_textures[TILEID_COUNT], const view_t* view, const chunk_t* chunk) {
	tilepos_t chunk_tilepos = chunkpos_to_tilepos(chunk->pos);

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
			render_tile(renderer, tile_textures, view, pos, bg_tile, light_level, true);
		}
		render_tile(renderer, tile_textures, view, pos, fg_tile, light_level, false);
	}}

	/*
	SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
	SDL_RenderRect(renderer, &(SDL_FRect){ 
		chunk_tilepos.x - camera_pos.x, chunk_tilepos.y - camera_pos.y,
		CHUNK_SIZE, CHUNK_SIZE	
	});
	*/
}
