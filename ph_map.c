#ifndef _LIBWEBD_PH_MAP_H_
#define _LIBWEBD_PH_MAP_H_
#include <stdbool.h>
#include <inttypes.h>
#include <webd/list.h>
#include <webd/ph_map.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Implements a minimally perfect hash map. Used to implement the route lookups
 */
typedef struct ph_map ph_map;

typedef struct {
  const char* key;
  void* val;
} ph_map_key_val;

/**
 * Creates a new minimally perfect hash map with a list of key value pairs,
 * terminated with a null entry (null key, value is ignored)
 * @param key_value_pairs a list of key value pairs used
 */
ph_map *ph_map_create(ph_map_key_val* key_val_pairs);

/**
 * Returns the value associated with the given key.
 *
 * @param ph The minimal perfect hash map object handle
 * @param key The key to lookup
 * @return The value associated with the key, or NULL of no value exists
 */
const void* ph_map_get(ph_map *map, const char *key);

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
bool ph_map_set(ph_map *map, const char *key, void *val);

typedef bool(*ph_map_iterate_callback)(const char* key, void* val, void* data);
/**
 * Iterates through all keys and values in the map.
 */
bool ph_map_iterate(ph_map* map, ph_map_iterate_callback callback, void* data);

void ph_map_free(ph_map* map);

#define PH_MAP_FROM_INT(val) (void*)((intptr_t)(val))
#define PH_MAP_END_LIST {.key=NULL}
#define PH_MAP_TO_INT(val) (intptr_t)(val)


#ifdef __cplusplus
} /* extern "C" */
#endif

#endif

#ifdef PH_MAP_IMPLEMENTATION

struct ph_map {
  uint64_t k;
  uint64_t size;
  int32_t* seeds;
  ph_map_key_val* buckets;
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

ph_map* ph_map_create(ph_map_key_val* key_val_pairs) {
  uint32_t length = 0;
  for (ph_map_key_val* pair = key_val_pairs; pair->key != NULL; pair++) {
    length++;
  }
  uint64_t* hashes = malloc(sizeof(uint64_t) * length);
  intptr_t i = 0;
  for (ph_map_key_val* pair = key_val_pairs; pair->key != NULL; pair++, i++) {
    hashes[i] = fnv1a_hash64(pair->key);
  }
  uint64_t size = next_power_of_2(length);
  ph_map* map = malloc(sizeof(ph_map));
  map->size = size;
  map->buckets = malloc(sizeof(ph_map_key_val) * size);
  map->seeds = malloc(sizeof(uint32_t) * size);
  list** first_hash_buckets = malloc(sizeof(list*) * size);
  for (int i = 0; i < size; i++) {
    first_hash_buckets[i] = list_create();
  }
  memset(map->buckets, 0, sizeof(ph_map_key_val) * size);
  memset(map->seeds, 0, sizeof(uint32_t) * size);
  srand(time(NULL));
  // First distribute the keys over the first level
  i = 0;
  for (ph_map_key_val* pair = key_val_pairs; pair->key != NULL; pair++, i++) {
    uint32_t hash = hashes[i];
    uint32_t index = hash & (size - 1);
    // Save the index of the key_val pair into the list
    list_append(first_hash_buckets[index], (void*)i);
  }
  // Find seeds for the second level where buckets hold more than one value
  uint64_t total = 0;
  int32_t seed;
  // Always find positive seed because negatives are specially encoded
  // direct offsets into the values table
  while ((seed = (int32_t)rand32()) < 0)
    ;
  for (uint64_t i = 0; i < size; i++) {
    list* bucket = first_hash_buckets[i];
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
          ph_map_key_val* pair = &(key_val_pairs[index]);
          uint32_t val_index = hash & (size - 1);
          ph_map_key_val* val_bucket = &(map->buckets[val_index]);
          if (val_bucket->key != NULL) {
            if (0 == strcmp(pair->key, val_bucket->key)) {
              // A duplicate key was specified in the list,
              // return NULL to indicate failure
              ph_map_free(map);
              map = NULL;
              goto cleanup;
            }
            // We have a conflict, cleanup and try a new seed
            for (int k = 0; k < j; k++) {
              uint32_t idx = writes[k];
              map->buckets[idx].key = NULL;
              map->buckets[idx].val = NULL;
            }
            goto retry_seed;
          }
          // Keep a list of indexes around in case we need to undo
          writes[j] = val_index;
          val_bucket->key = pair->key;
          val_bucket->val = pair->val;
        }
        // This passed, save the seed to seed list under the index for this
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
    list* first_bucket = first_hash_buckets[i];
    if (first_bucket->len == 1) {
      // There is only one pair in the list
      ph_map_key_val* pair = &(key_val_pairs[(intptr_t)first_bucket->array[0]]);
      // Find next free bucket
      while (map->buckets[next_free_bucket].key != NULL) {
        next_free_bucket++;
      }
      map->buckets[next_free_bucket].key = pair->key;
      map->buckets[next_free_bucket].val = pair->val;
      // Encode with negative offset to signal simple second hash of * -1
      map->seeds[i] = -(next_free_bucket);
    }
  }
cleanup:
  free(hashes);
  for (uint64_t i = 0; i < size; i++) {
    list_free(first_hash_buckets[i]);
  }
  free(first_hash_buckets);
  return map;
}

static ph_map_key_val* _lookup_bucket(ph_map* map, const char* key) {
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
  ph_map_key_val* bucket = &(map->buckets[second_hash]);
  if (bucket->key && 0 == strcmp(bucket->key, key)) {
    return bucket;
  }
  return NULL;
}

const void* ph_map_get(ph_map* map, const char* key) {
  ph_map_key_val* bucket;
  if ((bucket = _lookup_bucket(map, key))) {
    return bucket->val;
  }
  return NULL;
}

bool ph_map_set(ph_map* map, const char* key, void* val) {
  ph_map_key_val* bucket;
  if ((bucket = _lookup_bucket(map, key))) {
    bucket->val = val;
    return true;
  }
  return false;
}

bool ph_map_iterate(ph_map* map, ph_map_iterate_callback callback, void* data) {
  for (int i = 0; i < map->size; i++) {
    ph_map_key_val* bucket = &(map->buckets[i]);
    if (bucket->key) {
      if (callback(bucket->key, bucket->val, data) == false) {
        return false;
      }
    }
  }
  return true;
}

void ph_map_free(ph_map* map) {
  free(map->buckets);
  free(map->seeds);
  free(map);
}

#endif
