#pragma once
#include "world/entity.h"
#include "world/pos.h"

typedef enum side_t {
	SIDE_RIGHT,
	SIDE_LEFT,
	SIDE_COUNT,
} side_t;

typedef struct comptransform_t {
	compheader_t _header;
	tileposf_t pos; 
	tileposf_t origin;
	tileposf_t size;
	side_t side;
	float rot;
} comptransform_t;

tileposf_t transform_calc_pos(const comptransform_t* transform);
