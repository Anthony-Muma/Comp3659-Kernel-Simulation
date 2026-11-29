#ifndef K_TERMINATED_H
#define K_TERMINATED_H

#include "k_task.h"

#include <stdint.h>

void terminated_init();

void terminated_update();

/** Add a task to a blocking queue, blocked for pid */
int terminated_blocking_queue_add(struct task_struct *t, uint16_t pid);

int terminated_queue_add(struct task_struct *t);
struct task_struct *terminated_collect_pid(uint16_t pid);

#endif