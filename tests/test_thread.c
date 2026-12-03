/**
 * Tests for task_create_thread and the VECTOR_THREAD_CREATE handler
 */

#include <stdio.h>

#include "k_task.h"
#include "k_dispatcher.h"
#include "k_scheduler.h"
#include "vm_cpu.h"
#include "config.h"

#define CODE_SIZE 10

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

static void test_create_threads(struct task_struct *parent) {
    printf("\n--- Creating threads ---\n");

    uint16_t start = parent->mm->start_code;
    uint16_t top = start + PROCESS_MEMORY_CHUNK;

    parent->thread_context.r[0] = 4; // entry point
    parent->thread_context.r[1] = 7; // should not be inherited

    struct task_struct *threads[MAX_THREAD_NAMES] = {0};

    for (int slot = 1; slot < MAX_THREAD_NAMES; slot++) {
        struct task_struct *t = task_create_thread(parent);
        threads[slot] = t;

        printf("Slot %d\n", slot);
        check(t != NULL, "thread is created");
        if (t == NULL) return;
        print_thread("thread", t);

        check(t->mm == parent->mm, "shares the parent's mm");
        check(t->thread_context.sp == top - STACK_SZ * slot, "sp is at the top of its slot");
        check(t->thread_stack_base == t->thread_context.sp, "stack base matches sp");
        check(t->thread_context.pc == start + 4, "pc is code start + entry");
        check(t->thread_context.base == parent->thread_context.base, "base is copied");
        check(t->thread_context.r[0] == 0 && t->thread_context.r[1] == 0, "registers start at zero");
        check(t->state == TASK_STATE_NEW, "state is NEW");
        check(t->pid != parent->pid, "pid differs from parent");
        check(parent->mm->thread_pid[slot] == t->pid, "pid is recorded in its slot");
    }

    printf("\n--- Limits ---\n");
    check(parent->thread_context.r[0] == 4 && parent->thread_context.r[1] == 7, "parent registers are unchanged");
    check(task_create_thread(parent) == NULL, "refused when all slots are taken");

    // Free slot 2 by hand, as thread exit will later
    parent->mm->thread_pid[2] = 0;
    struct task_struct *reused = task_create_thread(threads[1]);
    check(reused != NULL, "a thread can create a thread");
    if (reused == NULL) return;
    check(reused->thread_context.sp == top - STACK_SZ * 2, "freed slot is reused");
}

static void test_bad_entry(struct task_struct *parent) {
    printf("\n--- Entry point ---\n");

    parent->thread_context.r[0] = CODE_SIZE;
    check(task_create_thread(parent) == NULL, "refused just past the end of code");

    parent->thread_context.r[0] = CODE_SIZE - 1;
    check(task_create_thread(parent) != NULL, "accepted on the last code word");
}

static void test_stack_fit(struct task_struct *exact, struct task_struct *too_big) {
    printf("\n--- Stack fit ---\n");

    exact->thread_context.r[0] = 0;
    check(task_create_thread(exact) != NULL, "accepted when the stack ends exactly at end of data");
    check(task_create_thread(exact) == NULL, "refused when the next stack would overwrite data");

    too_big->thread_context.r[0] = 0;
    check(task_create_thread(too_big) == NULL, "refused when data is one word too large");
}

static void test_handler(struct task_struct *parent) {
    printf("\n--- Trap handler ---\n");

    // Free two slots by hand, and make the parent the running task
    parent->mm->thread_pid[3] = 0;
    parent->mm->thread_pid[4] = 0;
    parent->thread_context.r[0] = 4; // entry point
    dispatcher_restore_context(parent, &cpu);

    uint16_t pc = cpu.pc;
    uint16_t sp = cpu.sp;
    vector_thread_create_handler();

    struct task_struct *t = scheduler_get_next();
    check(t != NULL, "new thread is on the ready queue");
    if (t == NULL) return;
    print_thread("thread", t);

    check(cpu.r[0] == t->pid, "parent's R0 holds the new pid");
    check(t->thread_context.pc == parent->mm->start_code + 4, "thread starts at the entry point");
    check(t->state == TASK_STATE_READY, "thread state is READY");
    check(cpu.pc == pc && cpu.sp == sp, "parent continues where it was");

    // A slot is still free, so the entry point is the only reason to refuse
    cpu.r[0] = CODE_SIZE;
    vector_thread_create_handler();
    check(cpu.r[0] == 0, "parent's R0 is 0 when creation fails");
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

    // Free a slot so the entry point is the only reason to refuse
    normal->mm->thread_pid[1] = 0;
    test_bad_entry(normal);

    test_stack_fit(exact, too_big);

    test_handler(normal);

    printf("\n%d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
