#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_video.h>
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
#include "util/gametime.h"
#include "world/constants.h"
#include "world/world.h"
#include "world/lighting.h"
#include "world/pos.h"
#include "render/chunk_renderer.h"

const uint8_t ASSET_STONE[] = {
#include "assets/stone.png.asset"
};

const uint8_t ASSET_DIRT[] = {
#include "assets/dirt.png.asset"
};

const uint8_t ASSET_GRASS[] = {
#include "assets/grass.png.asset"
};

const uint8_t ASSET_GLOWSTONE[] = {
#include "assets/glowstone.png.asset"
};

SDL_Texture* util_texture_load_mem(SDL_Renderer* renderer, size_t length, const void* ptr) {
	SDL_IOStream* stream = SDL_IOFromConstMem(ptr, length);
	SDL_Texture* tex = IMG_LoadTexture_IO(renderer, stream, true);
	SDL_assert_always(tex != NULL);
	return tex;
}

void chunkloader_update(world_t* world, chunkpos_t player_chunkpos, int load_dist) {
	// Load chunks
	for (int relx = -load_dist; relx <= load_dist; relx++) {
	for (int rely = -load_dist; rely <= load_dist; rely++) {
		chunkpos_t relchunk = pos_add(player_chunkpos, (chunkpos_t){ relx, rely });
		world_load_chunk(world, relchunk);
	}}

	// Unload chunks
	for (hashmap_node_t* node = hashmap_iter_begin(&world->chunks.header); node != NULL; node = hashmap_iter_next(&world->chunks.header, node)) {
		chunk_t* chunk = (chunk_t*)node;
		chunkpos_t rel = pos_sub(chunk->pos, player_chunkpos);
		if (SDL_abs(rel.x) > load_dist || SDL_abs(rel.y) > load_dist) {
			world_unload_chunk(world, chunk);
		}
	}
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
		_[TILEID_GLOWSTONE] = util_texture_load_mem(game.renderer, sizeof(ASSET_GLOWSTONE), ASSET_GLOWSTONE);
	}

	game.world = malloc(sizeof(world_t));
	memset(game.world, 0, sizeof(world_t));

	hashmap_init(&game.world->chunks.header, sizeof(chunk_t), sizeof(game.world->chunks.nodes), game.world->chunks.nodes);

	view_t view = { (tileposf_t){ 0, 0 }, (tileposf_t){ 0.5, 0.5 }, 1.f };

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
					view.pos.y += 1;
					break;

				case SDLK_S:
				case SDLK_DOWN:
					view.pos.y -= 1;
					break;
				case SDLK_A:
				case SDLK_LEFT:
					view.pos.x -= 1;
					break;

				case SDLK_D:
				case SDLK_RIGHT:
					view.pos.x += 1;
					break;

				case SDLK_EQUALS: // Unshifted plus
					view.zoom = SDL_max(0, view.zoom - 0.1f);
					break;

				case SDLK_MINUS:
					view.zoom += 0.1f;
					break;

				case SDLK_G:
					printf("CHUNKS:\n");
					for (hashmap_node_t* node = hashmap_iter_begin(&game.world->chunks.header); node != NULL; node = hashmap_iter_next(&game.world->chunks.header, node)) {
						chunk_t* chunk = (chunk_t*)node;
						printf("(%i, %i)\n", chunk->pos.x, chunk->pos.y);
					}
					break;
				}
			}
		}

		chunkpos_t player_chunkpos = tilepos_to_chunkpos(tileposf_to_tilepos(view.pos));
		gametime_update(&game.time);	
		chunkloader_update(game.world, player_chunkpos, 2);
		lighting_calculate_dirty(game.world);

		SDL_SetRenderDrawColor(game.renderer, 103, 225, 255, 255);
		SDL_SetRenderScale(game.renderer, view.zoom, -view.zoom);
		SDL_SetRenderLogicalPresentation(game.renderer, CHUNK_SIZE, CHUNK_SIZE, SDL_LOGICAL_PRESENTATION_OVERSCAN);
		SDL_RenderClear(game.renderer);

		world_t* world = game.world;
		for (hashmap_node_t* node = hashmap_iter_begin(&world->chunks.header); node != NULL; node = hashmap_iter_next(&world->chunks.header, node)) {
			chunk_t* chunk = (chunk_t*)node;
			render_chunk(game.renderer, game.tile_textures, &view, chunk);
		}

		SDL_SetRenderViewport(game.renderer, NULL);
		SDL_SetRenderLogicalPresentation(game.renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
		SDL_SetRenderDrawColor(game.renderer, 255, 255, 255, 255);
		SDL_SetRenderScale(game.renderer, 2, 2);
		SDL_RenderDebugTextFormat(game.renderer, 0, 0, 
			"FPS: %i\n"
			"Delta Time: %lf\n"	
			"Player Pos: (%i, %i)\n"
			"Chunk Pos: (%i, %i)\n"
			,
			(int)(1.0 / game.time.delta),
			game.time.delta,
			(int)view.pos.x, (int)view.pos.y,
			player_chunkpos.x, player_chunkpos.y
		);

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
