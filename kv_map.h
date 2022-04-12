#ifndef LIBWEBD_KV_MAP_H_
#define LIBWEBD_KV_MAP_H_
#define _KV_MAP_H_
#include <stdbool.h>
#include <stdio.h>

/* TODO Convert to macro-based generic version */

/**
 * Implements a key-value map (hash table). Used for parsed POST and GET
 * variables as well as for HTTP headers.
 */
typedef struct kv_map kv_map;

/**
 * Creates a new key value map initialized to a specific size
 *
 * @param size The initial size of the map. The size must be a power of two.
 * @param copy_strings Whether strings for keys and values are to be copied. If
 *  true, the strings passed to `kv_map_set` are copied for both key and
 *  value. If false, the strings are not copied. It is up to the caller to
 *  ensure that the lifetime of the strings are as long as the lifetime of the
 *  map.
 * @param resize_enabled Indicates whether the key value map is allowed to
 *  resize the map (using realloc) in order to grow continuously as new key
 *  value pairs are added. The reallocation doubles the current size to
 *  maintain a power of two size. The reallocation occurs when the number of
 *  key value pair mappings > 1/2 the size
 * @return A new handle to a key value map. `NULL` on allocation failure or
 * non-power of two `size` parameter
 */
kv_map *kv_map_create2(int size, bool copy_strings, bool resize_enabled);

/**
 * Creates a new key value map with default size
 *
 * This function is the equivalent of calling `kv_map_create2(32, true, true)`
 * which is with a size of 32 (power of 2 required), string copies
 * enabled, and reallocation enabled.
 *
 * @return A new handle to a key value map. `NULL` on allocation failure
 */
kv_map *kv_map_create();

/**
 * Returns the value associated with the given key.
 *
 * @param kv The key value map object handle
 * @param key The key to lookup
 * @return The value associated with the key, or NULL of no value exists
 */
const char *kv_map_get(kv_map *kv, const char *key);

/**
 * Sets a value associated with the given key. If a value is already set for
 * the key, the value is overwritten.
 *
 * @param kv The key vale map object handle
 * @param key The key to associate the value with
 * @param val The value to store
 * @return True on success, false on failure. Failure conditions include malloc
 * failure or table is full and resize is disabled
 */
bool kv_map_set(kv_map *kv, const char *key, const char *val);

/**
 * Clears a value associated with the given key
 *
 * @param kv The key vale map object handle
 * @param key The key whose associated value is removed
 * @return True on sucess, false if the key is not found
 */
bool kv_map_unset(kv_map *kv, const char *key);

/**
 * A callback called for every key in the map using `kv_map_iterate`
 *
 * @param key The key
 * @param val The value
 * @param data The data parameter passed in `kv_map_iterate`
 * @return The callback must return true to continue iteration or false if the
 *  iteration should be aborted
 */
typedef bool (*kv_map_iterate_callback)(const char *key, const char *val,
                                         void *data);
/**
 * Iterate through all key value pairs in the map
 *
 * @param kv THe key value map object handle
 * @param callback The function callback which is issued for every key value
 *  pair
 * @param data A user specified data parameter which is passed into the
 *  `callback` function for every key value pair
 * @return true if the iteration completed, false if it was aborted by a
 *  callback function call
 */
bool kv_map_iterate(kv_map *kv, kv_map_iterate_callback callback,
                     void *data);

/**
 * Prints the kv map in something that looks like JSON. (designed for humans)
 *
 * May be actually JSON compatible but no rigorous attempt is made
 */
void kv_map_print(kv_map* kv, FILE* fp);

/**
 * Empties the kv map without freeing underlying backing memory.
 * Useful for reusing kv object without a free/malloc turnaround
 */
void kv_map_empty(kv_map* kv);

/**
 * Frees the key value map object and deallocates all resources
 */
void kv_map_free(kv_map* kv);



#endif
