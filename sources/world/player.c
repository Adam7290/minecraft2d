#include "player.h"
#include "util/gametime.h"
#include "util/misc.h"
#include "util/spritebatch.h"
#include "util/mat.h"
#include "world/world.h"

#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_log.h>

void inputframe_get(inputframe_t* input, const bool* keyboard) {
	input->left = keyboard[SDL_SCANCODE_A];
	input->right = keyboard[SDL_SCANCODE_D];
	input->jump = keyboard[SDL_SCANCODE_SPACE];
}

tileposf_t player_physical_move(player_t* player, const world_t* world, tileposf_t dir) {
	tileposf_t new_pos = tileposf_add(player->pos, dir);

	tileposf_t normorigin = tileposf_mul(player->origin, player->hitbox_size);
	tileposf_t bottomleft = tileposf_sub(player->pos, normorigin);
	float left = bottomleft.x;
	float right = left + player->hitbox_size.x;
	float bottom = bottomleft.y;
	float top = bottomleft.y + player->hitbox_size.y;
	tileposf_t bottomright = { right, bottom };
	tileposf_t topright = { right, top };
	tileposf_t topleft = { left, top };

	const float margin = 0.1;
	if (dir.y != 0) {
		if (dir.y > 0) {
			if (world_is_solid_tile(world, (tileposf_t){ topleft.x + margin, topleft.y + dir.y}) == true || world_is_solid_tile(world, (tileposf_t){ topright.x - margin, topright.y + dir.y} ) == true) {
				new_pos.y = SDL_floorf(top + dir.y) + normorigin.y;
			}
		} else {
			if (world_is_solid_tile(world, (tileposf_t){ bottomleft.x + margin, bottomleft.y + dir.y}) == true || world_is_solid_tile(world, (tileposf_t){ bottomright.x - margin, bottomright.y + dir.y} ) == true) {
				new_pos.y = SDL_ceilf(bottom + dir.y) - normorigin.y;
			}
		}
	} 

	if (dir.x != 0) {
		if (dir.x > 0) {
			if (world_is_solid_tile(world, (tileposf_t){ bottomright.x + dir.x, bottomright.y + margin }) == true || world_is_solid_tile(world, (tileposf_t){ topright.x - dir.x, topright.y - margin}) == true) {
				new_pos.x = SDL_floorf(right + dir.x) - normorigin.x;
			}
		} else {
			if (world_is_solid_tile(world, (tileposf_t){ bottomleft.x + dir.x, bottomleft.y + margin }) == true || world_is_solid_tile(world, (tileposf_t){ topleft.x - dir.x, topleft.y - margin}) == true) {
				new_pos.x = SDL_ceilf(left + dir.x) + normorigin.x;
			}
		}
	}

	tileposf_t difference = tileposf_sub(new_pos, player->pos);
	player->pos = new_pos;
	return difference;
}

const float GRAVITY = -12;
const float LERP_EPSILON = 0.1;
void player_update(player_t* player, const world_t* world, const gametime_t* time, const inputframe_t* inputs) {
	// Check if on ground
	const float margin = 0.1;
	const float checkdist = 0.001;
	bool onground; {
		tileposf_t origin = tileposf_sub(player->pos, tileposf_mul(player->hitbox_size, player->origin));
		onground = world_is_solid_tile(world, (tileposf_t){ origin.x + margin, origin.y - checkdist }) == true || world_is_solid_tile(world, (tileposf_t){ origin.x + player->hitbox_size.x - margin, origin.y - checkdist }) == true;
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
	if (onground == true && inputs->jump == true) {
		player->physics.gravvel = player->jumppower;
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
		player->physics.walkvel * time->delta,
		player->physics.gravvel * time->delta,
	};
	float actual_walk_amount = player_physical_move(player, world, velocity).x;

	player_update_armswing(player, time, actual_walk_amount);
}

void player_update_armswing(player_t* player, const gametime_t* time, float walkamount) {
	const float STOP_SWING_SPEED = 20;
	const float SWING_RANGE = 33;

	if (walkamount != 0) {
		player->armswing.rotation = SDL_sinf(player->armswing.timer) * SWING_RANGE;
		player->armswing.timer += time->delta * player->walkspeed * 2;
	} else {
		player->armswing.timer = 0;
		player->armswing.rotation = util_fuzzylerp(player->armswing.rotation, 0, time->delta * STOP_SWING_SPEED, 0.1);
	}
}

typedef struct humanoid_sprite_rects_t {
	const struct {
		const SDL_Rect HEAD;
		const SDL_Rect TORSO;
		const SDL_Rect OUTSIDE_ARM;
		const SDL_Rect INSIDE_ARM;
		const SDL_Rect OUTSIDE_LEG;
		const SDL_Rect INSIDE_LEG;
	} SIDE[HUMANOID_SIDE_COUNT];
} humanoid_sprite_rects_t;

// TODO: Finish left side rects
static const humanoid_sprite_rects_t PLAYER_SPRITES = {
	.SIDE[HUMANOID_SIDE_RIGHT] = {
		.HEAD = { 0, 48, 8, 8 },
		.TORSO = { 16, 32, 4, 12 },
		.OUTSIDE_ARM = { 40, 32, 4, 12 },
		.INSIDE_ARM = { 40, 0, 4, 12 },
		.OUTSIDE_LEG = { 0, 32, 4, 12 },
		.INSIDE_LEG = { 24, 0, 4, 12 },
	},
	.SIDE[HUMANOID_SIDE_LEFT] = {
		.HEAD = { 16, 48, 8, 8 },
		.TORSO = { 16, 32, 4, 12 },
		.OUTSIDE_ARM = { 40, 32, 4, 12 },
		.INSIDE_ARM = { 40, 0, 4, 12 },
		.OUTSIDE_LEG = { 16, 0, 4, 12 },
		.INSIDE_LEG = { 24, 0, 4, 12 },
	},
};

void player_render(player_t* player, spritebatch_t* sb, GLuint skintex, const mat_t* mat) {
	spritebatch_begin(sb, &(spritebatch_params_t){
		.mat = *mat,
		.tex = skintex, 
	}); {

		const SDL_FPoint HEAD_SIZE = { 8.0 / 16.0, 8.0 / 16.0 };
		const SDL_FPoint TORSO_SIZE = { 4.0 / 16.0, 12.0 / 16.0 };
		const SDL_FPoint ARM_SIZE = TORSO_SIZE;
		const SDL_FPoint LEG_SIZE = TORSO_SIZE;

		humanoid_side_t dir = player->direction;

		// INSIDE ARM 
		spritebatch_add(sb, &(sprite_t){
			.pos = &(SDL_FPoint){ player->pos.x, player->pos.y + 2 - HEAD_SIZE.y },
			.size = &ARM_SIZE,
			.origin = &(SDL_FPoint){ 0.5, 1 },
			.src = &PLAYER_SPRITES.SIDE[dir].INSIDE_ARM,
			.rot = -player->armswing.rotation,
		});

		// INSIDE LEG 
		spritebatch_add(sb, &(sprite_t){
			.pos = &(SDL_FPoint){ player->pos.x, player->pos.y + 2 - HEAD_SIZE.y - TORSO_SIZE.y },
			.size = &LEG_SIZE,
			.origin = &(SDL_FPoint){ 0.5, 1 },
			.src = &PLAYER_SPRITES.SIDE[dir].INSIDE_LEG,
			.rot = -player->armswing.rotation,
		});
		
		// TORSO 
		spritebatch_add(sb, &(sprite_t){
			.pos = &(SDL_FPoint){ player->pos.x, player->pos.y + 2 - HEAD_SIZE.y },
			.size = &TORSO_SIZE,
			.origin = &(SDL_FPoint){ 0.5, 1 },
			.src = &PLAYER_SPRITES.SIDE[dir].TORSO,
		});

		// OUTSIDE ARM 
		spritebatch_add(sb, &(sprite_t){
			.pos = &(SDL_FPoint){ player->pos.x, player->pos.y + 2 - HEAD_SIZE.y },
			.size = &ARM_SIZE,
			.origin = &(SDL_FPoint){ 0.5, 1 },
			.src = &PLAYER_SPRITES.SIDE[dir].OUTSIDE_ARM,
			.rot = player->armswing.rotation,
		});

		// OUTSIDE LEG 
		spritebatch_add(sb, &(sprite_t){
			.pos = &(SDL_FPoint){ player->pos.x, player->pos.y + 2 - HEAD_SIZE.y - TORSO_SIZE.y },
			.size = &LEG_SIZE,
			.origin = &(SDL_FPoint){ 0.5, 1 },
			.src = &PLAYER_SPRITES.SIDE[dir].OUTSIDE_LEG,
			.rot = player->armswing.rotation,
		});

		// HEAD
		spritebatch_add(sb, &(sprite_t){
			.pos = &(SDL_FPoint){ player->pos.x, player->pos.y + 2 },
			.size = &HEAD_SIZE,
			.origin = &(SDL_FPoint){ 0.5, 1 },
			.src = &PLAYER_SPRITES.SIDE[dir].HEAD,
		});

	} spritebatch_end(sb);
}
