#ifndef K_TERMINATED_H
#define K_TERMINATED_H

#include "k_task.h"

#include <stdint.h>

extern struct basic_queue *terminated_queue;
extern struct basic_queue *blocking_queue;

struct blocking_node {
    struct task_struct *task;
    uint16_t pid;
};

void terminated_init();

// WIP
void terminated_update();

/** Add a task to a blocking queue, blocked for pid */
int terminated_blocking_queue_add(struct task_struct *t, uint16_t pid);

int terminated_queue_add(struct task_struct *t);
struct task_struct *terminated_collect_pid(uint16_t pid);

void test_terminated_queue_add(struct task_struct *task);
void test_terminated_blocking_queue_add(struct task_struct *task, uint16_t pid);
void test_terminated_collect_pid(struct task_struct *task, uint16_t pid);

#endif