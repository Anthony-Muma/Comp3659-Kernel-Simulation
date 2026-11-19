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
    .limit = USABLE_MEMORY_CHUCKS,
    .base_stack = USABLE_MEMORY_CHUCKS,
    .show_code = true,
    .show_data = true,
    .show_remaining = false,
    .show_stack = true,
    .show_address = true
};

// to be used by the kernel to set context
void monitor_set_reference_points(
    uint16_t base_stack,
    uint16_t start_code,
    uint16_t end_code,
    uint16_t start_data,
    uint16_t end_data)
{
    vm_monitor.base_stack = base_stack;
    vm_monitor.start_code = start_code;
    vm_monitor.end_code   = end_code;
    vm_monitor.start_data = start_data;
    vm_monitor.end_data   = end_data;
}

// uses CPU and memory global vars
// uses reference point from internal struct set by the kernel
void monitor_pre_run(FILE *out) {
    fprintf(out, " > ");
}


// uses CPU and memory global vars
// uses reference point from internal struct set by the kernel


void monitor_post_run(FILE *out) {
    fprintf(out, PC_COLOUR"pc=0x%04X, " SP_COLOUR"sp=0x%04X, " RESET"R0=0x%04X, R1=0x%04X, R2=0x%04X \n", cpu.pc, cpu.sp, cpu.r[0], cpu.r[1], cpu.r[2]);

    bool enable_dots = true;
    bool enable_display = true;
    for (uint16_t i = vm_monitor.start_code; i < vm_monitor.limit + vm_monitor.start_code; i++) {

        // Code segment
        if (i >= vm_monitor.start_code && i < vm_monitor.end_code) {
            fprintf(out, CODE_COLOUR);
            enable_display = vm_monitor.show_code;

        // Data segment
        } else if (i >= vm_monitor.start_data && i < vm_monitor.end_data) {
            fprintf(out, DATA_COLOUR);
            enable_display = vm_monitor.show_data;

        // Stack segment
        } else if (cpu.sp <= i && i < vm_monitor.base_stack) {
            fprintf(out, STACK_COLOUR);
            enable_display = vm_monitor.show_stack;

        // Remaining segment
        } else {
            fprintf(out, RESET);
            enable_display = vm_monitor.show_remaining;

        }


        if (enable_display) {
            if (cpu.pc == i) fprintf(out, PC_COLOUR);
            else if (cpu.sp == i) fprintf(out, SP_COLOUR);
            fprintf(out, "0x%04X ", memory.memory[i]);
        } else if (enable_dots) {
            fprintf(out, " ... ");
            enable_dots = false;
        }

        enable_dots = (i == vm_monitor.end_code - 1) || (i == vm_monitor.end_data - 1) || (i == vm_monitor.base_stack - 1);
    }

    fprintf(out, RESET"\n");

}
