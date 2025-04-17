#include <stddef.h>
#include <stdbool.h>
#include <string.h>

#include "plist.h"

struct plist process_list;

static bool pid_is_valid(const pid_t pid) 
{
    return pid >= 0 && pid < PLIST_CAPACITY && !process_list.content[pid].is_free;
}

void plist_init()
{
    memset(process_list.content, 0, PLIST_CAPACITY * sizeof(*process_list.content));

    for (int i = 0; i < PLIST_CAPACITY; ++i) {
      process_list.free_pids[i] = i;
    }

    process_list.free_pid_count = PLIST_CAPACITY;
}

int plist_insert(struct process *proc)
{
    if (process_list.free_pid_count > 0) {
        const int pid = process_list.free_pids[process_list.free_pid_count - 1];
        
        process_list.free_pid_count -= 1;
        process_list.content[pid] = *proc;

        return pid;
    }

    return INVALID_PID;
}

struct process *plist_find(pid_t pid)
{
    // returnera null om den inte finns
    // bounds check
    if (!pid_is_valid(pid)) {
        return NULL;
    }


    return &process_list.content[pid];
}

struct process *plist_remove(pid_t pid)
{
    if (!pid_is_valid(pid)) {
        return NULL;
    }

    // markera som ledig
    return &process_list.content[pid];
}