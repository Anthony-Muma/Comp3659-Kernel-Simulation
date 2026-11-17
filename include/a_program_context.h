#ifndef ASSEMBLER_PROGRAM_CONTEXT_H
#define ASSEMBLER_PROGRAM_CONTEXT_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "isa.h"
#include "basic_container.h"

struct opcode_data {
    /**
     * 
     */
    uint16_t type : 8; // uses opcode_type enum, Must BE 8 bits 
    uint16_t additional_bits : 4; // MUST BE 4 bit
    uint16_t operand_count : 4; // MUST BE 4 bit
};

struct operand_data {
    uint16_t value;
    char label[MAX_SYMBOL_SIZE + 1];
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

static void program_context_init(struct program_context *program_context) {
    queue_init(&(program_context->code_queue));
    queue_init(&(program_context->data_queue));
}

static void code_block_push(struct code_block *code_block, struct program_context *program_context) {
    if (queue_push(&(program_context->code_queue), code_block) < 0) { exit(EXIT_FAILURE); }
}

static void data_block_push(struct data_block *data_block, struct program_context *program_context) {
    if (queue_push(&(program_context->data_queue), data_block) < 0) { exit(EXIT_FAILURE); }
}

static struct code_block *code_block_dequeue(struct program_context *program_context) {
    return (struct code_block *) queue_pop(&(program_context->code_queue));
}

static struct data_block *data_block_dequeue(struct program_context *program_context) {
    return (struct data_block *) queue_pop(&(program_context->data_queue));
}

static struct data_block *malloc_data_block() {
    struct data_block *block = malloc(sizeof(struct data_block));
    memset(block, 0, sizeof(struct data_block));
    if (block == NULL) { perror("data_block malloc failed"); exit(EXIT_FAILURE); } // Critical error
    return block;
}

static struct code_block *malloc_code_block() {
    struct code_block *block = malloc(sizeof(struct code_block));
    memset(block, 0, sizeof(struct code_block));
    if (block == NULL) { perror("code_block malloc failed"); exit(EXIT_FAILURE); } // Critical error
    return block;
}

// extern struct program_context program_context;

#endif