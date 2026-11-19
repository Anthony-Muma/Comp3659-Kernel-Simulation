#include "kernel.h"
#include "vector_table.h"
#include "vm_cpu.h"
#include "vm_memory.h"
#include "task.h"

static void vector_thread_create(void);
static void vector_thread_wait(void);

static void vector_sem_init(void);
static void vector_sem_wait(void);
static void vector_sem_post(void);

static void vector_sleep(void);
static void vector_exit(void);

static void vector_fault(void);
static void vector_invalid(void);
static void vector_timer(void);
// get next task
// dispatch next task


void kernel_start(void) {
    // ... 
    // set_vector(VECTOR_EXIT, vector_exit);
    // set_vector(VECTOR_TIMER, vector_timer);
    // set_vector(VECTOR_THREAD_CREATE, vector_thread_create);
}

