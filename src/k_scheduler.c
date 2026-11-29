#include "k_scheduler.h"
#include "k_task.h"
#include "basic_container.h"

static struct basic_queue ready_queue;

void scheduler_init() {
    queue_init(&ready_queue);
}

void scheduler_add_ready(struct task_struct *t) {
    if (t == NULL) return;
    t->state = TASK_STATE_READY;
    queue_push(&ready_queue, t);
}

struct task_struct *scheduler_get_next() {
    return (struct task_struct *) queue_pop(&ready_queue);
}