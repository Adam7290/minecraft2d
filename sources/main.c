#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_surface.h>
#include <stddef.h>
#include <stdlib.h>

#include <GL/glew.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_assert.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_opengl.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3_image/SDL_image.h>

#include "render/chunk_renderer.h"
#include "util/mat.h"
#include "util/spritebatch.h"
#include "util/gametime.h"
#include "util/glutil.h"
#include "world/lighting.h"
#include "world/pos.h"
#include "world/world.h"
#include "world/player.h"
#include "world/chunkloader.h"

static const uint8_t _ASSET_PLAYER_SPRITESHEET[] = (uint8_t[]){
#include "assets/player.png.inc"
}; static const SDL_Rect _PLAYER_HEAD_SRCRECT = { 8, 48, 8, 8 };


struct {
	SDL_Window* window;
	SDL_GLContext glctx;
	spritebatch_t spritebatch;
	chunk_renderer_t chunk_renderer;

	gametime_t time;
	world_t* world;

	GLuint player_texture;
} game;

int main() {
	memset(&game, 0, sizeof(game));

	SDL_Init(SDL_INIT_VIDEO);

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
	SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

	game.window = SDL_CreateWindow("Minecraft 2D", 1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_OPENGL);

	game.glctx = SDL_GL_CreateContext(game.window);
	SDL_GL_MakeCurrent(game.window, game.glctx);

	glewInit();

	glEnable(GL_DEBUG_OUTPUT);
	glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
	glDebugMessageCallback((GLDEBUGPROC)glutil_debug_callback, NULL);

	spritebatch_init(&game.spritebatch);
	chunk_renderer_init(&game.chunk_renderer);

	game.world = malloc(sizeof(world_t)); memset(game.world, 0, sizeof(world_t));
	hashmap_init(&game.world->chunks.header, sizeof(chunk_t), sizeof(game.world->chunks.nodes), game.world->chunks.nodes);

	game.player_texture = glutil_create_texture_png(sizeof(_ASSET_PLAYER_SPRITESHEET), _ASSET_PLAYER_SPRITESHEET, GL_NEAREST);

	player_t player = {
		.pos = { 0, 5 },
		.size = { 1, 1 },
		.origin = { 0.5, 0 },
		.walkspeed = 16,
	};

	bool should_close = false;
	while (should_close == false) {
		// POLL SDL EVENTS //
		{ SDL_Event e; while (SDL_PollEvent(&e) == true) {
			switch (e.type) {
			case SDL_EVENT_QUIT:
				should_close = true;
				break;

			case SDL_EVENT_KEY_DOWN:
				switch (e.key.key) {
				case SDLK_Q:
					SDL_PushEvent(&(SDL_Event){.type = SDL_EVENT_QUIT });
					break;
				}
			}
		}}

		inputframe_t inputframe; inputframe_get(&inputframe, SDL_GetKeyboardState(NULL));

		// UPDATING //
		gametime_update(&game.time);
		player_update(&player, game.world, &game.time, &inputframe);
		chunkloader_update(game.world, tilepos_to_chunkpos((tilepos_t){ player.pos.x, player.pos.y }), 2);
		lighting_calculate_dirty(game.world);

		// RENDERING //
		glClearColor(135 / 255.0, 206 / 255.0, 235 / 255.0, 1);
		glClear(GL_COLOR_BUFFER_BIT);

		mat_t proj = MAT_IDENTITY; {
			int scale = CHUNK_SIZE;
			int w, h;
			SDL_GetWindowSizeInPixels(game.window, &w, &h);
			float ratio = h / (float)w;
			mat_ortho(&proj, -scale/2.0, scale/2.0, -scale/2.0 * ratio, scale/2.0 * ratio, 0, 1);
			glViewport(0, 0, w, h);
		}
		mat_t view = MAT_IDENTITY; {
			mat_trans(&view, -player.pos.x - 0.5, -player.pos.y - 0.5);
		}
		mat_t mat; {
			mat = view;
			mat_mul(&mat, &proj);
		}

		chunk_renderer_render(&game.chunk_renderer, game.world, &game.spritebatch, &mat);
		
		spritebatch_begin(&game.spritebatch, &(spritebatch_params_t){
			.mat = mat,
			.tex = game.player_texture
		}); {

			tileposf_t transformed = tileposf_sub(player.pos, tileposf_mul(player.size, player.origin));
			spritebatch_add(&game.spritebatch, &(sprite_t){
				.pos = &transformed,
				.size = &player.size,
				.src = &_PLAYER_HEAD_SRCRECT,
			});

		} spritebatch_end(&game.spritebatch);

		SDL_GL_SwapWindow(game.window);
	}

	free(game.world);

	spritebatch_destroy(&game.spritebatch);
	chunk_renderer_destroy(&game.chunk_renderer);
	glDeleteTextures(1, &game.player_texture);

	SDL_GL_DestroyContext(game.glctx);
	SDL_DestroyWindow(game.window);
	SDL_Quit();
	return 0;
}
