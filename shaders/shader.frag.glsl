#version 460

layout (location = 0) in vec4 IN_color;
layout (location = 1) in vec2 IN_uv;

layout (location = 0) out vec4 OUT_color;

layout (set = 2, binding = 0) uniform sampler2D UNI_texture;

void main() {
	OUT_color = IN_color * texture(UNI_texture, IN_uv);
}
