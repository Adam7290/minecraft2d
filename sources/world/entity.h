#pragma once
#include <SDL3/SDL_assert.h>
#include <SDL3/SDL_log.h>
#include "util/gametime.h"

struct worldlayer_t;
struct entitypool_t;
struct compheader_t;
struct entity_t;

enum comptype_t {
	COMP_TRANSFORM,
	COMP_HUMANOID,
	COMP_PLAYER,
	COMP_COUNT,
}; typedef unsigned int comptype_t;

typedef struct entityid_t {
	uint32_t version;
	uint32_t index;
} entityid_t;

typedef struct compdef_t {
	struct {
		// Called as soon as component is added to entity
		void(*init)(struct entitypool_t* pool, entityid_t id, void* comp);
		// Called as soon as component is removed from entity
		void(*deinit)(struct entitypool_t* pool, entityid_t id, void* comp);
		// Deferred frame after init call
		void(*start)(struct entitypool_t* pool, entityid_t id, void* comp);
		// Called every frame (BEFORE RENDER CALLS), update values and stuff here, do not render
		void(*update)(struct entitypool_t* pool, entityid_t id, void* comp, const gametime_t* time);
		// Called every frame (AFTER UPDATE CALLS), try not to update values here 
		void(*render)(struct entitypool_t* pool, entityid_t id, void* comp, const gametime_t* time);
	} vtable;

	struct { size_t count; const comptype_t* ptr; } required_comps;

	size_t mem_length;
} compdef_t;

typedef struct compheader_t {
	struct compheader_t* next;
	comptype_t type;
	struct {
		//bool initialized : 1;
		bool started : 1;
		bool invisible : 1;
	} flags;
} compheader_t;

typedef struct entitymeta_t {
	char* name;
	uint32_t version;
	bool alive;
	bool active_comps[COMP_COUNT];
} entitymeta_t;

typedef struct entitypool_t {
	size_t max;
	size_t count;
	entitymeta_t* metas;
	void* comps[COMP_COUNT];	
	struct worldlayer_t* layer;
} entitypool_t;

extern const compdef_t* COMPDEFS[COMP_COUNT];

// Initialize the pool
void entitypool_init(entitypool_t* pool, size_t max_ents, struct worldlayer_t* layer);
// Deinitialize the pool
void entitypool_deinit(entitypool_t* pool);
// Returns a freshly initialized entity ID
entityid_t entitypool_create(entitypool_t* pool, char* name);
// Invalidates and destroys an entity
void entitypool_destroy(entitypool_t* pool, entityid_t id);
// Returns true if entity is alive and entity.version == id.version
bool entitypool_is_valid(entitypool_t* pool, entityid_t id);
// Update all entities in pool
void entitypool_update(entitypool_t* pool, const gametime_t* time);
// Render all entities in pool
void entitypool_render(entitypool_t* pool, const gametime_t* time);
// Get a pointer to a component attached to entity
void* entitypool_get_comp(entitypool_t* pool, entityid_t id, comptype_t type);
// Get a pointer to a component attached to entity and assert that it exists
void* entitypool_get_comp_unwrap(entitypool_t* pool, entityid_t id, comptype_t type);
// Add a component to the entity, returns NULL if component already exists
void* entitypool_add_comp(entitypool_t* pool, entityid_t id, comptype_t type, const void* initial_data);
// Delete a component from the entity.
// Component must not be a dependent of another attached component.
// Returns true on success
bool entitypool_del_comp(entitypool_t* pool, entityid_t id, comptype_t type);
// Returns true if the component is designated to be a dependent of another attached component
bool entitypool_is_comp_dependant(entitypool_t* pool, entityid_t id, comptype_t type);
char* entitypool_get_name(entitypool_t* pool, entityid_t id);
