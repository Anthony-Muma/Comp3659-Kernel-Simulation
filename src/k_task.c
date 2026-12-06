#include "k_task.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vm_memory.h"
#include "isa.h"
#include "basic_container.h"
#include "config.h"
#include "k_manager.h"
#include "k_dispatcher.h"
#include "k_scheduler.h"

struct basic_queue task_queue;

static uint16_t pid_counter = 1;

int load_program_into_memory(struct program_struct *program, struct task_struct *task) {
    // TODO: add check for how large program is

    if (program == NULL) {
        fprintf(stderr, "Invalid program\n");
        return -1;
    }

    static uint16_t index = 0;
    uint16_t memory_start = PROCESS_MEMORY_CHUNK * index;

    // Bound check TODO: FIX
    if (index >= USABLE_MEMORY_CHUCKS / PROCESS_MEMORY_CHUNK) {
        fprintf(stderr, "No available memory chunk space for the process\n");
        return -1;
    }

    // Load the program into memory
    for (uint16_t i = 0; i < program->count; i++) {
        memory.memory[memory_start + i] = program->file[i];
    }
    

    // Set the task's thread context to point to the start of the program
    task->thread_context.pc = memory_start;
    task->thread_context.base = memory_start;
    task->thread_context.sp = memory_start + PROCESS_MEMORY_CHUNK; // Set stack pointer to the top of process memory chunk
    task->thread_context.limit = memory_start + PROCESS_MEMORY_CHUNK;
    task->thread_stack_base = memory_start + PROCESS_MEMORY_CHUNK;

    task->mm->start_code = memory_start;
    task->mm->end_code = memory_start + program->header.code_segment_size;
    task->mm->start_data = memory_start + program->header.code_segment_size; // + 1
    task->mm->end_data = memory_start + program->header.code_segment_size + program->header.data_segment_size;

    index++;

    return 0;
}

struct task_struct *task_create_process(struct program_struct *program) {
    struct task_struct *task = malloc(sizeof(struct task_struct));

    if (task == NULL) {
        fprintf(stderr, "Failed to allocate memory for task\n");
        return NULL;
    }

    memset(task, 0, sizeof(struct task_struct));


    task->mm = malloc(sizeof(struct mm_struct));

    if (task->mm == NULL) {
        fprintf(stderr, "Failed to allocate memory for mm_struct\n");
        free(task);
        return NULL;
    }

    memset(task->mm, 0, sizeof(struct mm_struct));

    if (load_program_into_memory(program, task) < 0)
        return 0;

    queue_push(&task_queue, task);

    task->state = TASK_STATE_NEW;
    task->pid = pid_counter++;
    task->mm->thread_pid[0] = task->pid;

    return task;
}
static int find_free_slot (struct mm_struct *mm) {
    int partition_end = mm->start_code + PROCESS_MEMORY_CHUNK;

    for (int i = 1; i < MAX_THREAD_NAMES; i++) {
        if (mm->thread_pid[i] == 0) {
            int slot_sp = partition_end - STACK_SZ * i;
            int lowest_word = slot_sp - STACK_SZ;

            if (lowest_word < mm-> end_data) {
                return -1;  // give up since stack would overwrite data
            }
            return i; // slot is free and fits
        }
    }
    return -1; // every slot is taken
}

struct task_struct *task_create_thread(struct task_struct *task) {
    struct mm_struct *mm = task->mm;

    // find slot
    int slot = find_free_slot(mm);
    if (slot < 0) {
        fprintf(stderr, "No stack space for a new thread \n");
        return NULL;
    }
    // create new task
    struct task_struct *thread = malloc(sizeof(struct task_struct));
    if (thread == NULL) {
        fprintf(stderr, "Failed to allocate memory for thread \n");
        return NULL;
    }
    memset(thread, 0, sizeof(struct task_struct));

    // share parent's memory map
    thread->mm = mm;

    // copy the parent's CPU state: same pc (just after the TRAP), same registers
    thread->thread_context = task->thread_context;
    thread->thread_context.r[0] = 0; // the new thread sees 0

    // give it a fresh, empty stack in its slot
    uint16_t stack_top = mm->start_code + PROCESS_MEMORY_CHUNK - STACK_SZ * slot;
    thread->thread_stack_base = stack_top;
    thread->thread_context.sp = stack_top;


    //register thread

    if (queue_push(&task_queue,thread) < 0) {
        free(thread);
        return NULL;
    }
    thread->state = TASK_STATE_NEW;
    thread->pid = pid_counter++;
    mm->thread_pid[slot] = thread->pid;
    return thread;

}
void vector_thread_create_handler(void) {
    // Pause running task to save current registers

    struct task_struct *parent = dispatcher_save_context(&cpu, "THREAD CREATE");
    if (parent == NULL) {
        return;
    }

    // create thread and prepare it to run
    struct task_struct *thread = task_create_thread(parent);
    if (thread != NULL) {
        scheduler_add_ready(thread);
        parent -> thread_context.r[0] = thread->pid;
    }
    else {
        parent->thread_context.r[0] = THREAD_CREATE_FAILED;
    }

    // resume parent
    dispatcher_restore_context(parent,&cpu, "THREAD CREATE");
}
void clear_task_struct(struct task_struct *task) {
    // queue_remove(&active_tasks, task);
    if (task == NULL) {
        return;
    }
    struct mm_struct *mm = task->mm;
    if (mm != NULL) {
        bool still_in_use = false;

        for(int i = 0; i < MAX_THREAD_NAMES; i++) {
            if(mm->thread_pid[i] == task->pid) {
                mm->thread_pid[i] = 0; // sign task out
            }
            else if (mm->thread_pid[i] != 0) {
                still_in_use = true; // someone else remains
            }
        }
        if (!still_in_use) {
            free(mm);
        }
    }
    free(task);
}


void task_init() {
    queue_init(&task_queue);
}

int task_is_equal(struct task_struct *task1, struct task_struct *task2) {
    if ((task1->pid == task2->pid) && (task1->mm == task2->mm) && (task1->thread_context.pc == task2->thread_context.pc) && (task1->thread_context.sp == task2->thread_context.sp) && (task1->thread_stack_base == task2->thread_stack_base)) {
        return 1;
    }
    return 0;
}

/*
void test_clear_task_struct(){
    struct task_struct *task = malloc(sizeof(struct task_struct));
    task->mm = malloc(sizeof(struct mm_struct));
    clear_task_struct(task);
    if (task->mm != NULL) {
        printf("Test failed: mm_struct not freed\n");
    } else {
        printf("Test passed: mm_struct freed\n");
    }
    if (task != NULL) {
        printf("Test failed: task_struct not freed\n");
    } else {
        printf("Test passed: task_struct freed\n");
    }
}*/
void test_load_program_into_memory(struct program_struct program){
    
    struct task_struct *task = malloc(sizeof(struct task_struct));
    task->mm = malloc(sizeof(struct mm_struct));
    load_program_into_memory(&program, task);

    // store static index value because load_program_into_memory increments its own static index variable
    static uint16_t old_index = 0;
    // Check if the program was loaded correctly

    for (uint16_t i = 0; i < program.count; i++) {
        if (memory.memory[(PROCESS_MEMORY_CHUNK * old_index) + i] != program.file[i]) {
            printf("Test failed: program not loaded correctly into memory\n");
            return;
        }
    }
    /*
    if (memory.memory[(PROCESS_MEMORY_CHUNK * old_index)] != 0x1234 || memory.memory[(PROCESS_MEMORY_CHUNK * old_index) + 1] != 0x5678 || memory.memory[(PROCESS_MEMORY_CHUNK * old_index) + 2] != 0x9ABC || memory.memory[(PROCESS_MEMORY_CHUNK * old_index) + 3] != 0xDEF0) {
        printf("Test failed: program not loaded correctly into memory\n");
    } else {
        printf("Test passed: program loaded correctly into memory\n");
    }*/

    // Check if the task's thread context was set correctly
    if (task->thread_context.pc != (PROCESS_MEMORY_CHUNK * old_index) || task->thread_context.sp != (PROCESS_MEMORY_CHUNK * old_index) + PROCESS_MEMORY_CHUNK) {
        printf("Test failed: task's thread context not set correctly\n");
    } else {
        printf("Test passed: task's thread context set correctly\n");
    }
    old_index++;
}

void print_task_struct(const struct task_struct *task, FILE *out){
    // Print the task's PID and state
    fprintf(out, "Task PID: %u\n", task->pid);
    fprintf(out, "Task State: %u\n", task->state);
    // Print the task's memory management information
    fprintf(out, "Task Memory Management:\n");
    fprintf(out, "  Start Code: %u\n", task->mm->start_code);
    fprintf(out, "  End Code: %u\n", task->mm->end_code);    fprintf(out, "  Start Data: %u\n", task->mm->start_data);
    fprintf(out, "  End Data: %u\n", task->mm->end_data);
    // Print the task's thread context
    fprintf(out, "Task Thread Context:\n");
    fprintf(out, "  PC: %u\n", task->thread_context.pc);
    fprintf(out, "  SP: %u\n", task->thread_context.sp);
    fprintf(out, "  Registers: ");
    for (int i = 0; i < GENERAL_REGISTERS; i++) {
        fprintf(out, "%u ", task->thread_context.r[i]);
    }
    fprintf(out, "\n");
    fprintf(out, "  Status Register: %u\n", task->thread_context.stat);
    fprintf(out, "  Base: %u\n", task->thread_context.base);
    fprintf(out, "  Limit: %u\n", task->thread_context.limit);
    // Print the task's thread stack base
    fprintf(out, "Task Thread Stack Base: %u\n", task->thread_stack_base);
    
    // Print the task's memory usage
    fprintf(out, "Task Memory Usage:\n");
    fprintf(out, "  Memory Chunk Index: %u\n", task->mm->start_code / PROCESS_MEMORY_CHUNK);
    fprintf(out, "  Memory Chunk Size: %u\n", PROCESS_MEMORY_CHUNK);
}
