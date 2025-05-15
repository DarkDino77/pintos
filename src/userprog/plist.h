#ifndef _PLIST_H_
#define _PLIST_H_


/* Place functions to handle a running process here (process list).

   plist.h : Your function declarations and documentation.
   plist.c : Your implementation.

   The following is strongly recommended:

   - A function that given process inforamtion (up to you to create)
     inserts this in a list of running processes and return an integer
     that can be used to find the information later on.

   - A function that given an integer (obtained from above function)
     FIND the process information in the list. Should return some
     failure code if no process matching the integer is in the list.
     Or, optionally, several functions to access any information of a
     particular process that you currently need.

   - A function that given an integer REMOVE the process information
     from the list. Should only remove the information when no process
     or thread need it anymore, but must guarantee it is always
     removed EVENTUALLY.

   - A function that print the entire content of the list in a nice,
     clean, readable format.

 */

#include "threads/synch.h"
#include "process.h"

#define PLIST_CAPACITY 128
#define INVALID_PID -1

struct plist {
  struct process content[PLIST_CAPACITY];
  pid_t free_pids[PLIST_CAPACITY];
  size_t free_pid_count;
  struct lock process_list_lock;
};
extern struct plist process_list;
void plist_init(void);
pid_t plist_insert(const pid_t parent_pid);
struct process *plist_find(pid_t pid);
struct process *plist_remove(pid_t pid);
void plist_for_each(void (*exec)(pid_t, struct process *, int), int aux);

#endif
