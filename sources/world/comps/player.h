#pragma once
#include "world/entity.h"

typedef struct comptransform_t comptransform_t;
typedef struct compname_t compname_t;
typedef struct comphumanoid_t comphumanoid_t;

typedef struct compplayer_t {
	compheader_t _header;

	float walkspeed;

	/* COMPONENT REFS */
	compname_t* compname;
	comptransform_t* comptransform;
	comphumanoid_t* comphumanoid;
} compplayer_t;
