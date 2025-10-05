#pragma once

#include "world/pos.h"
#include "tile/tileid.h"

typedef struct worldgen_result_t {
	tileid_t fg;
	tileid_t bg;
} worldgen_result_t;

worldgen_result_t worldgen_basic(tilepos_t pos);
