#pragma once

#include "world/world.h"
#include <external/nuklear.h>

void dbgmenu_render(bool* open, const bool* keyboard_keys, struct nk_context* nkctx, world_t* world);
