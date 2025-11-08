#include "transform.h"

tileposf_t transform_calc_pos(const comptransform_t* transform) {
	return tileposf_add(
		transform->pos,
		tileposf_mul(
			transform->size,
			transform->origin
		)
	);
}

const compdef_t COMPDEF_TRANSFORM = {
	.vtable = {
	},
	.mem_length = sizeof(comptransform_t),
};
