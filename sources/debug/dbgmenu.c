#include "dbgmenu.h"
#include "external/nuklear.h"
#include "world/pos.h"
#include "world/tile.h"
#include "world/world.h"
#include <float.h>
#include <SDL3/SDL_keyboard.h>

const SDL_Scancode DEBUG_MENU_KEY = SDL_SCANCODE_F3;

void dbgmenu_render(bool* open, const bool* keyboard_keys, struct nk_context* nkctx, world_t* world) {
	static const nk_flags NK_FLAGS = NK_WINDOW_SCALABLE | NK_WINDOW_TITLE | NK_WINDOW_CLOSABLE | NK_WINDOW_MOVABLE | NK_WINDOW_BORDER;
	static bool s_key_down_last_frame = false;
	if (s_key_down_last_frame == false && keyboard_keys[DEBUG_MENU_KEY] == true) {
		*open = !*open;
	}
	s_key_down_last_frame = keyboard_keys[DEBUG_MENU_KEY];

	if (*open == true) {
		if (nk_begin(nkctx, "Debug Menu", (struct nk_rect){ 0, 0, 500, 500 }, NK_FLAGS) == true) {
			if (nk_tree_push(nkctx, NK_TREE_TAB, "Player", NK_MAXIMIZED)) {
				player_t* player = world->player;
				if (player != NULL) {
					{ // Read-Write stats
						nk_layout_row_dynamic(nkctx, 0, 2);
						nk_property_float(nkctx, "Pos X", FLT_MIN, &player->pos.x, FLT_MAX, 0.1, 1);
						nk_property_float(nkctx, "Pos Y", FLT_MIN, &player->pos.y, FLT_MAX, 0.1, 1);

						nk_layout_row_dynamic(nkctx, 0, 2);
						nk_property_float(nkctx, "Walk Speed", 0, &player->walkspeed, FLT_MAX, 0.1, 1);
						nk_property_float(nkctx, "Jump Power", 0, &player->jumppower, FLT_MAX, 0.1, 1);
					}

					{ // Read-Only Stats
						tilepos_t playerpos = tileposf_to_tilepos(player->pos);
						nk_layout_row_dynamic(nkctx, 0, 1);
						nk_labelf(nkctx, NK_TEXT_LEFT, "Tile Pos: (%i, %i)", playerpos.x, playerpos.y);

						chunkpos_t chunkpos = tileposf_to_chunkpos(player->pos);
						tilepos_t chunktilepos = chunkpos_to_tilepos(chunkpos);
						nk_layout_row_dynamic(nkctx, 0, 2);
						nk_labelf(nkctx, NK_TEXT_LEFT, "Chunk Pos: (%i, %i)", chunkpos.x, chunkpos.y);
						nk_labelf(nkctx, NK_TEXT_LEFT, "Chunk Tile Pos: (%i, %i)", chunktilepos.x, chunktilepos.y);

						localtilepos_t localtilepos = tilepos_to_localtilepos(tileposf_to_tilepos(player->pos));
						nk_layout_row_dynamic(nkctx, 0, 1);
						nk_labelf(nkctx, NK_TEXT_LEFT, "Local Tile Pos: (%i, %i)", localtilepos.x, localtilepos.y);

						tileid_t fg = TILEID_NONE;
						world_try_get_tile(world, player->pos, true, &fg);
						tileid_t bg = TILEID_NONE;
						world_try_get_tile(world, player->pos, true, &bg);
						tileid_t stepping_on = TILEID_NONE;
						world_try_get_tile(world, (tileposf_t){ player->pos.x, player->pos.y - 0.01 }, true, &stepping_on);

						nk_layout_row_dynamic(nkctx, 0, 2);
						nk_labelf(nkctx, NK_TEXT_LEFT, "FG Tile: %s", TILE_DISPLAY_NAMES[fg]);
						nk_labelf(nkctx, NK_TEXT_LEFT, "BG Tile: %s", TILE_DISPLAY_NAMES[bg]);

						nk_layout_row_dynamic(nkctx, 0, 2);
						nk_labelf(nkctx, NK_TEXT_LEFT, "Stepping Tile: %s", TILE_DISPLAY_NAMES[stepping_on]);

					}
				} else {
					nk_label(nkctx, "No player", NK_TEXT_LEFT);
				}
				nk_tree_pop(nkctx);
			}
		} else {
			*open = false;
		}
		nk_end(nkctx);
	} else {
	}
}
