#include "k_task.h"
#include "k_terminated.h"
#include "basic_container.h"
#include "k_scheduler.h"
#include <stdio.h>
#include <stdlib.h>

#include <stdint.h>

struct basic_queue *terminated_queue;
struct basic_queue *blocking_queue;

void terminated_init(){
    terminated_queue = malloc(sizeof(struct basic_queue));
    blocking_queue = malloc(sizeof(struct basic_queue));
    queue_init(terminated_queue); 
    queue_init(blocking_queue); 
}

void terminated_update(){}

int terminated_blocking_queue_add(struct task_struct *t, uint16_t pid){
    struct blocking_node *node = malloc(sizeof(struct blocking_node));
    if (node == NULL) {
        fprintf(stderr, "Error: Failed to allocate memory for blocking_node\n");
        return -1;
    }
    node->task = t;
    node->pid = pid;
    queue_push(blocking_queue, node);
    return 0;
}

int terminated_queue_add(struct task_struct *t){
    queue_push(terminated_queue, t);
    struct task_struct *collected = terminated_collect_pid(t->pid);
    if (collected != NULL) {
        scheduler_add_ready(collected);
    }
    return 0;
}

// When called, collected blocked tasks should be returned to the ready queue. 
struct task_struct *terminated_collect_pid(uint16_t pid){
    struct basic_node *current = blocking_queue->head;
    while (current != NULL) {
        struct blocking_node *blocking_node = (struct blocking_node *)current->item;
        if (blocking_node->pid == pid) {
            // Found a task with the given pid, remove it from the blocking queue
            queue_pop(blocking_queue);
            struct task_struct *task = blocking_node->task;
            return task;
        }
        current = current->next;
    }
    return NULL;
}


void test_terminated_queue_add(struct task_struct *task){
    int old_count = terminated_queue->count;
    terminated_queue_add(task);
    if (terminated_queue->count != old_count + 1) {
        printf("Test failed: task not added to terminated queue\n");
    } else {
        printf("Test passed: task added to terminated queue\n");
    }
}

void test_terminated_blocking_queue_add(struct task_struct *task, uint16_t pid){
    int old_count = blocking_queue->count;
    terminated_blocking_queue_add(task, pid);
    if (blocking_queue->count != old_count + 1) {
        printf("Test failed: task not added to blocking queue\n");
    } else {
        printf("Test passed: task added to blocking queue\n");
    }
}

void test_terminated_collect_pid(struct task_struct *task, uint16_t pid){
    terminated_blocking_queue_add(task, pid);
    struct task_struct *collected = terminated_collect_pid(pid);
    if (collected == NULL || collected->pid != pid) {
        printf("Test failed: task not collected from blocking queue\n");
    } else {
        printf("Test passed: task collected from blocking queue\n");
    }
}
