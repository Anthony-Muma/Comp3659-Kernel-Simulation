#include "scheduler.h"
#include "task.h"
#include "basic_container.h"

// Keep one private ready queue instead of one copy per file that includes scheduler.h.
static struct basic_queue ready_queue;

// Define the time slice here so including scheduler.h doesn't create another symbol.
const int quantum = 3;

struct task_struct * scheduler_rr(struct task_struct * current) {
    // put current task at the back of the ready queue
    if (current) {
        if (current->state == RUNNING_STATE) {
            current->state = READY_STATE;
        }
        if(current->state != TERMINATED_STATE) {
            queue_push(&ready_queue, current);
        }
        else if (current->state == TERMINATED_STATE) {
            clear_task_struct(current);
        }

    }

    // get the next task from the front of the ready queue
    if (queue_is_empty(&ready_queue)) {
        return NULL;
    }
    struct task_struct * next_task = (struct task_struct *) queue_pop(&ready_queue);
    return next_task;
}

void scheduler_init() {
    queue_init(&ready_queue);
}
