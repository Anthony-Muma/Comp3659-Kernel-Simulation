#ifndef TASK_H
#define TASK_H

#include <stdint.h>
#include "config.h"
#include "vm_cpu.h"
#include "isa.h"


enum task_state {
    NEW_STATE,
    READY_STATE,
    RUNNING_STATE,
    BLOCK_SLEEP_STATE,
    BLOCK_THREAD_STATE,
    BLOCK_SEM_STATE,
    TERMINATED_STATE
};

// struct registers {
//     uint16_t pc;                    // Program counter
//     uint16_t sp;                    // Stack pointer
//     uint16_t r[GENERAL_REGISTERS];  // General registers
//     uint16_t stat;                  // Status register
//     uint16_t base;                  // Smallest physical memory address for a running process
//     uint16_t limit;                 // Range of logical addresses allocated to the process 
// };

struct mm_struct {
    uint16_t start_code, end_code;
    uint16_t start_data, end_data;
    uint16_t thread_pid[MAX_THREAD_NAMES]; 
};


struct task_struct {
    uint16_t pid;
    // uint16_t ppid;
    
    // uint16_t exit_code;
    enum task_state state;

    struct mm_struct *mm;
    //struct registers thread_context;
    struct cpu_struct thread_context;
    uint16_t thread_stack_base;

    // struct task_struct *prev; replace with basic_container
    // struct task_struct *next;
    uint16_t priority;
};

void task_create_thread(struct task_struct *task);
struct task_struct *task_create_process(struct program_struct *program);
void clear_task_struct(struct task_struct *task);

// Tests
void test_clear_task_struct();
void test_load_program_into_memory();
void print_task_struct(const struct task_struct *task, FILE *out);

#endif