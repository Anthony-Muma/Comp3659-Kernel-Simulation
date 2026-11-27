#include "task.h"
#include <stdio.h>
#include <stdlib.h>
#include "vm_memory.h"
#include "isa.h"
#include "basic_container.h"
#include "config.h"
#include "k_task_manager.h"

void load_program_into_memory(struct program_struct *program, struct task_struct *task) {
    if (!program) {
        fprintf(stderr, "Invalid program\n");
        return;
    }
    static uint16_t index;


    // find an empty memory chunk for the process
    /*for (uint16_t i = 0; i < USABLE_MEMORY_CHUCKS / PROCESS_MEMORY_CHUNK; i++) {
        if (memory.memory[i * PROCESS_MEMORY_CHUNK] == 0 && memory.memory[i * PROCESS_MEMORY_CHUNK + PROCESS_MEMORY_CHUNK - 1] == 0) {
            index = i;
            break;
        }
    }*/

    // Bound check
    if (index < 0 || index >= USABLE_MEMORY_CHUCKS) {
        fprintf(stderr, "No available memory chunk space for the process\n");
        return;
    }

    // Load the program into memory
    for (uint16_t i = 0; i < program->count; i++) {
        memory.memory[PROCESS_MEMORY_CHUNK * index + i] = program->file[i];
    }
    index++;

    // Set the task's thread context to point to the start of the program
    task->thread_context.pc = PROCESS_MEMORY_CHUNK * index;
    task->thread_context.sp = PROCESS_MEMORY_CHUNK * index + PROCESS_MEMORY_CHUNK; // Set stack pointer to the top of process memory chunk
    
    task->mm->start_code = PROCESS_MEMORY_CHUNK * index;

    task->mm->end_code = PROCESS_MEMORY_CHUNK * index + program->header.code_segment_size;

    task->mm->start_data = PROCESS_MEMORY_CHUNK * index + program->header.code_segment_size; // + 1
    
    task->mm->end_data = PROCESS_MEMORY_CHUNK * index + program->header.code_segment_size + program->header.data_segment_size;

}

struct task_struct *task_create_process(struct program_struct *program){
    struct task_struct *task = malloc(sizeof(struct task_struct));
    if (!task) {
        fprintf(stderr, "Failed to allocate memory for task\n");
        return NULL;
    }
    task->mm = malloc(sizeof(struct mm_struct));
    if (!task->mm) {
        fprintf(stderr, "Failed to allocate memory for mm_struct\n");
        free(task);
        return NULL;
    }
    // Load into the memory
    // sets the task's thread context to point to the start pc and stack of the program
    load_program_into_memory(program, task);

    //set pid based on the list of active tasks.
    int pid;
    if (queue_is_empty(&active_tasks)) {
        pid = 1;
    } else {
        // go through the list of active tasks and find the lowest empty pid
        struct basic_node *n = active_tasks.head;
        pid = 1;
        while (n) {
            struct task_struct *t = (struct task_struct *) n->item;
            if (t->pid == pid) {
                pid++;
                n = n->next;
            } else {
                break;
            }
        }
    }
    queue_push(&active_tasks, task);

    task->state = NEW_STATE;
    task->pid = pid;

    return task;
}

void clear_task_struct(struct task_struct *task) {
    //queue_remove(&active_tasks, task);
    if (task) {
        if(task->mm) {
            free(task->mm);
        }
        free(task);
    }
}


void init_task_system() {
    queue_init(&active_tasks);
    
}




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
}
void test_load_program_into_memory(){
    // Create a dummy program
    struct program_struct program;
    program.header.code_segment_size = 2;
    program.header.data_segment_size = 2;
    program.count = 4;
    program.file[0] = 0x1234;
    program.file[1] = 0x5678;
    program.file[2] = 0x9ABC;
    program.file[3] = 0xDEF0;
    // Create a dummy task
    struct task_struct *task = malloc(sizeof(struct task_struct));
    task->mm = malloc(sizeof(struct mm_struct));
    load_program_into_memory(&program, task);

    // store static index value because load_program_into_memory increments its own static index variable
    static uint16_t old_index = 0;
    // Check if the program was loaded correctly
    if (memory.memory[(PROCESS_MEMORY_CHUNK * old_index)] != 0x1234 || memory.memory[(PROCESS_MEMORY_CHUNK * old_index) + 1] != 0x5678 || memory.memory[(PROCESS_MEMORY_CHUNK * old_index) + 2] != 0x9ABC || memory.memory[(PROCESS_MEMORY_CHUNK * old_index) + 3] != 0xDEF0) {
        printf("Test failed: program not loaded correctly into memory\n");
    } else {
        printf("Test passed: program loaded correctly into memory\n");
    }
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
    // Print the task's priority
    fprintf(out, "Task Priority: %u\n", task->priority);
    
    // Print the task's memory usage
    fprintf(out, "Task Memory Usage:\n");
    fprintf(out, "  Memory Chunk Index: %u\n", task->mm->start_code / PROCESS_MEMORY_CHUNK);
    fprintf(out, "  Memory Chunk Size: %u\n", PROCESS_MEMORY_CHUNK);
}
