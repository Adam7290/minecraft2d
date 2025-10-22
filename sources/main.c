#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_stdinc.h>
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
#include <SDL3/SDL_stdinc.h>
#include <SDL3_image/SDL_image.h>

#include <external/nuklear.h>

#include "util/mat.h"
#include "util/spritebatch.h"
#include "util/gametime.h"
#include "util/glutil.h"
#include "world/lighting.h"
#include "world/world.h"
#include "world/player.h"
#include "debug/dbgmenu.h"

struct {
	SDL_Window* window;
	SDL_GLContext glctx;
	spritebatch_t spritebatch;

	struct nk_context* nkctx;

	gametime_t time;
	world_t* world;

	bool dbgmenu_open;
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

	game.nkctx = nk_sdl_init(game.window);
	{ struct nk_font_atlas* atlas;
		nk_sdl_font_stash_begin(&atlas);
		nk_sdl_font_stash_end();
	}
	
	spritebatch_init(&game.spritebatch);

	world_init(&game.world);

	bool should_close = false;
	while (should_close == false) {
		// POLL SDL EVENTS //
		nk_input_begin(game.nkctx);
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

			nk_sdl_handle_event(&e);
		}}
		nk_sdl_handle_grab();
		nk_input_end(game.nkctx);

		// UPDATING //
		gametime_update(&game.time);
		world_update(game.world, &game.time);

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

		world_render(game.world, &game.spritebatch, &proj);

		dbgmenu_render(&game.dbgmenu_open, SDL_GetKeyboardState(NULL), game.nkctx, game.world);
		nk_sdl_render(NK_ANTI_ALIASING_ON, 512 * 1024, 128 * 1024);

		SDL_GL_SwapWindow(game.window);
	}

	world_deinit(&game.world);

	nk_sdl_shutdown();

	spritebatch_destroy(&game.spritebatch);

	SDL_GL_DestroyContext(game.glctx);
	SDL_DestroyWindow(game.window);
	SDL_Quit();
	return 0;
}
