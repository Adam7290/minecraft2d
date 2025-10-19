#include "player.h"
#include "util/gametime.h"
#include "util/misc.h"
#include "world/world.h"

#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_log.h>

void inputframe_get(inputframe_t* input, const bool* keyboard) {
	input->left = keyboard[SDL_SCANCODE_A];
	input->right = keyboard[SDL_SCANCODE_D];
	input->jump = keyboard[SDL_SCANCODE_SPACE];
}

void player_physical_move(player_t* player, const world_t* world, tileposf_t dir) {
	tileposf_t new_pos = tileposf_add(player->pos, dir);

	tileposf_t bottomleft = tileposf_sub(player->pos, player->origin);
	float left = bottomleft.x;
	float right = left + player->size.x;
	float bottom = bottomleft.y;
	float top = bottomleft.y + player->size.y;
	tileposf_t bottomright = { right, bottom };
	tileposf_t topright = { right, top };
	tileposf_t topleft = { left, top };

	const float margin = 0.1;
	if (dir.y != 0) {
		if (dir.y > 0) {
			if (world_is_solid_tile(world, (tileposf_t){ topleft.x + margin, topleft.y + dir.y}) == true || world_is_solid_tile(world, (tileposf_t){ topright.x - margin, topright.y + dir.y} ) == true) {
				new_pos.y = SDL_floorf(new_pos.y) + player->origin.y;
			}
		} else {
			if (world_is_solid_tile(world, (tileposf_t){ bottomleft.x + margin, bottomleft.y + dir.y}) == true || world_is_solid_tile(world, (tileposf_t){ bottomright.x - margin, bottomright.y + dir.y} ) == true) {
				new_pos.y = SDL_ceilf(new_pos.y) - player->origin.y;
			}
		}
	} 

	if (dir.x != 0) {
		if (dir.x > 0) {
			if (world_is_solid_tile(world, (tileposf_t){ bottomright.x + dir.x, bottomright.y + margin }) == true || world_is_solid_tile(world, (tileposf_t){ topright.x - dir.x, topright.y - margin}) == true) {
				new_pos.x = SDL_floorf(new_pos.x) + player->origin.x;
			}
		} else {
			if (world_is_solid_tile(world, (tileposf_t){ bottomleft.x + dir.x, bottomleft.y + margin }) == true || world_is_solid_tile(world, (tileposf_t){ topleft.x - dir.x, topleft.y - margin}) == true) {
				new_pos.x = SDL_ceilf(new_pos.x) - player->origin.x;
			}
		}
	}

	player->pos = new_pos;
	return;
}

const float GRAVITY = -12;
const float LERP_EPSILON = 0.1;
void player_update(player_t* player, const world_t* world, const gametime_t* time, const inputframe_t* inputs) {
	// Check if on ground
	const float margin = 0.1;
	const float checkdist = 0.001;
	bool onground; {
		tileposf_t origin = tileposf_sub(player->pos, player->origin);
		onground = world_is_solid_tile(world, (tileposf_t){ origin.x + margin, origin.y - checkdist }) == true || world_is_solid_tile(world, (tileposf_t){ origin.x + player->size.x - margin, origin.y - checkdist }) == true;
	}

	// Do gravity
	const float gravaccel = 10;
	const float gravdecel = 20;
	if (onground == false) {
		if (player->physics.gravvel > 1) {
			player->physics.gravvel = util_fuzzylerp(player->physics.gravvel, 0, gravdecel * time->delta, LERP_EPSILON);
		} else {
			player->physics.gravvel = util_fuzzylerp(player->physics.gravvel, GRAVITY, gravaccel * time->delta, LERP_EPSILON);
		}
	} else {
		player->physics.gravvel = 0;
	}

	// Do jump
	const float jumppower = 30;
	if (onground == true && inputs->jump == true) {
		player->physics.gravvel = jumppower;
	}

	// Process left right inputs
	const float walkaccel = 20;
	const float walkdeccel = 30;
	const float airwalkaccel = walkaccel * 0.25;
	const float airwalkdeccel = walkdeccel * 0.25;
	if (inputs->left == true) {
		player->physics.walkvel = util_fuzzylerp(player->physics.walkvel, -player->walkspeed, (onground ? walkaccel : airwalkaccel) * time->delta, LERP_EPSILON);
		player->direction = HUMANOID_SIDE_LEFT;
	} else if (inputs->right == true) {
		player->physics.walkvel = util_fuzzylerp(player->physics.walkvel, player->walkspeed, (onground ? walkaccel : airwalkaccel) * time->delta, LERP_EPSILON);
		player->direction = HUMANOID_SIDE_RIGHT;
	} else {
		player->physics.walkvel = util_fuzzylerp(player->physics.walkvel, 0, (onground ? walkdeccel : airwalkdeccel) * time->delta, LERP_EPSILON);
	}


	tileposf_t velocity = {
		player->physics.walkvel,
		player->physics.gravvel,
	};
	player_physical_move(player, world, tileposf_mul(velocity, (tileposf_t){ time->delta, time->delta })); 

	player_update_armswing(player, time);
}

void player_update_armswing(player_t* player, const gametime_t* time) {
	const float STOP_SWING_SPEED = 20;

	if (player->physics.walkvel != 0) {
		player->armswing.rotation = SDL_sinf(player->armswing.timer) * 45;
		player->armswing.timer += time->delta * player->walkspeed * 2;
	} else {
		player->armswing.timer = 0;
		player->armswing.rotation = util_fuzzylerp(player->armswing.rotation, 0, time->delta * STOP_SWING_SPEED, 0.1);
	}
}
