#pragma once
#include <stddef.h>
#include <stdbool.h>

#include "util/gametime.h"

typedef struct SDL_Window SDL_Window;
typedef struct SDL_GLContextState SDL_GLContextState;
typedef union SDL_Event SDL_Event;
typedef struct spritebatch_t spritebatch_t;
typedef struct inputmgr_t inputmgr_t;

// Must be the VERY FIRST field in a layer's structure
typedef struct layerheader_t {

} layerheader_t;

// The order of these enums are the order in which the layers are updated + rendered
typedef enum layerid_t {
	LAYERID_WORLD,
	LAYERID_COUNT,
} layerid_t;

typedef struct layerdef_t {
	const struct {
		void(*init)(layerheader_t* layer);
		void(*deinit)(layerheader_t* layer);
		void(*sdlevent)(layerheader_t* layer, const SDL_Event* ev);
		void(*update)(layerheader_t* layer, const gametime_t* time);
		void(*render)(layerheader_t* layer, const gametime_t* time);
	} vtable;
	const size_t memory_len;
} layerdef_t;

typedef struct game_t {
	layerheader_t* layers[LAYERID_COUNT];
	bool running;

	gametime_t time;

	SDL_Window* window;
	SDL_GLContextState* glctx;
	spritebatch_t* spritebatch;
	inputmgr_t* inputmgr;
} game_t;

extern const layerdef_t* LAYERDEFS[LAYERID_COUNT];

// Main thread access only
extern game_t* g_game;

void game_init(game_t* game);
void game_deinit(game_t* game);
void game_update(game_t* game);
void game_render(game_t* game);

layerheader_t* game_create_layer(game_t* game, layerid_t id);
void game_destroy_layer(game_t* game, layerid_t id);
