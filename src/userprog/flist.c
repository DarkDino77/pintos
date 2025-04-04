#include <stddef.h>

#include "debug.h"
#include "flist.h"

/* Translate file descriptor to index */
static int fd_index(const int fd)
{
  ASSERT(fd >= FIRST_VALID_FD);
  return fd - FIRST_VALID_FD;
}

void flist_init(struct flist *f)
{
  f->free_fd_count = FLIST_CAPACITY;

  for (int i = 0; i < FLIST_CAPACITY; ++i) {
    f->open_files[i] =  NULL;
    f->free_fds[i] = FIRST_VALID_FD + i;
  }
}

int flist_insert(struct flist *fl, struct file *f)
{
  ASSERT(fl->free_fd_count > 0);

  const int fd = fl->free_fds[fl->free_fd_count--];
  fl->open_files[fd_index(fd)] = f;

  return fd;
}

struct file *flist_find(struct flist *fl, int fd)
{
  if (!fd_is_valid(fl, fd)) {
    return NULL;
  }

  return fl->open_files[fd_index(fd)];
}

struct file *flist_remove(struct flist *fl, int fd)
{
  if (!fd_is_valid(fl, fd)) {
    return NULL;
  }

  fl->free_fds[fl->free_fd_count++] = fd;

  struct file *f = fl->open_files[fd];
  fl->open_files[fd_index(fd)] = NULL;

  return f;
}

bool fd_is_valid(struct flist *fl, const int fd)
{
  return (fd >= FIRST_VALID_FD) && (fd < FLIST_CAPACITY) &&
    (fl->open_files[fd_index(fd)] != NULL);
}
