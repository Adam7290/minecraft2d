#pragma once

#include <GL/glew.h>

typedef struct spritebatch_t spritebatch_t;
typedef struct chunk_t chunk_t;
typedef struct mat_t mat_t;

void render_chunk(const chunk_t* chunk, spritebatch_t* sb, GLuint tile_spritesheet, const mat_t* mat);
