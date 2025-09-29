#include <SDL3/SDL_rect.h>
#include <stdlib.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_assert.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_render.h>
#include <SDL3_image/SDL_image.h>
#include <stdio.h>

#include "main.h"
#include "tile/tileid.h"
#include "util/hashmap.h"
#include "world/chunk.h"
#include "render/chunk_renderer.h"
#include "worldgen/worldgen.h"

const uint8_t ASSET_STONE[] = {
#include "assets/stone.png.asset"
};

const uint8_t ASSET_DIRT[] = {
#include "assets/dirt.png.asset"
};

const uint8_t ASSET_GRASS[] = {
#include "assets/grass.png.asset"
};

SDL_Texture* util_texture_load_mem(SDL_Renderer* renderer, size_t length, const void* ptr) {
	SDL_IOStream* stream = SDL_IOFromConstMem(ptr, length);
	SDL_Texture* tex = IMG_LoadTexture_IO(renderer, stream, true);
	SDL_assert_always(tex != NULL);
	return tex;
}

int main(int argc, const char** argv) {
	game_t game = {0};

	SDL_assert_always(SDL_Init(SDL_INIT_VIDEO) == true); 

	SDL_assert_always(SDL_CreateWindowAndRenderer("Minecraft 2D", 1280, 720, SDL_WINDOW_RESIZABLE, &game.window, &game.renderer) == true);
	SDL_assert_always(game.window != NULL);
	SDL_assert_always(game.renderer != NULL);

	{	SDL_Texture** _ = game.tile_textures;
		_[TILEID_STONE] = util_texture_load_mem(game.renderer, sizeof(ASSET_STONE), ASSET_STONE);
		_[TILEID_DIRT] = util_texture_load_mem(game.renderer, sizeof(ASSET_DIRT), ASSET_DIRT);
		_[TILEID_GRASS] = util_texture_load_mem(game.renderer, sizeof(ASSET_GRASS), ASSET_GRASS);
	}

	game.world = malloc(sizeof(world_t));
	memset(game.world, 0, sizeof(world_t));

	hashmap_init(&game.world->chunks.header, sizeof(chunk_t), sizeof(game.world->chunks.nodes), game.world->chunks.nodes);

	for (int x = -16; x < 16; x++) {
	for (int y = -16; y < 16; y++) {
		chunkpos_t chunkpos = { x, y };
		chunk_t* chunk = (chunk_t*)hashmap_insert(&game.world->chunks.header, pos_to_hash(chunkpos));	
		SDL_assert_always(chunk != NULL);
		chunk->pos = chunkpos;

		tilepos_t chunk_tilepos = chunkpos_to_tilepos(chunkpos);
		for (int tile_x = 0; tile_x < CHUNK_SIZE; tile_x++) {
		for (int tile_y = 0; tile_y < CHUNK_SIZE; tile_y++) {
			tilepos_t tilepos = pos_add(chunk_tilepos, (pos_t){ tile_x, tile_y });
			tileid_t id = worldgen_basic(tilepos);
			chunk->tiles[tile_x + tile_y * CHUNK_SIZE] = id;
		}}
	}}

	tilepos_t player_pos = {0};

	bool should_close = false;
	SDL_Event e;
	while (should_close == false) {
		while (SDL_PollEvent(&e) == true) {
			switch (e.type) {
			case SDL_EVENT_QUIT:
				should_close = true;
			case SDL_EVENT_KEY_DOWN:
				switch (e.key.key) {
				case SDLK_ESCAPE:
				case SDLK_Q:
					should_close = true;
					break;

				case SDLK_W:
				case SDLK_UP:
					player_pos.y += 1;
					break;

				case SDLK_S:
				case SDLK_DOWN:
					player_pos.y -= 1;
					break;

				case SDLK_A:
				case SDLK_LEFT:
					player_pos.x -= 1;
					break;

				case SDLK_D:
				case SDLK_RIGHT:
					player_pos.x += 1;
					break;
				}
			}
		}

		SDL_SetRenderDrawColor(game.renderer, 103, 225, 255, 255);
		SDL_RenderClear(game.renderer);

		world_t* world = game.world;
		SDL_FPoint camera_point = tilepos_to_fpoint(player_pos);
		for (hashmap_node_t* node = hashmap_iter_begin(&world->chunks.header); node != NULL; node = hashmap_iter_next(&world->chunks.header, node)) {
			chunk_t* chunk = (chunk_t*)node;
			render_chunk(game.renderer, game.tile_textures, camera_point, chunk);
		}

		SDL_SetRenderViewport(game.renderer, NULL);
		SDL_SetRenderDrawColor(game.renderer, 255, 255, 255, 255);
		SDL_RenderDebugTextFormat(game.renderer, 0, 0, "Player Pos: (%i, %i)", player_pos.x, player_pos.y);

		SDL_RenderPresent(game.renderer);
	}

	if (game.world != NULL) {
		hashmap_destroy(&game.world->chunks.header);
		free(game.world);
	}

	for (int i = 0; i < TILEID_COUNT; i++) {
		if (game.tile_textures[i] != NULL) {
			SDL_DestroyTexture(game.tile_textures[i]);
		}
	}
	SDL_DestroyRenderer(game.renderer);
	SDL_DestroyWindow(game.window);
	SDL_Quit();
	return 0;
}
