#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

#include "config.h"



#include "isa.h"
#include "vm_cpu.h"
#include "vm_memory.h"
#include "vm_simulator.h"
#include "vector_table.h"
#include "vm_monitor.h"

enum ls_flag {
    LS_STORE_STACK,
    LS_STORE_DATA,

    LS_LOAD_STACK,
    LS_LOAD_DATA
};

static int32_t address_from_register_offset (uint16_t offset, uint16_t mem_location) {
    int32_t address = (int32_t) mem_location + (int16_t) offset;

    // overflow and underflow check
    if (address < 0 || address >= USABLE_MEMORY_CHUCKS || address >= UINT16_MAX) {
        return -1;
    }

    return address;
}

static void TRAP(uint16_t operand) {
    // set pc to address at vector
    // cpu.pc = KERNEL_PC_SPACE;
    // set kernel mode bit
    if (call_vector((int) operand) < 0)
        call_vector(VECTOR_FAULT); 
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

static void LS_OFFSET(uint16_t offset, uint16_t reg, enum ls_flag ls_flag) {
    
    if (reg >= GENERAL_REGISTERS) {
        call_vector(VECTOR_FAULT); 
        return;
    }

    uint16_t mem_location = (ls_flag == LS_LOAD_DATA || ls_flag == LS_STORE_DATA) ? cpu.base : cpu.sp;
    int32_t address = address_from_register_offset(offset, mem_location);
    // overflow and underflow check
    if (address < 0) {
        call_vector(VECTOR_FAULT);
        return;
    }

    // TODO: Check MPU

    if (ls_flag == LS_LOAD_DATA || ls_flag == LS_LOAD_STACK) 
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

static void BRA(uint16_t operand) {
    int32_t address = address_from_register_offset(operand, cpu.base);
    if (address < 0) {
        call_vector(VECTOR_FAULT);
        return;
    }
    cpu.pc = address;
}

static void run_instruction() {

    // Fetch
    uint16_t instruction = memory.memory[cpu.pc];
    uint16_t opcode = instruction >> 8;
    uint16_t operands_count = (instruction & 0xF0) >> 4;
    uint16_t additional_bits = instruction & 0x0F;
    // printf("%08X", instruction);
    uint16_t operands[MAX_OPERAND_COUNT] = {0};

    int32_t new_pc_address = address_from_register_offset(operands_count + 1, cpu.pc);
    // cpu.pc += operands_count;

    if (new_pc_address < 0) {
        // print couldn't retrieve full instruction
        
    } else {
        for (uint16_t i = 0; i < operands_count; i++) {
            operands[i] = memory.memory[cpu.pc + i + 1];
            // printf("%04X", memory.memory[cpu.pc + i + 1]);
        }

        instruction_print(stdout, opcode, operands, (size_t) operands_count);
    }
    
    getchar(); // Halt
    

    if (new_pc_address < 0) {
        call_vector(VECTOR_FAULT); 
        return;
    }
    
    cpu.pc = (uint16_t) new_pc_address;
    

    // TODO: instruction switch case
    switch (opcode) {

    case OPCODE_PUSH: PUSH(); break;
    // immediate # operand
    case OPCODE_PUSH_I: PUSH_INIT(operands[0]); break;

    case OPCODE_POP: POP_AMOUNT(1); break;

    // immediate # operand
    case OPCODE_POP_I: POP_AMOUNT(operands[0]); break;

    // vector # operand
    case OPCODE_TRAP: TRAP(operands[0]); break;

    // immediate # operand
    case OPCODE_ADD_I_R: IMMEDIATE_TO_REGISTER(operands[0], additional_bits, OPCODE_ADD_I_R); break;
    case OPCODE_SUB_I_R: IMMEDIATE_TO_REGISTER(operands[0], additional_bits, OPCODE_SUB_I_R); break;
    case OPCODE_SET_I_R: IMMEDIATE_TO_REGISTER(operands[0], additional_bits, OPCODE_SET_I_R); break;

    case OPCODE_LOAD_S_R: LS_OFFSET(operands[0], additional_bits, LS_LOAD_STACK); break;
    case OPCODE_LOAD_D_R: LS_OFFSET(operands[0], additional_bits, LS_LOAD_DATA); break;

    case OPCODE_STORE_R_S: LS_OFFSET(operands[0], additional_bits, LS_STORE_STACK); break;
    case OPCODE_STORE_R_D: LS_OFFSET(operands[0], additional_bits, LS_STORE_DATA); break;

    case OPCODE_BRA: BRA(operands[0]); break;


    default: call_vector(VECTOR_INVALID); break;
    }

    monitor_post_run(stdout);

}

void hardware_simulator_loop_post() {
    monitor_post_run(stdout);

    uint32_t tick = 1;
    while (1) {
        
        run_instruction();

        tick++;
    }
    
}