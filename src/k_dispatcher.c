#include "k_dispatcher.h"
#include "vm_cpu.h"
#include "vm_monitor.h"

struct task_struct *running_task;

void dispatcher_restore_context(struct task_struct *t, struct cpu_struct *cpu) {
    if (t == NULL) {
        printf("No task to run left.\n");
        // Make idle state? Otherwise it just keeps running the last task that was running, which is not ideal.
    } else {
        monitor_set_reference_points(t->thread_stack_base, t->mm->start_code, t->mm->end_code, t->mm->start_data, t->mm->end_data);
        running_task = t;
        t->state = TASK_STATE_RUNNING;
        *cpu = t->thread_context;
    }
}

struct task_struct *dispatcher_save_context(struct cpu_struct *cpu) {
    struct task_struct *old_task = running_task;
    
    if (old_task == NULL)
        return NULL;

    old_task->thread_context = *cpu;
    running_task = NULL;

    return old_task;
}