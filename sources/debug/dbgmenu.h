#pragma once

#include "world/player.h"
#include <external/nuklear.h>

void dbgmenu_render(bool* open, struct nk_context* nkctx, player_t* player);
