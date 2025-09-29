#include "chunk.h"

hashmap_hash_t pos_to_hash(pos_t pos) {
	// Reinterpret bytes of pos_t to hashmap_hash_t 
	return *(hashmap_hash_t*)(&pos);
}
