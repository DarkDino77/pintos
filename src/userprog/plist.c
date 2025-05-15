#include <stddef.h>
#include <stdbool.h>
#include <string.h>

#include "plist.h"
#include "threads/synch.h"

struct plist process_list;

static bool pid_is_valid(const pid_t pid)
{
    return pid >= 0 && pid < PLIST_CAPACITY ;
}

void plist_init()
{
    memset(process_list.content, 0, PLIST_CAPACITY * sizeof(*process_list.content));

    for (int i = 0; i < PLIST_CAPACITY; ++i) {
      struct process *proc = &process_list.content[i];
      process_list.free_pids[i] = PLIST_CAPACITY - i - 1;
      proc->is_free = true;

      sema_init(&proc->wait_sema, 0);
      lock_init(&proc->process_lock);
    }

    process_list.free_pid_count = PLIST_CAPACITY;

    lock_init(&process_list.process_list_lock);
}

pid_t plist_insert(const pid_t parent_pid)
{
  pid_t pid = INVALID_PID;

  /* Lock the global lock while we acquire a pid */
  lock_acquire(&process_list.process_list_lock);
  if (process_list.free_pid_count > 0) {
    pid = process_list.free_pids[process_list.free_pid_count - 1];

    process_list.free_pid_count -= 1;
  }

  if (pid != INVALID_PID) {
    struct process *proc = &process_list.content[pid];
    proc->parent_pid = parent_pid;
    proc->alive_count = 2;
    proc->is_free = false;
    proc->exit_code = -1;
  }

  // TODO: can this lock be moved up to after the first if-block?
  lock_release(&process_list.process_list_lock);

  return pid;
}

struct process *plist_find(pid_t pid)
{
  struct process *result = NULL;

  if (pid_is_valid(pid) ) {

    //lock_acquire(&process_list.content[pid].process_lock);
    if (!process_list.content[pid].is_free) {
        result = &process_list.content[pid];
    }
    //lock_release(&process_list.content[pid].process_lock);
  }

  return result;
}

struct process *plist_remove(pid_t pid)
{

  struct process *result = NULL;

  if (pid_is_valid(pid)  ) {
    //lock_acquire(&process_list.process_list_lock);
    if (!process_list.content[pid].is_free) {
      const int free_index = process_list.free_pid_count++;
      process_list.free_pids[free_index] = pid;

      process_list.content[pid].is_free = true;

      result = &process_list.content[pid];
    }
    //lock_release(&process_list.process_list_lock);
  }
  return result;
}

void plist_for_each(void (*exec)(pid_t, struct process *, int), int aux)
{
  for (int i = 0; i < PLIST_CAPACITY; ++i) {
    struct process *proc = &process_list.content[i];

    /* We don't need to lock when checking is_free here since it can't be changed without holding global list lock */
    //lock_acquire(&proc->process_lock);
    lock_acquire(&process_list.process_list_lock);
    // TODO: snygga till
    if (!proc->is_free) {
     lock_release(&process_list.process_list_lock);
     exec(i, proc, aux);
    }else {
      lock_release(&process_list.process_list_lock);
    }
    //lock_release(&proc->process_lock);
  }
}
