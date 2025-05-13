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

/*
  Lås alltid globala låset först sedan lokala låset för o undvika


  - flist
    - en global för listan
  - plist
    - global för listan
    - per process
  - filesys?
    - när man öppnar fil, så den ej tas bort under tiden
  - inode
    - listan måste synkas? eller bara enskilda inodes?
    - inode_read_at och inode_write_at måste synkas.
      Låset rekommenderas läggas i inode-structen
  - directory?
    - lås i inoden i directory-structen,
      lås den när man gör operationer på hela directoryt
    - dir_add så flera ej lägger till samma filnamn samtidigt
  - file-structen
    - Räcker ej med bara inode
  - free_map?
    - globalt lås för hela free_map

  1.
    - Räcker dir_add?
      Skrivning till sektorer är synkade så de kan
      ej skriva över varandra.
      inode skapas och delas ej mellan processer kan bara
      delas i inode_open.
      Behöver bara låsa när man väl lägger till i dir.
    - free_map?
    - inode_create behöver inte synkroniseras eftersom den
      skapar en ny inode-struct som inte ännu kan vara delad
      mellan trådar
    - För att låsa en dir kan man låsa den directoryns inode
    - free_map allocate och release måste synkas eftersom de
      sätter flera bits
    - dir_open o dir_close behöver inte synkas så länge inode_* som anropas
      i dem är synkade
    - dir_add måste låsas, dvs lås directoryts inode.
      Samma för dir_remove

    Sammanfattning:
    - dir_add
      - lås hela directoryt mha låset i directoryts inode
      - Lås INNAN lookup, så kontrollen att namnet ej är upptaget
        görs EFTER att låset fåtts
    - bitmap_set_multiple -- lås loopen mha globalt lås
    - inode_close:
      - lås inodens lås under hela funktionen
      - Lås listan när man tar bort från den
        - Lås även prev och next i länkade listan
        - Gör funktion för o ta bort från inode-listan?


  2.
  - Lås dir_remove mha samma lås som dir_add använder,
    då kan de inte köra samtidigt
  - dir_add är redan låst
  - Se till att när man väl fått låset i dir_add/dir_remove så kontrollerar
    man att filen inte redan finns
  - inode_open
    - Lås listan
    - Bara inode_reopen behöver låsa inodens lås i sig? Eftersom inode->sector ej modifieras?
    - Om noden inte är öppen redan så allokeras en ny och den allokeringen kan inte delas
    - Lås även listan i branchen som allokerar ny inode
  - inode_reopen
    - Lokalt lås
  - inode_write_at
    - Lokalt lås
  - inode_remove
    - Lokalt lås


    flist:
    - flist globalt lås
    - flist_insert
    - flist_find
    - flist_remove
    - flist_for_each
       - lås hela loopen
    - flist_remove_if
       - lås hela loopen
    - fd_is_valid? eller är den redan låst?

    file:
    - lås på varje file-struct, för o synka pos

    plist:
    - pid_is_valid? eller är den redan låst?
    - plist_insert
    - plist_find
    - plist_remove
    - plist_for_each

    process:
    - lås
*/

/*
  - exec
  - open
  -read
  - write
  - remove
  - create
 */

static void syscall_handler (struct intr_frame *);

static bool verify_fix_length(void* start, unsigned length)
{
  // ADD YOUR CODE HERE
  struct thread *thread = thread_current();

  void *curr_addr = pg_round_down(start);
  size_t diff = (size_t)start - (size_t)curr_addr;

  for (unsigned i = 0; i < (length + diff); i += PGSIZE) {
      if (!is_user_vaddr(curr_addr)) {

        return false;
      }

    if (!pagedir_get_page(thread->pagedir, curr_addr)) {
      return false;
    }

    curr_addr = (char *)curr_addr + PGSIZE;
  }

  return true;
}

/* Verify all addresses from and including 'start' up to and including
 * the address first containg a null-character ('\0'). (The way
 * C-strings are stored.)
 */
static bool verify_variable_length(const char* start)
{
  struct thread *thread = thread_current();

  for (const char *c = start; ; ++c) {
    if (pg_round_down(c) == c || c == start) {
      if (!is_user_vaddr(c)) {
        return false;
      }

      if (!pagedir_get_page(thread->pagedir, c)) {
        return false;
      }
    }

    if (*c == '\0') {
      break;
    }
  }

  return true;
}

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

static int
handle_open(int32_t *esp)
{
  const char *name = (const char *)esp[1];

  if (!verify_variable_length(name)) {
    process_exit(-1);
    return -1;
  }

  struct file *opened_file = filesys_open(name);

  if (!opened_file) {
    return -1;
  }

  struct thread *current_thread =  thread_current();

  return flist_insert(&current_thread->fdtable, opened_file);
}

static int
handle_filesize(int32_t *esp)
{
  const int fd = esp[1];
  struct thread *current_thread =  thread_current();
  struct file *fc= flist_find(&current_thread->fdtable, fd);

  if (fc) {
    return file_length(fc);
  }

  return -1;
}

static int
handle_read(int32_t *esp)
{
  const int fd = esp[1];
  uint8_t *buffer = (uint8_t *)esp[2];
  const unsigned int length = esp[3];

  if (!verify_fix_length(buffer, length)) {
    process_exit(-1);
    return -1;
  }

  if (fd != STDIN_FILENO) {
    /* fd is a regular file */
    struct thread *current_thread = thread_current();
    struct file *fc = flist_find(&current_thread->fdtable, fd);

    if (fc) {
      return file_read(fc, buffer, length);
    } else {
      process_exit(-1);
      return -1;
    }
  } else {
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

    return i;
  }
}

static int
handle_write(int32_t *esp)
{
  const int fd = esp[1];
  char *buffer = (char *)esp[2];
  const size_t length = esp[3];

  if (!verify_fix_length(buffer, length)) {
    process_exit(-1);
    return -1;
  }

  if (fd != STDOUT_FILENO) {
    /* fd is a regular file */
    struct thread *current_thread = thread_current();
    struct file *fc = flist_find(&current_thread->fdtable, fd);

    if (fc) {
      return file_write(fc, buffer, length);
    } else {
      process_exit(-1);
      return -1;
    }
  } else {
    /* fd is stdout */
    putbuf(buffer, length);

    return length;
  }
}

static void
handle_seek(int32_t *esp)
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
}


static unsigned int
handle_tell(int32_t *esp)
{
  const int fd = esp[1];

  struct thread *current_thread = thread_current();
  struct file *fc = flist_find(&current_thread->fdtable, fd);

  if (!fc) {
    return -1;
  }

  return file_tell(fc);
}

static void
handle_close(int32_t *esp)
{
  const int fd = (int)esp[1];
  struct thread *current_thread =  thread_current();

  struct file *fc = flist_remove(&current_thread->fdtable, fd);

  if (fc) {
    filesys_close(fc);
  }
}

static void
syscall_handler (struct intr_frame *f)
{
  int32_t* esp = (int32_t*)f->esp;

  if (!verify_fix_length(esp, sizeof(*esp))) {
    process_exit(-1);

    return;
  }

  const int32_t syscall_nr = esp[0];

  if (syscall_nr >= SYS_NUMBER_OF_CALLS || syscall_nr < 0) {
    // TODO: don't duplicate code from default case in switch
    printf ("Executed an unknown system call!\n");

    printf ("Stack top + 0: %d\n", esp[0]);
    printf ("Stack top + 1: %d\n", esp[1]);

    process_exit(-1);

    return;
  }

  const int arg_count = argc[syscall_nr];

  /* Check that there is space for the number of arguments passed */
  if (!verify_fix_length(esp, (arg_count + 1) * sizeof(int32_t))) {
    process_exit(-1);

    return;
  }

  switch (syscall_nr)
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

      if (!verify_variable_length(cmd_line)) {
        f->eax = -1;
        process_exit(-1);
      } else {
        const pid_t pid = process_execute(cmd_line);

        f->eax = pid;
      }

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

      // TODO hjälpfunktion
      // TODO flytta till egen funktion
      if (!verify_variable_length(name)) {
        f->eax = -1;
        process_exit(-1);
      } else {
        f->eax = filesys_create(name, size);
      }

      break;
    }

    case SYS_REMOVE:
    {
      const char *name = (const char *)esp[1];

      if (!verify_variable_length(name)) {
        f->eax = -1;
        process_exit(-1);
      } else {
        f->eax = filesys_remove(name);
      }

      break;
    }

    case SYS_OPEN:
    {
      f->eax = handle_open(esp);

      break;
    }

    case SYS_FILESIZE:
    {
      f->eax = handle_filesize(esp);

      break;
    }

    case SYS_READ:
    {
      f->eax = handle_read(esp);

      break;
    }
    case SYS_WRITE:
    {
      f->eax = handle_write(esp);

      break;
    }

    case SYS_SEEK:
    {
      handle_seek(esp);

      break;
    }

    case SYS_TELL:
    {
      f->eax = handle_tell(esp);

      break;
    }
    case SYS_CLOSE:
    {
      handle_close(esp);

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

      process_exit(-1);
    }
  }
}
