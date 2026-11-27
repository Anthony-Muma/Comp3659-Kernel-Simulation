#include "a_assembler.h"
#include "vm_cpu.h"
#include "config.h"
#include "vm_memory.h"
#include "vm_simulator.h"
#include "k_scheduler.h"
#include "k_task_manager.h"

static void bare_loader(const char *filename) {
    struct program_struct program;
    assemble_file(filename, &program);

    for (uint16_t i = 0; i < program.count && i < USABLE_MEMORY_CHUCKS; i++) {
        memory.memory[i] = program.file[i];
    }

    cpu.sp = USABLE_MEMORY_CHUCKS;
}

int main(int argc, char *argv[]) {
    //test_load_program_into_memory();
    //test_task_manager();
    //test_scheduler_rr();
    fprintf(stdout, "Welcome!, Launching bare metal\n");
    (void) argc;
    (void) argv;

    // 
    bare_loader("./programs/test1.moc");

    vm_simulator_loop_post();

    fprintf(stdout, "Goodbye\n");
    return 0;
}