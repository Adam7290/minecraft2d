#include "game.h"
#include "assets.h"
#include "layer.h"
#include "util/mat.h"
#include "util/spritebatch.h"
#include "util/glutil.h"
#include "util/inputmgr.h"
#include "constants.h"
#include "comps/player.h"
#include "comps/humanoid.h"
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_assert.h>

static void _recalc_proj(mat_t* proj, SDL_Window* window) {
	int w, h;
	SDL_GetWindowSizeInPixels(window, &w, &h);

	float ratio = h / (float)w;
	float scale = CHUNK_SIZE;

	*proj = MAT_IDENTITY;
	mat_ortho(proj, -scale/2.0, scale/2.0, -scale/2.0 * ratio, scale/2.0 * ratio, 0, 1);
}

static void _init(worldlayer_t* layer) {
	layer->oglobjs.tilestex = glutil_create_texture_png(ASSET_TILES_PNG_SIZE, ASSET_TILES_PNG, GL_NEAREST);
	layer->oglobjs.playertex = glutil_create_texture_png(ASSET_PLAYER_PNG_SIZE, ASSET_PLAYER_PNG, GL_NEAREST);
	_recalc_proj(&layer->proj, g_game->window);

	entitypool_init(&layer->pool, 1024, layer);
	
	entitypool_t* pool = &layer->pool;
	entityid_t ent = entitypool_create(pool, "Local Player");
	entitypool_add_comp(pool, ent, COMP_PLAYER, &(compplayer_t){
		.walkspeed = 8,
	});

	entityid_t ent2 = entitypool_create(pool, "Second Local Player");
	entitypool_add_comp(pool, ent2, COMP_TRANSFORM, &(comptransform_t){
		.pos = { 2, 2 }
	});
	entitypool_add_comp(pool, ent2, COMP_PLAYER, &(compplayer_t){
		.walkspeed = 16,
	});
}

static void _deinit(worldlayer_t* layer) {
	entitypool_deinit(&layer->pool);
	chunkmap_destroy(&layer->chunkmap);

	glDeleteTextures(1, &layer->oglobjs.playertex);
	glDeleteTextures(1, &layer->oglobjs.tilestex);
}

static void _sdlevent(worldlayer_t* world, SDL_Event* ev) {
	if (ev->type == SDL_EVENT_WINDOW_RESIZED) {
		_recalc_proj(&world->proj, g_game->window);
	}
}

static void _update(worldlayer_t* layer, const gametime_t* time) {
	entitypool_update(&layer->pool, time);
}

static void _render_tile(tileid_t tile, spritebatch_t* sb, tilepos_t pos, float light_level, bool bg) {
	SDL_Rect tile_uv = TILE_SPRITERECTS[tile];

	// If the src rect has no area than it wasn't defined in the array, so we skip rendering this tile
	if (tile_uv.w == 0) {
		return;
	}

	if (bg == true) {
		light_level *= 0.75;
	}

	spritebatch_add(sb, &(sprite_t){
		.pos = &(SDL_FPoint){ pos.x, pos.y },
		.size = &(SDL_FPoint){ 1, 1 },
		.src = &tile_uv,
		.color = &(SDL_FColor){ light_level, light_level, light_level, 1.0 },
	});
}

static void _render_chunk(const chunkmap_t* chunkmap, const chunk_t* chunk, spritebatch_t* sb) {
	tilepos_t chunk_tilepos = chunkpos_to_tilepos(chunk->pos);

	for (int x = 0; x < CHUNK_SIZE; x++) {
	for (int y = 0; y < CHUNK_SIZE; y++) {
		int index = x + y * CHUNK_SIZE;

		tileid_t fg_tile = chunk->fg_tiles[index];
		SDL_assert_paranoid(fg_tile < TILEID_COUNT);
		tileid_t bg_tile = chunk->bg_tiles[index];
		SDL_assert_paranoid(bg_tile < TILEID_COUNT);

		SDL_assert_paranoid(chunk->light_levels[index] <= LIGHTING_MAX_LEVEL);
		float light_level = (float)chunk->light_levels[index] / LIGHTING_MAX_LEVEL;
		tilepos_t pos = pos_add(chunk_tilepos, (localtilepos_t){ x, y });

		if (fg_tile == TILEID_NONE) {
			_render_tile(bg_tile, sb, pos, light_level, true);
		}
		_render_tile(fg_tile, sb, pos, light_level, false);
	}}
}
static void _render(worldlayer_t* layer, const gametime_t* time) {
	spritebatch_t* sb = g_game->spritebatch;
	chunkmap_t* chunkmap = &layer->chunkmap;

	// Render sky
	glClearColor(135 / 255.0, 206 / 255.0, 235 / 255.0, 1);

	// Render tiles
	spritebatch_begin(sb, &(spritebatch_params_t){
		.mat = layer->proj,
		.tex = layer->oglobjs.tilestex,
	}); {
		for (hashmap_node_t* node = hashmap_iter_begin(&chunkmap->header); node != NULL; node = hashmap_iter_next(&chunkmap->header, node)) {
			chunk_t* chunk = (chunk_t*)node;
			_render_chunk(chunkmap, chunk, sb);
		}
	} spritebatch_end(sb);

	entitypool_render(&layer->pool, time);
}

const layerdef_t LAYERDEF_WORLD = (layerdef_t){
	.vtable = {
		.init = (void*)_init,
		.deinit = (void*)_deinit,
		.sdlevent = (void*)_sdlevent,
		.update = (void*)_update,
		.render = (void*)_render,
	},
	.memory_len = sizeof(worldlayer_t),
};
