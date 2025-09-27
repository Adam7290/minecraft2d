#version 460

layout (location = 0) in vec2 IN_pos;
layout (location = 1) in vec2 IN_uv;
layout (location = 2) in vec3 IN_color;

layout (location = 0) out vec4 OUT_color;
layout (location = 1) out vec2 OUT_uv;

void main() {
	OUT_color = vec4(IN_color, 1.0);
	OUT_uv = IN_uv;
	gl_Position = vec4(IN_pos, 0.0, 1.0);
}
