#include "k_task_manager.h"
#include "task.h"
#include "basic_container.h"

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
