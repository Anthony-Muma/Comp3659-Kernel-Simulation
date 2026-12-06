#include <stdint.h>
#include <stdbool.h>
#include <ctype.h>
#include <stdio.h>

#include "vm_simulator.h"
#include "vm_cpu.h"
#include "vm_memory.h"
#include "vm_monitor.h"
#include "vector_table.h"

#include "config.h"
#include "isa.h"

/* --------------------------------- HELPERS -------------------------------- */
/**
 * @brief Adds the positive offset to a memory location 
 * @return Result of addition, -1 if out of range
 */
static int32_t add_offset_to_address_register(uint16_t offset, uint16_t address_register) {
    int32_t address = (int32_t) address_register + (int16_t) offset;

    // Overflow and underflow check
    if (address < 0 || address >= USABLE_MEMORY_CHUCKS || address >= UINT16_MAX) {
        return -1;
    }

    return address;
}

// static bool is_address_in_range(uint16_t base, uint16_t limit, int32_t address) {
//     int32_t upper_address = add_offset_to_address_register(base, limit);

//     if (address < 0 || upper_address < 0) {
//         return false;
//     }

//     if (address >= (int32_t) base && address <= upper_address) {
//         return true;
//     }

//     return false;
// }

/* --------------------------- HANDLER PROTOTYPES --------------------------- */

/*
    Note: these use and change the global cpu and memory structs depending on the instructions
*/

static void execute_push(void);
static void execute_push_initialize(uint16_t operand);
static void execute_pop(uint16_t operand);
static void execute_trap(uint16_t operand);
static void execute_branch(uint16_t operand, enum opcode_type bra_code);
static void execute_load_store(uint16_t offset, uint16_t reg, enum opcode_type ls_code);
static void execute_immediate_to_register(uint16_t operand, uint16_t reg, enum opcode_type i_r_code);
static void execute_register_to_register(uint16_t auxilary_bits, enum opcode_type r_r_code);

/* ------------------------- FETCH, DECODE, EXECUTE ------------------------- */

int fetch_instruction(struct instruction_struct *instr, uint16_t *pc, uint16_t memory[USABLE_MEMORY_CHUCKS]) {
    uint16_t raw = memory[*pc];
    
    instr->opcode = raw >> OPCODE_SHIFT;
    instr->auxiliary = raw & AUX_MASK;
    instr->operand_count = (raw & OPERAND_COUNT_MASK) >> OPERAND_COUNT_SHIFT;
    
    int32_t new_pc_address = add_offset_to_address_register(instr->operand_count + 1, cpu.pc);
    
    // TODO: add mpu
    // Cannot access memory
    if (new_pc_address < 0)
        return -1;

    for (uint16_t i = 0; i < instr->operand_count; i++) 
        instr->operands[i] = memory[cpu.pc + i + 1];

    cpu.pc = (uint16_t) new_pc_address;

    return 0;
}

void decode_execute_instruction(struct instruction_struct *instr) {
    if (instr == NULL)      vector_call(VECTOR_INVALID);

    switch (instr->opcode) {
    case OPCODE_NOP:        break;
    case OPCODE_PUSH:       execute_push(); break;

    // Immediate # operand
    case OPCODE_PUSH_I:     execute_push_initialize(instr->operands[0]); break;
    case OPCODE_POP:        execute_pop(1); break;
    case OPCODE_POP_I:      execute_pop(instr->operands[0]); break;

    // Vector # operand
    case OPCODE_TRAP:       execute_trap(instr->operands[0]); break;

    // Immediate # operand
    case OPCODE_ADD_I_R:    execute_immediate_to_register(instr->operands[0], instr->auxiliary, OPCODE_ADD_I_R); break;
    case OPCODE_SUB_I_R:    execute_immediate_to_register(instr->operands[0], instr->auxiliary, OPCODE_SUB_I_R); break;
    case OPCODE_SET_I_R:    execute_immediate_to_register(instr->operands[0], instr->auxiliary, OPCODE_SET_I_R); break;
    case OPCODE_CMP_I_R:    execute_immediate_to_register(instr->operands[0], instr->auxiliary, OPCODE_CMP_I_R); break;

    case OPCODE_ADD_R_R:    execute_register_to_register(instr->auxiliary, OPCODE_ADD_R_R); break;
    case OPCODE_SUB_R_R:    execute_register_to_register(instr->auxiliary, OPCODE_SUB_R_R); break;
    case OPCODE_SET_R_R:    execute_register_to_register(instr->auxiliary, OPCODE_SET_R_R); break;
    case OPCODE_CMP_R_R:    execute_register_to_register(instr->auxiliary, OPCODE_CMP_R_R); break;

    // Offset # operand
    case OPCODE_LOAD_S_R:   execute_load_store(instr->operands[0], instr->auxiliary, OPCODE_LOAD_S_R); break;
    case OPCODE_LOAD_D_R:   execute_load_store(instr->operands[0], instr->auxiliary, OPCODE_LOAD_D_R); break;
    case OPCODE_STORE_R_S:  execute_load_store(instr->operands[0], instr->auxiliary, OPCODE_STORE_R_S); break;
    case OPCODE_STORE_R_D:  execute_load_store(instr->operands[0], instr->auxiliary, OPCODE_STORE_R_D); break;
    case OPCODE_BRA:        execute_branch(instr->operands[0], OPCODE_BRA); break;
    case OPCODE_BEQ:        execute_branch(instr->operands[0], OPCODE_BEQ); break;
    case OPCODE_BNE:        execute_branch(instr->operands[0], OPCODE_BNE); break;

    default:                vector_call(VECTOR_INVALID); break;
    }
}

/* ----------------------------- VM DEFINITIONS ----------------------------- */

int vm_run_instruction(void) {
    display_resources(stdout, &cpu, &memory);

    struct instruction_struct instr;
    int fetch_result = fetch_instruction(&instr, &cpu.pc, memory.memory);

    fetch_result >= 0 ? display_instruction(stdout, &instr) : display_instruction(stdout, NULL);

    fflush(stdout);
    int c = getchar();
    if ((toupper((unsigned char)c) == 'E') || (c == EOF))
        return -1;
    printf("\n");

    // Fetch failed
    if (fetch_result < 0) {
        vector_call(VECTOR_FAULT);
    } else {
        decode_execute_instruction(&instr);
    }

   return 0;
}

void vm_simulator_loop_post(void) {
    // monitor_post_run(stdout);

    uint32_t tick = 0;
    while (vm_run_instruction() >= 0) {
        tick++;

        if (tick == 5) {
            vector_call(VECTOR_TIMER);
            tick = 0;
        }
        
    }
    
}

/* --------------------------- HANDLER DEFINITIONS -------------------------- */

static void execute_push(void) {
    cpu.sp--;
}

static void execute_push_initialize(uint16_t operand) {
    cpu.sp--;

    // TODO: Check MPU
    int32_t address = add_offset_to_address_register(0, cpu.sp);

    // Overflow and underflow check
    if (address < 0) {
        vector_call(VECTOR_FAULT);
        return;
    }

    memory.memory[cpu.sp] = operand;
}

static void execute_pop(uint16_t operand) {
    cpu.sp += operand;
}

static void execute_trap(uint16_t operand) {
    if (vector_call((int) operand) < 0)
        vector_call(VECTOR_FAULT); 
}

static void execute_branch(uint16_t operand, enum opcode_type bra_code) {

    if (bra_code == OPCODE_BEQ && !(cpu.stat != 0)) return;
    if (bra_code == OPCODE_BNE && !(cpu.stat == 0)) return;

    int32_t new_address = add_offset_to_address_register(operand, cpu.base);

    if (new_address < 0) {
        vector_call(VECTOR_FAULT);
        return;
    }

    cpu.pc = new_address;
}

static void execute_load_store(uint16_t offset, uint16_t reg, enum opcode_type ls_code) {

    if (reg >= GENERAL_REGISTERS) {
        vector_call(VECTOR_FAULT); 
        return;
    }

    uint16_t address_register = (ls_code == OPCODE_LOAD_D_R || ls_code == OPCODE_STORE_R_D) ? cpu.base : cpu.sp;
    int32_t address = add_offset_to_address_register(offset, address_register);

    // Overflow and underflow check
    if (address < 0) {
        vector_call(VECTOR_FAULT);
        return;
    }

    // TODO: Check MPU

    if (ls_code == OPCODE_LOAD_D_R || ls_code == OPCODE_LOAD_S_R) 
        cpu.r[reg] = memory.memory[(uint16_t) address];
    else 
        memory.memory[(uint16_t) address] = cpu.r[reg];
}

static void execute_immediate_to_register(uint16_t operand, uint16_t reg, enum opcode_type i_r_code) {
    switch (i_r_code) {
    case OPCODE_ADD_I_R: cpu.r[reg] += operand; break;
    case OPCODE_SUB_I_R: cpu.r[reg] -= operand; break;
    case OPCODE_SET_I_R: cpu.r[reg] = operand; break;
    case OPCODE_CMP_I_R: cpu.stat = (operand - cpu.r[reg]) == 0; return;
    default:
        fprintf(stderr, "IMMEDIATE_TO_REGISTER opcode invalid\n");
        break;
    }
    cpu.stat = cpu.r[reg] == 0;
}

static void execute_register_to_register(uint16_t auxiliary_bits, enum opcode_type r_r_code) {

    // 0x  _ _ 0 [qqrr]

    uint16_t src_reg = auxiliary_bits >> 2;
    uint16_t dest_reg = auxiliary_bits & 0x03;

    switch (r_r_code) {
    case OPCODE_ADD_R_R: cpu.r[dest_reg] += cpu.r[src_reg]; break;
    case OPCODE_SUB_R_R: cpu.r[dest_reg] -= cpu.r[src_reg]; break;
    case OPCODE_SET_R_R: cpu.r[dest_reg] = cpu.r[src_reg]; break;
    case OPCODE_CMP_R_R: cpu.stat = (cpu.r[dest_reg] - cpu.r[src_reg]) == 0; return;
    default:
        fprintf(stderr, "REGISTER_TO_REGISTER opcode invalid\n");
        break;
    }

    cpu.stat = cpu.r[dest_reg] == 0;
}

