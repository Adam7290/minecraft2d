#include "assets.h"

const uint8_t ASSET_TILES_PNG[] = (uint8_t[]){
#include "assets/tiles.png.inc"
}; const size_t ASSET_TILES_PNG_SIZE = sizeof(ASSET_TILES_PNG);

const uint8_t ASSET_PLAYER_PNG[] = (uint8_t[]){
#include "assets/player.png.inc"
}; const size_t ASSET_PLAYER_PNG_SIZE = sizeof(ASSET_PLAYER_PNG);

const uint8_t ASSET_SPRITEBATCH_VERT_GLSL[] = (uint8_t[]){
#include "assets/spritebatch.vert.glsl.inc"
};

const uint8_t ASSET_SPRITEBATCH_FRAG_GLSL[] = (uint8_t[]){
#include "assets/spritebatch.frag.glsl.inc"
};
