#include "entity.h"
#include "game.h"
#include "util/misc.h"
#include <SDL3/SDL_log.h>
#include <stdlib.h>

extern const compdef_t COMPDEF_TRANSFORM;
extern const compdef_t COMPDEF_HUMANOID;
extern const compdef_t COMPDEF_PLAYER;
const compdef_t* COMPDEFS[COMP_COUNT] = {
	[COMP_TRANSFORM] = &COMPDEF_TRANSFORM,
	[COMP_HUMANOID] = &COMPDEF_HUMANOID,
	[COMP_PLAYER] = &COMPDEF_PLAYER,
};

#define _CALL_VTABLE(callback, ...) if (callback != NULL) { callback(__VA_ARGS__); };
#define _ENTITYPOOL_PARANOIA(pool) \
	SDL_assert_paranoid(pool->count <= pool->max);

#define _ENTITYID_PARANOIA(pool, id) \
	SDL_assert_paranoid(id.index <= pool->max);

void entitypool_init(entitypool_t* pool, size_t max_ents, struct worldlayer_t* layer) {
	SDL_assert_always(pool != NULL);

	pool->layer = layer;
	pool->max = max_ents;
	pool->count = 0;
	pool->metas = util_malloc_zeros(max_ents * sizeof(entitymeta_t));

	// Allocate space for sizeof(component) * max_ents
	for (int i = 0; i < COMP_COUNT; i++) {
		const compdef_t* def = COMPDEFS[i];
		pool->comps[i] = util_malloc_zeros(def->mem_length * max_ents);
	}

	_ENTITYPOOL_PARANOIA(pool);
}

void entitypool_deinit(entitypool_t* pool) {
	_ENTITYPOOL_PARANOIA(pool);

	for (int i = 0; i < pool->max; i++) {
		entitymeta_t* meta = &pool->metas[i];
		if (meta->alive == false) { continue; }

		entitypool_destroy(pool, (entityid_t){
			.version = meta->version,
			.index = i,
		});
	}

	free(pool->metas);
	for (int i = 0; i < COMP_COUNT; i++) {
		free(pool->comps[i]);
	}
}

entityid_t entitypool_create(entitypool_t* pool, char* name) {
	_ENTITYPOOL_PARANOIA(pool);
	SDL_assert_always(pool->count + 1 <= pool->max && "Out of space in entity pool.");
	
	// Find the first free entity in pool and increment version to invalidate all ids
	int index = -1;
	entitymeta_t* meta = NULL;
	for (unsigned int i = 0; i < pool->max; i++) {
		meta = &pool->metas[i];
		if (meta->alive == false) {
			index = i;
			break;
		}
	}
	SDL_assert_always(index != -1 && "Mismatch between entity count and actual free space in pool.");

	meta->version++;
	meta->alive = true;
	meta->name = name;

	return (entityid_t){
		.version = meta->version,
		.index = index,
	};
}

void entitypool_destroy(entitypool_t* pool, entityid_t id) {
	_ENTITYPOOL_PARANOIA(pool);
	_ENTITYID_PARANOIA(pool, id);
	SDL_assert_always(entitypool_is_valid(pool, id) == true);

	entitymeta_t* meta = &pool->metas[id.index];

	for (int i = 0; i < COMP_COUNT; i++) {
		if (meta->active_comps[i] == false) { continue; }

		const compdef_t* def = COMPDEFS[i];
		void* comp = entitypool_get_comp_unwrap(pool, id, i);
		_CALL_VTABLE(def->vtable.deinit, pool, id, comp);
	}

	meta->alive = false;
}

bool entitypool_is_valid(entitypool_t* pool, entityid_t id) {
	_ENTITYPOOL_PARANOIA(pool);
	_ENTITYID_PARANOIA(pool, id);

	const entitymeta_t* meta = &pool->metas[id.index];
	return meta->alive == true && meta->version == id.version;
}

void entitypool_update(entitypool_t* pool, const gametime_t* time) {
	_ENTITYPOOL_PARANOIA(pool);

	for (int i = 0; i < pool->max; i++) {
		const entitymeta_t* meta = &pool->metas[i];
		if (meta->alive == false) { continue; }

		entityid_t id = {
			.version = meta->version,
			.index = i,
		};
		for (int j = 0; j < COMP_COUNT; j++) {
			compheader_t* comp = entitypool_get_comp(pool, id, j);
			if (comp == NULL) { continue; }

			const compdef_t* def = COMPDEFS[j];
			if (comp->flags.started == false) {
				_CALL_VTABLE(def->vtable.start, pool, id, comp);
				comp->flags.started = true;
			}

			_CALL_VTABLE(def->vtable.update, pool, id, comp, time);
		}
	}
}

void entitypool_render(entitypool_t* pool, const gametime_t* time) {
	_ENTITYPOOL_PARANOIA(pool);

	for (int i = 0; i < pool->max; i++) {
		const entitymeta_t* meta = &pool->metas[i];
		if (meta->alive == false) { continue; }

		entityid_t id = {
			.version = meta->version,
			.index = i,
		};
		for (int j = 0; j < COMP_COUNT; j++) {
			compheader_t* comp = entitypool_get_comp(pool, id, j);
			if (comp == NULL) { continue; }

			const compdef_t* def = COMPDEFS[j];
			if (comp->flags.started == false) { continue; }
			if (comp->flags.invisible == true) { continue; }

			_CALL_VTABLE(def->vtable.render, pool, id, comp, time);
		}
	}
}

void* entitypool_get_comp(entitypool_t* pool, entityid_t id, comptype_t type) {
	_ENTITYPOOL_PARANOIA(pool);
	_ENTITYID_PARANOIA(pool, id);

	if (entitypool_is_valid(pool, id) == false) {
		return NULL;
	}

	const compdef_t* def = COMPDEFS[type];
	const entitymeta_t* meta = &pool->metas[id.index];
	if (meta->active_comps[type] == false) { return NULL; }

	
	return (void*)((size_t)pool->comps[type] + (id.index * def->mem_length));
}

void* entitypool_get_comp_unwrap(entitypool_t* pool, entityid_t id, comptype_t type) {
	void* comp = entitypool_get_comp(pool, id, type);
	SDL_assert_always(comp != NULL);
	return comp;
}

void* entitypool_add_comp(entitypool_t* pool, entityid_t id, comptype_t type, const void* initial_data) {
	_ENTITYPOOL_PARANOIA(pool);
	_ENTITYID_PARANOIA(pool, id);
	SDL_assert_always(entitypool_is_valid(pool, id) == true);

	// If we already have the component we just return NULL
	const compdef_t* def = COMPDEFS[type];
	entitymeta_t* meta = &pool->metas[id.index];
	if (meta->active_comps[type] == true) {
		return NULL;
	}

	// Copy any initial data or zero out component memory
	void* comp = (void*)((size_t)pool->comps[type] + (id.index * def->mem_length));
	if (initial_data != NULL) {
		memcpy(comp, initial_data, def->mem_length);
	} else {
		memset(comp, 0, def->mem_length);
	}

	// Add any required components
	for (int i = 0; i < def->required_comps.count; i++) {
		entitypool_add_comp(pool, id, def->required_comps.ptr[i], NULL);
	}

	meta->active_comps[type] = true;
	_CALL_VTABLE(def->vtable.init, pool, id, comp);

	return comp;
}

bool entitypool_del_comp(entitypool_t* pool, entityid_t id, comptype_t type) {
	_ENTITYPOOL_PARANOIA(pool);
	_ENTITYID_PARANOIA(pool, id);
	SDL_assert_always(entitypool_is_valid(pool, id) == true);

	const compdef_t* def = COMPDEFS[type];
	entitymeta_t* meta = &pool->metas[id.index];

	// Entity does not have component, return false
	if (meta->active_comps[type] == false) { return false; }

	// Check component isn't a dependant
	if (entitypool_is_comp_dependant(pool, id, type) == true) { return false; }

	void* comp = entitypool_get_comp_unwrap(pool, id, type);
	_CALL_VTABLE(def->vtable.deinit, pool, id, comp);
	meta->active_comps[type] = false;
	return true;
}

bool entitypool_is_comp_dependant(entitypool_t* pool, entityid_t id, comptype_t type) {
	_ENTITYPOOL_PARANOIA(pool);
	_ENTITYID_PARANOIA(pool, id);
	SDL_assert_always(entitypool_is_valid(pool, id) == true);

	const entitymeta_t* meta = &pool->metas[id.index];

	for (int i = 0; i < COMP_COUNT; i++) {
		// Check that entity has comp
		if (meta->active_comps[i] == false) { continue; }

		// Component cannot require its self
		if (i == type) { continue; }

		const compdef_t* def = COMPDEFS[i];
		for (int j = 0; j < def->required_comps.count; j++) {
			if (def->required_comps.ptr[j] == type) {
				return true;
			}
		}
	}

	return false;
}

char* entitypool_get_name(entitypool_t* pool, entityid_t id) {
	_ENTITYPOOL_PARANOIA(pool);
	_ENTITYID_PARANOIA(pool, id);
	SDL_assert_always(entitypool_is_valid(pool, id) == true);

	return pool->metas[id.index].name;
}
