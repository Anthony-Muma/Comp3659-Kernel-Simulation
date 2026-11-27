#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

#include "config.h"
#include "isa.h"

#include "vm_cpu.h"
#include "vm_memory.h"
#include "vm_monitor.h"
#include "vm_simulator.h"

#include "vector_table.h"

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

static void execute_push();
static void execute_push_initialize(uint16_t operand);
static void execute_pop(uint16_t operand);
static void execute_branch(uint16_t operand);
static void execute_trap(uint16_t operand);
static void execute_load_store(uint16_t offset, uint16_t reg, enum opcode_type ls_code);
static void execute_immediate_to_register(uint16_t operand, uint16_t reg, enum opcode_type i_r_code);
//static void execute_register_to_register(uint16_t additional_bits, enum opcode_type r_r_code);

// struct instruction_struct {
//     uint16_t opcode : 8;
//     uint16_t auxiliary : 4;
//     uint16_t operand_count : 4;
//     uint16_t operands[MAX_OPERAND_COUNT];
// };

/* ------------------------- FETCH, DECODE, EXECUTE ------------------------- */

int fetch_instruction(struct instruction_struct *instr, uint16_t *pc, uint16_t memory[USABLE_MEMORY_CHUCKS]) {
    uint16_t raw = memory[*pc];
    
    instr->opcode = raw >> 8;
    instr->auxiliary = raw & 0x0F;
    instr->operand_count = (raw & 0xF0) >> 4;
    // instr->operands[MAX_OPERAND_COUNT];
    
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
    if (instr == NULL) 
        vector_call(VECTOR_INVALID);

    switch (instr->opcode) {
    case OPCODE_PUSH:       execute_push(); break;
    // immediate # operand
    case OPCODE_PUSH_I:     execute_push_initialize(instr->operands[0]); break;
    case OPCODE_POP:        execute_pop(1); break;
    // immediate # operand
    case OPCODE_POP_I:      execute_pop(instr->operands[0]); break;
    // vector # operand
    case OPCODE_TRAP:       execute_trap(instr->operands[0]); break;

    // immediate # operand
    case OPCODE_ADD_I_R:    execute_immediate_to_register(instr->operands[0], instr->auxiliary, OPCODE_ADD_I_R); break;
    case OPCODE_SUB_I_R:    execute_immediate_to_register(instr->operands[0], instr->auxiliary, OPCODE_SUB_I_R); break;
    case OPCODE_SET_I_R:    execute_immediate_to_register(instr->operands[0], instr->auxiliary, OPCODE_SET_I_R); break;

    // offset # operand
    case OPCODE_LOAD_S_R:   execute_load_store(instr->operands[0], instr->auxiliary, OPCODE_LOAD_S_R); break;
    case OPCODE_LOAD_D_R:   execute_load_store(instr->operands[0], instr->auxiliary, OPCODE_LOAD_D_R); break;
    case OPCODE_STORE_R_S:  execute_load_store(instr->operands[0], instr->auxiliary, OPCODE_STORE_R_S); break;
    case OPCODE_STORE_R_D:  execute_load_store(instr->operands[0], instr->auxiliary, OPCODE_STORE_R_D); break;

    case OPCODE_BRA:        execute_branch(instr->operands[0]); break;
    default:                vector_call(VECTOR_INVALID); break;
    }
}

/* ----------------------------- VM DEFINITIONS ----------------------------- */

void vm_run_instruction() {
    display_resources(stdout, &cpu, &memory);

    struct instruction_struct instr;
    int fetch_result = fetch_instruction(&instr, &cpu.pc, memory.memory);

    fetch_result >= 0 ? display_instruction(stdout, &instr) : display_instruction(stdout, NULL);

    getchar(); // Halt

    // Fetch failed
    if (fetch_result < 0) {
        vector_call(VECTOR_FAULT); 
        return;
    }

    decode_execute_instruction(&instr);

    /*
    // Fetch
    uint16_t instruction = memory.memory[cpu.pc];
    uint16_t opcode = instruction >> 8;
    uint16_t operands_count = (instruction & 0xF0) >> 4;
    uint16_t additional_bits = instruction & 0x0F;
    uint16_t operands[MAX_OPERAND_COUNT] = {0};

    int32_t new_pc_address = add_offset_to_address_register(operands_count + 1, cpu.pc);

    if (new_pc_address >= 0) {
        for (uint16_t i = 0; i < operands_count; i++) 
            operands[i] = memory.memory[cpu.pc + i + 1];
        instruction_print(stdout, opcode, operands, (size_t) operands_count);
    } 
    
    fflush(stdout);
    getchar(); // Halt
    // int c;
    // while ((c = getchar()) != '\n' && c != EOF) {}
    
    if (new_pc_address < 0) {
        vector_call(VECTOR_FAULT); 
        return;
    }
    
    cpu.pc = (uint16_t) new_pc_address;

    switch (opcode) {
    case OPCODE_PUSH:       execute_push(); break;
    // immediate # operand
    case OPCODE_PUSH_I:     execute_push_initialize(operands[0]); break;
    case OPCODE_POP:        execute_pop(1); break;
    // immediate # operand
    case OPCODE_POP_I:      execute_pop(operands[0]); break;
    // vector # operand
    case OPCODE_TRAP:       execute_trap(operands[0]); break;

    // immediate # operand
    case OPCODE_ADD_I_R:    execute_immediate_to_register(operands[0], additional_bits, OPCODE_ADD_I_R); break;
    case OPCODE_SUB_I_R:    execute_immediate_to_register(operands[0], additional_bits, OPCODE_SUB_I_R); break;
    case OPCODE_SET_I_R:    execute_immediate_to_register(operands[0], additional_bits, OPCODE_SET_I_R); break;

    // offset # operand
    case OPCODE_LOAD_S_R:   execute_load_store(operands[0], additional_bits, OPCODE_LOAD_S_R); break;
    case OPCODE_LOAD_D_R:   execute_load_store(operands[0], additional_bits, OPCODE_LOAD_D_R); break;
    case OPCODE_STORE_R_S:  execute_load_store(operands[0], additional_bits, OPCODE_STORE_R_S); break;
    case OPCODE_STORE_R_D:  execute_load_store(operands[0], additional_bits, OPCODE_STORE_R_D); break;

    case OPCODE_BRA:        execute_branch(operands[0]); break;

    default:                vector_call(VECTOR_INVALID); break;
    }

    monitor_post_run(stdout);
    */
}

void vm_simulator_loop_post() {
    // monitor_post_run(stdout);

    uint32_t tick = 1;
    while (1) {
        
        vm_run_instruction();

        tick++;
    }
    
}

/* --------------------------- HANDLER DEFINITIONS -------------------------- */

static void execute_push() {
    cpu.sp--;
}

static void execute_push_initialize(uint16_t operand) {
    cpu.sp--;

    // TODO: Check MPU

    memory.memory[cpu.sp] = operand;
}

static void execute_pop(uint16_t operand) {
    cpu.sp += operand;
}

static void execute_branch(uint16_t operand) {

    int32_t new_address = add_offset_to_address_register(operand, cpu.base);

    if (new_address < 0) {
        vector_call(VECTOR_FAULT);
        return;
    }

    cpu.pc = new_address;
}

static void execute_trap(uint16_t operand) {
    if (vector_call((int) operand) < 0)
        vector_call(VECTOR_FAULT); 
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
    default:
        fprintf(stderr, "IMMEDIATE_TO_REGISTER opcode invalid\n");
        break;
    }
}

/*
static void execute_register_to_register(uint16_t additional_bits, enum opcode_type r_r_code) {

    // 0x  _ _ 0 [qqrr]

    uint16_t src_reg = additional_bits >> 2;
    uint16_t dest_reg = additional_bits & 0x03;

    switch (r_r_code) {
    case OPCODE_ADD_R_R: cpu.r[dest_reg] += cpu.r[src_reg]; break;
    case OPCODE_SUB_R_R: cpu.r[dest_reg] -= cpu.r[src_reg]; break;
    case OPCODE_SET_R_R: cpu.r[dest_reg] = cpu.r[src_reg]; break;
    default:
        fprintf(stderr, "REGISTER_TO_REGISTER opcode invalid\n");
        break;
    }
}
*/
