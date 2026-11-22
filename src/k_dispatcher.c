#include "task.h"
#include "vm_cpu.h"

void dispatcher_save_context(struct task_struct *task) {
    task->thread_context = cpu;
}

void dispatcher_restore_context(struct task_struct *task) {
    cpu = task->thread_context;
}


void kernel_swap(struct task_struct *outgoing, struct task_struct *incoming){
    dispatcher_save_context(outgoing);
    dispatcher_restore_context(incoming);
    
}