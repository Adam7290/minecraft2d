#include "hash.h"
#include <string.h>

// FNV-1a algorithm
static const hash_t _fnv_offset = 14695981039346656037ul;
static const hash_t _fnv_prime = 1099511628211ul;
hash_t hash_bytes(size_t length, const void* ptr) {
    hash_t hash = _fnv_offset;

    // Loop through each byte...
    for (int i = 0; i < length; i++) {
        char b = (char)((char*)ptr)[i];
        hash ^= b;
        hash *= _fnv_prime;
    }

    return hash;
}

hash_t hash_cstr(const char* str) {
    return hash_bytes(strlen(str), str);
}
