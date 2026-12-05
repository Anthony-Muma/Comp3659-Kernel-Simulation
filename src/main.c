#include "assembler.h"
#include "vm_cpu.h"
#include "config.h"
#include "vm_memory.h"
#include "vm_monitor.h"
#include "vm_simulator.h"
#include "kernel.h"

static void bare_loader(const char *filename) {
    struct program_struct program;
    if (assemble_file(filename, &program) < 0) return;

    for (uint16_t i = 0; i < program.count && i < USABLE_MEMORY_CHUCKS; i++) {
        memory.memory[i] = program.file[i];
    }

    cpu.sp = USABLE_MEMORY_CHUCKS;

    monitor_set_reference_points(USABLE_MEMORY_CHUCKS, 0, program.header.code_segment_size, program.header.code_segment_size, program.header.code_segment_size + program.header.data_segment_size, USABLE_MEMORY_CHUCKS);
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