#ifndef VM_MEMORY_H
#define VM_MEMORY_H

#include <stdint.h>

#include "config.h"

struct memory_struct {
    uint16_t memory[USABLE_MEMORY_CHUCKS]; 
};

// Global MEMORY
extern struct memory_struct memory;

#endif