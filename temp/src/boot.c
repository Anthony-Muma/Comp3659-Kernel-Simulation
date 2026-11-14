#include "kernel.h"
#include "cpu.h"
int main(int argc, char *argv[]) {
    // Before boot
    // assemble prog

    // set PC
    // cpu.pc = KERNEL_MEMORY_CHUNK;
    load_kernel();


    return -1;
}