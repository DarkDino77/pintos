#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "map.h"

void map_init(struct map *m)
{
    memset(m->content, 0, MAP_SIZE * sizeof(*m->content));

    for (int i = 0; i < MAP_SIZE; ++i) {
        m->free_slots[i] = i;
    }

    m->free_slots_size = MAP_SIZE;
}

key_t map_insert(struct map* m, value_t v)
{
    assert(m->free_slots_size > 0);

    const key_t index = m->free_slots[MAP_SIZE - m->free_slots_size];
    m->free_slots_size -= 1;

    m->content[index] = v;//copy_value(v);

    return index;
}

value_t map_find(struct map* m, key_t k) 
{
    assert(k < MAP_SIZE);
    return m->content[k];
}

value_t map_remove(struct map* m, key_t k)
{
    m->free_slots[m->free_slots_size++] = k;

    value_t value = m->content[k];
    m->content[k] = NULL;

    return value;
}

void map_for_each(struct map* m,
    void (*exec)(key_t k, value_t v, int aux),
    int aux)
{
    for (key_t i = 0; i < MAP_SIZE; ++i) {
        value_t curr = m->content[i];

        if (curr) {
            exec(i, curr, aux);
        }
    }
}

void map_remove_if(struct map* m,
    bool (*cond)(key_t k, value_t v, int aux),
    int aux)
{
    for (key_t i = 0; i < MAP_SIZE; ++i) {
        value_t curr = m->content[i];

        if (curr && cond(i, curr, aux)) {
            map_remove(m, i);
        }
    }
}