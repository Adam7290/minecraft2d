#include "dbgmenu.h"
#include <float.h>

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
