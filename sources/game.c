#include "game.h"
#include "util/misc.h"
#include "util/spritebatch.h"
#include "util/inputmgr.h"

#include <SDL3/SDL_assert.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_video.h>
#include <GL/glew.h>
#include <stdlib.h>

game_t* g_game;

extern const layerdef_t LAYERDEF_WORLD;
const layerdef_t* LAYERDEFS[LAYERID_COUNT] = {
	[LAYERID_WORLD] = &LAYERDEF_WORLD,
};

#define _GAME_PARANOIA(game) do { \
	SDL_assert_always(game != NULL); \
	SDL_assert_always(g_game == game); \
} while (0);

void game_init(game_t* game) {
	SDL_assert_always(game != NULL);
	SDL_assert_always(g_game == NULL);

	memset(game, 0, sizeof(game_t));

	SDL_Init(SDL_INIT_VIDEO);

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
	SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

	game->window = SDL_CreateWindow("minecraft2d", 1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_OPENGL);

	game->glctx = SDL_GL_CreateContext(game->window);
	SDL_GL_MakeCurrent(game->window, game->glctx);
	glewInit();

	game->spritebatch = util_malloc_zeros(sizeof(spritebatch_t));
	spritebatch_init(game->spritebatch);

	game->inputmgr = util_malloc_zeros(sizeof(inputmgr_t));

	game->running = true;

	g_game = game;

	_GAME_PARANOIA(game);
}

void game_deinit(game_t* game) {
	_GAME_PARANOIA(game);

	for (layerid_t id = 0; id < LAYERID_COUNT; id++) {
		const layerdef_t* def = LAYERDEFS[id];
		layerheader_t* layer = game->layers[id];
		if (layer != NULL && def->vtable.deinit != NULL) {
			def->vtable.deinit(layer);
		}
	}

	spritebatch_destroy(game->spritebatch);

	SDL_GL_DestroyContext(game->glctx);
	SDL_DestroyWindow(game->window);

	SDL_Quit();
}

void game_update(game_t* game) {
	_GAME_PARANOIA(game);

	inputmgr_update(game->inputmgr);

	SDL_Event ev;
	while (SDL_PollEvent(&ev) == true) {
		gametime_update(&game->time);

		switch (ev.type) {
		case SDL_EVENT_QUIT:
			game->running = false;
			break;

		case SDL_EVENT_KEY_DOWN:
			if (ev.key.scancode == SDL_SCANCODE_Q) {
				SDL_PushEvent(&(SDL_Event){ .type = SDL_EVENT_QUIT });
			}
			break;
		}

		for (layerid_t id = 0; id < LAYERID_COUNT; id++) {
			const layerdef_t* def = LAYERDEFS[id];
			layerheader_t* layer = game->layers[id];
			if (layer != NULL && def->vtable.sdlevent != NULL) {
				def->vtable.sdlevent(layer, &ev);
			}
		}
	}

	for (layerid_t id = 0; id < LAYERID_COUNT; id++) {
		const layerdef_t* def = LAYERDEFS[id];
		layerheader_t* layer = game->layers[id];
		if (layer != NULL && def->vtable.update != NULL) {
			def->vtable.update(layer, &game->time);
		}
	}
}

void game_render(game_t* game) {
	_GAME_PARANOIA(game);

	glClear(GL_COLOR_BUFFER_BIT);

	for (layerid_t id = 0; id < LAYERID_COUNT; id++) {
		const layerdef_t* def = LAYERDEFS[id];
		layerheader_t* layer = game->layers[id];
		if (layer != NULL && def->vtable.render != NULL) {
			def->vtable.render(layer, &game->time);
		}
	}

	SDL_GL_SwapWindow(game->window);
}

layerheader_t* game_create_layer(game_t* game, layerid_t id) {
	_GAME_PARANOIA(game);
	SDL_assert_always(id < LAYERID_COUNT);

	const layerdef_t* def = LAYERDEFS[id];
	layerheader_t** layer = &game->layers[id];
	SDL_assert_always(*layer == NULL && "Failed to create layer because layer already exists");

	*layer = malloc(def->memory_len);
	memset(*layer, 0, def->memory_len);

	if (def->vtable.init != NULL) {
		def->vtable.init(*layer);
	}
	
	return *layer;
}

void game_destroy_layer(game_t* game, layerid_t id) {
	_GAME_PARANOIA(game);
	SDL_assert_always(id < LAYERID_COUNT);

	const layerdef_t* def = LAYERDEFS[id];
	layerheader_t** layer = &game->layers[id];
	SDL_assert_always(*layer != NULL && "Failed to destroy a non-existant layer");

	if (def->vtable.deinit != NULL) {
		def->vtable.deinit(*layer);
	}
}
