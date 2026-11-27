#ifndef ISA_H
#define ISA_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "config.h"

enum opcode_type {
    OPCODE_INVALID,
    OPCODE_NOP,

    OPCODE_PUSH,
    OPCODE_PUSH_I,

    OPCODE_POP,
    OPCODE_POP_I,

    OPCODE_TRAP,

    OPCODE_ADD_I_R,
    OPCODE_ADD_R_R,

    OPCODE_SUB_I_R,
    OPCODE_SUB_R_R,

    OPCODE_SET_I_R,
    OPCODE_SET_R_R,

    OPCODE_LOAD_S_R,
    OPCODE_LOAD_D_R,

    OPCODE_STORE_R_S,
    OPCODE_STORE_R_D,

    OPCODE_BRA,
    OPCODE_BEQ,
    OPCODE_BNE
};

enum operand_type {
    OPERAND_INVALID,
    OPERAND_LOCAL,
    OPERAND_SHARED,
    OPERAND_LABEL,
    OPERAND_IMMEDIATE
};

struct program_header_struct {
    uint16_t code_segment_size; // Change to size_t
    uint16_t data_segment_size; // Change to size_t
};


struct program_struct {
    struct program_header_struct header;
    uint16_t file[MAX_COMPILED_WORD_SIZE];
    uint16_t count; // Change to size_t
};

struct instruction_struct {
    uint16_t opcode : 8;
    uint16_t auxiliary : 4;
    uint16_t operand_count : 4;
    uint16_t operands[MAX_OPERAND_COUNT];
};

const char *opcode_to_string(enum opcode_type type);

#define MNEMONIC_WIDTH 9

const char *instruction_to_string(uint16_t opcode, uint16_t operands[], size_t count, char buffer[MAX_INSTRUCTION_STRING_LENGTH]);

void instruction_print(FILE * out, uint16_t opcode, uint16_t operands[], size_t count);

#endif