#include "kernel.h"
#include "vector_table.h"
#include "vm_cpu.h"
#include "vm_memory.h"
#include "k_manager.h"
#include "k_task.h"
#include "k_terminated.h"
#include "k_dispatcher.h"
#include <stdio.h>
#include "k_semaphore.h"

/* ---------------------------- VECTOR PROTOTYPES --------------------------- */

// static void vector_thread_create_handler(void);
static void vector_thread_wait_handler(void);

// static void vector_sem_init_handler(void);
// static void vector_sem_wait_handler(void);
// static void vector_sem_post_handler(void);

static void vector_sleep_handler(void);
static void vector_exit_handler(void);

static void vector_fault_handler(void);
static void vector_invalid_handler(void);
static void vector_timer_handler(void);

/* ------------------------------- KERNEL BOOT ------------------------------ */

void kernel_boot(const char *filenames[]) {
    manager_init();
    terminated_init();
    manager_load(filenames);
    semaphore_init();

    // ... 
    vector_set(VECTOR_EXIT, vector_exit_handler);
    vector_set(VECTOR_SLEEP, vector_sleep_handler);
    vector_set(VECTOR_FAULT, vector_fault_handler);
    vector_set(VECTOR_INVALID, vector_invalid_handler);
    vector_set(VECTOR_TIMER, vector_timer_handler);
    vector_set(VECTOR_THREAD_CREATE, vector_thread_create_handler);
    vector_set(VECTOR_THREAD_WAIT, vector_thread_wait_handler);

    vector_set(VECTOR_SEM_INIT, vector_sem_init_handler);
    vector_set(VECTOR_SEM_WAIT, vector_sem_wait_handler);
    vector_set(VECTOR_SEM_POST, vector_sem_post_handler);
    // ...


    // Schedule first task
    manager_swap(&cpu);
}

/* --------------------------- VECTOR DEFINITIONS --------------------------- */

// static void vector_thread_create_handler(void);
static void vector_thread_wait_handler(void){
    manager_wait_thread();
}

// static void vector_sem_init_handler(void);
// static void vector_sem_wait_handler(void);
// static void vector_sem_post_handler(void);

static void vector_sleep_handler(void) {
    cpu.r[0] = terminated_blocking_queue_add(dispatcher_save_context(&cpu, "SLEEP"), cpu.r[0]);
}
static void vector_exit_handler(void) {
    manager_exit();
}

static void vector_fault_handler(void) {
    manager_exit();
}

static void vector_invalid_handler(void) {
    manager_exit();
}

static void vector_timer_handler(void) {
    manager_swap(&cpu);
}