#include "chunkloader.h"

void chunkloader_update(world_t* world, chunkpos_t player_chunkpos, int load_dist) {
	// Load chunks
	for (int relx = -load_dist; relx <= load_dist; relx++) {
	for (int rely = -load_dist; rely <= load_dist; rely++) {
		chunkpos_t relchunk = pos_add(player_chunkpos, (chunkpos_t){ relx, rely });
		world_load_chunk(world, relchunk);
	}}

	// Unload chunks
	for (hashmap_node_t* node = hashmap_iter_begin(&world->chunks.header); node != NULL; node = hashmap_iter_next(&world->chunks.header, node)) {
		chunk_t* chunk = (chunk_t*)node;
		chunkpos_t rel = pos_sub(chunk->pos, player_chunkpos);
		if (SDL_abs(rel.x) > load_dist || SDL_abs(rel.y) > load_dist) {
			world_unload_chunk(world, chunk);
		}
	}
}
