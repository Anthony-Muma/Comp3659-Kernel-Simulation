#include "a_assembler.h"
#include "vm_cpu.h"
#include "config.h"
#include "vm_memory.h"
#include "vm_simulator.h"
#include "k_scheduler.h"
#include "k_task_manager.h"

// static int parse_argv(int argc, char *argv[]);

int main(int argc, char *argv[]) {
    // 
    //test_load_program_into_memory();
    //test_task_manager();
    //test_scheduler_rr();
    struct program_struct program;
    assemble_file("./programs/test1.moc", &program);
    cpu.sp = USABLE_MEMORY_CHUCKS;
    vm_simulator_loop_post();
    return 0;
}

// static int parse_argv(int argc, char *argv[]) {
//     for (int i; i < argc; i++) {
//         const char *current_arg = argv[i];

//         // Load current arg.
//         // 
//     }
    
//     return 0;
// }