#pragma once

#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_pixels.h>
#include <GL/glew.h>

#include "mat.h"

typedef struct sprite_t {
	// If NULL: { 0, 0 }
	const SDL_FPoint* pos;
	// If NULL: { texwidth, texheight }
	const SDL_FPoint* size;
	// If NULL: { 0, 0, texwidth, texheight }
	const SDL_Rect* src;
	// If NULL: { 0, 0 } (Bottom-Left)
	const SDL_FPoint* origin;
	// If NULL: { 1, 1, 1, 1 }
	const SDL_FColor* color;
	const float rot;
} sprite_t;

typedef struct spritebatch_item_t {
	SDL_FRect dest;
	SDL_FRect src;
	SDL_FColor color;
	SDL_FPoint origin;
	float rot;
	float __PAD0[1];
} spritebatch_item_t;

// Must free program with glDeleteProgram
typedef struct spritebatch_effect_t {
	GLuint program;
	struct {
		GLuint BLKitems, UNImat;
	} indexes;
} spritebatch_effect_t;

typedef struct spritebatch_params_t {
	spritebatch_effect_t effect;
	mat_t mat;
	// If 0: Blank white texture
	GLuint tex;
} spritebatch_params_t;

typedef struct spritebatch_t {
	GLuint vao, vbo, ubo;
	spritebatch_effect_t default_effect;
	GLuint default_texture;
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

// Create an OpenGL shader program for spritebatch
// If vertex is NULL, use default spritebatch vertex shader
// If fragment is NULL, use default spritebatch fragment shader
spritebatch_effect_t spritebatch_create_effect(const char* vertex, const char* fragment);
