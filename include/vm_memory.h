#ifndef VM_MEMORY_H
#define VM_MEMORY_H

#define MEMORY_SIZE (sizeof(memory.memory) / sizeof(memory.memory[0]))

#include "config.h"

#include <stdint.h>
#include <stdio.h>

// represents the PROCESS SPACE memory

struct memory_struct {
    uint16_t memory[USABLE_MEMORY_CHUCKS];
};

// Global memory
extern struct memory_struct memory;

static void memory_print(FILE *out) {
    for (int i = 0; i < USABLE_MEMORY_CHUCKS; i++) {
        fprintf(out, "0x%04X, ", memory.memory[i]);
    }
    fprintf(out, "\n");
}


#endif