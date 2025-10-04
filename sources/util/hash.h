#pragma once

#include <stddef.h>
#include <stdint.h>

typedef uint64_t hash_t;

hash_t hash_bytes(size_t length, const void* ptr);
hash_t hash_cstr(const char* cstr);
