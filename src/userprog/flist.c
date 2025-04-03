#include <stddef.h>

#include "debug.h"
#include "flist.h"

void flist_init(struct flist *f)
{
  f->free_fd_count = FLIST_CAPACITY;

  for (int i = 0; i < FLIST_CAPACITY; ++i) {
    f->open_files[i] =  NULL;
    f->free_fds[i] = i;
  }
}

int flist_insert(struct flist *fl, struct file *f)
{
  ASSERT(fl->free_fd_count > 0);

  const int fd = fl->free_fds[fl->free_fd_count--];
  fl->open_files[fd] = f;

  return fd;
}

struct file *flist_find(struct flist *fl, int fd)
{
  ASSERT(fd < FLIST_CAPACITY);
  return fl->open_files[fd];
}

struct file *flist_remove(struct flist *fl, int fd)
{
  ASSERT(fd < FLIST_CAPACITY);
  ASSERT(fl->open_files[fd]); // Should actually be contained in list

  fl->free_fds[fl->free_fd_count++] = fd;

  struct file *f = fl->open_files[fd];
  fl->open_files[fd] = NULL;

  return f;
}
