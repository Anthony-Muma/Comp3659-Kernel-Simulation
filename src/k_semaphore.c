#include "k_semaphore.h"
#include "basic_container.h"
#include "config.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "k_dispatcher.h"
#include "k_scheduler.h"
#include "vm_cpu.h"

static struct semaphore semaphores[MAX_SEMAPHORES];


void semaphore_init(void) {
    for (int i = 0; i < MAX_SEMAPHORES; i++) {
        semaphores[i].in_use = false;
        semaphores[i].count = 0;
        queue_init(&semaphores[i].waiting);
    }
}


void vector_sem_init_handler(void) {
    uint16_t start_count = cpu.r[0];

    for (int i = 0; i<MAX_SEMAPHORES; i++) {
        if(!semaphores[i].in_use) {
            semaphores[i].in_use = true;
            semaphores[i].count = start_count;
            cpu.r[0] = i + 1; // IDs start at 0
            return;
        }
    }
    fprintf(stderr,"No free semaphores \n");
    cpu.r[0] = 0; // 0 is failure
}


static struct semaphore *find_semaphore(uint16_t id) {
    if (id == 0 || id > MAX_SEMAPHORES) {
        return NULL;
    }
    struct semaphore *sem = &semaphores[id-1];
    if (!sem-> in_use) {
        return NULL;
    }
    return sem;
}


void vector_sem_wait_handler(void) {
    struct semaphore *sem = find_semaphore(cpu.r[0]);
    if (sem == NULL) {
        fprintf(stderr, "Invalid semaphore ID %u\n", (unsigned) cpu.r[0]);
        return;
    }
    // a unit is free, take it and continue running

    if (sem->count > 0) {
        sem->count--;
        return;
    }
    // no unit, block task in semaphore's line

    struct task_struct *task = dispatcher_save_context(&cpu, "SEM WAIT");
    if (task == NULL) {
        return;
    }

    task->state = TASK_STATE_BLOCK_SEM;
    queue_push(&sem->waiting,task);

    // Run next available task

    struct task_struct *next = scheduler_get_next();
    if(next == NULL) {
        fprintf(stderr,"Deadlock: every task is blocked \n");
        exit(EXIT_FAILURE);
    }
    dispatcher_restore_context(next, &cpu, "SEM WAIT");
 }

 void vector_sem_post_handler(void) {
    struct semaphore *sem = find_semaphore(cpu.r[0]);
    if (sem == NULL){
        fprintf(stderr, "Invalid semaphore ID %u\n", (unsigned) cpu.r[0]);
        return;
    }
    struct task_struct *woken = queue_pop(&sem->waiting);
    if (woken!= NULL) {
        scheduler_add_ready(woken);
    }
    else {
        sem->count ++;
    }
 }