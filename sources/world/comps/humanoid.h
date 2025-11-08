#pragma once
#include "world/entity.h"
#include "transform.h"

// Used for rendering humanoid like entities like
// players, zombies, skeletons, etc.
typedef struct comphumanoid_t {
	compheader_t _header;

	/* FIELDS */
	struct {
		float timer;
		float rotation;
	} walkswing;
	unsigned int skintex;

	/* REQUIRED COMPS */
	comptransform_t* comptransform;
} comphumanoid_t;

void humanoid_update_armswing(comphumanoid_t* humanoid, const gametime_t* time, float walkamount);
