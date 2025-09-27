#include <SDL3/SDL.h>
#include <SDL3/SDL_assert.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_render.h>
#include <SDL3_image/SDL_image.h>

const uint8_t ASSET_DIRT[] = {
#include "assets/dirt.png.asset"
};

#define TILE_SIZE 16
#define CHUNK_SIZE 16
#define CHUNK_SIZE_SQ CHUNK_SIZE * CHUNK_SIZE

typedef enum tileid_t {
	TILEID_NONE,
	TILEID_DIRT,
} tileid_t;

typedef struct chunk_t {
	struct { int x, y; } pos;
	tileid_t tiles[CHUNK_SIZE_SQ];
} chunk_t;

typedef struct renderer_chunk_t {
	SDL_Renderer* renderer;
	struct {
		SDL_Texture* dirt;
	} textures;
} renderer_chunk_t;

void chunk_render(renderer_chunk_t* renderer, const chunk_t* chunk) {
	for (int x = 0; x < CHUNK_SIZE; x++) {
	for (int y = 0; y < CHUNK_SIZE; y++) {
		tileid_t id = chunk->tiles[x + y * CHUNK_SIZE];
		if (id != TILEID_NONE) {
			SDL_RenderTexture(renderer->renderer, renderer->textures.dirt, NULL, &(SDL_FRect){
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
			.dirt = util_texture_load_mem(renderer, sizeof(ASSET_DIRT), ASSET_DIRT),
		},
	};

	chunk_t chunk = {
		.pos = { 0, 0 },
	};
	for (int x = 0; x < CHUNK_SIZE; x++) {
	for (int y = 0; y < CHUNK_SIZE; y++) {
		chunk.tiles[x + y * CHUNK_SIZE] = (x == y) ? TILEID_DIRT : TILEID_NONE;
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

	SDL_DestroyTexture(renderer_chunk.textures.dirt);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();
	return 0;
}
