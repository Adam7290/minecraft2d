#pragma once

#include "game.h"
#include "chunkmap.h"
#include "entity.h"
#include "util/mat.h"

typedef struct worldlayer_t {
	layerheader_t layerheader;
	mat_t proj;
	chunkmap_t chunkmap;
	entitypool_t pool;

	struct {
		unsigned int tilestex;
		unsigned int playertex;
	} oglobjs;
} worldlayer_t;
