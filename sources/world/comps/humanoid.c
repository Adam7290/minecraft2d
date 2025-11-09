#include "humanoid.h"
#include "util/misc.h"
#include "util/spritebatch.h"
#include "transform.h"
#include "game.h"
#include "world/entity.h"
#include "world/layer.h"

typedef struct humanoid_sprite_rects_t {
	const struct {
		const SDL_Rect HEAD;
		const SDL_Rect TORSO;
		const SDL_Rect OUTSIDE_ARM;
		const SDL_Rect INSIDE_ARM;
		const SDL_Rect OUTSIDE_LEG;
		const SDL_Rect INSIDE_LEG;
	} SIDE[SIDE_COUNT];
} humanoid_sprite_rects_t;

static const humanoid_sprite_rects_t HUMANOID_SPRITE_RECTS = {
	.SIDE[SIDE_RIGHT] = {
		.HEAD = { 0, 48, 8, 8 },
		.TORSO = { 16, 32, 4, 12 },
		.OUTSIDE_ARM = { 40, 32, 4, 12 },
		.INSIDE_ARM = { 40, 0, 4, 12 },
		.OUTSIDE_LEG = { 0, 32, 4, 12 },
		.INSIDE_LEG = { 24, 0, 4, 12 },
	},
	.SIDE[SIDE_LEFT] = {
		.HEAD = { 16, 48, 8, 8 },
		.TORSO = { 16, 32, 4, 12 },
		.OUTSIDE_ARM = { 40, 32, 4, 12 },
		.INSIDE_ARM = { 40, 0, 4, 12 },
		.OUTSIDE_LEG = { 16, 0, 4, 12 },
		.INSIDE_LEG = { 24, 0, 4, 12 },
	},
};

static void _start(entitypool_t* pool, entityid_t id, comphumanoid_t* humanoid) {
	humanoid->comptransform = entitypool_get_comp_unwrap(pool, id, COMP_TRANSFORM);
}

void humanoid_update_armswing(comphumanoid_t* humanoid, const gametime_t* time, float walkamount) {
	const float STOP_SWING_SPEED = 20;
	const float SWING_RANGE = 33;

	if (walkamount != 0) {
		humanoid->walkswing.rotation = SDL_sinf(humanoid->walkswing.timer) * SWING_RANGE;
		humanoid->walkswing.timer += time->delta * walkamount * 2;
	} else {
		humanoid->walkswing.timer = 0;
		humanoid->walkswing.rotation = util_fuzzylerp(humanoid->walkswing.rotation, 0, time->delta * STOP_SWING_SPEED, 0.1);
	}
}

static void _render(entitypool_t* pool, entityid_t id, comphumanoid_t* humanoid, const gametime_t* time) {
	const comptransform_t* transform = humanoid->comptransform;
	spritebatch_t* sb = g_game->spritebatch;
	worldlayer_t* layer = pool->layer;

	spritebatch_begin(sb, &(spritebatch_params_t){
		.mat = layer->proj,
		.tex = humanoid->skintex,
	}); {

		const SDL_FPoint HEAD_SIZE = { 8.0 / 16.0, 8.0 / 16.0 };
		const SDL_FPoint TORSO_SIZE = { 4.0 / 16.0, 12.0 / 16.0 };
		const SDL_FPoint ARM_SIZE = TORSO_SIZE;
		const SDL_FPoint LEG_SIZE = TORSO_SIZE;

		const tileposf_t pos = transform_calc_pos(transform);
		const side_t side = transform->side;

		// INSIDE ARM 
		spritebatch_add(sb, &(sprite_t){
			.pos = &(SDL_FPoint){ pos.x, pos.y + 2 - HEAD_SIZE.y },
			.size = &ARM_SIZE,
			.origin = &(SDL_FPoint){ 0.5, 1 },
			.src = &HUMANOID_SPRITE_RECTS.SIDE[side].INSIDE_ARM,
			.rot = -humanoid->walkswing.rotation,
		});

		// INSIDE LEG 
		spritebatch_add(sb, &(sprite_t){
			.pos = &(SDL_FPoint){ pos.x, pos.y + 2 - HEAD_SIZE.y - TORSO_SIZE.y },
			.size = &LEG_SIZE,
			.origin = &(SDL_FPoint){ 0.5, 1 },
			.src = &HUMANOID_SPRITE_RECTS.SIDE[side].INSIDE_LEG,
			.rot = -humanoid->walkswing.rotation,
		});
		
		// TORSO 
		spritebatch_add(sb, &(sprite_t){
			.pos = &(SDL_FPoint){ pos.x, pos.y + 2 - HEAD_SIZE.y },
			.size = &TORSO_SIZE,
			.origin = &(SDL_FPoint){ 0.5, 1 },
			.src = &HUMANOID_SPRITE_RECTS.SIDE[side].TORSO,
		});

		// OUTSIDE ARM 
		spritebatch_add(sb, &(sprite_t){
			.pos = &(SDL_FPoint){ pos.x, pos.y + 2 - HEAD_SIZE.y },
			.size = &ARM_SIZE,
			.origin = &(SDL_FPoint){ 0.5, 1 },
			.src = &HUMANOID_SPRITE_RECTS.SIDE[side].OUTSIDE_ARM,
			.rot = humanoid->walkswing.rotation,
		});

		// OUTSIDE LEG 
		spritebatch_add(sb, &(sprite_t){
			.pos = &(SDL_FPoint){ pos.x, pos.y + 2 - HEAD_SIZE.y - TORSO_SIZE.y },
			.size = &LEG_SIZE,
			.origin = &(SDL_FPoint){ 0.5, 1 },
			.src = &HUMANOID_SPRITE_RECTS.SIDE[side].OUTSIDE_LEG,
			.rot = humanoid->walkswing.rotation,
		});

		// HEAD
		spritebatch_add(sb, &(sprite_t){
			.pos = &(SDL_FPoint){ pos.x, pos.y + 2 },
			.size = &HEAD_SIZE,
			.origin = &(SDL_FPoint){ 0.5, 1 },
			.src = &HUMANOID_SPRITE_RECTS.SIDE[side].HEAD,
		});

	} spritebatch_end(sb);
}

const compdef_t COMPDEF_HUMANOID = {
	.vtable = {
		.start = (void*)_start,
		.render = (void*)_render,
	},
	
	.required_comps = {
		UTIL_CONSTARR(comptype_t, {
			COMP_TRANSFORM,
		}),
	},

	.mem_length = sizeof(comphumanoid_t),
};
