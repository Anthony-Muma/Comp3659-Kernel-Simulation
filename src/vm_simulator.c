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
static int32_t address_from_register_offset(uint16_t offset, uint16_t mem_location) {
    int32_t address = (int32_t) mem_location + (int16_t) offset;

    // Overflow and underflow check
    if (address < 0 || address >= USABLE_MEMORY_CHUCKS || address >= UINT16_MAX) {
        return -1;
    }

    return address;
}

/* --------------------------- HANDLER PROTOTYPES --------------------------- */

static void PUSH();
static void PUSH_INIT(uint16_t operand);
static void POP_AMOUNT(uint16_t operand);
static void BRANCH(uint16_t operand);
static void TRAP(uint16_t operand);
static void LS_OFFSET(uint16_t offset, uint16_t reg, enum opcode_type ls_code);
static void IMMEDIATE_TO_REGISTER(uint16_t operand, uint16_t reg, enum opcode_type i_r_code);
static void REGISTER_TO_REGISTER(uint16_t additional_bits, enum opcode_type r_r_code);


void vm_run_instruction() {

    // Fetch
    uint16_t instruction = memory.memory[cpu.pc];
    uint16_t opcode = instruction >> 8;
    uint16_t operands_count = (instruction & 0xF0) >> 4;
    uint16_t additional_bits = instruction & 0x0F;
    uint16_t operands[MAX_OPERAND_COUNT] = {0};

    int32_t new_pc_address = address_from_register_offset(operands_count + 1, cpu.pc);

    if (new_pc_address >= 0) {
        for (uint16_t i = 0; i < operands_count; i++) 
            operands[i] = memory.memory[cpu.pc + i + 1];
        instruction_print(stdout, opcode, operands, (size_t) operands_count);
    } 
    
    getchar(); // Halt
    
    if (new_pc_address < 0) {
        call_vector(VECTOR_FAULT); 
        return;
    }
    
    cpu.pc = (uint16_t) new_pc_address;

    switch (opcode) {
    case OPCODE_PUSH:       PUSH(); break;
    // immediate # operand
    case OPCODE_PUSH_I:     PUSH_INIT(operands[0]); break;
    case OPCODE_POP:        POP_AMOUNT(1); break;
    // immediate # operand
    case OPCODE_POP_I:      POP_AMOUNT(operands[0]); break;
    // vector # operand
    case OPCODE_TRAP:       TRAP(operands[0]); break;

    // immediate # operand
    case OPCODE_ADD_I_R:    IMMEDIATE_TO_REGISTER(operands[0], additional_bits, OPCODE_ADD_I_R); break;
    case OPCODE_SUB_I_R:    IMMEDIATE_TO_REGISTER(operands[0], additional_bits, OPCODE_SUB_I_R); break;
    case OPCODE_SET_I_R:    IMMEDIATE_TO_REGISTER(operands[0], additional_bits, OPCODE_SET_I_R); break;

    // offset # operand
    case OPCODE_LOAD_S_R:   LS_OFFSET(operands[0], additional_bits, OPCODE_LOAD_S_R); break;
    case OPCODE_LOAD_D_R:   LS_OFFSET(operands[0], additional_bits, OPCODE_LOAD_D_R); break;
    case OPCODE_STORE_R_S:  LS_OFFSET(operands[0], additional_bits, OPCODE_STORE_R_S); break;
    case OPCODE_STORE_R_D:  LS_OFFSET(operands[0], additional_bits, OPCODE_STORE_R_D); break;

    case OPCODE_BRA:        BRANCH(operands[0]); break;

    default:                call_vector(VECTOR_INVALID); break;
    }

    monitor_post_run(stdout);
}

void vm_simulator_loop_post() {
    monitor_post_run(stdout);

    uint32_t tick = 1;
    while (1) {
        
        vm_run_instruction();

        tick++;
    }
    
}

static void PUSH() {
    cpu.sp--;
}

static void PUSH_INIT(uint16_t operand) {
    cpu.sp--;

    // TODO: Check MPU

    memory.memory[cpu.sp] = operand;
}

static void POP_AMOUNT(uint16_t operand) {
    cpu.sp += operand;
}

static void BRANCH(uint16_t operand) {

    int32_t new_address = address_from_register_offset(operand, cpu.base);

    if (new_address < 0) {
        call_vector(VECTOR_FAULT);
        return;
    }

    cpu.pc = new_address;
}

static void TRAP(uint16_t operand) {
    if (call_vector((int) operand) < 0)
        call_vector(VECTOR_FAULT); 
}

static void LS_OFFSET(uint16_t offset, uint16_t reg, enum opcode_type ls_code) {

    if (reg >= GENERAL_REGISTERS) {
        call_vector(VECTOR_FAULT); 
        return;
    }

    uint16_t mem_location = (ls_code == OPCODE_LOAD_D_R || ls_code == OPCODE_STORE_R_D) ? cpu.base : cpu.sp;
    int32_t address = address_from_register_offset(offset, mem_location);

    // Overflow and underflow check
    if (address < 0) {
        call_vector(VECTOR_FAULT);
        return;
    }

    // TODO: Check MPU

    if (ls_code == OPCODE_LOAD_D_R || ls_code == OPCODE_LOAD_S_R) 
        cpu.r[reg] = memory.memory[(uint16_t) address];
    else 
        memory.memory[(uint16_t) address] = cpu.r[reg];
}

static void IMMEDIATE_TO_REGISTER(uint16_t operand, uint16_t reg, enum opcode_type i_r_code) {
    switch (i_r_code) {
    case OPCODE_ADD_I_R: cpu.r[reg] += operand; break;
    case OPCODE_SUB_I_R: cpu.r[reg] -= operand; break;
    case OPCODE_SET_I_R: cpu.r[reg] = operand; break;
    default:
        fprintf(stderr, "IMMEDIATE_TO_REGISTER opcode invalid\n");
        break;
    }
}

static void REGISTER_TO_REGISTER(uint16_t additional_bits, enum opcode_type r_r_code) {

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

