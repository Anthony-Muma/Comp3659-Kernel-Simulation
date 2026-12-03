#include "k_task.h"
#include "k_manager.h"
#include "k_scheduler.h"
#include "k_dispatcher.h"
#include "vm_cpu.h"
#include "a_assembler.h"
#include "k_terminated.h"

void manager_init() {
    task_init();
    scheduler_init();
}

void manager_load(const char *filenames[]) {
    struct program_struct program;
    for (int i = 0; filenames[i] != NULL; i++) {
        assemble_file(filenames[i], &program);
        struct task_struct *t = task_create_process(&program);

        scheduler_add_ready(t);
    }
}

void manager_swap(struct cpu_struct *cpu) {
    fprintf(stdout, "--------------------------------------------------\n");
    fprintf(stdout, "-----------------------SWAP-----------------------\n");
    fprintf(stdout, "--------------------------------------------------\n");
    struct task_struct *t;
    t = dispatcher_save_context(cpu);
    scheduler_add_ready(t);
    t = scheduler_get_next();
    dispatcher_restore_context(t, cpu);
}

void manager_exit() {
    struct task_struct *t = dispatcher_save_context(&cpu);
    t->state = TASK_STATE_TERMINATED;
    terminated_queue_add(t);
    t = scheduler_get_next();
    dispatcher_restore_context(t, &cpu);
}