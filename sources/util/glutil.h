#pragma once

#include <GL/glew.h>

typedef enum opengl_block_binding_t {
	OPENGLBLOCKBINDING_SPRITEBATCH,
	OPENGLBLOCKBINDING_COUNT,
} opengl_block_binding_t;

GLuint glutil_create_program(const GLchar* vertsrc, const GLchar* fragsrc);
GLuint glutil_create_texture_png(GLsizei buflen, const uint8_t* buf, GLenum filter);
void glutil_debug_callback(GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* msg, const void* userdata);
