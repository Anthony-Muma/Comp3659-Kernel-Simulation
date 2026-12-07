// /**
//  * A test for assembler + vm + vm_monitor
//  */

// #include <stdio.h>

// #include "assembler.h"
// #include "vm_cpu.h"
// #include "config.h"
// #include "vm_memory.h"
// #include "vm_simulator.h"

// static void loader(const char *filename) {
//     struct program_struct program;
//     assemble_file(filename, &program);

//     for (uint16_t i = 0; i < program.count && i < USABLE_MEMORY_CHUCKS; i++) {
//         memory.memory[i] = program.file[i];
//     }
// }

int main(){return 0;}
// int main(int argc, char *argv[]) {
//     // 
//     // if (argc != 2) {
//     //     fprintf(stderr, "Usage: <file.moc>");
//     // }

//     loader("./programs/test1.moc");

//     cpu.sp = USABLE_MEMORY_CHUCKS;
//     vm_simulator_loop_post();
//     return 0;
// }