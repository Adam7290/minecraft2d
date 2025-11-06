#pragma once
#include "world/entity.h"
#include "world/pos.h"

typedef struct comptransform_t {
	compheader_t _header;
	tileposf_t pos;
	tileposf_t origin;
	float rot;
} comptransform_t;
