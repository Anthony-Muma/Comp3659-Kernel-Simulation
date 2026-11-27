#include "k_scheduler.h"
#include "basic_container.h"
#include "k_task_manager.h"
#include "task.h"
#include <stdio.h>
#include <stdlib.h>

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
            put_task_in_ready_queue(current);
        }
        if (current->state == TERMINATED_STATE) {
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

void test_scheduler_rr() {
    scheduler_init();
    // Create dummy tasks
    struct task_struct *task1 = malloc(sizeof(struct task_struct));
    task1->pid = 1;
    task1->state = READY_STATE;
    struct task_struct *task2 = malloc(sizeof(struct task_struct));
    task2->pid = 2;
    task2->state = READY_STATE;
    struct task_struct *task3 = malloc(sizeof(struct task_struct));
    task3->pid = 3;
    task3->state = READY_STATE;

    // Add tasks to the ready queue
    queue_push(&ready_queue, task1);
    queue_push(&ready_queue, task2);
    queue_push(&ready_queue, task3);

    // Simulate running tasks
    struct task_struct *current_task = NULL;
    current_task = scheduler_rr(current_task);
    if (current_task != task1) {
        printf("Test failed: expected task1, got task with PID %u\n", current_task->pid);
    } else {
        printf("Test passed: got task1\n");
    }
    current_task->state = RUNNING_STATE;
    current_task = scheduler_rr(current_task);
    if (current_task != task2) {
        printf("Test failed: expected task2, got task with PID %u\n", current_task->pid);
    } else {
        printf("Test passed: got task2\n");
    }
    current_task->state = RUNNING_STATE;
    current_task = scheduler_rr(current_task);
    if (current_task != task3) {
        printf("Test failed: expected task3, got task with PID %u\n", current_task->pid);
    } else {
        printf("Test passed: got task3\n");
    }
    current_task->state = TERMINATED_STATE;
    current_task = scheduler_rr(current_task);
    if (current_task != task1) {
        printf("Test failed: expected task1, got task with PID %u\n", current_task->pid);
    } else {
        printf("Test passed: got task1\n");
    }
    current_task->state = TERMINATED_STATE;
    current_task = scheduler_rr(current_task);
    if (current_task != &task2) {
        printf("Test failed: expected task2, got task with PID %u\n", current_task->pid);
    } else {
        printf("Test passed: got task2\n");
    }
    current_task->state = TERMINATED_STATE;
    current_task = scheduler_rr(current_task);
    if (current_task != NULL) {
        printf("Test failed: expected NULL, got task with PID %u\n", current_task->pid);
    } else {
        printf("Test passed: got NULL\n");
    }

    if (queue_is_empty(&ready_queue)) {
        printf("Test passed: ready queue is empty\n");
    } else {
        printf("Test failed: ready queue is not empty\n");
    }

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

