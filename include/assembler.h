#ifndef ASSEMBLER_H
#define ASSEMBLER_H

#include "isa.h"

int assemble_file(const char *filename, struct program_struct *program);

// int write_binary(const char *filename, struct program_struct *program);

#endif