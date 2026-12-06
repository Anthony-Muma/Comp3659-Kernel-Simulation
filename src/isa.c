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
    case OPCODE_LOAD_S_R:   return "LOAD_S_R";
    case OPCODE_LOAD_D_R:   return "LOAD_D_R";
    case OPCODE_STORE_R_S:  return "STORE_R_S";
    case OPCODE_STORE_R_D:  return "STORE_R_D";
    case OPCODE_ADD_I_R:    return "ADD_I_R";
    case OPCODE_ADD_R_R:    return "ADD_R_R";
    case OPCODE_SUB_I_R:    return "SUB_I_R";
    case OPCODE_SUB_R_R:    return "SUB_R_R";
    case OPCODE_SET_I_R:    return "SET_I_R";
    case OPCODE_SET_R_R:    return "SET_R_R";
    case OPCODE_CMP_I_R:    return "CMP_I_R";
    case OPCODE_CMP_R_R:    return "CMP_R_R";
    case OPCODE_BRA:        return "BRA";
    case OPCODE_BEQ:        return "BEQ";
    case OPCODE_BNE:        return "BNE";
    }
    return "UNKNOWN_OPCODE";
}

const char *aux_reg_to_string(uint16_t reg) {
    reg = AUX_REGISTER_MAIN(reg);
    switch (reg) {
    case 0:     return "R0";
    case 1:     return "R1";
    case 2:     return "R2";
    case 3:     return "R3";
    default:    return "R-INVALID";
    }
}