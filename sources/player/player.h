#pragma once

#include "world/pos.h"

typedef struct SDL_Renderer SDL_Renderer;
typedef struct gametime_t gametime_t;
typedef struct view_t view_t;

typedef struct player_t {
	tileposf_t pos;
} player_t;

typedef struct player_inputframe_t {
	bool up : 1;
	bool down : 1;
	bool left : 1;
	bool right : 1;
} player_inputframe_t;

void player_update(player_t* player, const player_inputframe_t* inputframe, const gametime_t* time);
void player_render(const player_t* player, const view_t* view, SDL_Renderer* renderer);
