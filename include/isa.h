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
    uint16_t code_segment_size;
    uint16_t data_segment_size;
};


struct program_struct {
    struct program_header_struct header;
    uint16_t file[MAX_COMPILED_WORD_SIZE];
    uint16_t count;
};

static inline const char *opcode_to_string(enum opcode_type type) {
    switch (type) {
    case OPCODE_INVALID:    return "INVALID";
    case OPCODE_NOP:        return "NOP";
    case OPCODE_PUSH:       return "PUSH";
    case OPCODE_PUSH_I:     return "PUSH_I";
    case OPCODE_POP:        return "POP";
    case OPCODE_TRAP:       return "TRAP";
    case OPCODE_ADD_I_R:    return "ADD_I_R";
    case OPCODE_ADD_R_R:    return "ADD_R_R";
    case OPCODE_SUB_I_R:    return "SUB_I_R";
    case OPCODE_SUB_R_R:    return "SUB_R_R";
    case OPCODE_SET_I_R:    return "SET_I_R";
    case OPCODE_SET_R_R:    return "SET_R_R";
    case OPCODE_LOAD_S_R:   return "LOAD_S_R";
    case OPCODE_LOAD_D_R:   return "LOAD_D_R";
    case OPCODE_STORE_R_S:  return "STORE_R_S";
    case OPCODE_STORE_R_D:  return "STORE_R_D";
    case OPCODE_BRA:        return "BRA";
    case OPCODE_BEQ:        return "BEQ";
    case OPCODE_BNE:        return "BNE";
    }
    return "UNKNOWN_OPCODE";
}

#define MNEMONIC_WIDTH 9

static inline const char *instruction_to_string(uint16_t opcode, uint16_t operands[], size_t count, char buffer[MAX_INSTRUCTION_STRING_LENGTH]) {
    const char *name = opcode_to_string((enum opcode_type)opcode);
    size_t offset = 0;
    int written;

    if (count == 0) {
        // No operands: no padding, so no trailing whitespace
        snprintf(buffer, MAX_INSTRUCTION_STRING_LENGTH, "%s", name);
        return buffer;
    }

    // Pad mnemonic to a fixed column, plus one space before the operands
    written = snprintf(buffer, MAX_INSTRUCTION_STRING_LENGTH,
                       "%-*s ", MNEMONIC_WIDTH, name);
    if (written < 0) {
        buffer[0] = '\0';
        return buffer;
    }
    offset = (size_t)written;

    for (size_t i = 0; i < count; i++) {
        if (offset >= MAX_INSTRUCTION_STRING_LENGTH - 1) {
            break; // buffer full, already NUL-terminated
        }

        written = snprintf(buffer + offset,
                           MAX_INSTRUCTION_STRING_LENGTH - offset,
                           "%s0x%04X",
                           i == 0 ? "" : ", ",
                           operands[i]);
        if (written < 0) {
            break;
        }
        offset += (size_t)written;
    }

    return buffer;
}

static void instruction_print(FILE * out, uint16_t opcode, uint16_t operands[], size_t count) {
    char buffer[MAX_INSTRUCTION_STRING_LENGTH];
    instruction_to_string(opcode, operands, count, buffer);
    fprintf(out, "%s", buffer);
    // for (size_t i = 0; i < count; i++) {
    //     fprintf(out, "%04X", memory.memory[i]);
    // }
}

#endif