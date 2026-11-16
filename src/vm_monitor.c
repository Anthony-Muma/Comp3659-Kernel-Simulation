#include <stdio.h>

#include "vm_monitor.h"
#include "vm_memory.h"
#include "vm_cpu.h"
#include "config.h"

static struct vm_monitor vm_monitor = {
    .start_code = 0,
    .end_code = 0,
    .start_data = 0,
    .end_data = 0,
    .end_program = USABLE_MEMORY_CHUCKS,
    .stack_base = USABLE_MEMORY_CHUCKS,
    .show_code = true,
    .show_data = true,
    .show_remaining = false,
    .show_stack = true,
    .show_address = true
};

// to be used by the kernel to set context
void monitor_set_reference_points(
    uint16_t stack_base,
    uint16_t start_code,
    uint16_t end_code,
    uint16_t start_data,
    uint16_t end_data)
{
    vm_monitor.stack_base = stack_base;
    vm_monitor.start_code = start_code;
    vm_monitor.end_code   = end_code;
    vm_monitor.start_data = start_data;
    vm_monitor.end_data   = end_data;
}

// uses CPU and memory global vars
// uses reference point from internal struct set by the kernel
void monitor_pre_run(void) {

}


// static void address_print(FILE *out) {
//     uint16_t code_length = vm_monitor.end_code - vm_monitor.start_code + 1;
//     fprintf(out, CODE_COLOUR"[... ");
//     for (uint16_t i = vm_monitor.start_code; i < code_length; i++) {
//         if (cpu.pc == i) fprintf(out, PC_COLOUR"0x%04X "CODE_COLOUR, i);
//         else fprintf(out, "0x%04X ", i);
//     }
//     fprintf(out, "...]\n");
// }

// uses CPU and memory global vars
// uses reference point from internal struct set by the kernel


void monitor_post_run(FILE *out) {
    fprintf(out, PC_COLOUR"pc=0x%04X, " SP_COLOUR"sp=0x%04X, " RESET"R0=0x%04X, R1=0x%04X, R2=0x%04X \n", cpu.pc, cpu.sp, cpu.r[0], cpu.r[1], cpu.r[2]);

    bool enable_dots = true;
    bool enable_display = true;
    for (uint16_t i = vm_monitor.start_code; i < vm_monitor.end_program; i++) {
        // registers


        if (i >= vm_monitor.start_code && i < vm_monitor.end_code) {
            fprintf(out, CODE_COLOUR);
            enable_display = vm_monitor.show_code;

        } else if (i >= vm_monitor.start_data && i < vm_monitor.end_data) {
            fprintf(out, DATA_COLOUR);
            enable_display = vm_monitor.show_data;

        } else if (cpu.sp <= i && i < vm_monitor.stack_base) {
            fprintf(out, STACK_COLOUR);
            enable_display = vm_monitor.show_stack;
        } else {
            enable_display = vm_monitor.show_remaining;
            fprintf(out, RESET);
        }

        

        if (enable_display) {
            if (cpu.pc == i) fprintf(out, PC_COLOUR);
            else if (cpu.sp == i) fprintf(out, SP_COLOUR);
            fprintf(out, "0x%04X ", memory.memory[i]);
        } else if (enable_dots) {
            fprintf(out, " ... ");
            enable_dots = false;
        }

        enable_dots = (i == vm_monitor.end_code - 1) || (i == vm_monitor.end_data - 1) || (i == vm_monitor.stack_base - 1);
    }

    fprintf(out, RESET"\n");

}

// REFACTOR

/** 
void monitor_post_run(FILE *out) {
    fprintf(out, PC_COLOUR"pc=0x%04X, "RESET"sp=0x%04X, R0=0x%04X, R1=0x%04X, R2=0x%04X \n", cpu.pc, cpu.sp, cpu.r[0], cpu.r[1], cpu.r[2]);

    if (vm_monitor.show_code) {
       
        fprintf(out, CODE_COLOUR);
        for (uint16_t i = vm_monitor.start_code; i < vm_monitor.end_code; i++) {
            if (cpu.pc == i) fprintf(out, PC_COLOUR"0x%04X "CODE_COLOUR, memory.memory[i]);
            else if (cpu.sp == i) fprintf(out, SP_COLOUR"0x%04X "CODE_COLOUR, memory.memory[i]);
            else fprintf(out, "0x%04X ", memory.memory[i]);
        }
        fprintf(out, RESET);
        
    } else {
        fprintf(out, CODE_COLOUR" ... "RESET);
    }

    if (vm_monitor.show_data) {
    
        fprintf(out, DATA_COLOUR);
        for (uint16_t i = vm_monitor.start_data; i < vm_monitor.end_data; i++) {
            if (cpu.pc == i) fprintf(out, PC_COLOUR"0x%04X "DATA_COLOUR, memory.memory[i]);
            else if (cpu.sp == i) fprintf(out, SP_COLOUR"0x%04X "DATA_COLOUR, memory.memory[i]);
            else fprintf(out, "0x%04X ", memory.memory[i]);
        }
        fprintf(out, RESET);
        
    } else {
        fprintf(out, DATA_COLOUR" ... "RESET);
    }

    bool before = false;
    bool stack_seen = false;
    bool after = false;
    if (vm_monitor.show_remaining || vm_monitor.show_stack) {
       

        for (uint16_t i = vm_monitor.end_data + 1; i < vm_monitor.end_program; i++) {
            
            if (cpu.sp <= i && i < vm_monitor.stack_base && vm_monitor.show_stack) {
                stack_seen = true;
                if (cpu.pc == i) fprintf(out, PC_COLOUR"0x%04X "RESET, memory.memory[i]);
                else if (cpu.sp == i) fprintf(out, SP_COLOUR"0x%04X "RESET, memory.memory[i]);
                else fprintf(out, STACK_COLOR"0x%04X "RESET, memory.memory[i]);
            }
            else if (vm_monitor.show_remaining)
                if (cpu.pc == i) fprintf(out, PC_COLOUR"0x%04X "RESET, memory.memory[i]);
                else if (cpu.sp == i) fprintf(out, SP_COLOUR"0x%04X "RESET, memory.memory[i]);
                else fprintf(out, "0x%04X ", memory.memory[i]);
            else {
                if (!before && stack_seen) { 
                    before = true;
                    fprintf(out, " ... ");
                } else if (!after && !stack_seen) {
                    after = true;
                    fprintf(out, " ... ");
                }
            }
        }

        fprintf(out, RESET);
        
    } else {
        fprintf(out, " ... ");
    }

    if (vm_monitor.show_stack && !stack_seen) {
        fprintf(out, " ... ");
    }

    fprintf(out, "\n");
}
*/