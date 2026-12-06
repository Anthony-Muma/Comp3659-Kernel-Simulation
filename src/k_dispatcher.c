#include "k_dispatcher.h"
#include "vm_cpu.h"
#include "vm_monitor.h"

#include <stdlib.h>

struct task_struct *running_task;

void dispatcher_restore_context(struct task_struct *t, struct cpu_struct *cpu, const char *source) {
    if (t == NULL) {
        printf(ALERT_ORANGE"         NEW PID = No task, [%s]\n"RESET, source);
        printf(ALERT_ORANGE" --------------------------------------------\n"RESET);
        exit(EXIT_FAILURE);
        // Make idle state? Otherwise it just keeps running the last task that was running, which is not ideal.
    } else {
        printf(ALERT_ORANGE"         NEW PID = %d [%s]\n"RESET, (int)t->pid, source);
        printf(ALERT_ORANGE" --------------------------------------------\n"RESET);
        monitor_set_reference_points(t->thread_stack_base, t->mm->start_code, t->mm->end_code, t->mm->start_data, t->mm->end_data, t->thread_context.limit);
        running_task = t;
        t->state = TASK_STATE_RUNNING;
        *cpu = t->thread_context;
    }
}

struct task_struct *dispatcher_save_context(struct cpu_struct *cpu, const char *source) {
    printf(ALERT_ORANGE" -- DISPATCHED ------------------------------\n"RESET);
    struct task_struct *old_task = running_task;
    
    if (old_task == NULL)
        return NULL;

    printf(ALERT_ORANGE"         OLD PID = %d [%s]\n"RESET, (int)old_task->pid, source);
    old_task->thread_context = *cpu;
    running_task = NULL;

    return old_task;
}