#include "glutil.h"

#include <GL/glew.h>
#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_assert.h>
#include <SDL3/SDL_log.h>
#include <SDL3_image/SDL_image.h>

GLuint glutil_create_program(const GLchar* vertsrc, const GLchar* fragsrc) {
	GLint success = true;

	GLuint prog = glCreateProgram();
	GLuint vert = glCreateShader(GL_VERTEX_SHADER);
	GLuint frag = glCreateShader(GL_FRAGMENT_SHADER);

	glShaderSource(vert, 1, &vertsrc, NULL);
	glCompileShader(vert);

	glShaderSource(frag, 1, &fragsrc, NULL);
	glCompileShader(frag);

	// Basically just repeat error checking for both vert and frag
	for (int i = 0; i < 2; i++) {
		GLuint shader = i == 0 ? vert : frag;
		glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
		if (success != GL_TRUE) {
			GLchar logbuf[1024];
			GLsizei length;
			
			const char* stage_name = shader == vert ? "Vertex" : "Fragment";
			glGetShaderInfoLog(shader, sizeof(logbuf), &length, logbuf);
			SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s shader failed to compile: %s", stage_name, logbuf);
			goto error;
		}
	}

	glAttachShader(prog, vert);
	glAttachShader(prog, frag);
	glLinkProgram(prog);

	glGetProgramiv(prog, GL_LINK_STATUS, &success);
	if (success != GL_TRUE) {
		GLchar logbuf[1024];
		GLsizei length;
		glGetProgramInfoLog(prog, sizeof(logbuf), &length, logbuf);
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Shader program failed to link: %s", logbuf);
		goto error;
	}

	glDeleteShader(vert);
	glDeleteShader(frag);

	return prog;

error:
	glDeleteShader(vert);
	glDeleteShader(frag);
	glDeleteProgram(prog);
	return 0;
}

GLuint glutil_create_texture_png(GLsizei buflen, const uint8_t* buf, GLenum filter) {
	GLuint tex;
	glGenTextures(1, &tex);

	glBindTexture(GL_TEXTURE_2D, tex); {
		SDL_IOStream* io = SDL_IOFromConstMem(buf, buflen);
		SDL_Surface* sf = IMG_Load_IO(io, true);
		SDL_assert(sf != NULL);

		if (sf->format != SDL_PIXELFORMAT_RGBA32) {
			SDL_Surface* newsf = SDL_ConvertSurface(sf, SDL_PIXELFORMAT_RGBA32);
			SDL_assert(newsf != NULL);
			SDL_DestroySurface(sf);
			sf = newsf;
		}

		SDL_FlipSurface(sf, SDL_FLIP_VERTICAL);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, sf->w, sf->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, sf->pixels);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
		glGenerateMipmap(GL_TEXTURE_2D);
		SDL_DestroySurface(sf);
	} glBindTexture(GL_TEXTURE_2D, 0);

	return tex;
}

void glutil_debug_callback(GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* msg, const void* userdata) {
	SDL_LogDebug(SDL_LOG_CATEGORY_APPLICATION, "OpenGL Log: %s", msg);
}
