#include <stdio.h>

#include "vm_monitor.h"
#include "vm_memory.h"
#include "vm_cpu.h"
#include "config.h"

static struct vm_monitor_config config = {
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
    config.base_stack = base_stack;
    config.start_code = start_code;
    config.end_code   = end_code;
    config.start_data = start_data;
    config.end_data   = end_data;
}

void monitor_set_config(struct vm_monitor_config *new_config) {
    config = *new_config;
}

// uses CPU and memory global vars
// uses reference point from internal struct set by the kernel
void display_instruction(FILE *out, struct instruction_struct *instr) {
    fprintf(out, " > ");

    if (instr == NULL) {
        fprintf(out, " COULD NOT READ INSTRUCTION\n");
    } else {
        instruction_print(stdout, instr->opcode, instr->operands, (size_t) instr->operand_count);
    }
}


// uses CPU and memory global vars
// uses reference point from internal struct set by the kernel


void display_resources(FILE *out, struct cpu_struct *cpu, struct memory_struct *memory) {
    fprintf(out, PC_COLOUR"pc=0x%04X, " SP_COLOUR"sp=0x%04X, " RESET"R0=0x%04X, R1=0x%04X, R2=0x%04X \n", cpu->pc, cpu->sp, cpu->r[0], cpu->r[1], cpu->r[2]);

    bool enable_dots = true;
    bool enable_display = true;
    for (uint16_t i = config.start_code; i < config.limit + config.start_code; i++) {

        // Code segment
        if (i >= config.start_code && i < config.end_code) {
            fprintf(out, CODE_COLOUR);
            enable_display = config.show_code;

        // Data segment
        } else if (i >= config.start_data && i < config.end_data) {
            fprintf(out, DATA_COLOUR);
            enable_display = config.show_data;

        // Stack segment
        } else if (cpu->sp <= i && i < config.base_stack) {
            fprintf(out, STACK_COLOUR);
            enable_display = config.show_stack;

        // Remaining segment
        } else {
            fprintf(out, RESET);
            enable_display = config.show_remaining;

        }

        if (enable_display) {
            if (cpu->pc == i) fprintf(out, PC_COLOUR);
            else if (cpu->sp == i) fprintf(out, SP_COLOUR);
            fprintf(out, "0x%04X ", memory->memory[i]);
        } else if (enable_dots) {
            fprintf(out, " ... ");
            enable_dots = false;
        }

        enable_dots = (i == config.end_code - 1) || (i == config.end_data - 1) || (i == config.base_stack - 1);
    }

    fprintf(out, RESET"\n");

}
