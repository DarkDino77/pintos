#include <stdio.h>
#include <syscall-nr.h>
#include "userprog/syscall.h"
#include "flist.h"
#include "threads/interrupt.h"
#include "threads/thread.h"

/* header files you probably need, they are not used yet */
#include <string.h>
#include "filesys/filesys.h"
#include "filesys/file.h"
#include "threads/vaddr.h"
#include "threads/init.h"
#include "userprog/pagedir.h"
#include "userprog/process.h"
#include "devices/input.h"

static void syscall_handler (struct intr_frame *);

void
syscall_init (void)
{
  intr_register_int (0x30, 3, INTR_ON, syscall_handler, "syscall");
}


/* This array defined the number of arguments each syscall expects.
   For example, if you want to find out the number of arguments for
   the read system call you shall write:

   int sys_read_arg_count = argc[ SYS_READ ];

   All system calls have a name such as SYS_READ defined as an enum
   type, see `lib/syscall-nr.h'. Use them instead of numbers.
 */
const int argc[] = {
  /* basic calls */
  0, 1, 1, 1, 2, 1, 1, 1, 3, 3, 2, 1, 1,
  /* not implemented */
  2, 1,    1, 1, 2, 1, 1,
  /* extended, you may need to change the order of these two (plist, sleep) */
  0, 1
};

static void
syscall_handler (struct intr_frame *f)
{
  int32_t* esp = (int32_t*)f->esp;

  switch (esp[0])
  {
    case SYS_HALT:
    {
      power_off();
      break;
    }

    case SYS_EXIT:
    {
      printf("System exit paramerter: %d\n", esp[1]);
      thread_exit();
      break;
    }

    case SYS_READ: {
      const int fd = esp[1];
      uint8_t *buffer = (uint8_t *)esp[2];
      const unsigned int length = esp[3];

      if (fd == STDIN_FILENO) {
        /* Read input from console */
        unsigned int i;
        for (i = 0; i < length; i++) {
          uint8_t result = input_getc();

          if (result == '\r')
            result = '\n';

          buffer[i] = result;
        }

        f->eax = i;
      } else {
        /* Read from regular file */
        struct thread *t = thread_current();
        struct file *opened_file = flist_find(&t->open_file_table, fd);

        if (!opened_file) {
          /* File isn't opened by process, return -1 */
          f->eax = -1;
        } else {
          const int bytes_read = file_read(opened_file, buffer, length);
          f->eax = bytes_read;
        }
      }

      break;
    }

    case SYS_WRITE: {
      const int fd = esp[1];
      const char *buffer = (char *)esp[2];
      const size_t length = (size_t)esp[3];

      if (fd == STDOUT_FILENO) {
        /* Print to console */
        putbuf(buffer, length);

        f->eax = length;
      } else {
        /* Write to file */
        struct thread *t = thread_current();
        struct file *opened_file = flist_find(&t->open_file_table, fd);

        if (!opened_file) {
          /* File isn't opened by process, return -1 */
          f->eax = -1;
        } else {
          const int bytes_written = file_write(opened_file, buffer, length);
          f->eax = bytes_written;
        }
      }

      break;
    }

  case SYS_CREATE: {
    const char *name = (const char *)esp[1];
    const unsigned int size = esp[2];

    const bool result = filesys_create(name, size);
    f->eax = result;

    break;
  }

  case SYS_OPEN: {
    const char *name = (const char *)esp[1];
    struct file *opened_file = filesys_open(name);

    if (!opened_file) {
      /* File doesn't exist or can't be opened, return -1 */
      f->eax = -1;
    } else {
      /* Insert the opened file into the threads open file table */
      struct thread *t = thread_current();
      int fd = flist_insert(&t->open_file_table, opened_file);

      /* Return the file descriptor */
      f->eax = fd;
    }

    break;
  }

  case SYS_CLOSE: {
    const int fd = esp[1];
    struct thread *t = thread_current();
    struct file *file_to_close = flist_find(&t->open_file_table, fd);

    if (file_to_close) {
      file_close(file_to_close);
      flist_remove(&t->open_file_table, fd);
    }

    break;
  }

  case SYS_FILESIZE: {
    const int fd = esp[1];
    struct thread *t = thread_current();
    struct file *fi = flist_find(&t->open_file_table, fd);

    if (!fi) {
      f->eax = -1;
    } else {
      const off_t len = file_length(fi);
      f->eax = len;
    }

    break;
  }

  case SYS_SEEK: {
    const int fd = esp[1];
    const unsigned int offs = esp[2];
    struct thread *t = thread_current();
    struct file *fi = flist_find(&t->open_file_table, fd);

    if (fi && (offs >= 0)) {
      const off_t file_len = file_length(fi);

      if (offs < file_len) {
        file_seek(fi, offs);
      } else {
        file_seek(fi, file_len);
      }
    }

    break;
  }

  case SYS_TELL: {
    const int fd = esp[1];
    struct thread *t = thread_current();
    struct file *fi = flist_find(&t->open_file_table, fd);

    if (!fi) {
      f->eax = -1;
    } else {
      const off_t offs = file_tell(fi);
      f->eax = offs;
    }

    break;
  }

  case SYS_REMOVE: {
    const char *name = (const char *)esp[1];
    const bool result = filesys_remove(name);

    f->eax = result;

    break;
  }

    default:
    {
      printf ("Executed an unknown system call!\n");
      ASSERT(false);

      printf ("Stack top + 0: %d\n", esp[0]);
      printf ("Stack top + 1: %d\n", esp[1]);

      thread_exit ();
    }
  }
}
