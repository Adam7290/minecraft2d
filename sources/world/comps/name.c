#include "name.h"

static void _init(worldlayer_t* layer, entity_t* ent, compname_t* comp) {
	SDL_Log("Name Component: Init %s", comp->name);
}

static void _deinit(worldlayer_t* layer, entity_t* ent, compname_t* comp) {
	SDL_Log("Name Component: Deinit %s", comp->name);
}

static void _start(worldlayer_t* layer, entity_t* ent, compname_t* comp) {
	SDL_Log("Name Component: Start %s", comp->name);
}

static void _update(worldlayer_t* layer, entity_t* ent, compname_t* comp, const gametime_t* time) {
	SDL_Log("Name Component: Update %s", comp->name);
}

static void _render(worldlayer_t* layer, entity_t* ent, compname_t* comp, const gametime_t* time) {
	SDL_Log("Name Component: Render %s", comp->name);
}

const compdef_t COMPDEF_NAME = {
	.vtable = {
		.init = (void*)_init,
		.deinit = (void*)_deinit,
		.start = (void*)_start,
		.update = (void*)_update,
		.render = (void*)_render,
	},
	.mem_length = sizeof(compname_t),
};
