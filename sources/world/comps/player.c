#include <SDL3/SDL_log.h>
#include <SDL3/SDL_scancode.h>
#include <SDL3/SDL_stdinc.h>
#include "util/inputmgr.h"
#include "util/spritebatch.h"
#include "util/misc.h"
#include "world/layer.h"
#include "game.h"
#include "player.h"
#include "name.h"
#include "transform.h"
#include "humanoid.h"

static void _start(worldlayer_t* layer, entity_t* ent, compplayer_t* player) {
	player->compname = (compname_t*)entity_get_comp_unwrap(ent, COMP_NAME);
	player->comptransform = (comptransform_t*)entity_get_comp_unwrap(ent, COMP_TRANSFORM);
	player->comphumanoid = (comphumanoid_t*)entity_get_comp_unwrap(ent, COMP_HUMANOID);
}

static void _update(worldlayer_t* layer, entity_t* ent, compplayer_t* player, const gametime_t* time) {
	inputmgr_t* inputmgr = g_game->inputmgr;
	comptransform_t* transform = player->comptransform;
	comphumanoid_t* humanoid = player->comphumanoid;

	tileposf_t movement = { 0, 0 };
	if (inputmgr_key_down(inputmgr, SDL_SCANCODE_W) == true) {
		movement.y += player->walkspeed;
	}
	if (inputmgr_key_down(inputmgr, SDL_SCANCODE_S) == true) {
		movement.y -= player->walkspeed;
	}
	if (inputmgr_key_down(inputmgr, SDL_SCANCODE_A) == true) {
		movement.x -= player->walkspeed;
	}
	if (inputmgr_key_down(inputmgr, SDL_SCANCODE_D) == true) {
		movement.x += player->walkspeed;
	}

	transform->pos.x += movement.x * time->delta;
	transform->pos.y += movement.y * time->delta;

	if (movement.x > 0) {
		transform->side = SIDE_RIGHT;
	} else if (movement.x < 0) {
		transform->side = SIDE_LEFT;
	}

	humanoid_update_armswing(humanoid, time, movement.x);
}

const compdef_t COMPDEF_PLAYER = {
	.vtable = {
		.start = (void*)_start,
		.update = (void*)_update,
	},
	.required_comps = {
		UTIL_CONSTARR(comptype_t, {
			COMP_NAME,
			COMP_TRANSFORM,
			COMP_HUMANOID,
		}),
	},
	.mem_length = sizeof(compplayer_t),
};
