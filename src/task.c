#include "task.h"
#include <stdio.h>
#include <stdlib.h>
#include "vm_memory.h"
#include "isa.h"
#include "basic_container.h"
#include "config.h"

static struct basic_queue active_tasks;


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