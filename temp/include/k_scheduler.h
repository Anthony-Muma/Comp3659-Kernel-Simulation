#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "task.h"

// Round-robin scheduler returns the next task to run, or NULL if no tasks are ready and places the current task at the back of the ready queue if it is not terminated
struct task_struct * scheduler_rr(struct task_struct * current);

void scheduler_init();
void test_scheduler_rr();

#endif