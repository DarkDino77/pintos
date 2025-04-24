#include <stdio.h>
#include <syscall-nr.h>
#include "userprog/syscall.h"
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
#include "devices/timer.h"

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

  switch ( esp[0] /* retrive syscall number */ )
  {
    case SYS_HALT:
    {
      power_off();
      break;
    }
    case SYS_EXIT:
    {
      process_exit(esp[1]);
      break;
    }

    case SYS_EXEC: 
    {
      const char *cmd_line = (const char *)esp[1];
      const pid_t pid = process_execute(cmd_line);

      f->eax = pid;
      break;
    }

    case SYS_WAIT: 
    {
      const pid_t pid = esp[1];
      const int status = process_wait(pid);

      f->eax = status;

      break;
    }

    case SYS_CREATE:
    {
      const char *name = (const char *)esp[1];
      unsigned int size = (unsigned int)esp[2];

      f->eax = filesys_create(name, size);

      break;
    }

    case SYS_REMOVE:
    {
      const char *name = (const char *)esp[1];
      f->eax = filesys_remove(name);

      break;
    }

    case SYS_OPEN:
    {
      const char *name = (const char *)esp[1];
      struct file *opened_file = filesys_open(name);

      if(!opened_file){
        f->eax = -1;
      } else {
        struct thread *current_thread =  thread_current();

        f->eax = flist_insert(&current_thread->fdtable, opened_file);
      }

      break;
    }

    case SYS_FILESIZE:
    {
      const int fd = (int)esp[1];
      struct thread *current_thread =  thread_current();
      struct file *fc= flist_find(&current_thread->fdtable, fd);

      if (fc) {
        f->eax = file_length(fc);
      } else {
        f->eax = -1;
      }

      break;
    }

    case SYS_READ:
    {
      const int fd = esp[1];
      uint8_t *buffer = (uint8_t *)esp[2];
      const unsigned int length = esp[3];

      if (fd != STDIN_FILENO) {
        /* fd is a regular file */
        struct thread *current_thread = thread_current();
        struct file *fc= flist_find(&current_thread->fdtable, fd);

        if (fc) {
          f->eax = file_read(fc, buffer, length);
        } else {
          f->eax = -1;
        }
      }
      else {
        /* fd is stdin */
        unsigned int i;
        for (i = 0; i < length; i++){
          uint8_t result = input_getc();

          if (result == '\r') {
            result = '\n';
          }

          putbuf((char *)&result, 1);

          buffer[i] = result;
        }

        f->eax = i;
      }

      break;
    }
    case SYS_WRITE:
    {
      const int fd = esp[1];
      char *buffer = (char *)esp[2];
      const size_t length = esp[3];

      if (fd != STDOUT_FILENO) {
        /* fd is a regular file */
        struct thread *current_thread = thread_current();
        struct file *fc = flist_find(&current_thread->fdtable, fd);

        if (fc) {
          f->eax = file_write(fc, buffer, length);
        } else {
          f->eax = -1;
        }
      }
      else {
        /* fd is stdout */
        putbuf(buffer, length);

        f->eax = length;
      }
      break;
    }

    case SYS_SEEK:
    {
      const int fd = (int)esp[1];
      unsigned int pos = esp[2];

      struct thread *current_thread =  thread_current();
      struct file *fc = flist_find(&current_thread->fdtable, fd);

      if (fc) {
        const unsigned int file_size = file_length(fc);

        if (pos > file_size) {
           pos = file_size;
        }

        file_seek(fc, pos);
      }

      break;
    }

    case SYS_TELL:
    {
      const int fd = (int)esp[1];
      struct thread *current_thread = thread_current();
      struct file *fc= flist_find(&current_thread->fdtable, fd);

      if (!fc) {
        f->eax = -1;
      } else {
        f->eax = file_tell(fc);
      }

      break;
    }
    case SYS_CLOSE:
    {
      const int fd = (int)esp[1];
      struct thread *current_thread =  thread_current();

      struct file *fc = flist_remove(&current_thread->fdtable, fd);

      if (fc) {
        filesys_close(fc);
      }

      break;
    }

    case SYS_PLIST: 
    {
      process_print_list();
      break;
    }

    case SYS_SLEEP: 
    {
      const int millis = esp[1];
      timer_msleep(millis);

      break;
    }

    default:
    {
      printf ("Executed an unknown system call!\n");

      printf ("Stack top + 0: %d\n", esp[0]);
      printf ("Stack top + 1: %d\n", esp[1]);

      thread_exit ();
    }
  }
}
