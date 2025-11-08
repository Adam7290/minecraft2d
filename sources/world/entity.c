#include "entity.h"
#include "game.h"
#include <stdlib.h>

extern const compdef_t COMPDEF_NAME;
extern const compdef_t COMPDEF_TRANSFORM;
extern const compdef_t COMPDEF_HUMANOID;
extern const compdef_t COMPDEF_PLAYER;
const compdef_t* COMPDEFS[COMP_COUNT] = {
	[COMP_NAME] = &COMPDEF_NAME,
	[COMP_TRANSFORM] = &COMPDEF_TRANSFORM,
	[COMP_HUMANOID] = &COMPDEF_HUMANOID,
	[COMP_PLAYER] = &COMPDEF_PLAYER,
};

#define _CALL_VTABLE(callback, ...) if (callback != NULL) { callback(__VA_ARGS__); };

void entity_init(entity_t* ent, worldlayer_t* layer) {
	compheader_t* comp = ent->complist;

	while (comp != NULL) {
		if (comp->flags.initialized == true) { goto init_next; }

		const compdef_t* def = COMPDEFS[comp->type];
		_CALL_VTABLE(def->vtable.init, layer, ent, comp);
		comp->flags.initialized = true;

init_next:
		comp = comp->next;
	}
}

void entity_deinit(entity_t* ent, worldlayer_t* layer) {
	compheader_t* comp = ent->complist;

	while (comp != NULL) {
		if (comp->flags.initialized == true) { 
			const compdef_t* def = COMPDEFS[comp->type];
			_CALL_VTABLE(def->vtable.deinit, layer, ent, comp);
		}

		compheader_t* next = comp->next;
		free(comp);
		comp = next;
	}
}

void entity_update(entity_t* ent, worldlayer_t* layer, const gametime_t* time) {
	compheader_t* comp = ent->complist;

	while (comp != NULL) {
		if (comp->flags.initialized == false) { goto update_next; }

		const compdef_t* def = COMPDEFS[comp->type];
		if (comp->flags.started == false) { 
			_CALL_VTABLE(def->vtable.start, layer, ent, comp);
			comp->flags.started = true;
		}
		_CALL_VTABLE(def->vtable.update, layer, ent, comp, time);

update_next:
		comp = comp->next;
	}
}

void entity_render(entity_t* ent, worldlayer_t* layer, const gametime_t* time) {
	compheader_t* comp = ent->complist;

	while (comp != NULL) {
		if (comp->flags.initialized == false) { goto render_next; }
		if (comp->flags.started == false) { goto render_next; }
		if (comp->flags.invisible == true) { goto render_next; }

		const compdef_t* def = COMPDEFS[comp->type];
		_CALL_VTABLE(def->vtable.render, layer, ent, comp, time);

render_next:
		comp = comp->next;
	}
}

compheader_t* entity_get_comp(entity_t* ent, comptype_t type) {
	compheader_t* comp = ent->complist;
	while (comp != NULL) {
		if (comp->type == type) {
			return comp;
		}
		comp = comp->next;
	}
	return NULL;
}

compheader_t* entity_get_comp_unwrap(entity_t* ent, comptype_t type) {
	compheader_t* comp = entity_get_comp(ent, type);
	SDL_assert_always(comp != NULL && "Required component does not exist");
	return comp;
}

compheader_t* entity_add_comp_w(entity_t* ent, comptype_t type, const void* initial_data) {
	if (entity_get_comp(ent, type) != NULL) { return NULL; }

	const compdef_t* def = COMPDEFS[type];
	compheader_t* comp = malloc(def->mem_length);
	if (initial_data != NULL) {
		memcpy(comp, initial_data, def->mem_length);
	} else {
		memset(comp, 0, def->mem_length);
	}

	comp->type = type;
	if (ent->complist == NULL) {
		ent->complist = comp;
	} else {
		comp->next = ent->complist;
		ent->complist = comp;
	}

	return comp;
}

compheader_t* entity_add_comp(entity_t* ent, comptype_t type) {
	return entity_add_comp_w(ent, type, NULL);
}

bool entity_is_comp_dependant(entity_t* ent, comptype_t type) {
	compheader_t* comp = ent->complist;
	while (comp != NULL) {
		const compdef_t* def = COMPDEFS[comp->type];
		if (def->required_comps.count == 0) { goto next; }

		for (int i = 0; i < def->required_comps.count; i++) {
			if (type == def->required_comps.ptr[i]) {
				// This component does require our comp
				return true;
			}
		}
		
next:
		comp = comp->next;
	}

	return false;
}

bool entity_del_comp(entity_t* ent, comptype_t type) {
	if (entity_is_comp_dependant(ent, type) == true) { return false; }

	compheader_t* comp = ent->complist;
	compheader_t* prev = NULL;
	while (comp != NULL) {
		if (comp->type == type) {
			if (prev != NULL) {
				prev->next = comp->next;
			}
			
			const compdef_t* def = COMPDEFS[type];
			_CALL_VTABLE(def->vtable.deinit, (worldlayer_t*)g_game->layers[LAYERID_WORLD], ent, comp);
			if (ent->complist == comp) { 
				ent->complist = comp->next;
			}
			free(comp);
			return true;
		}

		prev = comp;
		comp = comp->next;
	}

	return false;
}
