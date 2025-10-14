#pragma once

#include <GL/glew.h>
#include "util/spritebatch.h"

typedef struct spritebatch_t spritebatch_t;
typedef struct mat_t mat_t;
typedef struct world_t world_t;

typedef struct chunk_renderer_t {
	GLuint tile_spritesheet;
	spritebatch_effect_t effect;
} chunk_renderer_t;

void chunk_renderer_init(chunk_renderer_t* data);
void chunk_renderer_destroy(chunk_renderer_t* data);
void chunk_renderer_render(const chunk_renderer_t* renderer, const world_t* world, spritebatch_t* sb, const mat_t* mat);
