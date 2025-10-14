#include <SDL3/SDL_log.h>
#include <SDL3/SDL_surface.h>
#include <stddef.h>
#include <stdlib.h>

#include <GL/glew.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_assert.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_opengl.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3_image/SDL_image.h>

#include "render/chunk_renderer.h"
#include "util/glutil.h"
#include "util/mat.h"
#include "util/spritebatch.h"
#include "util/gametime.h"
#include "world/lighting.h"
#include "world/pos.h"
#include "world/world.h"

const uint8_t ASSET_TEXTURE_TILES[] = {
#include "assets/tiles.png.inc"
};

void gl_debug_callback(GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* msg, const void* userdata) {
	SDL_LogDebug(SDL_LOG_CATEGORY_APPLICATION, "OpenGL Log: %s", msg);
}

void chunkloader_update(world_t* world, chunkpos_t player_chunkpos, int load_dist) {
	// Load chunks
	for (int relx = -load_dist; relx <= load_dist; relx++) {
	for (int rely = -load_dist; rely <= load_dist; rely++) {
		chunkpos_t relchunk = pos_add(player_chunkpos, (chunkpos_t){ relx, rely });
		world_load_chunk(world, relchunk);
	}}

	// Unload chunks
	for (hashmap_node_t* node = hashmap_iter_begin(&world->chunks.header); node != NULL; node = hashmap_iter_next(&world->chunks.header, node)) {
		chunk_t* chunk = (chunk_t*)node;
		chunkpos_t rel = pos_sub(chunk->pos, player_chunkpos);
		if (SDL_abs(rel.x) > load_dist || SDL_abs(rel.y) > load_dist) {
			world_unload_chunk(world, chunk);
		}
	}
}

struct {
	SDL_Window* window;
	SDL_GLContext glctx;
	spritebatch_t spritebatch;
	GLuint tiles_texture;

	gametime_t time;
	world_t* world;
} game;

int main() {
	memset(&game, 0, sizeof(game));

	SDL_Init(SDL_INIT_VIDEO);

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
	SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

	game.window = SDL_CreateWindow("Minecraft 2D", 1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_OPENGL);

	game.glctx = SDL_GL_CreateContext(game.window);
	SDL_GL_MakeCurrent(game.window, game.glctx);

	glewInit();

	glEnable(GL_DEBUG_OUTPUT);
	glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
	glDebugMessageCallback((GLDEBUGPROC)gl_debug_callback, NULL);

	spritebatch_init(&game.spritebatch);
	game.tiles_texture = glutil_create_texture_png(sizeof(ASSET_TEXTURE_TILES), ASSET_TEXTURE_TILES, GL_NEAREST);

	game.world = malloc(sizeof(world_t)); memset(game.world, 0, sizeof(world_t));
	hashmap_init(&game.world->chunks.header, sizeof(chunk_t), sizeof(game.world->chunks.nodes), game.world->chunks.nodes);

	tileposf_t player_pos = { 0, 0 };

	bool should_close = false;
	while (should_close == false) {
		// POLL SDL EVENTS //
		{ SDL_Event e; while (SDL_PollEvent(&e) == true) {
			switch (e.type) {
			case SDL_EVENT_QUIT:
				should_close = true;
				break;

			case SDL_EVENT_KEY_DOWN:
				switch (e.key.key) {
				case SDLK_Q:
					SDL_PushEvent(&(SDL_Event){.type = SDL_EVENT_QUIT });
					break;

				case SDLK_UP:
				case SDLK_W:
					player_pos.y += 1;
					break;

				case SDLK_DOWN:
				case SDLK_S:
					player_pos.y -= 1;
					break;

				case SDLK_LEFT:
				case SDLK_A:
					player_pos.x -= 1;
					break;

				case SDLK_RIGHT:
				case SDLK_D:
					player_pos.x += 1;
					break;
				}
			}
		}}

		// UPDATING //
		gametime_update(&game.time);
		chunkloader_update(game.world, tilepos_to_chunkpos((tilepos_t){ player_pos.x, player_pos.y }), 2);
		lighting_calculate_dirty(game.world);

		// RENDERING //
		glClearColor(135 / 255.0, 206 / 255.0, 235 / 255.0, 1);
		glClear(GL_COLOR_BUFFER_BIT);

		mat_t proj = MAT_IDENTITY; {
			int scale = CHUNK_SIZE;
			int w, h;
			SDL_GetWindowSizeInPixels(game.window, &w, &h);
			float ratio = h / (float)w;
			mat_ortho(&proj, -scale/2.0, scale/2.0, -scale/2.0 * ratio, scale/2.0 * ratio, 0, 1);
			glViewport(0, 0, w, h);
		}
		mat_t view = MAT_IDENTITY; {
			mat_trans(&view, -player_pos.x, -player_pos.y);
		}
		mat_t mat; {
			mat = view;
			mat_mul(&mat, &proj);
		}

		spritebatch_t* sb = &game.spritebatch;
		world_t* world = game.world;

		spritebatch_begin(sb, &(spritebatch_params_t){
			.mat = proj,
		}); {

			spritebatch_add(sb, &(sprite_t){
				.size = &(SDL_FPoint){ 1, 1 },
			});

		} spritebatch_end(sb);
		for (hashmap_node_t* node = hashmap_iter_begin(&world->chunks.header); node != NULL; node = hashmap_iter_next(&world->chunks.header, node)) {
			chunk_t* chunk = (chunk_t*)node;
			render_chunk(chunk, sb, game.tiles_texture, &mat);
		}

		SDL_GL_SwapWindow(game.window);
	}

	free(game.world);

	glDeleteTextures(1, &game.tiles_texture);
	spritebatch_destroy(&game.spritebatch);

	SDL_GL_DestroyContext(game.glctx);
	SDL_DestroyWindow(game.window);
	SDL_Quit();
	return 0;
}
