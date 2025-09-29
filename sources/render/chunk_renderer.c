#include "main.h"
#include "chunk_renderer.h"
#include "world/chunk.h"

#include <SDL3/SDL_render.h>

#define TILE_SIZE_IN_POINTS 32 
#define CHUNK_SIZE_IN_POINTS (TILE_SIZE_IN_POINTS * CHUNK_SIZE)

SDL_FPoint tilepos_to_fpoint(tilepos_t pos) {
	return (SDL_FPoint){
		pos.x * TILE_SIZE_IN_POINTS,
		pos.y * TILE_SIZE_IN_POINTS * -1,
	};
}

tilepos_t fpoint_to_tile_pos(SDL_FPoint point) {
	return (pos_t){
		(uint32_t)(point.x / TILE_SIZE_IN_POINTS),
		(uint32_t)(point.y / TILE_SIZE_IN_POINTS * -1),
	};
}

tilepos_t chunkpos_to_tilepos(chunkpos_t pos) {
	return pos_mul(pos, (pos_t){ CHUNK_SIZE, CHUNK_SIZE });
}

void render_chunk(SDL_Renderer* renderer, SDL_Texture* tile_textures[TILEID_COUNT], SDL_FPoint camera_pos, const chunk_t* chunk) {
	SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

	tilepos_t chunk_tilepos = chunkpos_to_tilepos(chunk->pos);

	for (int x = 0; x < CHUNK_SIZE; x++) {
	for (int y = 0; y < CHUNK_SIZE; y++) {
		tileid_t id = chunk->tiles[x + y * CHUNK_SIZE];
		SDL_Texture* texture = tile_textures[id];
		if (texture == NULL) { continue; }
		
		tilepos_t pos = pos_add(chunk_tilepos, (tilepos_t){ x, y });
		SDL_FPoint point = tilepos_to_fpoint(pos);
		SDL_RenderTexture(renderer, texture, NULL, &(SDL_FRect){
			point.x - camera_pos.x, point.y - camera_pos.y,
			TILE_SIZE_IN_POINTS, TILE_SIZE_IN_POINTS
		});
	}}
}
