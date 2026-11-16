#include "kernel.h"
#include "vector_table.h"
#include "vm_cpu.h"
#include "task.h"

static void vector_exit(void) {

}

static void vector_timer(void) {
    // get next task
    // dispatch next task

    struct task_struct t;
    cpu.pc = t.thread_context.pc;
    return;
}

static void vector_thread_create(void) {
    //...
}

void kernel_start(void) {
    // ... 
    set_vector(VECTOR_EXIT, vector_exit);
    set_vector(VECTOR_TIMER, vector_timer);
    set_vector(VECTOR_THREAD_CREATE, vector_thread_create);
}

