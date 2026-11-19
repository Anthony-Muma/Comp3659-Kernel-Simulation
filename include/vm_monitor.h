#ifndef VM_MONITOR_H
#define VM_MONITOR_H

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>

struct vm_monitor {
    bool show_cpu;                  // Post view, Show cpu registers
    bool show_address;              // Post view, Show memory address numbers
    bool show_code;                 // Post view, Expand code section of memory region
    bool show_data;                 // Post view, Expand data section of memory region
    bool show_stack;                // Post view, Expand stack section of memory region
    bool show_remaining;            // Post view, Expand remaining section of memory region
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
    uint16_t end_data);

// uses CPU and memory global vars
// uses reference point from internal struct set by the kernel
void monitor_pre_run(FILE *out);

// uses CPU and memory global vars
// uses reference point from internal struct set by the kernel
void monitor_post_run(FILE *out);

#endif