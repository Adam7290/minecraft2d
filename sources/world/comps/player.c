#include <SDL3/SDL_log.h>
#include <SDL3/SDL_scancode.h>
#include <SDL3/SDL_stdinc.h>
#include "util/inputmgr.h"
#include "util/spritebatch.h"
#include "world/layer.h"
#include "game.h"
#include "player.h"
#include "name.h"
#include "transform.h"

static void _init(entity_t* ent, compplayer_t* player) {
	player->refs.transform = (void*)entity_add_comp(ent, COMP_TRANSFORM);
	player->refs.name = (void*)entity_add_comp(ent, COMP_NAME);

	player->refs.name->name = "Player";
}

static void _update(entity_t* ent, compplayer_t* player, const gametime_t* time) {
	char buf[2048];
	SDL_snprintf(buf, sizeof(buf), "Delta: %f", time->delta);
	SDL_SetWindowTitle(g_game->window, buf);

	inputmgr_t* inputmgr = g_game->inputmgr;
	tileposf_t* pos = &player->refs.transform->pos;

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
			.pos = &player->refs.transform->pos,
			.size = &(tileposf_t){ 1, 1 },
		});

	} spritebatch_end(sb);
}

const compdef_t COMPDEF_PLAYER = {
	.vtable = {
		.init = (void*)_init,
		.update = (void*)_update,
		.render = (void*)_render,
	},
	.mem_length = sizeof(compplayer_t),
};
