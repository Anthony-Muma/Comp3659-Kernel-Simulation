/**
 * Tests for the semaphore trap handlers (SEM_INIT, SEM_WAIT, SEM_POST)
 */

#include <stdio.h>

#include "k_task.h"
#include "k_semaphore.h"
#include "k_dispatcher.h"
#include "k_scheduler.h"
#include "vm_cpu.h"
#include "config.h"

// Defined in k_dispatcher.c
extern struct task_struct *running_task;

static int passed = 0;
static int failed = 0;

static void check(int condition, const char *description) {
    printf("[%s] %s\n", condition ? "PASS" : "FAIL", description);
    if (condition) passed++;
    else failed++;
}

// Simulates a program running: TRAP with R0 set
static uint16_t trap(void (*handler)(void), uint16_t r0) {
    cpu.r[0] = r0;
    handler();
    return cpu.r[0];
}

static void test_init(void) {
    printf("\n--- Init ---\n");

    for (uint16_t i = 1; i <= MAX_SEMAPHORES; i++) {
        uint16_t id = trap(vector_sem_init_handler, 1);
        check(id == i, "init returns the next ID");
    }
    check(trap(vector_sem_init_handler, 1) == 0, "init returns 0 when the table is full");
}

static void test_wait_post(struct task_struct *parent, struct task_struct *thread) {
    printf("\n--- Wait and post ---\n");

    uint16_t parent_sp = parent->thread_context.sp;
    uint16_t thread_sp = thread->thread_context.sp;

    dispatcher_restore_context(parent, &cpu, "WAIT POST");
    uint16_t id = trap(vector_sem_init_handler, 1);
    check(id != 0, "semaphore created with count 1");
    if (id == 0) return;

    trap(vector_sem_wait_handler, id);
    check(running_task == parent && cpu.sp == parent_sp, "wait with count 1: task keeps running");

    scheduler_add_ready(thread);
    trap(vector_sem_wait_handler, id);
    check(parent->state == TASK_STATE_BLOCK_SEM, "wait with count 0: task is blocked");
    check(running_task == thread && cpu.sp == thread_sp, "wait with count 0: next ready task runs");

    trap(vector_sem_post_handler, id);
    check(parent->state == TASK_STATE_READY, "post wakes the waiting task");
    check(running_task == thread, "post: posting task keeps running");

    // Post handed the unit to the woken task, so this wait must block
    trap(vector_sem_wait_handler, id);
    check(thread->state == TASK_STATE_BLOCK_SEM, "post hands the unit over: next wait blocks");
    check(running_task == parent && cpu.sp == parent_sp, "woken task resumes");
    check(cpu.r[0] == id, "woken task's R0 is unchanged");

    trap(vector_sem_post_handler, id); // wakes thread
    trap(vector_sem_post_handler, id); // nobody waiting: count becomes 1
    trap(vector_sem_wait_handler, id);
    check(running_task == parent, "post with nobody waiting: next wait passes");
}

static void test_bad_ids(void) {
    printf("\n--- Bad IDs ---\n");

    struct task_struct *before_task = running_task;
    uint16_t before_pc = cpu.pc;
    uint16_t before_sp = cpu.sp;

    trap(vector_sem_wait_handler, 0);
    trap(vector_sem_post_handler, 0);
    trap(vector_sem_wait_handler, MAX_SEMAPHORES + 1);
    trap(vector_sem_post_handler, MAX_SEMAPHORES + 1);

    check(running_task == before_task && cpu.pc == before_pc && cpu.sp == before_sp,
          "invalid IDs are ignored");
}

static void test_unused_id(struct task_struct *parent) {
    printf("\n--- Unused ID ---\n");

    // Fresh table: ID 2 is in range but was never created
    semaphore_init();
    dispatcher_restore_context(parent, &cpu, "UNUSED");
    trap(vector_sem_init_handler, 0);

    uint16_t before_sp = cpu.sp;
    trap(vector_sem_wait_handler, 2);
    check(running_task == parent && cpu.sp == before_sp, "wait on an unused ID is ignored");
}

int main(void) {
    task_init();
    scheduler_init();
    semaphore_init();

    struct program_struct program = {0};
    program.header.code_segment_size = 10;
    program.header.data_segment_size = 1;
    program.count = 11;

    struct task_struct *parent = task_create_process(&program);
    if (parent == NULL) {
        printf("Setup failed: could not create process\n");
        return 1;
    }
    parent->thread_context.r[0] = 0; // thread entry point
    struct task_struct *thread = task_create_thread(parent);
    if (thread == NULL) {
        printf("Setup failed: could not create thread\n");
        return 1;
    }

    test_init();

    semaphore_init(); // empty the table again
    test_wait_post(parent, thread);
    test_bad_ids();
    test_unused_id(parent);

    printf("\n%d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
