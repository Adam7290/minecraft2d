#include "spritebatch.h"
#include "glutil.h"
#include "misc.h"

#include <SDL3/SDL_log.h>
#include <SDL3/SDL_rect.h>
#include <stdlib.h>
#include <GL/glew.h>
#include <SDL3/SDL_assert.h>

#define _SPRITEBATCH_PARANOIA(sb, isdrawing) do { \
	SDL_assert_paranoid(sb != NULL); \
	SDL_assert_paranoid(sb->drawing == isdrawing); \
	SDL_assert_paranoid(sb->sprite_count < SPRITEBATCH_BUFFER_SIZE); \
} while(0);

static const size_t SPRITEBATCH_BUFFER_SIZE = 1024;

static const char* ASSET_SHADER_VERTEX = (char[]){
#include "assets/spritebatch.vert.glsl.inc"
};

static const char* ASSET_SHADER_FRAGMENT = (char[]){
#include "assets/spritebatch.frag.glsl.inc"
};

void spritebatch_init(spritebatch_t* sb) {
	SDL_assert_paranoid(sb != NULL);

	sb->drawing = false;
	sb->sprite_count = 0;
	sb->buffer = malloc(SPRITEBATCH_BUFFER_SIZE * sizeof(spritebatch_item_t));

	// Shader program
	sb->default_effect = spritebatch_create_effect(NULL, NULL);

	// Uniform buffer for sprite buffer
	glGenBuffers(1, &sb->ubo);
	glBindBuffer(GL_UNIFORM_BUFFER, sb->ubo); {
		glBufferData(GL_UNIFORM_BUFFER, SPRITEBATCH_BUFFER_SIZE * sizeof(spritebatch_item_t), NULL, GL_STREAM_DRAW);
		glBindBufferBase(GL_UNIFORM_BUFFER, OPENGLBLOCKBINDING_SPRITEBATCH, sb->ubo);
	} glBindBuffer(GL_UNIFORM_BUFFER, 0);

	// Vertex array and buffer for quad
	glGenVertexArrays(1, &sb->vao);
	glGenBuffers(1, &sb->vbo);
	glBindVertexArray(sb->vao);
	glBindBuffer(GL_ARRAY_BUFFER, sb->vbo); {

		const float VERTICES[] = {
			0.0f, 0.0f, // Bottom-left
			1.0f, 0.0f, // Bottom-right
			1.0f, 1.0f, // Top-right

			1.0f, 1.0f, // Top-right
			0.0f, 1.0f, // Top-left
			0.0f, 0.0f, // Bottom-left
		};

		glBufferData(GL_ARRAY_BUFFER, sizeof(VERTICES), VERTICES, GL_STATIC_DRAW);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), NULL);
		glEnableVertexAttribArray(0);

	} glBindVertexArray(0);
	  glBindBuffer(GL_ARRAY_BUFFER, 0);

	// Default white pixel texture
	glGenTextures(1, &sb->default_texture); 
	glBindTexture(GL_TEXTURE_2D, sb->default_texture); {
	
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, &(uint64_t){ 0xFFFFFFFF });

	} glBindTexture(GL_TEXTURE_2D, 0);

	_SPRITEBATCH_PARANOIA(sb, false);
}

void spritebatch_begin(spritebatch_t* sb, const spritebatch_params_t* params) {
	_SPRITEBATCH_PARANOIA(sb, false);
	sb->drawing = true;

	memcpy(&sb->params, params, sizeof(spritebatch_params_t));

	if (params->effect.program == 0) {
		sb->params.effect = sb->default_effect;
	}
	if (params->tex == 0) {
		sb->params.tex = sb->default_texture;
	}

	glBindTexture(GL_TEXTURE_2D, sb->params.tex); {
		glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &sb->passed_texture_size.w);
		glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &sb->passed_texture_size.h);
	} glBindTexture(GL_TEXTURE_2D, 0);
}

void spritebatch_flush(spritebatch_t* sb) {
	_SPRITEBATCH_PARANOIA(sb, true);

	if (sb->sprite_count == 0) {
		goto post_drawcall;
	}

	// SDL_Log("Flushing %zu sprites in batch...", sb->sprite_count);

	glUseProgram(sb->params.effect.program);
	glBindVertexArray(sb->vao);
	glBindBuffer(GL_UNIFORM_BUFFER, sb->ubo);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, sb->params.tex); {

		glUniformMatrix4fv(sb->params.effect.indexes.UNImat, 1, false, sb->params.mat.arr);
		glBufferSubData(GL_UNIFORM_BUFFER, 0, sb->sprite_count * sizeof(spritebatch_item_t), sb->buffer);
		glDrawArraysInstanced(GL_TRIANGLES, 0, 6, sb->sprite_count);

	} glBindTexture(GL_TEXTURE_2D, 0);
	  glBindBuffer(GL_UNIFORM_BUFFER, 0);
	  glBindVertexArray(0);
	  glUseProgram(0);

post_drawcall:
	sb->sprite_count = 0;
}

void spritebatch_end(spritebatch_t* sb) {
	_SPRITEBATCH_PARANOIA(sb, true);
	spritebatch_flush(sb);
	sb->drawing = false;
}

void spritebatch_add(spritebatch_t* sb, const sprite_t* sprite) {
	_SPRITEBATCH_PARANOIA(sb, true);

	spritebatch_item_t* item = &sb->buffer[sb->sprite_count++];

	SDL_FRect dest = {0};
	if (sprite->pos != NULL) {
		dest.x = sprite->pos->x;
		dest.y = sprite->pos->y;
	}
	if (sprite->size != NULL) {
		dest.w = sprite->size->x;
		dest.h = sprite->size->y;
	} else {
		dest.w = sb->passed_texture_size.w;
		dest.h = sb->passed_texture_size.h;
	}
	item->dest = dest;

	if (sprite->src != NULL) {
		item->src = (SDL_FRect){
			(float)sprite->src->x /	sb->passed_texture_size.w + (0.001 * 1),
			(float)sprite->src->y /	sb->passed_texture_size.h + (0.001 * 1),
			(float)sprite->src->w /	sb->passed_texture_size.w - (0.001 * 2),
			(float)sprite->src->h /	sb->passed_texture_size.h - (0.001 * 2),
		};
	} else {
		item->src = (SDL_FRect){
			0, 0, 1, 1
		};
	}

	item->origin = sprite->origin != NULL ? *sprite->origin : (SDL_FPoint){ 0, 0 };
	item->rot = util_deg2rad(sprite->rot);

	item->color = sprite->color != NULL ? *sprite->color : (SDL_FColor){ 1, 1, 1, 1 };

	if (sb->sprite_count >= SPRITEBATCH_BUFFER_SIZE) {
		spritebatch_flush(sb);
	}
}

void spritebatch_destroy(spritebatch_t* sb) {
	_SPRITEBATCH_PARANOIA(sb, false);

	free(sb->buffer);

	glDeleteVertexArrays(1, &sb->vao);
	glDeleteBuffers(1, &sb->vbo);
	glDeleteBuffers(1, &sb->ubo);
	glDeleteProgram(sb->default_effect.program);
	glDeleteTextures(1, &sb->default_texture);
}

spritebatch_effect_t spritebatch_create_effect(const char* vertex, const char* fragment) {
	spritebatch_effect_t effect;
	GLuint program = glutil_create_program(
		vertex != NULL ? vertex : ASSET_SHADER_VERTEX,
		fragment != NULL ? fragment : ASSET_SHADER_FRAGMENT);

	effect.program = program;

	effect.indexes.UNImat= glGetUniformLocation(program, "UNImat");
	effect.indexes.BLKitems = glGetUniformBlockIndex(program, "BLKitems");
	glUniformBlockBinding(program, effect.indexes.BLKitems, OPENGLBLOCKBINDING_SPRITEBATCH);
	glProgramUniform1i(program, glGetUniformLocation(effect.program, "UNItex0"), 0);

	return effect;
}
