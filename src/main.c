#include <stdbool.h>
#include <stdio.h>
#include <getopt.h>

#include "assembler.h"
#include "kernel.h"

#include "vm_cpu.h"
#include "vm_memory.h"
#include "vm_monitor.h"
#include "vm_simulator.h"

#include "config.h"

/* ------------------------------- BARE LOADER ------------------------------ */

static void bare_loader(const char *filename) {

    struct program_struct program;
    if (assemble_file(filename, &program) < 0) return;

    for (uint16_t i = 0; i < program.count && i < USABLE_MEMORY_CHUCKS; i++) {
        memory.memory[i] = program.file[i];
    }

    monitor_set_reference_points(USABLE_MEMORY_CHUCKS, 0, program.header.code_segment_size, program.header.code_segment_size, program.header.code_segment_size + program.header.data_segment_size, USABLE_MEMORY_CHUCKS);
}

/* --------------------------------- OPTIONS -------------------------------- */

// -c, --disable-code-view
// -d, --disable-data-view
// -u, --disable-unused-view
// -s, --disable-stack-view
// -o, --disable-other-view
// -N, --disable-kernel

static void opts(
    bool *show_code,
    bool *show_data,
    bool *show_unused,
    bool *show_stack,
    bool *show_other,
    bool *kernel_mode,

    int *argc,
    const char *argv[]
)
{
    static const struct option long_options[] = {
        { "disable-code-view",   no_argument, NULL, 'c' },
        { "disable-data-view",   no_argument, NULL, 'd' },
        { "disable-unused-view", no_argument, NULL, 'u' },
        { "disable-stack-view",  no_argument, NULL, 's' },
        { "disable-other-view",  no_argument, NULL, 'o' },
        { "disable-kernel",      no_argument, NULL, 'N' },
        { NULL, 0, NULL, 0 }
    };

    const char *prog = (*argc > 0 && argv[0]) ? argv[0] : "vm";
    int opt;

    optind = 1;
    opterr = 1;

    while ((opt = getopt_long(*argc, (char *const *)argv, "cdusoN", long_options, NULL)) != -1) {
        switch (opt) {
            case 'c': *show_code   = false; break;
            case 'd': *show_data   = false; break;
            case 'u': *show_unused = false; break;
            case 's': *show_stack  = false; break;
            case 'o': *show_other  = false; break;
            case 'N': *kernel_mode = false; break;
            case '?':
            default:
                fprintf(stderr,
                    "Usage: %s [options] <file>...\n"
                    "  -c, --disable-code-view\n"
                    "  -d, --disable-data-view\n"
                    "  -u, --disable-unused-view\n"
                    "  -s, --disable-stack-view\n"
                    "  -o, --disable-other-view\n"
                    "  -N, --disable-kernel\n",
                    prog);
                *argc = 1;
                return;
        }
    }

    int remaining = *argc - optind;
    for (int i = 0; i < remaining; i++) {
        argv[1 + i] = argv[optind + i];
    }
    *argc = 1 + remaining;
    argv[*argc] = NULL;
}
/* ---------------------------------- MAIN ---------------------------------- */

int main(int argc, const char *argv[]) {

    bool show_code      = true;
    bool show_data      = true;
    bool show_unused    = true;
    bool show_stack     = true;
    bool show_other     = true;

    bool kernel_mode    = true;

    opts(
        &show_code,
        &show_data,
        &show_unused,
        &show_stack,
        &show_other,
        &kernel_mode,
        &argc,
        argv);


    if ((!kernel_mode && argc > 2)) {
        const char *prog = (argc > 0 && argv[0]) ? argv[0] : "vm";

        fprintf(stderr, "Usage: %s [options] -N <file> \n", prog);
        return 1;
    }

    fprintf(stdout, "Welcome!\n");

    monitor_set_view(show_code, show_data, show_unused, show_stack, show_other);

    kernel_mode ? kernel_boot(argv + 1) : bare_loader(argv[1]);

    vm_simulator_loop_post();

    fprintf(stdout, "Exited\n");

    return 0;
}

