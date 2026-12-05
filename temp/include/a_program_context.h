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
    uint16_t operand_count : 4; // MUST BE 4 bit
    uint16_t additional_bits : 4; // MUST BE 4 bit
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

static void program_context_clear(struct program_context *program_context) {
    queue_clear(&(program_context->code_queue), NULL);
    queue_clear(&(program_context->data_queue), NULL);
}

static int code_block_push(struct code_block *code_block, struct program_context *program_context) {
    return queue_push(&(program_context->code_queue), code_block);
}

static int data_block_push(struct data_block *data_block, struct program_context *program_context) {
    return queue_push(&(program_context->data_queue), data_block);
}

static struct code_block *code_block_dequeue(struct program_context *program_context) {
    return (struct code_block *) queue_pop(&(program_context->code_queue));
}

static struct data_block *data_block_dequeue(struct program_context *program_context) {
    return (struct data_block *) queue_pop(&(program_context->data_queue));
}

static struct data_block *malloc_data_block() {
    struct data_block *block = malloc(sizeof(struct data_block));
    if (block == NULL) { perror("data_block malloc failed"); exit(EXIT_FAILURE); } // Critical error
    memset(block, 0, sizeof(struct data_block));
    return block;
}

static struct data_block *data_block_create(struct program_context *program_context) {
    struct data_block *block = malloc(sizeof(struct data_block));
    if (block == NULL) return NULL;

    memset(block, 0, sizeof(struct data_block));

    if (data_block_push(block, program_context) < 0) {
        free(block);
        return NULL;
    }
    return block;
}

static int data_block_set(struct data_block *block, uint16_t value) {
    if (block == NULL) return -1;
    block->value = value;
    return 0;
}

static struct code_block *malloc_code_block() {
    struct code_block *block = malloc(sizeof(struct code_block));
    if (block == NULL) { perror("code_block malloc failed"); exit(EXIT_FAILURE); } // Critical error
    memset(block, 0, sizeof(struct code_block));
    return block;
}

static struct code_block *code_block_create(enum code_block_type code_block_type, struct program_context *program_context) {
    struct code_block *block = malloc(sizeof(struct code_block));
    if (block == NULL) {
        return NULL;
    }

    memset(block, 0, sizeof(struct code_block));

    block->type = code_block_type;

    if (code_block_push(block, program_context) < 0) {
        free(block);
        return NULL;
    }

    return block;
}

static int opcode_set(struct code_block *opcode_block, enum opcode_type opcode_type, uint8_t operand_count, uint8_t auxiliary_bits) {
    if (opcode_block == NULL) return -1;
    if (opcode_block->type != CODE_BLOCK_OPCODE) return -2;

    // TODO: add warnings
    opcode_block->data.opcode.type = (uint16_t) opcode_type;
    opcode_block->data.opcode.operand_count = operand_count;
    opcode_block->data.opcode.additional_bits = auxiliary_bits;
    return 0;
}

static int operand_set(struct code_block *operand_block, enum operand_type operand_type, uint16_t value, const char *symbol_name) {
    if (operand_block == NULL) return -1;
    if (operand_block->type != CODE_BLOCK_OPERAND) return -2;

    operand_block->data.operand.type = operand_type;

    if (operand_type != OPERAND_IMMEDIATE) {
        if (symbol_name == NULL) return -3;
        strncpy(operand_block->data.operand.label, symbol_name, sizeof(operand_block->data.operand.label));
    }
        
    operand_block->data.operand.value = value;

    return 0;
}
// extern struct program_context program_context;

#endif