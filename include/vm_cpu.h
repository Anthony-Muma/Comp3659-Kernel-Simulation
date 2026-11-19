#ifndef VM_CPU_H
#define VM_CPU_H

#include <stdint.h>

#include "config.h"

struct cpu_struct {
    uint16_t pc;                    // Program counter
    uint16_t sp;                    // Stack pointer
    uint16_t r[GENERAL_REGISTERS];  // General registers
    uint16_t stat;                  // Status register
    uint16_t base;                  // Smallest physical memory address for a running process
    uint16_t limit;                 // Range of logical addresses allocated to the process 
};

// Global CPU
extern struct cpu_struct cpu;

// void context_switch(
//     uint16_t pc,
//     uint16_t sp,
// )

#endif