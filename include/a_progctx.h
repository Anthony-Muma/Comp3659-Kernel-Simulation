#ifndef A_PROGCTX_H
#define A_PROGCTX_H

#include <stdint.h>
#include "isa.h"
#include "basic_container.h"

struct opcode_data {
    // -- Main body --

    // Uses opcode_type enum, Must BE 8 bits 
    uint16_t type : 8; 

    // MUST BE 4 bit
    uint16_t operand_count : 4; 

    // MUST BE 4 bit
    uint16_t auxiliary_bits : 4; 
};

struct operand_data {
    // -- Main body --

    // Main contents
    uint16_t value;

    // -- Meta data -- 

    // Symbol name identifier, Null if unused
    char symbol[MAX_SYMBOL_SIZE + 1];

    // Operand type
    enum operand_type type;
};

enum code_block_type {
    CODE_BLOCK_OPCODE,
    CODE_BLOCK_OPERAND
};

struct code_block {
    enum code_block_type type;
    union {
        struct opcode_data opcode;
        struct operand_data operand;
    } data;
};

struct data_block {
    uint16_t value;
};

struct program_context {

    struct basic_queue code_queue;
    struct basic_queue data_queue;
    
};

void program_context_init(struct program_context *program_context);

void program_context_clear(struct program_context *program_context);

int code_block_enqueue(struct code_block *code_block, struct program_context *program_context);

int data_block_enqueue(struct data_block *data_block, struct program_context *program_context);

struct data_block *data_block_dequeue(struct program_context *program_context);

struct code_block *code_block_dequeue(struct program_context *program_context);

struct data_block *data_block_create(struct program_context *program_context);

struct code_block *code_block_create(enum code_block_type code_block_type, struct program_context *program_context);

int data_block_set(struct data_block *block, uint16_t value);

int opcode_set(struct code_block *opcode_block, enum opcode_type opcode_type, uint8_t operand_count, uint8_t auxiliary_bits);

int operand_set(struct code_block *operand_block, enum operand_type operand_type, uint16_t value, const char *symbol_name);

#endif