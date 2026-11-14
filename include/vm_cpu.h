#ifndef VM_CPU_H
#define VM_CPU_H

#include <stdint.h>
#include <stdio.h>
#include "config.h"


struct cpu_struct {
    uint16_t pc;
    uint16_t sp;
    uint16_t r[GENERAL_REGISTERS];
    uint16_t stat;
    uint16_t base;
};

extern struct cpu_struct cpu;


static void cpu_print(FILE *out) {
    fprintf(out, "pc=0x%04X, sp=0x%04X, R0=0x%04X, R1=0x%04X, R2=0x%04X,", cpu.pc, cpu.sp, cpu.r[0], cpu.r[1], cpu.r[2]);
    fprintf(out, "\n");
}

#endif