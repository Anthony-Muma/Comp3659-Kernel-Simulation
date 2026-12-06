#include "k_task.h"
#include "k_terminated.h"
#include "vm_memory.h"
#include <stdio.h>
#include <stdlib.h>

void test_all_tasks(); 
void test_terminated_all();


int main(void) {
    task_init();
    terminated_init();
    test_all_tasks();
    test_terminated_all();
    return 0;
}

void test_terminated_all(){
    // Create a dummy task
    struct task_struct *task = malloc(sizeof(struct task_struct));
    task->pid = 3;

    test_terminated_queue_add(task);
    test_terminated_blocking_queue_add(task, 3);
    test_terminated_collect_pid(task, 3);
}

void test_all_tasks(){
    printf("Running task tests (WARNING: tests may fail if processes have already been created in memory)... \n");
    //test_clear_task_struct();

    // Create dummy programs
    struct program_struct program;
    program.header.code_segment_size = 2;
    program.header.data_segment_size = 2;
    program.count = 4;
    program.file[0] = 0x1234;
    program.file[1] = 0x5678;
    program.file[2] = 0x9ABC;
    program.file[3] = 0xDEF0;
    
    struct program_struct program2;
    program2.header.code_segment_size = 4;
    program2.header.data_segment_size = 1;
    program2.count = 5;
    program2.file[0] = 0x1111;
    program2.file[1] = 0x2222;
    program2.file[2] = 0x3333;
    program2.file[3] = 0x4444;
    program2.file[4] = 0x5555;
    // Create 2 tasks and compare
    struct task_struct *task1 = task_create_process(&program);
    struct task_struct *task2 = task_create_process(&program2);
    if (task1 == NULL || task2 == NULL) {
        fprintf(stderr, "Test failed: could not create both test processes\n");
        return;
    }

    if (task1->mm->start_code != 0 ||
        memory.memory[task1->mm->start_code] != program.file[0] ||
        memory.memory[task1->mm->start_code + program.count - 1] != program.file[program.count - 1] ||
        memory.memory[task2->mm->start_code] != program2.file[0] ||
        memory.memory[task2->mm->start_code + program2.count - 1] != program2.file[program2.count - 1]) {
        printf("Test failed: program not loaded correctly into memory\n");
    } else {
        printf("Test passed: both programs loaded correctly into memory\n");
    }

    task_is_equal(task1, task2) ? printf("Test failed: tasks should not be equal\n") : printf("Test passed: tasks are not equal\n");
    task_is_equal(task1, task1) ? printf("Test passed: tasks are equal\n") : printf("Test failed: tasks should be equal\n");
}