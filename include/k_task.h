#ifndef K_TASK_H
#define K_TASK_H
// R0 value the parent gets when thread creation fails
#define THREAD_CREATE_FAILED 0xFFFF
#include <stdint.h>
#include <stdio.h>
#include "config.h"
#include "vm_cpu.h"
#include "isa.h"

enum task_state {
    TASK_STATE_NEW,
    TASK_STATE_READY,
    TASK_STATE_RUNNING,
    TASK_STATE_BLOCK_SLEEP,
    TASK_STATE_BLOCK_THREAD,
    TASK_STATE_BLOCK_SEM,
    TASK_STATE_TERMINATED
};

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
    struct cpu_struct thread_context;
    uint16_t thread_stack_base;

    // struct task_struct *prev; replace with basic_container
    // struct task_struct *next;
    // uint16_t priority;
};

struct task_struct *task_create_thread(struct task_struct *task);
void vector_thread_create_handler(void);
struct task_struct *task_create_process(struct program_struct *program);
void clear_task_struct(struct task_struct *task);
void task_init();

// Tests
void test_clear_task_struct();
void print_task_struct(const struct task_struct *task, FILE *out);
void test_load_program_into_memory(struct program_struct program);
int task_is_equal(struct task_struct *task1, struct task_struct *task2);
#endif