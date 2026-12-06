#ifndef VM_MONITOR_H
#define VM_MONITOR_H

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include "isa.h"
#include "vm_cpu.h"
#include "vm_memory.h"

struct vm_monitor_config {
    bool show_cpu;                  // Post view, Show cpu registers
    bool show_code;                 // Post view, Expand code section of memory region
    bool show_data;                 // Post view, Expand data section of memory region
    bool show_unused;               // Post view, Expand unused section of memory region
    bool show_stack;                // Post view, Expand stack section of memory region
    bool show_other;                // Post view, Show other protected memory region
    uint16_t limit, base_stack;
    uint16_t start_code, end_code;
    uint16_t start_data, end_data;
};

// to be used by the kernel to set context
void monitor_set_reference_points(
    uint16_t base_stack,
    uint16_t start_code,
    uint16_t end_code,
    uint16_t start_data,
    uint16_t end_data,
    uint16_t limit);

void monitor_set_view(
    bool show_code,
    bool show_data,
    bool show_unused,
    bool show_stack,
    bool show_other);
    
// uses CPU and memory global vars
// uses reference point from internal struct set by the kernel
void display_instruction(FILE *out, struct instruction_struct *instr);

void display_resources(FILE *out, struct cpu_struct *cpu, struct memory_struct *memory);

#endif