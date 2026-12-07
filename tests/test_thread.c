/**
 * Tests for task_create_thread and the VECTOR_THREAD_CREATE handler
 */

#include <stdio.h>

#include "k_task.h"
#include "k_dispatcher.h"
#include "k_scheduler.h"
#include "vm_cpu.h"
#include "vm_memory.h"
#include "config.h"

#define CODE_SIZE 10
#define PARENT_PC 6     // where the parent is when it traps
#define PARENT_USED 2   // words on the parent's stack

static int passed = 0;
static int failed = 0;

static void check(int condition, const char *description) {
    printf("[%s] %s\n", condition ? "PASS" : "FAIL", description);
    if (condition) passed++;
    else failed++;
}

static struct task_struct *make_process(uint16_t data_size) {
    struct program_struct program = {0};
    program.header.code_segment_size = CODE_SIZE;
    program.header.data_segment_size = data_size;
    program.count = CODE_SIZE + data_size;
    return task_create_process(&program);
}

static void print_thread(const char *name, const struct task_struct *t) {
    printf("       %-8s pid=%u pc=%u sp=%u base=%u\n", name,
           (unsigned) t->pid, (unsigned) t->thread_context.pc,
           (unsigned) t->thread_context.sp, (unsigned) t->thread_context.base);
}

// Puts the parent part-way through its program, with PARENT_USED words on its stack
// (the new thread must not inherit them)
static void setup_parent(struct task_struct *parent) {
    uint16_t top = parent->thread_stack_base;
    parent->thread_context.pc = parent->mm->start_code + PARENT_PC;
    parent->thread_context.sp = top - PARENT_USED;
    parent->thread_context.r[0] = 99;
    parent->thread_context.r[1] = 7;
    memory.memory[top - 1] = 0xAAAA;
    memory.memory[top - 2] = 0xBBBB;
}

static void test_create_threads(struct task_struct *parent) {
    printf("\n--- Creating threads ---\n");

    uint16_t top = parent->mm->start_code + PROCESS_MEMORY_CHUNK;
    setup_parent(parent);

    struct task_struct *threads[MAX_THREAD_NAMES] = {0};

    for (int slot = 1; slot < MAX_THREAD_NAMES; slot++) {
        struct task_struct *t = task_create_thread(parent);
        threads[slot] = t;

        printf("Slot %d\n", slot);
        check(t != NULL, "thread is created");
        if (t == NULL) return;
        print_thread("thread", t);

        uint16_t slot_top = top - STACK_SZ * slot;
        check(t->mm == parent->mm, "shares the parent's mm");
        check(t->thread_stack_base == slot_top, "stack base is the top of its slot");
        check(t->thread_context.sp == slot_top, "stack starts empty (sp at top of slot)");
        check(t->thread_context.pc == parent->thread_context.pc, "pc is the parent's pc (after the TRAP)");
        check(t->thread_context.r[0] == 0, "new thread's R0 is 0");
        check(t->thread_context.r[1] == 7, "other registers are copied");
        check(t->thread_context.base == parent->thread_context.base, "base is copied");
        check(t->state == TASK_STATE_NEW, "state is NEW");
        check(t->pid != parent->pid, "pid differs from parent");
        check(parent->mm->thread_pid[slot] == t->pid, "pid is recorded in its slot");
    }

    printf("\n--- Limits ---\n");
    check(parent->thread_context.r[0] == 99 && parent->thread_context.r[1] == 7, "parent registers are unchanged");
    check(parent->thread_context.sp == top - PARENT_USED, "parent sp is unchanged");
    check(task_create_thread(parent) == NULL, "refused when all slots are taken");

    // Free slot 2 by hand, as thread exit will later
    parent->mm->thread_pid[2] = 0;
    struct task_struct *reused = task_create_thread(threads[1]);
    check(reused != NULL, "a thread can create a thread");
    if (reused == NULL) return;
    check(reused->thread_stack_base == top - STACK_SZ * 2, "freed slot is reused");
    check(reused->thread_context.sp == top - STACK_SZ * 2, "reused slot starts empty");
}

static void test_stack_fit(struct task_struct *exact, struct task_struct *too_big) {
    printf("\n--- Stack fit ---\n");

    check(task_create_thread(exact) != NULL, "accepted when the stack ends exactly at end of data");
    check(task_create_thread(exact) == NULL, "refused when the next stack would overwrite data");

    check(task_create_thread(too_big) == NULL, "refused when data is one word too large");
}

static void test_handler(struct task_struct *parent) {
    printf("\n--- Trap handler ---\n");

    // Free one slot by hand, and make the parent the running task
    parent->mm->thread_pid[3] = 0;
    setup_parent(parent);
    dispatcher_restore_context(parent, &cpu, "TRAP HANDLER");

    uint16_t pc = cpu.pc;
    uint16_t sp = cpu.sp;
    vector_thread_create_handler();

    struct task_struct *t = scheduler_get_next();
    check(t != NULL, "new thread is on the ready queue");
    if (t == NULL) return;
    print_thread("thread", t);

    check(cpu.r[0] == t->pid, "parent's R0 holds the new pid");
    check(t->thread_context.r[0] == 0, "new thread's R0 is 0");
    check(t->thread_context.pc == pc, "new thread continues after the TRAP");
    check(t->state == TASK_STATE_READY, "thread state is READY");
    check(cpu.pc == pc && cpu.sp == sp, "parent continues where it was");

    // Every slot is now taken
    vector_thread_create_handler();
    check(cpu.r[0] == THREAD_CREATE_FAILED, "parent's R0 is THREAD_CREATE_FAILED when creation fails");
    check(scheduler_get_next() == NULL, "nothing is scheduled when creation fails");
}

int main(void) {
    task_init();
    scheduler_init();

    // Largest data segment that still leaves room for the main stack and one thread stack
    uint16_t exact_data = PROCESS_MEMORY_CHUNK - 2 * STACK_SZ - CODE_SIZE;

    // Memory holds three processes
    struct task_struct *normal = make_process(1);
    struct task_struct *exact = make_process(exact_data);
    struct task_struct *too_big = make_process(exact_data + 1);

    if (normal == NULL || exact == NULL || too_big == NULL) {
        printf("Setup failed: could not create processes\n");
        return 1;
    }

    test_create_threads(normal);

    test_stack_fit(exact, too_big);

    test_handler(normal);

    printf("\n%d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
