#ifndef K_MANAGER_H
#define K_MANAGER_H

#include "vm_cpu.h"

void manager_init();

void manager_load(const char *filenames[]);
void manager_swap(struct cpu_struct *cpu);
void manager_wait_thread();
void manager_exit();

#endif