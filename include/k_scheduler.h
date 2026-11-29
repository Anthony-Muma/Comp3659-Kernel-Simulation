#ifndef K_SCHEDULER_H
#define K_SCHEDULER_H

#include "k_task.h"

void scheduler_init();

void scheduler_add_ready(struct task_struct *t);
struct task_struct *scheduler_get_next();

#endif