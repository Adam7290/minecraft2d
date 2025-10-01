#include "main.h"
#include "chunk_renderer.h"
#include "world/world.h"
#include "world/constants.h"

#include <SDL3/SDL_render.h>
#include <SDL3/SDL_assert.h>

#define TILE_SIZE_IN_POINTS 32 
#define CHUNK_SIZE_IN_POINTS (TILE_SIZE_IN_POINTS * CHUNK_SIZE)

SDL_FPoint tilepos_to_fpoint(tilepos_t pos) {
	return (SDL_FPoint){
		pos.x * TILE_SIZE_IN_POINTS,
		pos.y * TILE_SIZE_IN_POINTS,
	};
}

tilepos_t fpoint_to_tile_pos(SDL_FPoint point) {
	return (pos_t){
		(uint32_t)(point.x / TILE_SIZE_IN_POINTS),
		(uint32_t)(point.y / TILE_SIZE_IN_POINTS),
	};
}

tilepos_t chunkpos_to_tilepos(chunkpos_t pos) {
	return pos_mul(pos, (pos_t){ CHUNK_SIZE, CHUNK_SIZE });
}

void render_chunk(SDL_Renderer* renderer, SDL_Texture* tile_textures[TILEID_COUNT], SDL_FPoint camera_pos, const chunk_t* chunk) {
	// We do not load semi loaded chunks
	if (chunk->flags.semi_loaded == true) {
		return;
	}

	tilepos_t chunk_tilepos = chunkpos_to_tilepos(chunk->pos);
	SDL_FPoint chunk_fpoint = tilepos_to_fpoint(chunk_tilepos);

	for (int x = 0; x < CHUNK_SIZE; x++) {
	for (int y = 0; y < CHUNK_SIZE; y++) {
		int index = x + y * CHUNK_SIZE;

		tileid_t id = chunk->tiles[index];
		SDL_assert_paranoid(id < TILEID_COUNT);

		SDL_assert_paranoid(chunk->light_levels[index] <= LIGHTING_MAX_LEVEL);
		float light_level = (float)chunk->light_levels[index] / LIGHTING_MAX_LEVEL;

		SDL_Texture* texture = tile_textures[id];
		if (texture == NULL) { continue; }

		SDL_SetTextureColorModFloat(texture, light_level, light_level, light_level);
		
		tilepos_t pos = pos_add(chunk_tilepos, (localtilepos_t){ x, y });
		SDL_FPoint point = tilepos_to_fpoint(pos);
		SDL_RenderTexture(renderer, texture, NULL, &(SDL_FRect){
			point.x - camera_pos.x, point.y - camera_pos.y,
			TILE_SIZE_IN_POINTS, TILE_SIZE_IN_POINTS
		});
	}}

	/*
	SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
	SDL_RenderRect(renderer, &(SDL_FRect){ 
		chunk_fpoint.x - camera_pos.x, chunk_fpoint.y - camera_pos.y,
		CHUNK_SIZE_IN_POINTS, CHUNK_SIZE_IN_POINTS
	});
	*/
}
