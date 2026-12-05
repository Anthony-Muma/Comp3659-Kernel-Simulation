#ifndef K_SEMAPHORE_H
#define K_SEMAPHORE_H

#include <stdint.h>
#include <stdbool.h>

#include "basic_container.h"
#include "config.h"

struct semaphore {
    bool in_use;
    uint16_t count;
    struct basic_queue waiting;   // tasks blocked on this semaphore
};

void semaphore_init(void);

void vector_sem_init_handler(void);
void vector_sem_wait_handler(void);
void vector_sem_post_handler(void);

#endif