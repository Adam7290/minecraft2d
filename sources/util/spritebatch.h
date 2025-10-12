#pragma once

#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_pixels.h>
#include <GL/glew.h>

#include "mat.h"

typedef struct sprite_t {
	// If NULL: { 0, 0 }
	SDL_FPoint* pos;
	// If NULL: { texwidth, texheight }
	SDL_FPoint* size;
	// If NULL: { 0, 0, texwidth, texheight }
	SDL_Rect* src;
	// If NULL: { 1, 1, 1, 1 }
	SDL_FColor* color;
} sprite_t;

typedef struct spritebatch_item_t {
	SDL_FRect dest;
	SDL_FRect src;
	SDL_FColor color;
} spritebatch_item_t;

typedef struct spritebatch_params_t {
	mat_t mat;
	// If 0: Blank white texture
	GLuint tex;
} spritebatch_params_t;

typedef struct spritebatch_t {
	GLuint prog, vao, vbo;
	GLuint ubo;
	struct {
		GLuint ubo_block;
		GLuint mat;
	} uniform_indices;
	spritebatch_params_t params;
	struct { GLint w, h; } passed_texture_size;
	size_t sprite_count;
	bool drawing;
	spritebatch_item_t* buffer;
} spritebatch_t;

void spritebatch_init(spritebatch_t* sb);
void spritebatch_begin(spritebatch_t* sb, const spritebatch_params_t* params);
void spritebatch_end(spritebatch_t* sb);
void spritebatch_add(spritebatch_t* sb, const sprite_t* sprite);
void spritebatch_destroy(spritebatch_t* sb);
