#ifndef PH_SKIP_INCLUDES
#include <stdint.h>
#include "generic_list.h"
#endif
int float_cmp(float a, float b) {
  return a - b;
}
uint32_t float_hash_func(float a) {
  union {
    float a;
    uint32_t b;
  } conv;
  conv.a = a;
  return conv.b;
}
// Uncomment or set define in IDE config to have IDE be happy
//#define PH_MAP_DEV
#ifdef PH_MAP_DEV
#define PH_MAP_NAME ph_set
#define PH_MAP_KEY_TYPE float
#define PH_MAP_VAL_TYPE float
#define PH_MAP_VAL_IS_NOT_PTR
#define PH_MAP_KEY_IS_NOT_PTR
#define PH_MAP_KEY_CMP float_cmp
#define PH_MAP_HASH_TYPE uint32_t
//#define PH_MAP_HASH_FUNC fnv1a_hash64
#define PH_MAP_HASH_FUNC float_hash_func
#define PH_MAP_IMPLEMENTATION
#endif

#ifndef PH_MAP_NAME
#error You must define PH_MAP_NAME to name this map. It will be \
  used as the name of the type for the map and a prefix to methods.
#endif

#ifndef PH_MAP_KEY_TYPE
#error You must define a PH_MAP_KEY_TYPE to the type of the lookup key in the\
  perfect hash map
#endif

#if !defined(PH_MAP_VAL_TYPE) && !defined(PH_MAP_IS_SET)
#error You must define PH_MAP_VAL_TYPE to the type of the value stored in the \
  perfect hash map, or define PH_MAP_VAL_IS_SET to indicate that no value is \
  stored, the hash map implements a key set
#endif

#ifndef PH_MAP_IS_SET
#if !defined(PH_MAP_VAL_IS_PTR) && !defined(PH_MAP_VAL_IS_NOT_PTR)
#error You must define whether the PH_MAP_VAL is a pointer or not by defining \
  either PH_MAP_VAL_IS_PTR or PH_MAP_VAL_IS_NOT_PTR. This changes whether the \
  get function returns a NULL pointer to indicate a missing value or whether \
  it returns a bool and takes an additional parameter for filling the result
#endif
#endif

#if !defined(PH_MAP_KEY_IS_PTR) && !defined(PH_MAP_KEY_IS_NOT_PTR)
#error You must define whether the PH_MAP_KEY is a pointer or not by defining \
  either PH_MAP_KEY_IS_PTR or PH_MAP_KEY_IS_NOT_PTR. This decides whether to \
  use a NULL value of key as the present marker
#endif

#ifndef PH_MAP_KEY_CMP
#error You must define PH_MAP_KEY_CMP to the function which compares keys of \
  the type PH_MAP_VAL_TYPE. This function must take two instances of the \
  PH_MAP_VAL_TYPE and return an int where 0 indicates equality
#endif

#ifndef PH_MAP_HASH_TYPE
#error You must define PH_MAP_HASH_TYPE to the type of hash, for example \
  uint64_t or uint32_t or unsigned long
#endif

#ifndef PH_MAP_HASH_FUNC
#error You must define PH_MAP_HASH_FUNC to the function which produces a hash \
  of the type PH_MAP_KEY_TYPE. The function must return a PH_MAP_HASH_TYPE. \
  Note that the hash function fnv1a_hash64 and fnv1a_hash32 are provided for \
  strings returning uint64_t and uint32_t respectively
#endif

#define _OUTER_CONCAT(x, y) x##y
#define _CONCAT(x, y) _OUTER_CONCAT(x, y)

#ifndef PH_SKIP_INCLUDES
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Implements a minimally perfect hash map. Used to implement the route lookups
 */
typedef struct PH_MAP_NAME PH_MAP_NAME;

#define PH_MAP_KEY_VAL _CONCAT(PH_MAP_NAME, _key_val)

// TODO Figure out how to move this into the implementation

typedef struct {
  PH_MAP_KEY_TYPE key;
#ifndef PH_MAP_IS_SET
  PH_MAP_VAL_TYPE val;
#endif
#if !defined(PH_MAP_VAL_IS_PTR) && !defined(PH_MAP_KEY_IS_PTR)
  bool present;
#define PH_MAP_KEY_VAL_SET_PRESENT(s) (s)->present = true
#define PH_MAP_KEY_VAL_CLEAR_PRESENT(s) (s)->present = false
#define PH_MAP_KEY_VAL_IS_PRESENT(s) (s)->present
#elif defined(PH_MAP_KEY_IS_PTR)
#define PH_MAP_KEY_VAL_SET_PRESENT(s) \
  while (0) {                         \
  }
#define PH_MAP_KEY_VAL_CLEAR_PRESENT(s) (s)->key = NULL;
#define PH_MAP_KEY_VAL_IS_PRESENT(s) (s)->key != NULL;
#elif defined(PH_MAP_VAL_IS_PTR)
#define PH_MAP_KEY_VAL_SET_PRESENT(s) \
  while (0) {                         \
  }
#define PH_MAP_KEY_VAL_CLEAR_PRESENT(s) (s)->val = NULL;
#define PH_MAP_KEY_VAL_IS_PRESENT(s) (s)->val != NULL;
#endif
} PH_MAP_KEY_VAL;

#define PH_MAP_CREATE _CONCAT(PH_MAP_NAME, _create)

/**
 * Creates a new minimally perfect hash map with a list of key value pairs,
 * terminated with a null entry (null key, value is ignored)
 * @param key_val_pairs a list of key value pairs used
 */
PH_MAP_NAME* PH_MAP_CREATE(PH_MAP_KEY_VAL* key_val_pairs,
                           int num_key_val_pairs);

#define PH_MAP_GET _CONCAT(PH_MAP_NAME, _get)

#ifdef PH_MAP_VAL_IS_PTR
/**
 * Returns the value associated with the given key.
 *
 * @param ph The minimal perfect hash map object handle
 * @param key The key to lookup
 * @return The value associated with the key, or NULL of no value exists
 */
PH_MAP_VAL_TYPE PH_MAP_GET(PH_MAP_NAME* map, PH_MAP_KEY_TYPE key);
#elif defined(PH_MAP_VAL_IS_NOT_PTR)
/**
 * Returns true if the given key exists in the map, and returns a pointer to
 * the val type in the val parameter if true
 * @param map The minimal perfect hash map object handle
 * @param key The key to lookup
 * @param val A pointer to the value to fill if the value exists
 * @return True if the value exists, false otherwise
 */
bool PH_MAP_GET(PH_MAP_NAME* map, PH_MAP_KEY_TYPE key, PH_MAP_VAL_TYPE* val);
#elif PH_MAP_IS_SET
bool PH_MAP_GET(PH_MAP_NAME* map, PH_MAP_KEY_TYPE key);
#endif

#define PH_MAP_SET _CONCAT(PH_MAP_NAME, _set)

/**
 * Sets a value associated with the given key. If a value is already set for
 * the key, the value is overwritten. The value is set only if the key existed
 * when the map was created
 *
 * @param map The minimally perfect hash map object handle
 * @param key The key to associate the value with
 * @param val The value to store
 * @return True on success, false on key non-existant
 */
#ifndef PH_MAP_IS_SET
bool PH_MAP_SET(PH_MAP_NAME* map, PH_MAP_KEY_TYPE key, PH_MAP_VAL_TYPE val);
#else
bool PH_MAP_SET(PH_MAP_NAME* map, PH_MAP_KEY_TYPE key);
#endif

#define PH_MAP_ITERATE_CALLBACK _CONCAT(PH_MAP_NAME, _iterate_callback)

#ifndef PH_MAP_IS_SET
typedef bool (*PH_MAP_ITERATE_CALLBACK)(PH_MAP_KEY_TYPE key,
                                        PH_MAP_VAL_TYPE val,
                                        void* data);
#else
typedef bool (*PH_MAP_ITERATE_CALLBACK)(PH_MAP_KEY_TYPE key, void* data);
#endif

#define PH_MAP_ITERATE _CONCAT(PH_MAP_NAME, _iterate)
/**
 * Iterates through all keys and values in the map.
 */
bool PH_MAP_ITERATE(PH_MAP_NAME* map,
                    PH_MAP_ITERATE_CALLBACK callback,
                    void* data);

#define PH_MAP_FREE _CONCAT(PH_MAP_NAME, _free)

void PH_MAP_FREE(PH_MAP_NAME* map);

#ifdef PH_MAP_IMPLEMENTATION

struct PH_MAP_NAME {
  uint64_t k;
  uint64_t size;
  int32_t* seeds;
  PH_MAP_KEY_VAL* buckets;
};

// Find last bit set (most significant)
// TODO consider using __builtin_clz (but for uint64_t)
static int fls(uint64_t val) {
  for (int i = sizeof(uint64_t) * 8; i >= 0; i--) {
    if (val & ((uint64_t)0x1 << (i - 1))) {
      return i;
    }
  }
  return 0;
}

static uint32_t rand32() {
  return (uint64_t)rand() << 16 ^ (uint64_t)rand();
}

static uint64_t next_power_of_2(uint64_t size) {
  int msb = fls(size);
  uint64_t po2 = 0x1 << msb;
  // Size is already a power of 2
  if (po2 >> 1 == size) {
    return size;
  }
  return po2;
}

static uint64_t fnv1a_hash64(const char* str) {
  static const uint64_t BASIS = 14695981039346656037ull;
  static const uint64_t FNV_PRIME = 1099511628211ull;
  uint64_t hash = BASIS;
  for (const char* c = str; *c != '\0'; c++) {
    hash = hash ^ *c;
    hash = hash * FNV_PRIME;
  }
  return hash;
}

static uint32_t fnv1a_hash32(const char* str) {
  static const uint64_t BASIS = 2166136261ul;
  static const uint64_t FNV_PRIME = 16777619ull;
  uint32_t hash = BASIS;
  for (const char* c = str; *c != '\0'; c++) {
    hash = hash ^ *c;
    hash = hash * FNV_PRIME;
  }
  return hash;
}


PH_MAP_NAME* PH_MAP_CREATE(PH_MAP_KEY_VAL* key_val_pairs,
                           int num_key_val_pairs) {
  PH_MAP_HASH_TYPE* hashes = malloc(sizeof(uint64_t) * num_key_val_pairs);
  intptr_t i = 0;
  for (int i = 0; i < num_key_val_pairs; i++) {
    PH_MAP_KEY_VAL* pair = &key_val_pairs[i];
    hashes[i] = PH_MAP_HASH_FUNC(pair->key);
  }
  uint64_t size = next_power_of_2(num_key_val_pairs);
  PH_MAP_NAME* map = malloc(sizeof(PH_MAP_NAME));
  map->size = size;
  map->buckets = malloc(sizeof(PH_MAP_KEY_VAL) * size);
  map->seeds = malloc(sizeof(uint32_t) * size);
  generic_list** first_hash_buckets = malloc(sizeof(generic_list*) * size);
  for (int i = 0; i < size; i++) {
    first_hash_buckets[i] = generic_list_create();
  }
  memset(map->buckets, 0, sizeof(PH_MAP_KEY_VAL) * size);
  memset(map->seeds, 0, sizeof(uint32_t) * size);
  srand(time(NULL));
  // First distribute the keys over the first level
  i = 0;
  for (int i = 0; i < num_key_val_pairs; i++) {
    uint32_t hash = hashes[i];
    uint32_t index = hash & (size - 1);
    // Save the index of the key_val pair into the list
    generic_list_append(first_hash_buckets[index], i);
  }
  // Find seeds for the second level where buckets hold more than one value
  uint64_t total = 0;
  int32_t seed;
  // Always find positive seed because negatives are specially encoded
  // direct offsets into the values table
  while ((seed = (int32_t)rand32()) < 0)
    ;
  for (uint64_t i = 0; i < size; i++) {
    generic_list* bucket = first_hash_buckets[i];
    if (bucket->len > 1) {
      uint32_t writes[bucket->len];
    retry_seed:
      for (;;) {
        if (seed == INT32_MAX) {
          seed = 0;
        }
        seed++;
        for (int j = 0; j < bucket->len; j++) {
          intptr_t index = (intptr_t)(bucket->array[j]);
          uint64_t hash = ((hashes[index] * (uint64_t)seed) >> 28);
          PH_MAP_KEY_VAL* pair = &(key_val_pairs[index]);
          uint32_t val_index = hash & (size - 1);
          PH_MAP_KEY_VAL* val_bucket = &(map->buckets[val_index]);
          if (PH_MAP_KEY_VAL_IS_PRESENT(val_bucket)) {
            if (0 == PH_MAP_KEY_CMP(pair->key, val_bucket->key)) {
              // A duplicate key was specified in the generic_list,
              // return NULL to indicate failure
              PH_MAP_FREE(map);
              map = NULL;
              goto cleanup;
            }
            // We have a conflict, cleanup and try a new seed
            for (int k = 0; k < j; k++) {
              uint32_t idx = writes[k];
              PH_MAP_KEY_VAL_CLEAR_PRESENT(&(map->buckets[idx]));
            }
            goto retry_seed;
          }
          // Keep a generic_list of indexes around in case we need to undo
          writes[j] = val_index;
          val_bucket->key = pair->key;
          val_bucket->val = pair->val;
          PH_MAP_KEY_VAL_SET_PRESENT(val_bucket);
        }
        // This passed, save the seed to seed generic_list under the index for this
        // hash and break;
        map->seeds[i] = seed;
        total += bucket->len;
        break;
      }
    }
  }
  // Now we allocate the rest
  uint64_t next_free_bucket = 0;
  for (uint64_t i = 0; i < size; i++) {
    generic_list* first_bucket = first_hash_buckets[i];
    if (first_bucket->len == 1) {
      // There is only one pair in the generic_list
      PH_MAP_KEY_VAL* pair = &(key_val_pairs[(intptr_t)first_bucket->array[0]]);
      // Find next free bucket
      while (PH_MAP_KEY_VAL_IS_PRESENT(&(map->buckets[next_free_bucket]))) {
        next_free_bucket++;
      }
      map->buckets[next_free_bucket].key = pair->key;
      map->buckets[next_free_bucket].val = pair->val;
      PH_MAP_KEY_VAL_SET_PRESENT(&(map->buckets[next_free_bucket]));
      // Encode with negative offset to signal simple second hash of * -1
      map->seeds[i] = -(next_free_bucket);
    }
  }
cleanup:
  free(hashes);
  for (uint64_t i = 0; i < size; i++) {
    generic_list_free(first_hash_buckets[i]);
  }
  free(first_hash_buckets);
  return map;
}

static PH_MAP_KEY_VAL* _lookup_bucket(PH_MAP_NAME* map, const char* key) {
  uint64_t hash = fnv1a_hash64(key);
  uint32_t first_hash = hash & (map->size - 1);
  int32_t seed = map->seeds[first_hash];
  uint64_t second_hash;
  // This means that there wasn't a conflict to resolve for the
  // second hash, we just encode the index of the bucket for the hash
  // directly into the seed
  if (seed <= 0) {
    second_hash = seed * -1;
  } else {
    second_hash = (hash * (uint64_t)seed) >> 28 & (map->size - 1);
  }
  PH_MAP_KEY_VAL* bucket = &(map->buckets[second_hash]);
  if (PH_MAP_KEY_VAL_IS_PRESENT(bucket) &&
      0 == PH_MAP_KEY_CMP(bucket->key, key)) {
    return bucket;
  }
  return NULL;
}

#ifdef PH_MAP_VAL_IS_PTR
PH_MAP_VAL_TYPE PH_MAP_GET(PH_MAP_NAME* map, PH_MAP_KEY_TYPE key) {
  PH_MAP_KEY_VAL* bucket;
  if ((bucket = _lookup_bucket(map, key))) {
    return bucket->val;
  }
  return NULL;
}
#elif defined(PH_MAP_VAL_IS_NOT_PTR)
bool PH_MAP_GET(PH_MAP_NAME* map, PH_MAP_KEY_TYPE key, PH_MAP_VAL_TYPE* val) {
  PH_MAP_KEY_VAL* bucket;
  if ((bucket = _lookup_bucket(map, key))) {
    *val = bucket->val;
    return true;
  }
  return false;
}
#elif defined(PH_MAP_IS_SET)
bool PH_MAP_GET(PH_MAP_NAME* map, PH_MAP_KEY_TYPE key) {
  PH_MAP_KEY_VAL* bucket;
  if ((bucket = _lookup_bucket(map, key))) {
    return true;
  }
  return false;
}
#endif

bool PH_MAP_SET(PH_MAP_NAME* map, PH_MAP_KEY_TYPE key, PH_MAP_VAL_TYPE val) {
  PH_MAP_KEY_VAL* bucket;
  if ((bucket = _lookup_bucket(map, key))) {
    bucket->val = val;
    return true;
  }
  return false;
}

bool PH_MAP_ITERATE(PH_MAP_NAME* map,
                    PH_MAP_ITERATE_CALLBACK callback,
                    void* data) {
  for (int i = 0; i < map->size; i++) {
    PH_MAP_KEY_VAL* bucket = &(map->buckets[i]);
    if (bucket->key) {
      if (callback(bucket->key, bucket->val, data) == false) {
        return false;
      }
    }
  }
  return true;
}

void PH_MAP_FREE(PH_MAP_NAME* map) {
  free(map->buckets);
  free(map->seeds);
  free(map);
}

#endif

#ifdef __cplusplus
} /* extern "C" */
#endif
