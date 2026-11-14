#ifndef VM_MONITOR_H
#define VM_MONITOR_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>

#include "config.h"


// singleton
struct vm_monitor {
    uint8_t mem_seg_count;
    bool show_mem;
    uint16_t stack_base;
    uint16_t data_start;

};

// static void instruction_print(FILE * out, uint16_t opcode, uint16_t operands[], size_t count) {
//     char buffer[MAX_INSTRUCTION_STRING_LENGTH];
//     instruction_to_string(opcode, operands, count, buffer);
//     fprintf(out, "%s", buffer);
//     // for (size_t i = 0; i < count; i++) {
//     //     fprintf(out, "%04X", memory.memory[i]);
//     // }
// }

// to be used by the kernel to set context
void monitor_set_reference_point();

// uses CPU and memory global vars
// uses reference point from internal struct set by the kernel
void monitor_pre_run(void);

// uses CPU and memory global vars
// uses reference point from internal struct set by the kernel
void monitor_post_run(void);

#endif