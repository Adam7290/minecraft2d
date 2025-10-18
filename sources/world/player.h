#pragma once
#include <stdbool.h>
#include "world/pos.h"

typedef struct world_t world_t;
typedef struct gametime_t gametime_t;

typedef struct inputframe_t {
	bool left: 1;
	bool right: 1;
	bool jump : 1;
} inputframe_t;

typedef struct player_t {
	tileposf_t pos;
	SDL_FPoint size;
	SDL_FPoint origin;
	float walkspeed;

	struct {
		float walkvel;
		float gravvel;
	} physics;
} player_t;

void inputframe_get(inputframe_t* input, const bool* keyboard);
void player_physical_move(player_t* player, const world_t* world, tileposf_t dir);
void player_update(player_t* player, const world_t* world, const gametime_t* time, const inputframe_t* inputs);
