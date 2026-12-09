#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "k_terminated.h"
#include "k_task.h"
#include "k_scheduler.h"

#include "basic_container.h"

static struct basic_queue terminated_queue;
static struct basic_queue blocking_queue;

/* --------------------------------- HELPERS -------------------------------- */

static struct basic_node *find_terminated_task_bn(uint16_t pid) {
    struct basic_node *current = terminated_queue.head;

    while (current != NULL) {

        struct task_struct *task = (struct task_struct *)current->item;

        if (task->pid == pid) {
            return current;
        }

        current = current->next;
    }

    return NULL;
}

static struct basic_node *find_blocking_node_bn(uint16_t pid) {
    struct basic_node *current = blocking_queue.head;

    while (current != NULL) {

        struct blocking_node *blocking_node = (struct blocking_node *)current->item;

        if (blocking_node->pid == pid) {
            return current;
        }

        current = current->next;
    }

    return NULL;
}

/* ------------------------------- DEFINITIONS ------------------------------ */

void terminated_init(){
    queue_init(&terminated_queue); 
    queue_init(&blocking_queue); 
}

int terminated_blocking_queue_add(struct task_struct *t, uint16_t pid){
    struct blocking_node *node = malloc(sizeof(struct blocking_node));

    if (node == NULL) {
        fprintf(stderr, "Error: Failed to allocate memory for blocking_node\n");
        return -1;
    }

    node->task = t;
    node->pid = pid;

    queue_push(&blocking_queue, node);

    struct task_struct *collected = terminated_collect_pid(pid);

    if (collected != NULL) {
        scheduler_add_ready(collected);
    }

    return 0;
}

int terminated_queue_add(struct task_struct *t){

    queue_push(&terminated_queue, t);
    struct task_struct *collected = terminated_collect_pid(t->pid);

    if (collected != NULL) {
        scheduler_add_ready(collected);
    }

    return 0;
}

// When called, collected blocked tasks should be returned to the ready queue. 
struct task_struct *terminated_collect_pid(uint16_t pid){
    struct basic_node *terminated_task_bn = find_terminated_task_bn(pid);
    struct basic_node *blocking_node_bn = find_blocking_node_bn(pid);

    if (terminated_task_bn && blocking_node_bn) {
        
        struct task_struct *terminated_task = (struct task_struct *)terminated_task_bn->item;
        struct blocking_node *blocking_node = (struct blocking_node *)blocking_node_bn->item;

        queue_node_remove(&blocking_queue, blocking_node_bn);
        queue_node_remove(&terminated_queue, terminated_task_bn);

        struct task_struct *unblocked_task = blocking_node->task;
        
        free(blocking_node);
        clear_task_struct(terminated_task);

        return unblocked_task;
    }

    return NULL;
}

/* ---------------------------------- TESTS --------------------------------- */

void test_terminated_queue_add(struct task_struct *task){
    int old_count = terminated_queue.count;
    terminated_queue_add(task);
    if (terminated_queue.count != old_count + 1) {
        printf("Test failed: task not added to terminated queue\n");
    } else {
        printf("Test passed: task added to terminated queue\n");
    }
}

void test_terminated_blocking_queue_add(struct task_struct *task, uint16_t pid){
    int old_count = blocking_queue.count;
    terminated_blocking_queue_add(task, pid);
    if (blocking_queue.count != old_count + 1) {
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
