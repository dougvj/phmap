#include <webd/ph_map.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <stdio.h>

#define NUM_ENTRIES 262144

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

bool free_val(const char* key, void* val, void* data) {
  int* num_iter = data;
  (*num_iter)++;
  free((void*)val);
  return true;
}

int main(int argc, char** argv) {
  ph_map* map = ph_map_create((ph_map_key_val[]) {
      {
        "test",
        "foo"
      },
      {
        "bar",
        "baz"
      },
      {
        "Hi Ty",
        "My Ty",
      },
      {
        "Testing 1234",
        "Testing 1234",
      },
      {},
  });
  assert(0 == strcmp(ph_map_get(map, "test"), "foo"));
  assert(0 == strcmp(ph_map_get(map, "bar"), "baz"));
  assert(0 == strcmp(ph_map_get(map, "Hi Ty"), "My Ty"));
  assert(ph_map_get(map, "THis shouldn't exist") == NULL);
  ph_map_set(map, "test", "bizmark");
  assert(0 == strcmp(ph_map_get(map, "test"), "bizmark"));
  assert(ph_map_set(map, "lskjdf", "test") == false);
  ph_map_free(map);
  ph_map_key_val* key_val_pairs = malloc(sizeof(ph_map_key_val) * NUM_ENTRIES);
  printf("Generating %u entries\n", NUM_ENTRIES);
  for (int i = 0; i < NUM_ENTRIES - 1; i++) {
    char rand_str[64];
    gen_random_ascii(rand_str, 64);
    key_val_pairs[i].key = strdup(rand_str);
    key_val_pairs[i].val = strdup(rand_str);
  }
  key_val_pairs[NUM_ENTRIES - 1].key = NULL;
  printf("Constructing map\n");
  map = ph_map_create(key_val_pairs);
  printf("Querying map\n");
  for (int i = 0; i < NUM_ENTRIES - 1; i++) {
    assert(0 == strcmp(ph_map_get(map, key_val_pairs[i].key), key_val_pairs[i].val));
  }
  printf("Checking that nonsense comes back NULL\n");
  for (int i = 0; i < NUM_ENTRIES - 1; i++) {
    char rand_str[64];
    gen_random_ascii(rand_str, 64);
    //Mutate 1 char to ensure no conflicts
    rand_str[0] = 'a';
    assert(NULL == ph_map_get(map, rand_str));
  }
  printf("Checking iteration\n");
  int num_iter = 0;
  ph_map_iterate(map, free_val, &num_iter);
  assert(num_iter == NUM_ENTRIES - 1);
  ph_map_free(map);
  for (int i = 0; i < NUM_ENTRIES - 1; i++) {
    free((void*)key_val_pairs[i].key);
  }
  free(key_val_pairs);
  // Test duplicate key failure
  printf("Test duplicate key failure\n");
  map = ph_map_create((ph_map_key_val[]) {
      {
        "test",
        "foo"
      },
      {
        "bar",
        "baz"
      },
      {
        "test",
        "My Ty",
      },
      {
        "Testing 1234",
        "Testing 1234",
      },
      {},
  });
  assert(map == NULL);
  return 0;
}
