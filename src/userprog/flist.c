#include <stddef.h>

#include "flist.h"

#include <debug.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define FIRST_VALID_FD (STDOUT_FILENO + 1)
#define LAST_VALID_FD  (FIRST_VALID_FD + FLIST_CAPACITY)

static size_t fd_to_index(const int fd)
{
    ASSERT(fd >= FIRST_VALID_FD);
    return fd - FIRST_VALID_FD;
}

static bool fd_is_valid(struct flist* fl, int fd){
  if ((fd >= FIRST_VALID_FD) && (fd < LAST_VALID_FD)) {
    return fl->content[fd_to_index(fd)];
  }

  return false;
}

void flist_init(struct flist *fl)
{
    memset(fl->content, 0, FLIST_CAPACITY * sizeof(*fl->content));

    for (int i = 0; i < FLIST_CAPACITY; ++i) {
      fl->free_fds[i] = FIRST_VALID_FD + i;
    }

    fl->free_fd_count = FLIST_CAPACITY;
}

int flist_insert(struct flist* fl, struct file* v)
{
    if (fl->free_fd_count > 0){

        const int fd = fl->free_fds[FLIST_CAPACITY - fl->free_fd_count];
        const int index = fd_to_index(fd);

        fl->free_fd_count -= 1;
        fl->content[index] = v;

        return fd;
    }
    
    return -1;
}

struct file* flist_find(struct flist* fl, int fd)
{
    if(!fd_is_valid(fl, fd)) {
      return NULL;
    }

    return fl->content[fd_to_index(fd)];
}

struct file* flist_remove(struct flist* fl, int fd)
{
    if(!fd_is_valid(fl, fd)){
      return NULL;
    }

    fl->free_fds[fl->free_fd_count++] = fd;

    const int index = fd_to_index(fd);
    struct file* value = fl->content[index];

    fl->content[index] = NULL;

    return value;
}

void flist_for_each(struct flist* fl,
    void (*exec)(int fd, struct file* v, int aux),
    int aux)
{
    for (int i = 0; i < FLIST_CAPACITY; ++i) {
        struct file* curr = fl->content[i];

        if (curr) {
            exec(FIRST_VALID_FD + i, curr, aux);
        }
    }
}

void flist_remove_if(struct flist* fl,
    bool (*cond)(int fd, struct file* v, int aux),
    int aux)
{
    for (int i = 0; i < FLIST_CAPACITY; ++i) {
        struct file* curr = fl->content[i];
        const int fd = FIRST_VALID_FD + i;

        if (curr && cond(fd, curr, aux)) {
            flist_remove(fl, fd);
        }
    }
}
