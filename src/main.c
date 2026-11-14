#include "a_assembler.h"
#include "vm_cpu.h"
#include "config.h"
#include "vm_memory.h"
#include "vm_simulator.h"

// static int parse_argv(int argc, char *argv[]);

int main(int argc, char *argv[]) {
    // 
    struct program_struct program;
    assemble_file("./programs/test1.moc", &program);
    cpu.sp = USABLE_MEMORY_CHUCKS;
    hardware_simulator_loop_post();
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