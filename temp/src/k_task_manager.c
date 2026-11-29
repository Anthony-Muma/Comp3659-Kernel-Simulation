#include "k_task_manager.h"
#include "task.h"
#include "basic_container.h"
#include <stdio.h>
#include <stdlib.h>


struct basic_queue active_tasks;

struct basic_queue ready_queue;

struct task_struct *current_task;


void initialize_task_manager() {
    queue_init(&active_tasks);
    queue_init(&ready_queue);
    current_task = NULL;
}

void put_task_in_ready_queue(struct task_struct *task) {
    if (!task) {
        fprintf(stderr, "Invalid task\n");
        return;
    }
    queue_push(&ready_queue, task);
}

void test_task_manager() {
    initialize_task_manager();
    // Create a dummy task
    struct task_struct *task1 = malloc(sizeof(struct task_struct));
    task1->pid = 1;
    task1->state = READY_STATE;
    struct task_struct *task2 = malloc(sizeof(struct task_struct));
    task2->pid = 2;
    task2->state = READY_STATE;
    struct task_struct *task3 = malloc(sizeof(struct task_struct));
    task3->pid = 3;
    task3->state = READY_STATE;

    put_task_in_ready_queue(task1);
    put_task_in_ready_queue(task2);
    put_task_in_ready_queue(task3);

    if (ready_queue.count != 3) {
        printf("Test failed: ready queue count is %u, expected 3\n", ready_queue.count);
    } else {
        printf("Test passed: ready queue count is 3\n");
    }

    struct task_struct *dequeued_task1 = (struct task_struct *)queue_pop(&ready_queue);
    struct task_struct *dequeued_task2 = (struct task_struct *)queue_pop(&ready_queue);
    struct task_struct *dequeued_task3 = (struct task_struct *)queue_pop(&ready_queue);

    if (dequeued_task1 != &task1 || dequeued_task2 != &task2 || dequeued_task3 != &task3) {
        printf("Test failed: tasks dequeued in wrong order\n");
    } else {
        printf("Test passed: tasks dequeued in correct order\n");
    }

    clear_task_struct(task1);
    clear_task_struct(task2);
    clear_task_struct(task3);
    
}


void print_ready_queue(FILE *out) {
    fprintf(out, "Ready Queue:\n");
    struct basic_node *n = ready_queue.head;
    while (n) {
        struct task_struct *task = (struct task_struct *) n->item;
        fprintf(out, "  Task PID: %u\n", task->pid);
        n = n->next;
    }
}

void print_active_tasks(FILE *out) {
    fprintf(out, "Active Tasks:\n");
    struct basic_node *n = active_tasks.head;
    while (n) {
        struct task_struct *task = (struct task_struct *) n->item;
        fprintf(out, "  Task PID: %u\n", task->pid);
        n = n->next;
    }
}

void print_current_task(FILE *out) {
    fprintf(out, "Current Task:\n");
    if (current_task) {
        fprintf(out, "  Task PID: %u\n", current_task->pid);
    } else {
        fprintf(out, "  No current task\n");
    }
}

void print_task_manager_state(FILE *out) {
    print_active_tasks(out);
    print_ready_queue(out);
    print_current_task(out);
}