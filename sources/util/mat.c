#include "mat.h"

const mat_t MAT_IDENTITY = { .arr = {
	1, 0, 0, 0,
	0, 1, 0, 0,
	0, 0, 1, 0,
	0, 0, 0, 1,
}};

void mat_mul(mat_t* m0, const mat_t* m1) {
	mat_t tmp;
	for (int x = 0; x < 4; x++) {
		for (int y = 0; y < 4; y++) {
			float sum = 0;
			for (int i = 0; i < 4; i++) {
				sum += m0->arr2d[x][i] * m1->arr2d[i][y];
			}
			tmp.arr2d[x][y] = sum;
		}
	}
	*m0 = tmp;
}

void mat_trans(mat_t* m0, float x, float y) {
	mat_mul(m0, &(mat_t){ .arr = {
		1, 0, 0, 0,
		0, 1, 0, 0,
		0, 0, 1, 0,
		x, y, 0, 1
	}});
}

void mat_scale(mat_t* m0, float x, float y) {
	mat_mul(m0, &(mat_t){ .arr = {
		x, 0, 0, 0,
		0, y, 0, 0,
		0, 0, 1, 0,
		0, 0, 0, 1,
	}});
}

void mat_ortho(mat_t* m0, float left, float right, float bottom, float top, float near, float far) {
	*m0 = (mat_t){ .arr = {
		2/(right-left), 0.f, 0.f, 0.0f,
		0.f, 2/(top-bottom), 0.f, 0.0f,
		0.f, 0.f, -2/(far-near), 0.0f,
		-((right+left)/(right-left)), -((top+bottom)/(top-bottom)), -((far+near)/(far-near)), 1.0f,
	}};
}
