#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

typedef uint64_t hashmap_hash_t;

typedef struct hashmap_t {
	size_t bucket_size;
	size_t bucket_count;
	void* buckets;
} hashmap_t;

struct hashmap_node_t;
typedef struct hashmap_node_t {
	// Nullable
	struct hashmap_node_t* next;
	hashmap_hash_t hash;
	bool has_value;
} hashmap_node_t;

// Index hashmap array
hashmap_node_t* hashmap_get_bucket(const hashmap_t* hashmap, size_t index);
// Setup hashmap
void hashmap_init(hashmap_t* hashmap, size_t bucket_size, size_t buckets_length, void* buckets);
// Returns a node or NULL
hashmap_node_t* hashmap_get(const hashmap_t* hashmap, hashmap_hash_t hash);
// Returns a pointer to the inserted node
hashmap_node_t* hashmap_insert(hashmap_t* hashmap, hashmap_hash_t hash);
// Returns false if hash node doesn't exit 
bool hashmap_remove(hashmap_t* hashmap, hashmap_hash_t hash);
// Free all allocated nodes (THIS DOES NOT INCLUDE ```void* buckets``` AS IT ISN'T ALLOCATED BY THE HASHMAP!
void hashmap_destroy(hashmap_t* hashmap);

// Returns iterator to first hash found in hashmap 
// or NULL if no nodes in hashmap 
hashmap_node_t* hashmap_iter_begin(const hashmap_t* hashmap);
// Iterator to return next node in hashmap
// Returns NULL if no next node
hashmap_node_t* hashmap_iter_next(const hashmap_t* hashmap, hashmap_node_t* node);
