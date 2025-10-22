#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_surface.h>
#include <stddef.h>
#include <stdlib.h>
#include <float.h>

#include <GL/glew.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_assert.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_opengl.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3_image/SDL_image.h>

#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#define NK_TRUETYPE_IMPLEMENTATION
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_IMPLEMENTATION
#include <external/nuklear/nuklear.h>

#define NK_SDL3_GL3_IMPLEMENTATION
#include <external/nuklear/demo/sdl3_opengl3_opengles3/nuklear_sdl3_ogl3.h>

#include "render/chunk_renderer.h"
#include "util/mat.h"
#include "util/spritebatch.h"
#include "util/gametime.h"
#include "util/glutil.h"
#include "world/lighting.h"
#include "world/pos.h"
#include "world/world.h"
#include "world/player.h"
#include "world/chunkloader.h"
#include "tile/settings.h"

static const uint8_t _ASSET_PLAYER_SPRITESHEET[] = (uint8_t[]){
#include "assets/player.png.inc"
}; 

typedef struct humanoid_sprite_rects_t {
	const struct {
		const SDL_Rect HEAD;
		const SDL_Rect TORSO;
		const SDL_Rect OUTSIDE_ARM;
		const SDL_Rect INSIDE_ARM;
		const SDL_Rect OUTSIDE_LEG;
		const SDL_Rect INSIDE_LEG;
	} SIDE[HUMANOID_SIDE_COUNT];
} humanoid_sprite_rects_t;

// TODO: Finish left side rects
static const humanoid_sprite_rects_t PLAYER_SPRITES = {
	.SIDE[HUMANOID_SIDE_RIGHT] = {
		.HEAD = { 0, 48, 8, 8 },
		.TORSO = { 16, 32, 4, 12 },
		.OUTSIDE_ARM = { 40, 32, 4, 12 },
		.INSIDE_ARM = { 40, 0, 4, 12 },
		.OUTSIDE_LEG = { 0, 32, 4, 12 },
		.INSIDE_LEG = { 24, 0, 4, 12 },
	},
	.SIDE[HUMANOID_SIDE_LEFT] = {
		.HEAD = { 16, 48, 8, 8 },
		.TORSO = { 16, 32, 4, 12 },
		.OUTSIDE_ARM = { 40, 32, 4, 12 },
		.INSIDE_ARM = { 40, 0, 4, 12 },
		.OUTSIDE_LEG = { 16, 0, 4, 12 },
		.INSIDE_LEG = { 24, 0, 4, 12 },
	},
};

struct {
	SDL_Window* window;
	SDL_GLContext glctx;
	spritebatch_t spritebatch;
	chunk_renderer_t chunk_renderer;

	struct nk_context* nkctx;

	gametime_t time;
	world_t* world;

	GLuint player_texture;
} game;

void dbgmenu_render(bool* open, struct nk_context* nkctx, player_t* player) {
	static const nk_flags NK_FLAGS = NK_WINDOW_SCALABLE | NK_WINDOW_TITLE | NK_WINDOW_CLOSABLE | NK_WINDOW_MOVABLE | NK_WINDOW_BORDER;

	if (*open == true) {
		if (nk_begin(nkctx, "Debug Menu", (struct nk_rect){ 0, 0, 250, 250 }, NK_FLAGS) == true) {
			if (nk_tree_push(nkctx, NK_TREE_TAB, "Player", NK_MINIMIZED)) {
				if (player != NULL) {
					nk_layout_row_dynamic(nkctx, 0, 3);
					nk_label(nkctx, "Player Pos:", NK_TEXT_LEFT);
					nk_property_float(nkctx, "#", FLT_MIN, &player->pos.x, FLT_MAX, 1, 1);
					nk_property_float(nkctx, "#", FLT_MIN, &player->pos.y, FLT_MAX, 1, 1);
				} else {
					nk_label(nkctx, "No player", NK_TEXT_LEFT);
				}
				nk_tree_pop(nkctx);
			}
		} else {
			*open = false;
		}
		nk_end(nkctx);
	}
}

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
	glDebugMessageCallback((GLDEBUGPROC)glutil_debug_callback, NULL);

	game.nkctx = nk_sdl_init(game.window);
	{ struct nk_font_atlas* atlas;
		nk_sdl_font_stash_begin(&atlas);
		nk_sdl_font_stash_end();
	}
	
	spritebatch_init(&game.spritebatch);
	chunk_renderer_init(&game.chunk_renderer);

	game.world = malloc(sizeof(world_t)); memset(game.world, 0, sizeof(world_t));
	hashmap_init(&game.world->chunks.header, sizeof(chunk_t), sizeof(game.world->chunks.nodes), game.world->chunks.nodes);

	game.player_texture = glutil_create_texture_png(sizeof(_ASSET_PLAYER_SPRITESHEET), _ASSET_PLAYER_SPRITESHEET, GL_NEAREST);

	player_t player = {
		.pos = { 0, 5 },
		.size = { 1, 2 },
		.origin = { 0.5, 0 },
		.walkspeed = 6,
	};

	bool should_close = false;
	while (should_close == false) {
		// POLL SDL EVENTS //
		nk_input_begin(game.nkctx);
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

			nk_sdl_handle_event(&e);
		}}
		nk_sdl_handle_grab();
		nk_input_end(game.nkctx);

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

			const SDL_FPoint HEAD_SIZE = { 8.0 / 16.0, 8.0 / 16.0 };
			const SDL_FPoint TORSO_SIZE = { 4.0 / 16.0, 12.0 / 16.0 };
			const SDL_FPoint ARM_SIZE = TORSO_SIZE;
			const SDL_FPoint LEG_SIZE = TORSO_SIZE;

			humanoid_side_t dir = player.direction;

			// INSIDE ARM 
			spritebatch_add(&game.spritebatch, &(sprite_t){
				.pos = &(SDL_FPoint){ player.pos.x, player.pos.y + 2 - HEAD_SIZE.y },
				.size = &TORSO_SIZE,
				.origin = &(SDL_FPoint){ 0.5, 1 },
				.src = &PLAYER_SPRITES.SIDE[dir].INSIDE_ARM,
				.rot = -player.armswing.rotation,
			});

			// INSIDE LEG 
			spritebatch_add(&game.spritebatch, &(sprite_t){
				.pos = &(SDL_FPoint){ player.pos.x, player.pos.y + 2 - HEAD_SIZE.y - TORSO_SIZE.y },
				.size = &TORSO_SIZE,
				.origin = &(SDL_FPoint){ 0.5, 1 },
				.src = &PLAYER_SPRITES.SIDE[dir].INSIDE_LEG,
				.rot = -player.armswing.rotation,
			});
			
			// TORSO 
			spritebatch_add(&game.spritebatch, &(sprite_t){
				.pos = &(SDL_FPoint){ player.pos.x, player.pos.y + 2 - HEAD_SIZE.y },
				.size = &TORSO_SIZE,
				.origin = &(SDL_FPoint){ 0.5, 1 },
				.src = &PLAYER_SPRITES.SIDE[dir].TORSO,
			});

			// OUTSIDE ARM 
			spritebatch_add(&game.spritebatch, &(sprite_t){
				.pos = &(SDL_FPoint){ player.pos.x, player.pos.y + 2 - HEAD_SIZE.y },
				.size = &TORSO_SIZE,
				.origin = &(SDL_FPoint){ 0.5, 1 },
				.src = &PLAYER_SPRITES.SIDE[dir].OUTSIDE_ARM,
				.rot = player.armswing.rotation,
			});

			// OUTSIDE LEG 
			spritebatch_add(&game.spritebatch, &(sprite_t){
				.pos = &(SDL_FPoint){ player.pos.x, player.pos.y + 2 - HEAD_SIZE.y - TORSO_SIZE.y },
				.size = &TORSO_SIZE,
				.origin = &(SDL_FPoint){ 0.5, 1 },
				.src = &PLAYER_SPRITES.SIDE[dir].OUTSIDE_LEG,
				.rot = player.armswing.rotation,
			});

			// HEAD
			spritebatch_add(&game.spritebatch, &(sprite_t){
				.pos = &(SDL_FPoint){ player.pos.x, player.pos.y + 2 },
				.size = &HEAD_SIZE,
				.origin = &(SDL_FPoint){ 0.5, 1 },
				.src = &PLAYER_SPRITES.SIDE[dir].HEAD,
			});

		} spritebatch_end(&game.spritebatch);

		static bool dbgmenu_open = true;
		dbgmenu_render(&dbgmenu_open, game.nkctx, &player);
		nk_sdl_render(NK_ANTI_ALIASING_ON, 512 * 1024, 128 * 1024);

		SDL_GL_SwapWindow(game.window);
	}

	free(game.world);

	nk_sdl_shutdown();

	spritebatch_destroy(&game.spritebatch);
	chunk_renderer_destroy(&game.chunk_renderer);
	glDeleteTextures(1, &game.player_texture);

	SDL_GL_DestroyContext(game.glctx);
	SDL_DestroyWindow(game.window);
	SDL_Quit();
	return 0;
}
