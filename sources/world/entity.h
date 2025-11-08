#pragma once
#include <SDL3/SDL_assert.h>
#include <SDL3/SDL_log.h>
#include "util/gametime.h"

typedef struct worldlayer_t worldlayer_t;
struct compheader_t;
struct entity_t;

enum comptype_t {
	COMP_TRANSFORM,
	COMP_HUMANOID,
	COMP_PLAYER,
	COMP_COUNT,
}; typedef unsigned int comptype_t;

typedef struct compdef_t {
	struct {
		// Called as soon as component is added to entity
		void(*init)(struct worldlayer_t* layer, struct entity_t* ent, struct compheader_t* comp);
		// Called as soon as component is removed from entity
		void(*deinit)(struct worldlayer_t* layer, struct entity_t* ent, struct compheader_t* comp);
		// Deferred frame after init call
		void(*start)(struct worldlayer_t* layer, struct entity_t* ent, struct compheader_t* comp);
		// Called every frame (BEFORE RENDER CALLS), update values and stuff here, do not render
		void(*update)(struct worldlayer_t* layer, struct entity_t* ent, struct compheader_t* comp, const gametime_t* time);
		// Called every frame (AFTER UPDATE CALLS), try not to update values here 
		void(*render)(struct worldlayer_t* layer, struct entity_t* ent, struct compheader_t* comp, const gametime_t* time);
	} vtable;

	struct { size_t count; const comptype_t* ptr; } required_comps;

	size_t mem_length;
} compdef_t;

typedef struct compheader_t {
	struct compheader_t* next;
	comptype_t type;
	struct {
		bool initialized : 1;
		bool started : 1;
		bool invisible : 1;
	} flags;
} compheader_t;

typedef struct entity_t {
	// Linked list of components
	compheader_t* complist;
	char* name;
} entity_t;

void entity_init(entity_t* entity, worldlayer_t* layer);
void entity_deinit(entity_t* entity, worldlayer_t* layer);
void entity_update(entity_t* entity, worldlayer_t* layer, const gametime_t* time);
// Directly call the render functions on all of the entity's components
void entity_render(entity_t* entity, worldlayer_t* layer, const gametime_t* time);
// Returns NULL if entity doesn't have component
compheader_t* entity_get_comp(entity_t* entity, comptype_t type);
// Get component and ASSERT it exists
compheader_t* entity_get_comp_unwrap(entity_t* ent, comptype_t type);
// Mallocs a component of the specified type and defers a call to init, returns the component or NULL if unsuccessful
compheader_t* entity_add_comp(entity_t* entity, comptype_t type);
compheader_t* entity_add_comp_w(entity_t* ent, comptype_t type, const void* initial_data);
// Returns true if component was successfully deleted from entity.
// Component must not be a dependant
bool entity_del_comp(entity_t* entity, comptype_t type);
// Returns true if the component is defined in another component's required_comps list
bool entity_is_comp_dependant(entity_t* ent, comptype_t type);

extern const compdef_t* COMPDEFS[COMP_COUNT];
