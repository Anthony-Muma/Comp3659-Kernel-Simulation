#ifndef K_DISPATCHER_H
#define K_DISPATCHER_H

#include "k_task.h"
#include "vm_cpu.h"

void dispatcher_restore_context(struct task_struct *task, struct cpu_struct *cpu, const char *source);
struct task_struct *dispatcher_save_context(struct cpu_struct *cpu, const char *source);

#endif