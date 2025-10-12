#pragma once

typedef struct mat_t {
	union {
		float arr[4*4];
		float arr2d[4][4];
	};
} mat_t;

extern const mat_t MAT_IDENTITY;

void mat_mul(mat_t* m0, const mat_t* m1);
void mat_trans(mat_t* m0, float x, float y);
void mat_scale(mat_t* m0, float x, float y);
void mat_ortho(mat_t* m0, float left, float right, float bottom, float top, float near, float far);
