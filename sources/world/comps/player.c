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

static void _start(entity_t* ent, compplayer_t* player) {
	player->compname = (compname_t*)entity_get_comp_unwrap(ent, COMP_NAME);
	player->comptransform = (comptransform_t*)entity_get_comp_unwrap(ent, COMP_TRANSFORM);
}

static void _update(entity_t* ent, compplayer_t* player, const gametime_t* time) {
	inputmgr_t* inputmgr = g_game->inputmgr;
	tileposf_t* pos = &player->comptransform->pos;

	if (inputmgr_key_down(inputmgr, SDL_SCANCODE_W) == true) {
		pos->y += player->walkspeed * time->delta;
	}
	if (inputmgr_key_down(inputmgr, SDL_SCANCODE_S) == true) {
		pos->y -= player->walkspeed * time->delta;
	}
	if (inputmgr_key_down(inputmgr, SDL_SCANCODE_A) == true) {
		pos->x -= player->walkspeed * time->delta;
	}
	if (inputmgr_key_down(inputmgr, SDL_SCANCODE_D) == true) {
		pos->x += player->walkspeed * time->delta;
	}
}

static void _render(entity_t* ent, compplayer_t* player, const gametime_t* time) {
	worldlayer_t* layer = (worldlayer_t*)g_game->layers[LAYERID_WORLD];
	spritebatch_t* sb = g_game->spritebatch;
	spritebatch_begin(sb, &(spritebatch_params_t){
		.tex = layer->oglobjs.playertex,
		.mat = layer->proj,
	}); {

		spritebatch_add(sb, &(sprite_t){
			.pos = &player->comptransform->pos,
			.size = &(tileposf_t){ 1, 1 },
		});

	} spritebatch_end(sb);
}

const compdef_t COMPDEF_PLAYER = {
	.vtable = {
		.start = (void*)_start,
		.update = (void*)_update,
		.render = (void*)_render,
	},
	.required_comps = {
		UTIL_CONSTARR(comptype_t, {
			COMP_NAME,
			COMP_TRANSFORM
		}),
	},
	.mem_length = sizeof(compplayer_t),
};
