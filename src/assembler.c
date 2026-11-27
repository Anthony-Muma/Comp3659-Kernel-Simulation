/**
 * TODO: REFACTOR
 * Issue 1, it's too difficult to keep track of fields 
 * 2, add error handling
 * 3, Free memory on fail
 */


#include "a_assembler.h"
#include "a_program_context.h"
#include "a_symbol_table.h"
#include "isa.h"
#include "config.h"
#include "vector_table.h"
#include "vm_memory.h"
#include "vm_monitor.h"

#include "debug_print.h"
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdio.h>

const char *delims = "\t\n ";

// Stack overflow https://stackoverflow.com/questions/20019786/safe-and-portable-way-to-convert-a-char-to-uint16-t
int string_to_uint16(const char *str, uint16_t *out_val) {
    char *endptr;
    
    errno = 0; 
    
    unsigned long val = strtoul(str, &endptr, 10);

    if (errno == ERANGE || endptr == str || *endptr != '\0' || val > UINT16_MAX) {
        return -1;
    }

    *out_val = (uint16_t)val;
    return 0;
}

static struct symbol_table symbol_table;
static struct program_context program_context;

// enum assembler_status {
//     ASSEMBLER_INVALID_UINT16 = -10,
//     ASSEMBLER_NO_SYMBOL_FOUND,
//     ASSEMBLER_INVALID_INSTRUCTION,
//     ASSEMBLER_INVALID_OPERAND,
//     ASSEMBLER_INVALID_REGISTER,
//     ASSEMBLER_OPEN_FILE_FAIL,
//     ASSEMBLER_OK = 0
// };

// // TODO: Add
// static const char *error_token = NULL;

static int handle_label() {

    // ... CREATE NEW SHARED SYMBOL
    struct symbol_struct *symbol = malloc_symbol_struct();
    symbol->value = program_context.code_queue.count;
    symbol->type = SYMBOL_LABEL;
    symbol_push(symbol, &symbol_table);
    
    const char *token;

    // Var name
    if ((token = strtok(NULL, delims)) == NULL) return -1;
    if (strlen(token) > MAX_SYMBOL_SIZE) return -1;

    // Will work as symbol->symbol_name is MAX_SYMBOL_SIZE + 1
    strcpy(symbol->name, token);

    return 0;
}

static int handle_shared() {

    // ... CREATE NEW SHARED SYMBOL
    struct symbol_struct *symbol = malloc_symbol_struct();
    struct symbol_struct *prev = (struct symbol_struct *) stack_peek(&(symbol_table.shared_stack));
    symbol->value = prev ? prev->value + 1 : 1;
    symbol->type = SYMBOL_SHARED;
    symbol_push(symbol, &symbol_table);
    
    // ... CREATE DATA BLOCK
    struct data_block *data_block = malloc_data_block();
    data_block->value = 0;
    data_block_push(data_block, &program_context);

    const char *token;

    // Var name
    if ((token = strtok(NULL, delims)) == NULL) return -1;
    if (strlen(token) > MAX_SYMBOL_SIZE) return -1;

    // Will work as symbol->symbol_name is MAX_SYMBOL_SIZE + 1
    strcpy(symbol->name, token);
    
    // Init Value [Optional]
    if ((token = strtok(NULL, delims)) == NULL) return 0;

    // Set data block value
    if (string_to_uint16(token, &(data_block->value)) < 0) return -1;

    return 0;
}

static int handle_local() {

     // ... CREATE NEW LOCAL SYMBOL
    struct symbol_struct *symbol = malloc_symbol_struct();
    struct symbol_struct *prev = (struct symbol_struct *) stack_peek(&(symbol_table.local_stack));
    symbol->value = prev ? prev->value + 1 : 1;
    symbol->type = SYMBOL_LOCAL;
    symbol_push(symbol, &symbol_table);
    
    // ... CREATE CODE [OPCODE] BLOCK
    struct code_block *opcode_block = malloc_code_block();
    opcode_block->type = CODE_BLOCK_OPCODE;
    opcode_block->data.opcode.type = OPCODE_PUSH;
    opcode_block->data.opcode.operand_count = 0;
    code_block_push(opcode_block, &program_context);

    const char *token;

    // Var name
    if ((token = strtok(NULL, delims)) == NULL) return -1;
    if (strlen(token) > MAX_SYMBOL_SIZE) return -1;

    // Will work as symbol->symbol_name is MAX_SYMBOL_SIZE + 1
    strcpy(symbol->name, token);
    
    // Init Value [Optional]
    if ((token = strtok(NULL, delims)) == NULL) return 0;

    opcode_block->data.opcode.type = OPCODE_PUSH_I;
    opcode_block->data.opcode.operand_count = 1;

    // ... CREATE CODE [OPERAND] BLOCK
    struct code_block *operand_block = malloc_code_block();
    operand_block->type = CODE_BLOCK_OPERAND;
    operand_block->data.operand.type = OPERAND_IMMEDIATE;
    code_block_push(operand_block, &program_context);

    // Set data block value
    if (string_to_uint16(token, &(operand_block->data.operand.value)) < 0) return -1;

    return 0;
}

static int handle_store() {

    // ... CREATE CODE [OPCODE] BLOCK
    struct code_block *opcode_block = malloc_code_block();
    opcode_block->type = CODE_BLOCK_OPCODE;
    opcode_block->data.opcode.operand_count = 1;
    // opcode_block->data.opcode.type = UNKNOWN
    code_block_push(opcode_block, &program_context);

    const char *token;

    // Register
    if ((token = strtok(NULL, delims)) == NULL) return -1;

    if (strcmp(token, "R0") == 0) opcode_block->data.opcode.additional_bits = 0x00; 
    else if (strcmp(token, "R1") == 0) opcode_block->data.opcode.additional_bits = 0x01; 
    else if (strcmp(token, "R2") == 0) opcode_block->data.opcode.additional_bits = 0x02; 
    else return -1;

    // Var name
    if ((token = strtok(NULL, delims)) == NULL) return -1;
    
    // ... CREATE CODE [OPERAND] BLOCK
    struct code_block *operand_block = malloc_code_block();
    operand_block->type = CODE_BLOCK_OPERAND;
    // operand_block->data.operand.type = UNKNOWN;
    code_block_push(operand_block, &program_context);

    // Find matching symbol
    struct symbol_struct *symbol;
    if ((symbol = symbol_match(token, SYMBOL_LOCAL, &symbol_table)) == NULL) {
        if ((symbol = symbol_match(token, SYMBOL_SHARED, &symbol_table)) == NULL) {
            if ((symbol = symbol_match(token, SYMBOL_LABEL, &symbol_table)) == NULL) {
                fprintf(stderr, "'%s' Not found\n", token);
                return -1;
            }
        }      
    }
    
    if (symbol->type == SYMBOL_LOCAL) { 
        opcode_block->data.opcode.type = OPCODE_STORE_R_S;

        operand_block->data.operand.value = symbol_table.local_stack.count - symbol->value;
        operand_block->data.operand.type = OPERAND_LOCAL;

        
    } else {
        opcode_block->data.opcode.type = OPCODE_STORE_R_D;

        operand_block->data.operand.value = symbol->value;
        operand_block->data.operand.type = OPERAND_SHARED;
    }

    return 0;
}

static int handle_load() {

    // ... CREATE CODE [OPCODE] BLOCK
    struct code_block *opcode_block = malloc_code_block();
    opcode_block->type = CODE_BLOCK_OPCODE;
    opcode_block->data.opcode.operand_count = 1;
    // opcode_block->data.opcode.type = UNKNOWN
    code_block_push(opcode_block, &program_context);

    const char *token;


    // Var name
    if ((token = strtok(NULL, delims)) == NULL) return -1;
    
    // ... CREATE CODE [OPERAND] BLOCK
    struct code_block *operand_block = malloc_code_block();
    operand_block->type = CODE_BLOCK_OPERAND;
    code_block_push(operand_block, &program_context);

    // Find matching symbol
    struct symbol_struct *symbol;
    if ((symbol = symbol_match(token, SYMBOL_LOCAL, &symbol_table)) == NULL) {
        if ((symbol = symbol_match(token, SYMBOL_SHARED, &symbol_table)) == NULL) {
            if ((symbol = symbol_match(token, SYMBOL_LABEL, &symbol_table)) == NULL) {
                fprintf(stderr, "'%s' Not found\n", token);
                return -1;
            }
        }      
    }
    
    if (symbol->type == SYMBOL_LOCAL) { 
        opcode_block->data.opcode.type = OPCODE_LOAD_S_R;

        operand_block->data.operand.value = symbol_table.local_stack.count - symbol->value;
        operand_block->data.operand.type = OPERAND_LOCAL;

        
    } else {
        opcode_block->data.opcode.type = OPCODE_LOAD_D_R;

        operand_block->data.operand.value = symbol->value;
        operand_block->data.operand.type = OPERAND_SHARED;
    }

    // Register
    if ((token = strtok(NULL, delims)) == NULL) return -1;

    if (strcmp(token, "R0") == 0) opcode_block->data.opcode.additional_bits = 0x0; 
    else if (strcmp(token, "R1") == 0) opcode_block->data.opcode.additional_bits = 0x1; 
    else if (strcmp(token, "R2") == 0) opcode_block->data.opcode.additional_bits = 0x2; 
    else return -1;

    return 0;
}

static int handle_immediate_to_register(enum opcode_type i_r_code) {
    const char *token;

    // ... CREATE CODE [OPCODE] BLOCK
    struct code_block *opcode_block = malloc_code_block();
    opcode_block->data.opcode.operand_count = 1;
    opcode_block->type = CODE_BLOCK_OPCODE;
    opcode_block->data.opcode.type = i_r_code;
    code_block_push(opcode_block, &program_context);

    // Init Value
    if ((token = strtok(NULL, delims)) == NULL) return -1;

    // ... CREATE CODE [OPERAND] BLOCK
    struct code_block *operand_block = malloc_code_block();
    operand_block->type = CODE_BLOCK_OPERAND;
    operand_block->data.operand.type = OPERAND_IMMEDIATE;
    code_block_push(operand_block, &program_context);

    // Set data block value
    if (string_to_uint16(token, &(operand_block->data.operand.value)) < 0) return -1;

    // Register
    if ((token = strtok(NULL, delims)) == NULL) return -1;

    if (strcmp(token, "R0") == 0) opcode_block->data.opcode.additional_bits = 0x00; 
    else if (strcmp(token, "R1") == 0) opcode_block->data.opcode.additional_bits = 0x01; 
    else if (strcmp(token, "R2") == 0) opcode_block->data.opcode.additional_bits = 0x02; 
    else return -1;

    return 0;
}

static int handle_trap() {
    const char *token;

    // ... CREATE CODE [OPCODE] BLOCK
    struct code_block *opcode_block = malloc_code_block();
    opcode_block->data.opcode.operand_count = 1;
    opcode_block->type = CODE_BLOCK_OPCODE;
    opcode_block->data.opcode.type = OPCODE_TRAP;
    code_block_push(opcode_block, &program_context);

    // Init Value
    if ((token = strtok(NULL, delims)) == NULL) return -1;

    // ... CREATE CODE [OPERAND] BLOCK
    struct code_block *operand_block = malloc_code_block();
    operand_block->type = CODE_BLOCK_OPERAND;
    operand_block->data.operand.type = OPERAND_IMMEDIATE;
    code_block_push(operand_block, &program_context);

    if (strcmp(token, "__EXIT") == 0) operand_block->data.operand.value = VECTOR_EXIT; 
    else if (strcmp(token, "__THREAD_CREATE") == 0) operand_block->data.operand.value = VECTOR_THREAD_CREATE; 
    else if (strcmp(token, "__THREAD_WAIT") == 0) operand_block->data.operand.value = VECTOR_THREAD_WAIT; 
    else return -1;
    // Set data block value
    // if (string_to_uint16(token, &(operand_block->data.operand.value)) < 0) return -1;


    return 0;
}

static int handle_branch(enum opcode_type branch_code) {
    const char *token;

    // ... CREATE CODE [OPCODE] BLOCK
    struct code_block *opcode_block = malloc_code_block();
    opcode_block->data.opcode.operand_count = 1;
    opcode_block->type = CODE_BLOCK_OPCODE;
    opcode_block->data.opcode.type = branch_code;
    code_block_push(opcode_block, &program_context);

    // Init Value
    if ((token = strtok(NULL, delims)) == NULL) return -1;
    if (strlen(token) > MAX_SYMBOL_SIZE) return -1;

    // ... CREATE CODE [OPERAND] BLOCK
    struct code_block *operand_block = malloc_code_block();
    operand_block->type = CODE_BLOCK_OPERAND;
    operand_block->data.operand.type = OPERAND_LABEL;
    

    // Will work as symbol->symbol_name is MAX_SYMBOL_SIZE + 1
    strcpy(operand_block->data.operand.label, token);
    operand_block->data.operand.value = 62000;
    code_block_push(operand_block, &program_context);

    return 0;
}

static int load_new_block(char * line_buffer) {
    const char *token = strtok(line_buffer, delims);
    if (token == NULL) return 0;

    if (strcmp(token, "SHARED") == 0) return handle_shared();
    if (strcmp(token, "LOCAL") == 0) return handle_local();
    if (strcmp(token, "//") == 0) return handle_label();

    if (strcmp(token, "STORE") == 0) return handle_store();
    if (strcmp(token, "LOAD") == 0) return handle_load();
    if (strcmp(token, "TRAP") == 0) return handle_trap();

    if (strcmp(token, "ADD") == 0) return handle_immediate_to_register(OPCODE_ADD_I_R);
    if (strcmp(token, "SUB") == 0) return handle_immediate_to_register(OPCODE_SUB_I_R);
    if (strcmp(token, "SET") == 0) return handle_immediate_to_register(OPCODE_SET_I_R);

    if (strcmp(token, "BRA") == 0) return handle_branch(OPCODE_BRA);
    if (strcmp(token, "BEQ") == 0) return handle_branch(OPCODE_BEQ);
    if (strcmp(token, "BNE") == 0) return handle_branch(OPCODE_BNE);

    return -1;
}

static int assemble_blocks(struct program_struct *program) {

    uint16_t binary;

    //struct symbol_struct *symbol;
    struct code_block *code_block;
    struct data_block *data_block;

    uint16_t size = 0;
    uint16_t code_size_total = program_context.code_queue.count;
    uint16_t data_size_total = program_context.data_queue.count;

    program->header.code_segment_size = code_size_total;
    program->header.data_segment_size = data_size_total;

    while ((code_block = code_block_dequeue(&program_context)) != NULL) {
        binary = 0x0000;
        size++;

        if (program->count >= MAX_COMPILED_WORD_SIZE) {
            fprintf(stderr, "Pass-2 error block %d: Program too large\n", (int) size);
            exit(EXIT_FAILURE);
        }

        if (code_block->type == CODE_BLOCK_OPCODE) {
            if (code_block->data.opcode.type == OPCODE_INVALID) {
                fprintf(stderr, "Pass-2 error block %d: Could not resolve opcode type\n", (int) size);
                exit(EXIT_FAILURE);
            }

            binary |= code_block->data.opcode.type;
            binary = binary << 4;
            binary |= code_block->data.opcode.operand_count;
            binary = binary << 4;
            binary |= code_block->data.opcode.additional_bits;

        } else if (code_block->type == CODE_BLOCK_OPERAND) {
            switch (code_block->data.operand.type) {
            case OPERAND_IMMEDIATE: binary = code_block->data.operand.value; break;
            case OPERAND_LOCAL: binary = code_block->data.operand.value; break;
            case OPERAND_SHARED: binary = code_block->data.operand.value + code_size_total - 1; break;
            case OPERAND_LABEL: {
                struct symbol_struct *symbol;
                if ((symbol = symbol_match(code_block->data.operand.label, SYMBOL_LABEL, &symbol_table)) == NULL) {
                    fprintf(stderr, "Pass-2 error block %d: Could not resolve label\n", (int) size);
                    exit(EXIT_FAILURE); // Add freeing
                }
                binary = symbol->value; 
                break;
            }
            default:
                fprintf(stderr, "Pass-2 error block %d: Could not resolve operand type\n", (int) size);
                exit(EXIT_FAILURE); // Add freeing
                break;
            }
        } else {
            fprintf(stderr, "Pass-2 error block %d: Could not resolve code block type\n", (int) size);
            // Add freeing
            exit(EXIT_FAILURE);
        }

        program->file[program->count++] = binary;
        printf("0x%04X, ", binary);
        free(code_block);

        // memory.memory[size - 1] = binary; // TEMP, REMOVE LATER
        
    }
    
    // printf("DATA START\n");
    while ((data_block = data_block_dequeue(&program_context)) != NULL) {
        if (program->count >= MAX_COMPILED_WORD_SIZE) {
            fprintf(stderr, "Pass-2 error block %d: Program too large\n", (int) size);
            exit(EXIT_FAILURE);
        }

        size++;
        binary = data_block->value;
        program->file[program->count++] = binary;
        printf("0x%04X, ", binary);
        free(data_block);

        // memory.memory[size - 1] = binary; // TEMP, REMOVE LATER
    }
    printf("\n");

    // TEMP REMOVE LATER
    monitor_set_reference_points(USABLE_MEMORY_CHUCKS, 0, code_size_total, code_size_total, code_size_total + data_size_total);
    symbol_table_clear(&symbol_table);
    return 0;
}

int assemble_file(const char *filename, struct program_struct *program) {
    memset(program, 0, sizeof(struct program_struct));
    program_context_init(&program_context);
    symbol_table_init(&symbol_table);

    FILE *file_ptr;
    char line_buffer[LINE_BUFFER_SIZE];

    file_ptr = fopen(filename, "r");

    if (file_ptr == NULL) {
        fprintf(stderr,"[%s] Error opening file\n", filename);
        return -1;
    }

    // Pass 1

    int line_number = 0;
    while (fgets(line_buffer, sizeof(line_buffer), file_ptr) != NULL) {
        line_number++;

        line_buffer[strcspn(line_buffer, "\r\n")] = '\0';
        if (strlen(line_buffer) == 0) continue;

        char old_buffer[LINE_BUFFER_SIZE];
        strcpy(old_buffer, line_buffer);

        if (load_new_block(line_buffer) < 0) {
            fprintf(stderr, "[%s] Pass-1 error line %d: '%s'\n", filename, line_number, old_buffer);
            return -1;
        }
    }

    fclose(file_ptr);


    // print_symbol_table(stdout, &symbol_table);
    // print_program_context(stdout, &program_context);

    assemble_blocks(program);
    return 0;
}