#include "hashmap.h"
#include <SDL3/SDL_stdinc.h>
#include <stdlib.h>
#include <SDL3/SDL_assert.h>

#define _HASHMAP_PARANOIA(hashmap) do { \
	SDL_assert_paranoid(hashmap != NULL); \
	SDL_assert_paranoid(hashmap->bucket_size > 0); \
	SDL_assert_paranoid(hashmap->bucket_count > 0); \
	SDL_assert_paranoid(hashmap->buckets != NULL); \
} while(0);

hashmap_node_t* hashmap_get_bucket(const hashmap_t* hashmap, size_t index) {
	_HASHMAP_PARANOIA(hashmap);
	SDL_assert_paranoid(index > 0 && index < hashmap->bucket_count);

	return (hashmap_node_t*)((size_t)hashmap->buckets + index * hashmap->bucket_size);
}

void hashmap_init(hashmap_t* hashmap, size_t bucket_size, size_t buckets_length, void* buckets) {
	SDL_assert_always(hashmap != NULL);
	SDL_assert_always(bucket_size > 0);
	SDL_assert_always(buckets_length > 0);
	SDL_assert_always(buckets != NULL);

	SDL_assert_always(buckets_length % bucket_size == 0);	
	const size_t bucket_count = buckets_length / bucket_size;

	hashmap->bucket_size = bucket_size;
	hashmap->bucket_count = bucket_count;
	hashmap->buckets = buckets;

	for (int i = 0; i < bucket_count; i++) {
		hashmap_node_t* node = hashmap_get_bucket(hashmap, i);
		memset(node, 0, sizeof(hashmap_node_t));
	}

	_HASHMAP_PARANOIA(hashmap);
}

hashmap_node_t* hashmap_get(const hashmap_t* hashmap, hashmap_hash_t hash) {
	_HASHMAP_PARANOIA(hashmap);
	
	hashmap_node_t* node = hashmap_get_bucket(hashmap, hash % hashmap->bucket_count);
	if (node->has_value == false) {
		return NULL;
	}

	while (node->hash != hash) {
		node = node->next;
		if (node == NULL) {
			return NULL;
		}
	}

	SDL_assert_always(node->has_value == true);
	return node;
}

hashmap_node_t* hashmap_insert(hashmap_t* hashmap, hashmap_hash_t hash) {
	_HASHMAP_PARANOIA(hashmap);

	hashmap_node_t* node = hashmap_get_bucket(hashmap, hash % hashmap->bucket_count);

	// The base node in bucket doesn't have value, we give the user this node
	if (node->has_value == false) {
		node->has_value = true;
		node->hash = hash;
		return node;
	}

	// Traverse linked list checking that hash doesn't exist
	for (;;) {
		hashmap_node_t* prev = node;
		node = node->next;

		if (node == NULL) {
			hashmap_node_t* new_node = malloc(hashmap->bucket_size);
			prev->next = new_node;
			new_node->next = NULL;
			new_node->has_value = true;
			new_node->hash = hash;
			return new_node;
		}

		if (node->hash == hash) {
			return NULL;
		}

	}

	return NULL;
}

// Returns false if hash node doesn't exit 
bool hashmap_remove(hashmap_t* hashmap, hashmap_hash_t hash) {
	_HASHMAP_PARANOIA(hashmap);

	hashmap_node_t* node = hashmap_get_bucket(hashmap, hash % hashmap->bucket_count);
	if (node->has_value == false) {
		return false;
	}

	// The bucket node is the correct hash
	if (node->hash == hash) {
		// If node has a next node then we copy the next node into the bucket node
		if (node->next != NULL) {
			memcpy(node, node->next, hashmap->bucket_size);
		} else {
			node->has_value = false;
		}
		return true;
	}

	hashmap_node_t* prev = NULL;
	for (;;) {
		prev = node;
		node = node->next;
		if (node != NULL && node->hash == hash) {
			if (prev == NULL) {
				node->has_value = false;
			} else {
				prev->next = NULL;
				free(node);
			}
			return true;
		}
	}

	return false;
}

void hashmap_destroy(hashmap_t* hashmap) {
	_HASHMAP_PARANOIA(hashmap);
	for (int i = 0; i < hashmap->bucket_count; i++) {
		hashmap_node_t* node = hashmap_get_bucket(hashmap, i);

		if (node->next != NULL) {
			node = node->next;
		}

		while (node->next != NULL) {
			hashmap_node_t* tmp = node->next;
			free(node);
			node = tmp;
		}
	}
}

hashmap_node_t* hashmap_iter_begin(const hashmap_t* hashmap) {
	_HASHMAP_PARANOIA(hashmap);

	for (int i = 0; i < hashmap->bucket_count; i++) {
		hashmap_node_t* node = hashmap_get_bucket(hashmap, i);
		if (node->has_value == true) {
			return node;
		}
	}

	return NULL;
}

hashmap_node_t* hashmap_iter_next(const hashmap_t* hashmap, hashmap_node_t* node) {
	_HASHMAP_PARANOIA(hashmap);

	if (node == NULL || node->has_value == false) {
		return NULL;
	}

	if (node->next != NULL) {
		SDL_assert_paranoid(node->next->has_value == true);
		return node->next;
	}

	// Iterate after bucket until we find one with a node in it
	for (int i = node->hash % hashmap->bucket_count + 1; i < hashmap->bucket_count; i++){
		node = hashmap_get_bucket(hashmap, i);
		if (node->has_value == true) {
			return node;
		}
	}

	return NULL;
}
