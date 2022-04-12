#include <webd/kv_map.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>

#define NUM_ENTRIES 1000000
#define NUM_REMOVE_TESTS (NUM_ENTRIES / 10)
#define MAX_LEN 128

void gen_random_ascii(char* gen, int max_len) {
  int rand_len = rand() % (max_len - 1);
  if (rand_len < 15) {
    rand_len = 15;
  }
  int i = 0;
  for (; i < rand_len; i++) {
    gen[i] = rand() % 26 + 65;
  }
  gen[i] = '\0';
}

bool iterate(const char* key, const char* val, void* data) {
  int* count = data;
  *count = *count + 1;
  return true;
}

bool iterate_with_abort(const char* key, const char* val, void* data) {
  int* count = data;
  *count = *count + 1;
  if (*count == 10)
    return false;
  return true;
}

int main(int argc, char** argv) {
  kv_map* kv = kv_map_create2(128, true, true);
  assert(kv != NULL);
  char (*entries)[MAX_LEN];
  entries = malloc(sizeof(char[256]) * NUM_ENTRIES);
  assert(entries != NULL);
  for (int i = 0; i < NUM_ENTRIES; i++) {
    gen_random_ascii(entries[i], MAX_LEN);
  }
  for (int i = 0; i < NUM_ENTRIES; i++) {
    kv_map_set(kv, entries[i], entries[(i + 1) % NUM_ENTRIES]);
  }
  for (int i = 0; i < NUM_ENTRIES; i++) {
    assert(strcmp(kv_map_get(kv, entries[i]), entries[(i+1)%NUM_ENTRIES]) == 0);
  }
  for (int i = 0; i < NUM_REMOVE_TESTS; i++) {
    int j;
    do {
      j = rand() % NUM_ENTRIES;
    } while (kv_map_get(kv, entries[j]) == NULL);
    kv_map_unset(kv, entries[j]);
    assert(kv_map_get(kv, entries[j]) == NULL);
  }
  int missing_count = 0;
  for (int i = 0; i < NUM_ENTRIES; i++) {
    const char* entry = kv_map_get(kv, entries[i]);
    if (entry) {
      assert(strcmp(entry,  entries[(i+1) % NUM_ENTRIES]) == 0);
    } else {
      missing_count++;
    }
  }
  assert(missing_count == NUM_REMOVE_TESTS);
  missing_count = 0;
  for (int i = 0; i < NUM_ENTRIES; i++) {
    const char* entry = kv_map_get(kv, entries[i]);
    if (entry) {
      assert(strcmp(entry,  entries[(i+1) % NUM_ENTRIES]) == 0);
    } else {
      missing_count++;
    }
  }
  assert(missing_count == NUM_REMOVE_TESTS);
  kv_map_set(kv, "foo", "bar");
  assert(strcmp("bar", kv_map_get(kv, "foo")) == 0);
  kv_map_set(kv, "foo", "baz");
  assert(strcmp("baz", kv_map_get(kv, "foo")) == 0);
  assert(kv_map_unset(kv, "foo") == true);
  assert(kv_map_unset(kv, "foo") == false);
  int count = 0;
  kv_map_iterate(kv, iterate, &count);
  assert(count ==NUM_ENTRIES - NUM_REMOVE_TESTS);
  count = 0;
  kv_map_iterate(kv, iterate_with_abort, &count);
  assert(count == 10);
  kv_map_free(kv);
  free(entries);
  kv = kv_map_create2(100, true, true);
  assert(kv == NULL);
  kv = kv_map_create();
  assert(kv);
  kv_map_free(kv);
  return 0;
}
