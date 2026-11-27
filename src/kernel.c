#include "kernel.h"
#include "vector_table.h"
#include "vm_cpu.h"
#include "vm_memory.h"
#include "isa.h"
#include "task.h"
#include "a_assembler.h"

/* ---------------------------- VECTOR PROTOTYPES --------------------------- */

// static void vector_thread_create_handler(void);
// static void vector_thread_wait_handler(void);

// static void vector_sem_init_handler(void);
// static void vector_sem_wait_handler(void);
// static void vector_sem_post_handler(void);

// static void vector_sleep_handler(void);
// static void vector_exit_handler(void);

// static void vector_fault_handler(void);
// static void vector_invalid_handler(void);
// static void vector_timer_handler(void);

// get next task
// dispatch next task

/* ------------------------------- KERNEL BOOT ------------------------------ */

void kernel_boot(const char *filenames[]) {

    struct program_struct program;
    for (int i = 0; filenames[i] != NULL; i++) {
        
        assemble_file("./programs/test1.moc", &program);

        // Load programs into memory, Create task
    }

    // ... 
    // vector_set(VECTOR_EXIT, vector_exit);
    // vector_set(VECTOR_TIMER, vector_timer);
    // vector_set(VECTOR_THREAD_CREATE, vector_thread_create);
    // ...

    // Schedule first task
}

/* --------------------------- VECTOR DEFINITIONS --------------------------- */

// static void vector_thread_create_handler(void);
// static void vector_thread_wait_handler(void);

// static void vector_sem_init_handler(void);
// static void vector_sem_wait_handler(void);
// static void vector_sem_post_handler(void);

// static void vector_sleep_handler(void);
// static void vector_exit_handler(void);

// static void vector_fault_handler(void);
// static void vector_invalid_handler(void);
// static void vector_timer_handler(void);