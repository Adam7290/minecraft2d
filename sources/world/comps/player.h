#pragma once
#include "world/entity.h"

typedef struct comptransform_t comptransform_t;
typedef struct compname_t compname_t;

typedef struct compplayer_t {
	compheader_t header;

	float walkspeed;

	struct {
		comptransform_t* transform; 
		compname_t* name;
	} refs;
} compplayer_t;
