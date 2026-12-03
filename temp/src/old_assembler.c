/**
 * TODO: REFACTOR
 * Issue 1, it's too difficult to keep track of fields 
 * 2, add error handling
 * 3, Free memory on fail
 */


#include "a_assembler.h"
#include "a_progctx.h"
//#include "a_symbol_table.h"
#include "a_symtab.h"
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

static uint8_t get_register(const char *token) {
    if (strcmp(token, "R0") == 0) return 0x00; 
    else if (strcmp(token, "R1") == 0) return 0x01; 
    else if (strcmp(token, "R2") == 0) return 0x02; 
    else if (strcmp(token, "R3") == 0) return 0x03; 
    else return 0xFF;
}

static uint16_t get_vector_numer(const char *token) {
    if (strcmp(token, "__THREAD_CREATE") == 0) return VECTOR_THREAD_CREATE; 
    else if (strcmp(token, "__THREAD_WAIT") == 0) return VECTOR_THREAD_WAIT; 
    else if (strcmp(token, "__SEM_INIT") == 0) return VECTOR_SEM_INIT; 
    else if (strcmp(token, "__SEM_WAIT") == 0) return VECTOR_SEM_WAIT; 
    else if (strcmp(token, "__SEM_POST") == 0) return VECTOR_SEM_POST; 
    else if (strcmp(token, "__EXIT") == 0) return VECTOR_EXIT; 
    else return 0xFFFF;
}



static struct symbol_table symbol_table;
static struct program_context program_context;

static void free_all() {
    symbol_table_clear(&symbol_table);
    program_context_clear(&program_context);
}

enum assembler_status {
    ASSEMBLER_INVALID_UINT16 = -10,
    ASSEMBLER_MALLOC_ERROR,
    ASSEMBLER_NO_SYMBOL_FOUND,
    ASSEMBLER_NAME_TOO_LONG,
    ASSEMBLER_INVALID_INSTRUCTION,
    ASSEMBLER_MISSING_OPERAND,
    ASSEMBLER_INVALID_REGISTER,
    ASSEMBLER_OPEN_FILE_FAIL,
    ASSEMBLER_INVALID_MACRO,
    ASSEMBLER_OK = 0
};

const char *assembler_status_to_string(enum assembler_status type) {
    switch (type) {

    case ASSEMBLER_INVALID_UINT16:      return "Invalid uint16";
    case ASSEMBLER_MALLOC_ERROR:        return "Malloc Failed";
    case ASSEMBLER_NO_SYMBOL_FOUND:     return "Not found";
    case ASSEMBLER_NAME_TOO_LONG:       return "Name too long";
    case ASSEMBLER_INVALID_INSTRUCTION: return "Invalid instruction";
    case ASSEMBLER_MISSING_OPERAND:     return "Missing operand";
    case ASSEMBLER_INVALID_REGISTER:    return "Invalid register";
    case ASSEMBLER_OPEN_FILE_FAIL:      return "Could not open file";
    case ASSEMBLER_INVALID_MACRO:       return "Invalid macro";
    case ASSEMBLER_OK :                 return "Ok";
    }
    return "UNKNOWN ERROR";
}

// // TODO: Add
// static const char *error_token = NULL;

static enum assembler_status handle_label() {

    // // ... CREATE NEW SHARED SYMBOL
    // struct symbol_struct *symbol = malloc_symbol_struct();
    // symbol->value = program_context.code_queue.count;
    // symbol->type = SYMBOL_LABEL;
    // symbol_push(symbol, &symbol_table);
    
    // const char *token;

    // // Var name
    // if ((token = strtok(NULL, delims)) == NULL) return -1;
    // if (strlen(token) > MAX_SYMBOL_SIZE) return -1;

    // // Will work as symbol->symbol_name is MAX_SYMBOL_SIZE + 1
    // strcpy(symbol->name, token);

    // return 0;a


    const char *token;
    if ((token = strtok(NULL, delims)) == NULL) return ASSEMBLER_MISSING_OPERAND;
    if (strlen(token) > MAX_SYMBOL_SIZE) return ASSEMBLER_NAME_TOO_LONG;
    
    struct symbol_struct *symbol = symbol_create(SYMBOL_LABEL, &symbol_table);
    if (symbol_set(symbol, program_context.code_queue.count, token)) return ASSEMBLER_MALLOC_ERROR;
    
    return ASSEMBLER_OK;
}

static enum assembler_status handle_shared() {

    // // ... CREATE NEW SHARED SYMBOL
    // struct symbol_struct *symbol = malloc_symbol_struct();
    // struct symbol_struct *prev = (struct symbol_struct *) stack_peek(&(symbol_table.shared_stack));
    // symbol->value = prev ? prev->value + 1 : 1;
    // symbol->type = SYMBOL_SHARED;
    // symbol_push(symbol, &symbol_table);
    
    // // ... CREATE DATA BLOCK
    // struct data_block *data_block = malloc_data_block();
    // data_block->value = 0;
    // data_block_push(data_block, &program_context);

    // const char *token;

    // // Var name
    // if ((token = strtok(NULL, delims)) == NULL) return -1;
    // if (strlen(token) > MAX_SYMBOL_SIZE) return -1;

    // // Will work as symbol->symbol_name is MAX_SYMBOL_SIZE + 1
    // strcpy(symbol->name, token);
    
    // // Init Value [Optional]
    // if ((token = strtok(NULL, delims)) == NULL) return 0;

    // // Set data block value
    // if (string_to_uint16(token, &(data_block->value)) < 0) return -1;

    // return 0;


    

    // shared_var
    const char *token;
    if ((token = strtok(NULL, delims)) == NULL) return ASSEMBLER_MISSING_OPERAND;
    if (strlen(token) > MAX_SYMBOL_SIZE) return ASSEMBLER_NAME_TOO_LONG;

    struct symbol_struct *prev = symbol_peek(SYMBOL_SHARED, &symbol_table);
    struct symbol_struct *symbol = symbol_create(SYMBOL_SHARED, &symbol_table);
    if (symbol_set(symbol, prev ? prev->value + 1 : 1, token)) return ASSEMBLER_MALLOC_ERROR;

    // immediate [Optional] -- Init value
    struct data_block *data_block = data_block_create(&program_context);
    uint16_t value = 0;

    if ((token = strtok(NULL, delims)) != NULL)
        if (string_to_uint16(token, &value) < 0) return ASSEMBLER_INVALID_UINT16;
    
    if (data_block_set(data_block, value) < 0) return ASSEMBLER_MALLOC_ERROR;

    return ASSEMBLER_OK;
}

static enum assembler_status handle_local() {

    // local_var
    const char *token;
    if ((token = strtok(NULL, delims)) == NULL) return ASSEMBLER_MISSING_OPERAND;
    if (strlen(token) > MAX_SYMBOL_SIZE) return ASSEMBLER_NAME_TOO_LONG;

    struct symbol_struct *prev = symbol_peek(SYMBOL_LOCAL, &symbol_table);
    struct symbol_struct *symbol = symbol_create(SYMBOL_LOCAL, &symbol_table);
    if (symbol_set(symbol, prev ? prev->value + 1 : 1, token)) return ASSEMBLER_MALLOC_ERROR;

    // immediate [Optional] -- Init value
    struct code_block *opcode_block = code_block_create(CODE_BLOCK_OPCODE, &program_context);
    enum opcode_type opcode_type = OPCODE_PUSH;
    uint8_t operand_count = 0;
    uint8_t auxiliary_bits = 0;

    if ((token = strtok(NULL, delims)) != NULL) {
        opcode_type = OPCODE_PUSH_I;
        operand_count = 1;

        uint16_t value = 0;
        if (string_to_uint16(token, &value) < 0) return ASSEMBLER_INVALID_UINT16;

        struct code_block *operand_block = code_block_create(CODE_BLOCK_OPERAND, &program_context);
        if (operand_set(operand_block, OPERAND_IMMEDIATE, value, NULL) < 0) return ASSEMBLER_MALLOC_ERROR;
    }
    
    if (opcode_set(opcode_block, opcode_type, operand_count, auxiliary_bits) < 0) return ASSEMBLER_MALLOC_ERROR;
        
    return ASSEMBLER_OK;

    //  // ... CREATE NEW LOCAL SYMBOL
    // struct symbol_struct *symbol = malloc_symbol_struct();
    // struct symbol_struct *prev = (struct symbol_struct *) stack_peek(&(symbol_table.local_stack));
    // symbol->value = prev ? prev->value + 1 : 1;
    // symbol->type = SYMBOL_LOCAL;
    // symbol_push(symbol, &symbol_table);
    
    // // ... CREATE CODE [OPCODE] BLOCK
    // struct code_block *opcode_block = malloc_code_block();
    // opcode_block->type = CODE_BLOCK_OPCODE;
    // opcode_block->data.opcode.type = OPCODE_PUSH;
    // opcode_block->data.opcode.operand_count = 0;
    // code_block_push(opcode_block, &program_context);

    // const char *token;

    // // Var name
    // if ((token = strtok(NULL, delims)) == NULL) return -1;
    // if (strlen(token) > MAX_SYMBOL_SIZE) return -1;

    // // Will work as symbol->symbol_name is MAX_SYMBOL_SIZE + 1
    // strcpy(symbol->name, token);
    
    // // Init Value [Optional]
    // if ((token = strtok(NULL, delims)) == NULL) return 0;

    // opcode_block->data.opcode.type = OPCODE_PUSH_I;
    // opcode_block->data.opcode.operand_count = 1;

    // // ... CREATE CODE [OPERAND] BLOCK
    // struct code_block *operand_block = malloc_code_block();
    // operand_block->type = CODE_BLOCK_OPERAND;
    // operand_block->data.operand.type = OPERAND_IMMEDIATE;
    // code_block_push(operand_block, &program_context);

    // // Set data block value
    // if (string_to_uint16(token, &(operand_block->data.operand.value)) < 0) return -1;

    // return 0;
}

static enum assembler_status handle_store() {

    struct code_block *opcode_block = code_block_create(CODE_BLOCK_OPCODE, &program_context);
    enum opcode_type opcode_type;
    uint8_t operand_count = 1;
    uint8_t auxiliary_bits = 0;

    // src_reg
    const char *token;
    if ((token = strtok(NULL, delims)) == NULL) return ASSEMBLER_MISSING_OPERAND;
    if ((auxiliary_bits = get_register(token)) == 0xFF) return ASSEMBLER_INVALID_REGISTER;

    // offset
    if ((token = strtok(NULL, delims)) == NULL) return ASSEMBLER_MISSING_OPERAND;
    
    struct code_block *operand_block = code_block_create(CODE_BLOCK_OPERAND, &program_context);
    enum operand_type operand_type;
    uint16_t value;
    const char *symbol_name;

    struct symbol_struct *symbol;
    if ((symbol = symbol_match(token, SYMBOL_LOCAL, &symbol_table)) != NULL) {
        opcode_type = OPCODE_STORE_R_S;
        value = symbol_table.local_stack.count - symbol->value;
        operand_type = OPERAND_LOCAL;
    } else if ((symbol = symbol_match(token, SYMBOL_SHARED, &symbol_table)) != NULL) {
        opcode_type = OPCODE_STORE_R_D;
        value = symbol->value;
        operand_type = OPERAND_SHARED;
    } else {
        return ASSEMBLER_NO_SYMBOL_FOUND;
    }
    
    symbol_name = symbol->name;

    if (opcode_set(opcode_block, opcode_type, operand_count, auxiliary_bits) < 0) return ASSEMBLER_MALLOC_ERROR;
    if (operand_set(operand_block, operand_type, value, symbol_name) < 0) return ASSEMBLER_MALLOC_ERROR;

    return ASSEMBLER_OK;
    // // ... CREATE CODE [OPCODE] BLOCK
    // struct code_block *opcode_block = malloc_code_block();
    // opcode_block->type = CODE_BLOCK_OPCODE;
    // opcode_block->data.opcode.operand_count = 1;
    // // opcode_block->data.opcode.type = UNKNOWN
    // code_block_push(opcode_block, &program_context);

    // const char *token;

    // // Register
    // if ((token = strtok(NULL, delims)) == NULL) return -1;

    // if (strcmp(token, "R0") == 0) opcode_block->data.opcode.additional_bits = 0x00; 
    // else if (strcmp(token, "R1") == 0) opcode_block->data.opcode.additional_bits = 0x01; 
    // else if (strcmp(token, "R2") == 0) opcode_block->data.opcode.additional_bits = 0x02; 
    // else return -1;

    // // Var name
    // if ((token = strtok(NULL, delims)) == NULL) return -1;
    
    // // ... CREATE CODE [OPERAND] BLOCK
    // struct code_block *operand_block = malloc_code_block();
    // operand_block->type = CODE_BLOCK_OPERAND;
    // // operand_block->data.operand.type = UNKNOWN;
    // code_block_push(operand_block, &program_context);

    // // Find matching symbol
    // struct symbol_struct *symbol;
    // if ((symbol = symbol_match(token, SYMBOL_LOCAL, &symbol_table)) == NULL) {
    //     if ((symbol = symbol_match(token, SYMBOL_SHARED, &symbol_table)) == NULL) {
    //         if ((symbol = symbol_match(token, SYMBOL_LABEL, &symbol_table)) == NULL) {
    //             fprintf(stderr, "'%s' Not found\n", token);
    //             return -1;
    //         }
    //     }      
    // }
    
    // if (symbol->type == SYMBOL_LOCAL) { 
    //     opcode_block->data.opcode.type = OPCODE_STORE_R_S;

    //     operand_block->data.operand.value = symbol_table.local_stack.count - symbol->value;
    //     operand_block->data.operand.type = OPERAND_LOCAL;

        
    // } else {
    //     opcode_block->data.opcode.type = OPCODE_STORE_R_D;

    //     operand_block->data.operand.value = symbol->value;
    //     operand_block->data.operand.type = OPERAND_SHARED;
    // }

    // return 0;
}

static enum assembler_status handle_load() {

    struct code_block *opcode_block = code_block_create(CODE_BLOCK_OPCODE, &program_context);
    enum opcode_type opcode_type;
    uint8_t operand_count = 1;
    uint8_t auxiliary_bits = 0;

    // offset
    const char *token;
    if ((token = strtok(NULL, delims)) == NULL) return ASSEMBLER_MISSING_OPERAND;
    
    struct code_block *operand_block = code_block_create(CODE_BLOCK_OPERAND, &program_context);
    enum operand_type operand_type;
    uint16_t value;
    const char *symbol_name;

    struct symbol_struct *symbol;
    if ((symbol = symbol_match(token, SYMBOL_LOCAL, &symbol_table)) != NULL) {
        opcode_type = OPCODE_LOAD_S_R;
        value = symbol_table.local_stack.count - symbol->value;
        operand_type = OPERAND_LOCAL;
    } else if ((symbol = symbol_match(token, SYMBOL_SHARED, &symbol_table)) != NULL) {
        opcode_type = OPCODE_LOAD_D_R;
        value = symbol->value;
        operand_type = OPERAND_SHARED;
    } else {
        return ASSEMBLER_NO_SYMBOL_FOUND;
    }
    
    symbol_name = symbol->name;

    // src_reg
    if ((token = strtok(NULL, delims)) == NULL) return ASSEMBLER_MISSING_OPERAND;
    if ((auxiliary_bits = get_register(token)) == 0xFF) return ASSEMBLER_INVALID_REGISTER;

    if (opcode_set(opcode_block, opcode_type, operand_count, auxiliary_bits) < 0) return ASSEMBLER_MALLOC_ERROR;
    if (operand_set(operand_block, operand_type, value, symbol_name) < 0) return ASSEMBLER_MALLOC_ERROR;

    return ASSEMBLER_OK;
    /*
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
    */
}

static enum assembler_status handle_immediate_to_register(enum opcode_type i_r_code) {

    struct code_block *opcode_block = code_block_create(CODE_BLOCK_OPCODE, &program_context);
    enum opcode_type opcode_type = i_r_code;
    uint8_t operand_count = 1;
    uint8_t auxiliary_bits = 0;

    struct code_block *operand_block = code_block_create(CODE_BLOCK_OPERAND, &program_context);
    enum operand_type operand_type = OPERAND_IMMEDIATE;
    uint16_t value;

    const char *token;
    if ((token = strtok(NULL, delims)) == NULL) return ASSEMBLER_MISSING_OPERAND;
    if (string_to_uint16(token, &value) < 0) return ASSEMBLER_INVALID_UINT16;
    
    if ((token = strtok(NULL, delims)) == NULL) return ASSEMBLER_MISSING_OPERAND;
    if ((auxiliary_bits = get_register(token)) == 0xFF) return ASSEMBLER_INVALID_REGISTER;

    if (opcode_set(opcode_block, opcode_type, operand_count, auxiliary_bits) < 0) return ASSEMBLER_MALLOC_ERROR;
    if (operand_set(operand_block, operand_type, value, NULL) < 0) return ASSEMBLER_MALLOC_ERROR;

    return ASSEMBLER_OK;
    /*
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
    */
}

static enum assembler_status handle_trap() {

    struct code_block *opcode_block = code_block_create(CODE_BLOCK_OPCODE, &program_context);
    enum opcode_type opcode_type = OPCODE_TRAP;
    uint8_t operand_count = 1;
    uint8_t auxiliary_bits = 0;

    struct code_block *operand_block = code_block_create(CODE_BLOCK_OPERAND, &program_context);
    enum operand_type operand_type = OPERAND_IMMEDIATE;
    uint16_t value;

    const char *token;
    if ((token = strtok(NULL, delims)) == NULL) return ASSEMBLER_MISSING_OPERAND;
    if ((value = get_vector_numer(token)) == 0xFFFF) return ASSEMBLER_INVALID_MACRO;

    if (opcode_set(opcode_block, opcode_type, operand_count, auxiliary_bits) < 0) return ASSEMBLER_MALLOC_ERROR;
    if (operand_set(operand_block, operand_type, value, NULL) < 0) return ASSEMBLER_MALLOC_ERROR;

    return ASSEMBLER_OK;

    /*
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
    */
}

static enum assembler_status handle_branch(enum opcode_type branch_code) {
    struct code_block *opcode_block = code_block_create(CODE_BLOCK_OPCODE, &program_context);
    enum opcode_type opcode_type = branch_code;
    uint8_t operand_count = 1;
    uint8_t auxiliary_bits = 0;

    struct code_block *operand_block = code_block_create(CODE_BLOCK_OPERAND, &program_context);
    enum operand_type operand_type;
    uint16_t value;
    const char *symbol_name;

    const char *token;
    if ((token = strtok(NULL, delims)) == NULL) return ASSEMBLER_MISSING_OPERAND;

    struct symbol_struct *symbol;
    if ((symbol = symbol_match(token, SYMBOL_LABEL, &symbol_table)) != NULL) {
        operand_type = OPERAND_LABEL;
        value = symbol->value;
        symbol_name = symbol->name;
    } else {
        return ASSEMBLER_NO_SYMBOL_FOUND;
    }

    if (opcode_set(opcode_block, opcode_type, operand_count, auxiliary_bits) < 0) return ASSEMBLER_MALLOC_ERROR;
    if (operand_set(operand_block, operand_type, value, symbol_name) < 0) return ASSEMBLER_MALLOC_ERROR;

    return ASSEMBLER_OK;

    /*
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
    */
}

static enum assembler_status load_new_block(char * line_buffer) {
    const char *token = strtok(line_buffer, delims);
    if (token == NULL) return ASSEMBLER_OK;
    if (token[0] == ';') return ASSEMBLER_OK;

    if (strcmp(token, "LOCAL") == 0) return handle_local();
    if (strcmp(token, "SHARED") == 0) return handle_shared();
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

    return ASSEMBLER_INVALID_INSTRUCTION;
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
            fprintf(stderr, ERROR_RED"Pass-2 error block %d: Program too large\n"RESET, (int) size);
            exit(EXIT_FAILURE);
        }

        if (code_block->type == CODE_BLOCK_OPCODE) {
            if (code_block->data.opcode.type == OPCODE_INVALID) {
                fprintf(stderr, ERROR_RED"Pass-2 error block %d: Could not resolve opcode type\n"RESET, (int) size);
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
                    fprintf(stderr, ERROR_RED"Pass-2 error block %d: Could not resolve label\n"RESET, (int) size);
                    exit(EXIT_FAILURE); // Add freeing
                }
                binary = symbol->value; 
                break;
            }
            default:
                fprintf(stderr, ERROR_RED"Pass-2 error block %d: Could not resolve operand type\n"RESET, (int) size);
                exit(EXIT_FAILURE); // Add freeing
                break;
            }
        } else {
            fprintf(stderr, ERROR_RED"Pass-2 error block %d: Could not resolve code block type\n"RESET, (int) size);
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
            fprintf(stderr, ERROR_RED"Pass-2 error block %d: Program too large\n"RESET, (int) size);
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

static int pass_one(const char *filename) {
    FILE *file_ptr;
    char line_buffer[LINE_BUFFER_SIZE];

    file_ptr = fopen(filename, "r");

    if (file_ptr == NULL) {
        fprintf(stderr, ERROR_RED"[%s] Error opening file\n"RESET, filename);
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

        enum assembler_status status;
        if ((status = load_new_block(line_buffer)) < 0) {
            fprintf(stderr, ERROR_RED"[%s] Pass-1 error line %d: '%s'\n", filename, line_number, old_buffer);
            fprintf(stderr, "'%s'\n"RESET, assembler_status_to_string(status));
            return -1;
        }
    }

    fclose(file_ptr);
    return 0;
}

int assemble_file(const char *filename, struct program_struct *program) {
    memset(program, 0, sizeof(struct program_struct));
    program_context_init(&program_context);
    symbol_table_init(&symbol_table);

    
    if (pass_one(filename) < 0) return -1;

    print_symbol_table(stdout, &symbol_table);
    print_program_context(stdout, &program_context);

    assemble_blocks(program);
    return 0;
}