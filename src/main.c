#include "a_assembler.h"
#include "vm_cpu.h"
#include "config.h"
#include "vm_memory.h"
#include "vm_simulator.h"
#include "kernel.h"

static void bare_loader(const char *filename) {
    struct program_struct program;
    assemble_file(filename, &program);

    for (uint16_t i = 0; i < program.count && i < USABLE_MEMORY_CHUCKS; i++) {
        memory.memory[i] = program.file[i];
    }

    cpu.sp = USABLE_MEMORY_CHUCKS;
}

int main(int argc, const char *argv[]) {
    fprintf(stdout, "Welcome!, Launching bare metal\n");
    (void) argc;
    (void) argv;

    // 
    //bare_loader("./programs/test1.moc");
    kernel_boot(argv + 1);
    vm_simulator_loop_post();

    fprintf(stdout, "Goodbye\n");
    return 0;
}