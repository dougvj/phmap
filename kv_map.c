#include <inttypes.h>
#include <webd/kv_map.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char* KV_REMOVED_MARKER = "REMOVED";

typedef struct {
  char* key;
  char* val;
} _kv_pair;

struct kv_map {
  uint32_t count;
  uint32_t
      mask; /* The bits that are mapped to the table, representing table
          size - 1. IE, if table size is 32, that's 0x20 and mask is 0x1F */
  _kv_pair* table;
  bool copy_strings, resize_enabled;
};


kv_map* kv_map_create2(int size, bool copy_strings, bool resize_enabled) {
  int bitcount = 0;
  for (int i = 0; i < sizeof(int) * 8; i++) {
    if ((size >> i & 1) == 1) {
      bitcount++;
    }
  }
  if (bitcount != 1) {
    return NULL;
  }
  kv_map* kv = malloc(sizeof(kv_map));
  if (kv) {
    kv->table = malloc(sizeof(_kv_pair) * size);
    if (kv->table == NULL) {
      free(kv);
      return NULL;
    }
    kv->count = 0;
    kv->mask = size - 1;
    kv->copy_strings = copy_strings;
    kv->resize_enabled = resize_enabled;
    for (int i = 0; i < size; i++) {
      kv->table[i] = (_kv_pair){NULL, NULL};
    }
  }
  return kv;
}

kv_map* kv_map_create() {
  return kv_map_create2(32, true, true);
}

static uint32_t fnv1a_hash(const char* str) {
  static const uint32_t BASIS = 16777619;
  static const uint32_t FNV_PRIME = 2166136261;
  uint32_t hash = BASIS;
  for (const char* c = str; *c != '\0'; c++) {
    hash = hash ^ *c;
    hash = hash * FNV_PRIME;
  }
  return hash;
}

static uint32_t _kv_map_search_index_for_insert(kv_map* kv, const char* key) {
  uint32_t index = fnv1a_hash(key) & kv->mask;
  _kv_pair candidate;
  for (;;) {
    candidate = kv->table[index];
    if (candidate.key == NULL || strcmp(candidate.key, key) == 0) {
      return index;
    }
    index = (index + 1) & kv->mask;
  }
}

static uint32_t _kv_map_search_index_for_lookup(kv_map* kv, const char* key) {
  uint32_t start_index = _kv_map_search_index_for_insert(kv, key);
  _kv_pair candidate;
  uint32_t index = start_index;
  int count = 0;
  for (;;) {
    candidate = kv->table[index];
    if ((candidate.key == NULL && candidate.val != KV_REMOVED_MARKER)) {
      if (count) {
        fprintf(stderr, "Max probed: %u\n", count);
      }
      return index;
    } else if (candidate.key != NULL && strcmp(candidate.key, key) == 0) {
      if (index != start_index) {
        fprintf(stderr, "Moving %" PRIu32 " to %" PRIu32 "\n", index,
                start_index);
        // Move the entry closer to hash index
        kv->table[start_index] = kv->table[index];
        kv->table[index].key = NULL;
        if (kv->table[(index + 1) & kv->mask].val != NULL) {
          kv->table[index].val = KV_REMOVED_MARKER;
        } else {
          fprintf(stderr, "Move was at a termination point\n");
          kv->table[index].val = NULL;
        }
        return start_index;
      } else {
        return index;
      }
    }
    index = (index + 1) & kv->mask;
    count++;
    // We have looped around, so just return free index
    if (index == start_index) {
      return index;
    }
  };
  return index;
}

const char* kv_map_get(kv_map* kv, const char* key) {
  _kv_pair candidate = kv->table[_kv_map_search_index_for_lookup(kv, key)];
  return candidate.val;
}

static void _kv_map_reindex(kv_map* kv) {
  for (uint32_t i = 0; i <= kv->mask; i++) {
    _kv_pair kv_pair = kv->table[i];
    if (kv_pair.key != NULL) {
      uint32_t index = _kv_map_search_index_for_insert(kv, kv_pair.key);
      if (index == i) {
        continue;
      } else {
        kv->table[index] = kv->table[i];
        kv->table[i].key = NULL;
        if (kv->table[(i + 1) & kv->mask].val != NULL) {
          kv->table[i].val = KV_REMOVED_MARKER;
        } else {
          kv->table[i].val = NULL;
        }
      }
    }
  }
  // Lookup all kv pairs to move into removed entries
  for (uint32_t i = 0; i <= kv->mask; i++) {
    _kv_pair kv_pair = kv->table[i];
    if (kv_pair.key != NULL) {
      _kv_map_search_index_for_lookup(kv, kv_pair.key);
    }
  }
  // Remove all removed entires
  for (uint32_t i = 0; i <= kv->mask; i++) {
    _kv_pair kv_pair = kv->table[i];
    if (kv_pair.val == KV_REMOVED_MARKER) {
      kv_pair.val = NULL;
    }
  }
}

static bool _kv_map_inplace_expand(kv_map* kv) {
  int size = kv->mask + 1;
  _kv_pair* new_table = realloc(kv->table, sizeof(_kv_pair) * (size)*2);
  if (!new_table) {
    return false;
  }
  kv->table = new_table;
  for (int i = size; i < size * 2; i++) {
    kv->table[i] = (_kv_pair){NULL, NULL};
  }
  kv->mask = (kv->mask << 1) | 1;
  _kv_map_reindex(kv);
  return true;
}

bool kv_map_set(kv_map* kv, const char* key, const char* val) {
  if (kv->resize_enabled && kv->count == (kv->mask / 2)) {
    if (!_kv_map_inplace_expand(kv)) {
      return false;
    }
  } else if (kv->count == kv->mask) {
    // IOW if count == table size - 1 (leave one null entry to terminate
    // probing)
    return false;
  }
  uint32_t index = _kv_map_search_index_for_insert(kv, key);
  // fprintf(stderr, "%"PRIu32"\n", index);
  _kv_pair candidate = kv->table[index];
  char* _key = (char*)key;
  char* _val = (char*)val;
  if (kv->copy_strings) {
    // If our key already exists then we free the existing value and retain the
    // key, otherwise we create the new key
    if (candidate.key != NULL) {
      _key = candidate.key;
      free(candidate.val);
    } else {
      _key = strdup(_key);
      if (!_key) {
        return false;
      }
    }
    _val = strdup(_val);
    if (_val == NULL) {
      free(_key);
      return false;
    }
  }
  candidate.key = _key;
  candidate.val = _val;
  kv->table[index] = candidate;
  kv->count++;
  return true;
}

bool kv_map_unset(kv_map* kv, const char* key) {
  uint32_t index = _kv_map_search_index_for_lookup(kv, key);
  _kv_pair candidate = kv->table[index];
  if (candidate.key) {
    if (kv->copy_strings) {
      free(candidate.key);
      free(candidate.val);
    }
    candidate.key = NULL;
    candidate.val =
        KV_REMOVED_MARKER;  // Marks 'was present' to keep probing intact
    kv->table[index] = candidate;
    kv->count--;
    return true;
  }
  return false;
}

bool kv_map_iterate(kv_map* kv, kv_map_iterate_callback callback, void* data) {
  for (int i = 0; i <= kv->mask; i++) {
    _kv_pair kv_pair = kv->table[i];
    if (kv_pair.key) {
      if (!callback(kv_pair.key, kv_pair.val, data)) {
        return false;
      }
    }
  }
  return true;
}

void kv_map_print(kv_map* kv, FILE* fp) {
  fprintf(fp, "{\n");
  for (int i = 0; i <= kv->mask; i++) {
    if (kv->table[i].key) {
      fprintf(fp, "\t\"%s\": \"%s\"\n", kv->table[i].key, kv->table[i].val);
    }
  }
  fprintf(fp, "}\n");
}

void kv_map_empty(kv_map* kv) {
  for (int i = 0; i <= kv->mask; i++) {
    if (kv->copy_strings) {
      free(kv->table[i].key);
      free(kv->table[i].val);
    }
    kv->table[i].key = NULL;
    kv->table[i].val = NULL;
    kv->count = 0;
  }
}

void kv_map_free(kv_map* kv) {
  if (kv->copy_strings) {
    for (int i = 0; i <= kv->mask; i++) {
      if (kv->table[i].key != NULL) {
        free(kv->table[i].key);
        free(kv->table[i].val);
      }
    }
  }
  free(kv->table);
  free(kv);
}
