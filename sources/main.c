#include <SDL3/SDL.h>
#include <SDL3/SDL_assert.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_render.h>
#include <SDL3_image/SDL_image.h>

const uint8_t ASSET_STONE[] = {
#include "assets/stone.png.asset"
};

const uint8_t ASSET_DIRT[] = {
#include "assets/dirt.png.asset"
};

const uint8_t ASSET_GRASS[] = {
#include "assets/grass.png.asset"
};

#define TILE_SIZE 32 
#define CHUNK_SIZE 16
#define CHUNK_SIZE_SQ CHUNK_SIZE * CHUNK_SIZE

typedef enum tileid_t {
	TILEID_NONE,
	TILEID_STONE,
	TILEID_DIRT,
	TILEID_GRASS,
	TILEID_COUNT,
} tileid_t;

typedef struct chunk_t {
	struct { int x, y; } pos;
	tileid_t tiles[CHUNK_SIZE_SQ];
} chunk_t;

typedef struct renderer_chunk_t {
	SDL_Renderer* renderer;
	SDL_Texture* textures[TILEID_COUNT];
} renderer_chunk_t;

void chunk_render(renderer_chunk_t* renderer, const chunk_t* chunk) {
	for (int x = 0; x < CHUNK_SIZE; x++) {
	for (int y = 0; y < CHUNK_SIZE; y++) {
		tileid_t id = chunk->tiles[x + y * CHUNK_SIZE];
		SDL_Texture* texture = renderer->textures[id];
		if (texture != NULL) {
			SDL_RenderTexture(renderer->renderer, texture, NULL, &(SDL_FRect){
				x * TILE_SIZE, y * TILE_SIZE,
				TILE_SIZE, TILE_SIZE
			});
		}
	}}
}

SDL_Texture* util_texture_load_mem(SDL_Renderer* renderer, size_t length, const void* ptr) {
	SDL_IOStream* stream = SDL_IOFromConstMem(ptr, length);
	SDL_Texture* tex = IMG_LoadTexture_IO(renderer, stream, true);
	SDL_assert_always(tex != NULL);
	return tex;
}

int main(int argc, const char** argv) {
	SDL_assert_always(SDL_Init(SDL_INIT_VIDEO) == true); 

	SDL_Window* window = NULL;
	SDL_Renderer* renderer = NULL;
	SDL_assert_always(SDL_CreateWindowAndRenderer("Minecraft 2D", 1280, 720, SDL_WINDOW_RESIZABLE, &window, &renderer) == true);
	SDL_assert_always(window != NULL);
	SDL_assert_always(renderer != NULL);

	renderer_chunk_t renderer_chunk = {
		.renderer = renderer,
		.textures = {
			[TILEID_STONE] = util_texture_load_mem(renderer, sizeof(ASSET_STONE), ASSET_STONE),
			[TILEID_DIRT] = util_texture_load_mem(renderer, sizeof(ASSET_DIRT), ASSET_DIRT),
			[TILEID_GRASS] = util_texture_load_mem(renderer, sizeof(ASSET_GRASS), ASSET_GRASS),
		},
	};

	chunk_t chunk = {
		.pos = { 0, 0 },
	};
	for (int x = 0; x < CHUNK_SIZE; x++) {
	for (int y = 0; y < CHUNK_SIZE; y++) {
		tileid_t tile = TILEID_STONE;
		if (y == 0) {
			tile = TILEID_GRASS;	
		} else if (y < 4) {
			tile = TILEID_DIRT;
		}
		chunk.tiles[x + y * CHUNK_SIZE] = tile;
	}}

	bool should_close = false;
	SDL_Event e;
	while (should_close == false) {
		while (SDL_PollEvent(&e) == true) {
			switch (e.type) {
			case SDL_EVENT_QUIT:
				should_close = true;
			case SDL_EVENT_KEY_DOWN:
				if (e.key.key == SDLK_Q) {
					should_close = true;
				}
			}
		}

		SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
		SDL_RenderClear(renderer);

		SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
		SDL_RenderDebugText(renderer, 0, 0, "Test");

		chunk_render(&renderer_chunk, &chunk);

		SDL_RenderPresent(renderer);
	}

	for (int i = 0; i < TILEID_COUNT; i++) {
		if (renderer_chunk.textures[i] != NULL) {
			SDL_DestroyTexture(renderer_chunk.textures[i]);
		}
	}
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();
	return 0;
}
