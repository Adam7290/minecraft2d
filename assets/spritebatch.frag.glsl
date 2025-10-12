#version 460 core

layout (location = 0) in vec2 INuv;
layout (location = 1) in vec4 INcolor;
layout (location = 0) out vec4 OUTcolor;

uniform sampler2D UNItex0;

void main() {
	OUTcolor = texture(UNItex0, INuv) * INcolor;
}
