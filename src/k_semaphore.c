#include "k_semaphore.h"
#include "basic_container.h"
#include "config.h"
#include <stdint.h>
#include <stdio.h>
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
            cpu.r[0] = i + 1; // ID start at 0
            return;
        }
    }
    fprintf(stderr,"No free semaphores \n");
    cpu.r[0] = 0; // 0 is failure
}