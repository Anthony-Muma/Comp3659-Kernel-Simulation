#ifndef CONFIG_H
#define CONFIG_H

/* --------------------------------- KERNEL --------------------------------- */

#define MAX_TASKS 5
#define MAX_THREADS 5
#define MAX_PROGRAMS 3
#define PROCESS_MEMORY_CHUNK 128
#define STACK_SZ 10 
#define STACK_MEMORY_MAX 4
#define MAX_SEMAPHORES 5

/* -------------------------------- ASSEMBLER ------------------------------- */

#define MAX_COMPILED_WORD_SIZE 128
#define MAX_SYMBOL_SIZE 16
#define LINE_BUFFER_SIZE 64

/* -------------------------------- HARDWARE -------------------------------- */

// DONT CHANGE FROM 4
// bbbb bbbb oooo qqrr, rr and qq is 4 max
#define GENERAL_REGISTERS 4

// DONT CHANGE FROM 15
// bbbb bbbb oooo aaaa, qqrr is 15 max
#define MAX_OPERAND_COUNT 15 

#define USABLE_MEMORY_CHUCKS 384 //4096

/* ----------------------------- MONITOR COLORS ----------------------------- */

#define BOLD            "\033[1m"
#define RED             "\033[31m"
#define GREEN           "\033[32m"
#define YELLOW          "\033[33m"
#define DARK_ORANGE     "\033[38;2;255;118;0m"
#define RESET           "\033[0m"

#define PC_COLOUR       "\033[1;95m"
#define SP_COLOUR       "\033[38;5;39m"
#define CODE_COLOUR     "\033[0;32m"

#define DATA_COLOUR     "\033[0;33m"
#define DATA_HIGHLIGHT  "\033[1;93m"  

#define STACK_COLOUR    "\033[0;35m"
#define STACK_HIGHLIGHT "\033[1;95m" 

#define OTHER_COLOUR    "\033[1;90m"

#define ERROR_RED       "\033[1;31m"
#define WARNING_YELLOW  "\033[1;33m"
#define OKAY_GREEN      "\033[1;32m"
#define ALERT_ORANGE    "\033[1;38;5;208m"

#endif