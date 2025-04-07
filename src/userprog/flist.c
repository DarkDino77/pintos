#include <stddef.h>

#include "flist.h"

#include <debug.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

static bool fd_is_valid(struct flist* m, int fd);

static size_t fd_to_index(const int fd)
{
    ASSERT(fd >= FIRST_VALID_FD);
    return fd - FIRST_VALID_FD;
}

void flist_init(struct flist *m)
{
    memset(m->content, 0, FLIST_SIZE * sizeof(*m->content));

    for (int i = 0; i < FLIST_SIZE; ++i) {
        m->free_slots[i] = FIRST_VALID_FD + i;
    }

    m->free_slots_size = FLIST_SIZE;
}

int flist_insert(struct flist* m, struct file* v)
{
    ASSERT(m->free_slots_size > 0);

    const int fd = m->free_slots[FLIST_SIZE - m->free_slots_size];
    const int index = fd_to_index(fd);

    m->free_slots_size -= 1;
    m->content[index] = v;

    return fd;
}

struct file* flist_find(struct flist* m, int k) 
{
    if(!fd_is_valid(m,k)){
        return NULL;
    }

    return m->content[fd_to_index(k)];
}

struct file* flist_remove(struct flist* m, int k)
{
    if(!fd_is_valid(m,k)){
        return NULL;
    }
    
    m->free_slots[m->free_slots_size++] = k;

    int index = fd_to_index(k);
    struct file* value = m->content[index];
    m->content[index] = NULL;

    return value;
}

void flist_for_each(struct flist* m,
    void (*exec)(int k, struct file* v, int aux),
    int aux)
{
    for (int i = 0; i < FLIST_SIZE; ++i) {
        struct file* curr = m->content[i];

        if (curr) {
            exec(FIRST_VALID_FD + i, curr, aux);
        }
    }
}

void flist_remove_if(struct flist* m,
    bool (*cond)(int k, struct file* v, int aux),
    int aux)
{
    for (int i = 0; i < FLIST_SIZE; ++i) {
        struct file* curr = m->content[i];
        const int fd = FIRST_VALID_FD + i;

        if (curr && cond(fd, curr, aux)) {
            flist_remove(m, fd);
        }
    }
}

static bool fd_is_valid(struct flist* m, int fd){
    if (fd >= FIRST_VALID_FD && fd < FIRST_VALID_FD + FLIST_SIZE) {
        return m->content[fd_to_index(fd)];
    }
    return false;
}