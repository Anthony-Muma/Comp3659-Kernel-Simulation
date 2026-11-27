#ifndef K_TASK_MANAGER_H
#define K_TASK_MANAGER_H

#include "task.h"
#include "basic_container.h"

extern struct basic_queue active_tasks;

extern struct basic_queue ready_queue;

extern struct task_struct *current_task;

void initialize_task_manager();
void put_task_in_ready_queue(struct task_struct *task);

#endif