#include "isa.h"

const char *opcode_to_string(enum opcode_type type) {
    switch (type) {
    case OPCODE_INVALID:    return "INVALID";
    case OPCODE_NOP:        return "NOP";
    case OPCODE_PUSH:       return "PUSH";
    case OPCODE_PUSH_I:     return "PUSH_I";
    case OPCODE_POP:        return "POP";
    case OPCODE_POP_I:      return "POP_I";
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

const char *instruction_to_string(uint16_t opcode, uint16_t operands[], size_t count, char buffer[MAX_INSTRUCTION_STRING_LENGTH]) {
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

void instruction_print(FILE * out, uint16_t opcode, uint16_t operands[], size_t count) {
    char buffer[MAX_INSTRUCTION_STRING_LENGTH];
    instruction_to_string(opcode, operands, count, buffer);
    fprintf(out, "%s", buffer);
    // for (size_t i = 0; i < count; i++) {
    //     fprintf(out, "%04X", memory.memory[i]);
    // }
}