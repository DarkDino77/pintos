#pragma once

#include <stddef.h>

/* do not forget the guard against multiple includes */

#define MAP_SIZE 3

typedef char* value_t;
typedef int key_t;

struct map {
    value_t content[MAP_SIZE];
    size_t free_slots[MAP_SIZE];
    size_t free_slots_size;
};

void map_init(struct map *m);
key_t map_insert(struct map* m, value_t v);
value_t map_find(struct map* m, key_t k);
value_t map_remove(struct map* m, key_t k);
void map_for_each(struct map* m,
    void (*exec)(key_t k, value_t v, int aux),
    int aux);
void map_remove_if(struct map* m,
    bool (*cond)(key_t k, value_t v, int aux),
    int aux);