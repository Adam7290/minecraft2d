#version 460 core

const uint SPRITEBATCH_BUFFER_SIZE = 1024;

struct spritebatch_item_t {
	vec4 dest;
	vec4 src;
	vec4 color;
};

layout (std140) uniform BLKitems {
	spritebatch_item_t UNIitems[SPRITEBATCH_BUFFER_SIZE];
};

uniform mat4 UNImat;

layout (location = 0) in vec2 INvert;
layout (location = 0) out vec2 OUTuv;
layout (location = 1) out vec4 OUTcolor;

void main() {
	spritebatch_item_t item = UNIitems[gl_InstanceID];

	OUTuv = item.src.xy + (item.src.zw * INvert);
	OUTcolor = item.color;
	gl_Position = UNImat * vec4(item.dest.xy + (item.dest.zw * INvert), 0.0, 1.0);
}
