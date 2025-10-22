#pragma once
#include <stdbool.h>
#include "world/pos.h"

typedef struct world_t world_t;
typedef struct gametime_t gametime_t;
typedef struct spritebatch_t spritebatch_t;
typedef struct mat_t mat_t;

typedef struct inputframe_t {
	bool left: 1;
	bool right: 1;
	bool jump : 1;
} inputframe_t;

typedef enum humanoid_side_t {
	HUMANOID_SIDE_RIGHT,
	HUMANOID_SIDE_LEFT,
	HUMANOID_SIDE_COUNT,
} humanoid_side_t;

typedef struct player_t {
	tileposf_t pos;
	SDL_FPoint hitbox_size;
	SDL_FPoint origin;
	float walkspeed;
	float jumppower;
	humanoid_side_t direction;

	struct { float timer; float rotation; } armswing;

	struct {
		float walkvel;
		float gravvel;
	} physics;
} player_t;

void inputframe_get(inputframe_t* input, const bool* keyboard);
// Returns the distance the player actually moved
tileposf_t player_physical_move(player_t* player, const world_t* world, tileposf_t dir);
void player_update(player_t* player, const world_t* world, const gametime_t* time, const inputframe_t* inputs);
void player_update_armswing(player_t* player, const gametime_t* time, float walkamount);
void player_render(player_t* player, spritebatch_t* sb, unsigned int skintex, const mat_t* mat);
