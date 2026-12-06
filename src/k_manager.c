#include "k_task.h"
#include "k_manager.h"
#include "k_scheduler.h"
#include "k_dispatcher.h"
#include "vm_cpu.h"
#include "assembler.h"
#include "k_terminated.h"

void manager_init() {
    task_init();
    scheduler_init();
}

void manager_load(const char *filenames[]) {
    struct program_struct program;
    for (int i = 0; filenames[i] != NULL; i++) {
        if (assemble_file(filenames[i], &program) < 0) continue;
        struct task_struct *t = task_create_process(&program);

        scheduler_add_ready(t);
    }
}

void manager_swap(struct cpu_struct *cpu) {
    struct task_struct *t;
    t = dispatcher_save_context(cpu, "TIMER");
    scheduler_add_ready(t);
    t = scheduler_get_next();
    dispatcher_restore_context(t, cpu, "TIMER");
}

void manager_wait_thread(){
    terminated_blocking_queue_add(dispatcher_save_context(&cpu, "THREAD WAIT"), cpu.r[0]);
    struct task_struct *t = scheduler_get_next();
    dispatcher_restore_context(t, &cpu, "THREAD WAIT");
}

void manager_exit() {
    struct task_struct *t = dispatcher_save_context(&cpu, "EXIT");
    t->state = TASK_STATE_TERMINATED;
    terminated_queue_add(t);
    t = scheduler_get_next();
    dispatcher_restore_context(t, &cpu, "EXIT");
}