#include <SDL3/SDL_keyboard.h>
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
#include "tile/tileid.h"
#include "util/glutil.h"
#include "util/mat.h"
#include "util/spritebatch.h"
#include "util/gametime.h"
#include "world/lighting.h"
#include "world/pos.h"
#include "world/world.h"
#include "world/chunkloader.h"

static const uint8_t _ASSET_PLAYER_SPRITESHEET[] = (uint8_t[]){
#include "assets/player.png.inc"
}; static const SDL_Rect _PLAYER_HEAD_SRCRECT = { 8, 48, 8, 8 };

void gl_debug_callback(GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* msg, const void* userdata) {
	SDL_LogDebug(SDL_LOG_CATEGORY_APPLICATION, "OpenGL Log: %s", msg);
}

typedef struct inputframe_t {
	bool left: 1;
	bool right: 1;
	bool jump : 1;
} inputframe_t;

typedef struct player_t {
	tileposf_t pos;
	SDL_FPoint size;
	SDL_FPoint origin;
	float walkspeed;

	struct {
		float walkvel;
		float gravvel;
	} physics;
} player_t;

void inputframe_get(inputframe_t* input, const bool* keyboard) {
	input->left = keyboard[SDL_SCANCODE_A];
	input->right = keyboard[SDL_SCANCODE_D];
	input->jump = keyboard[SDL_SCANCODE_SPACE];
}

bool world_is_solid_tile(const world_t* world, tileposf_t pos) {
	tileid_t tile;
	if (world_try_get_tile(world, pos, true, &tile) == false) {
		return true;
	}
	if (tile != TILEID_NONE) {
		return true;
	}
	return false;
}

void player_physical_move(player_t* player, const world_t* world, tileposf_t dir) {
	tileposf_t new_pos = tileposf_add(player->pos, dir);

	tileposf_t bottomleft = tileposf_sub(player->pos, player->origin);
	float left = bottomleft.x;
	float right = left + player->size.x;
	float bottom = bottomleft.y;
	float top = bottomleft.y + player->size.y;
	tileposf_t bottomright = { right, bottom };
	tileposf_t topright = { right, top };
	tileposf_t topleft = { left, top };

	const float margin = 0.1;
	if (dir.y != 0) {
		if (dir.y > 0) {
			if (world_is_solid_tile(world, (tileposf_t){ topleft.x + margin, topleft.y + dir.y}) == true || world_is_solid_tile(world, (tileposf_t){ topright.x - margin, topright.y + dir.y} ) == true) {
				new_pos.y = SDL_floorf(new_pos.y) + player->origin.y;
			}
		} else {
			if (world_is_solid_tile(world, (tileposf_t){ bottomleft.x + margin, bottomleft.y + dir.y}) == true || world_is_solid_tile(world, (tileposf_t){ bottomright.x - margin, bottomright.y + dir.y} ) == true) {
				new_pos.y = SDL_ceilf(new_pos.y) - player->origin.y;
			}
		}
	} 

	if (dir.x != 0) {
		if (dir.x > 0) {
			if (world_is_solid_tile(world, (tileposf_t){ bottomright.x + dir.x, bottomright.y + margin }) == true || world_is_solid_tile(world, (tileposf_t){ topright.x - dir.x, topright.y - margin}) == true) {
				new_pos.x = SDL_floorf(new_pos.x) + player->origin.x;
			}
		} else {
			if (world_is_solid_tile(world, (tileposf_t){ bottomleft.x + dir.x, bottomleft.y + margin }) == true || world_is_solid_tile(world, (tileposf_t){ topleft.x - dir.x, topleft.y - margin}) == true) {
				new_pos.x = SDL_ceilf(new_pos.x) - player->origin.x;
			}
		}
	}

	player->pos = new_pos;
	return;
}

float util_lerp(float a, float b, float t) {
	float result = a + t * (b - a);
	// if (SDL_fabsf(a - result) < 0.1) { return a; }
	// if (SDL_fabsf(b - result) < 0.1) { return b; }
	return result;
}

const float GRAVITY = -12;
void player_update(player_t* player, const world_t* world, const gametime_t* time, const inputframe_t* inputs) {
	// Check if on ground
	const float margin = 0.1;
	const float checkdist = 0.001;
	bool onground; {
		tileposf_t origin = tileposf_sub(player->pos, player->origin);
		onground = world_is_solid_tile(world, (tileposf_t){ origin.x + margin, origin.y - checkdist }) == true || world_is_solid_tile(world, (tileposf_t){ origin.x + player->size.x - margin, origin.y - checkdist }) == true;
	}

	// Do gravity
	const float gravaccel = 10;
	const float gravdecel = 20;
	if (onground == false) {
		if (player->physics.gravvel > 1) {
			player->physics.gravvel = util_lerp(player->physics.gravvel, 0, gravdecel * time->delta);
		} else {
			player->physics.gravvel = util_lerp(player->physics.gravvel, GRAVITY, gravaccel * time->delta);
		}
	} else {
		player->physics.gravvel = 0;
	}

	// Do jump
	if (inputs->jump == true) {
		player->physics.gravvel = 10;
	}

	// Process left right inputs
	const float walkaccel = 20;
	const float walkdeccel = 30;
	const float airwalkaccel = walkaccel * 0.25;
	const float airwalkdeccel = walkdeccel * 0.25;
	if (inputs->left == true) {
		player->physics.walkvel = util_lerp(player->physics.walkvel, -player->walkspeed, (onground ? walkaccel : airwalkaccel) * time->delta);
	} else if (inputs->right == true) {
		player->physics.walkvel = util_lerp(player->physics.walkvel, player->walkspeed, (onground ? walkaccel : airwalkaccel) * time->delta);
	} else {
		player->physics.walkvel = util_lerp(player->physics.walkvel, 0, (onground ? walkdeccel : airwalkdeccel) * time->delta);
	}


	tileposf_t velocity = {
		player->physics.walkvel,
		player->physics.gravvel,
	};
	player_physical_move(player, world, tileposf_mul(velocity, (tileposf_t){ time->delta, time->delta })); 
	SDL_Log("Velocity: (%f, %f)", velocity.x, velocity.y);
}

struct {
	SDL_Window* window;
	SDL_GLContext glctx;
	spritebatch_t spritebatch;
	chunk_renderer_t chunk_renderer;

	gametime_t time;
	world_t* world;

	GLuint player_texture;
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
	chunk_renderer_init(&game.chunk_renderer);

	game.world = malloc(sizeof(world_t)); memset(game.world, 0, sizeof(world_t));
	hashmap_init(&game.world->chunks.header, sizeof(chunk_t), sizeof(game.world->chunks.nodes), game.world->chunks.nodes);

	game.player_texture = glutil_create_texture_png(sizeof(_ASSET_PLAYER_SPRITESHEET), _ASSET_PLAYER_SPRITESHEET, GL_NEAREST);

	player_t player = {
		.pos = { 0, 5 },
		.size = { 1, 1 },
		.origin = { 0.5, 0 },
		.walkspeed = 16,
	};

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
				}
			}
		}}

		inputframe_t inputframe; inputframe_get(&inputframe, SDL_GetKeyboardState(NULL));

		// UPDATING //
		gametime_update(&game.time);
		player_update(&player, game.world, &game.time, &inputframe);
		chunkloader_update(game.world, tilepos_to_chunkpos((tilepos_t){ player.pos.x, player.pos.y }), 2);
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
			mat_trans(&view, -player.pos.x - 0.5, -player.pos.y - 0.5);
		}
		mat_t mat; {
			mat = view;
			mat_mul(&mat, &proj);
		}

		chunk_renderer_render(&game.chunk_renderer, game.world, &game.spritebatch, &mat);
		
		spritebatch_begin(&game.spritebatch, &(spritebatch_params_t){
			.mat = mat,
			.tex = game.player_texture
		}); {

			tileposf_t transformed = tileposf_sub(player.pos, tileposf_mul(player.size, player.origin));
			spritebatch_add(&game.spritebatch, &(sprite_t){
				.pos = &transformed,
				.size = &player.size,
				.src = &_PLAYER_HEAD_SRCRECT,
			});

		} spritebatch_end(&game.spritebatch);

		SDL_GL_SwapWindow(game.window);
	}

	free(game.world);

	spritebatch_destroy(&game.spritebatch);
	chunk_renderer_destroy(&game.chunk_renderer);
	glDeleteTextures(1, &game.player_texture);

	SDL_GL_DestroyContext(game.glctx);
	SDL_DestroyWindow(game.window);
	SDL_Quit();
	return 0;
}
