#include "k_scheduler.h"
#include "basic_container.h"
#include "k_task_manager.h"


void task_remove_queue(struct task_struct * task, struct basic_queue * queue) {
    struct basic_node *n = queue->head;
    while (n) {
        if (n->item == task) {
            // remove the node from the queue
            if (n->prev) {
                n->prev->next = n->next;
            } else {
                queue->head = n->next;
            }
            if (n->next) {
                n->next->prev = n->prev;
            } else {
                queue->tail = n->prev;
            }
            queue->count--;
            return;
        }
        n = n->next;
    }
}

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
            task_remove_queue(current, &active_tasks);
            clear_task_struct(current);
        }
       //remove_terminated_tasks();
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

// Not used
void remove_terminated_tasks() {
    struct basic_node *n = active_tasks.head;
    while (n) {
        struct task_struct *task = (struct task_struct *) n->item;
        if (task->state == TERMINATED_STATE) {
            struct basic_node *next = n->next;
            task_remove_queue(task, &active_tasks);
            clear_task_struct(task);
            n = next;
        } else {
            n = n->next;
        }
    }
}

