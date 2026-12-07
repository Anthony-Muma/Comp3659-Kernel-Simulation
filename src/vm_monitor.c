#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vm_monitor.h"
#include "vm_memory.h"
#include "vm_cpu.h"

#include "config.h"
#include "isa.h"

// Last minute AI fix, issue with Major VM flickering

static struct vm_monitor_config config = {
    .start_code = 0,
    .end_code = 0,
    .start_data = 0,
    .end_data = 0,
    .limit = USABLE_MEMORY_CHUCKS,
    .base_stack = USABLE_MEMORY_CHUCKS,
    .show_code = true,
    .show_data = true,
    .show_unused = true,
    .show_stack = true,
    .show_other = false
};

void monitor_set_reference_points(
    uint16_t base_stack,
    uint16_t start_code,
    uint16_t end_code,
    uint16_t start_data,
    uint16_t end_data,
    uint16_t limit)
{
    config.base_stack   = base_stack;
    config.start_code   = start_code;
    config.end_code     = end_code;
    config.start_data   = start_data;
    config.end_data     = end_data;
    config.limit        = limit;
}

void monitor_set_view(
    bool show_code,
    bool show_data,
    bool show_unused,
    bool show_stack,
    bool show_other) 
{
    config.show_code    = show_code;
    config.show_data    = show_data;
    config.show_unused  = show_unused;
    config.show_stack   = show_stack;
    config.show_other   = show_other;
}

void monitor_set_config(struct vm_monitor_config *new_config) {
    config = *new_config;
}

void display_instruction(FILE *out, struct instruction_struct *instr) {
    fprintf(out, " > ");

    if (instr == NULL) {
        fprintf(out, " COULD NOT READ INSTRUCTION");
    } else {
        fprintf(out, "%-*s", 10, opcode_to_string((enum opcode_type) instr->opcode));

        if (instr->opcode == OPCODE_STORE_R_D || 
            instr->opcode == OPCODE_STORE_R_S
        ) {
            fprintf(out, "[ %s ] ", aux_reg_to_string(AUX_REGISTER_MAIN(instr->auxiliary)));
        }

        if (instr->opcode == OPCODE_ADD_R_R ||
            instr->opcode == OPCODE_SUB_R_R ||
            instr->opcode == OPCODE_SET_R_R ||
            instr->opcode == OPCODE_CMP_R_R
        ) {
            fprintf(out, "[ %s ] ", aux_reg_to_string(AUX_REGISTER_SECONDARY(instr->auxiliary)));
        }

        for (int i = 0; i < instr->operand_count; i++)
            fprintf(out, "0x%04X ", instr->operands[i]);
        
        if (instr->opcode == OPCODE_LOAD_D_R || 
            instr->opcode == OPCODE_LOAD_S_R ||
            instr->opcode == OPCODE_ADD_I_R ||
            instr->opcode == OPCODE_SUB_I_R ||
            instr->opcode == OPCODE_SET_I_R ||
            instr->opcode == OPCODE_CMP_I_R ||
            instr->opcode == OPCODE_ADD_R_R ||
            instr->opcode == OPCODE_SUB_R_R ||
            instr->opcode == OPCODE_SET_R_R ||
            instr->opcode == OPCODE_CMP_R_R
        ) {
            fprintf(out, "[ %s ] ", aux_reg_to_string(AUX_REGISTER_MAIN(instr->auxiliary)));
        }
    }
    fprintf(out, " > ");
}


/* ------------------------------------------------------------------------
 * Fast frame writer
 *
 * display_resources used to make several thousand small fprintf calls per
 * frame. Each one is slow (format parsing) and, on a terminal, can result in
 * many separate write() calls, which the terminal paints as it goes: that is
 * the flicker. Here the frame is formatted by hand into one buffer and sent
 * with a single fwrite. The bytes produced are identical to the old version.
 * ------------------------------------------------------------------------ */

static char   *fb       = NULL;   /* reused between frames, so no malloc per frame */
static size_t  fb_len   = 0;
static size_t  fb_cap   = 0;
static FILE   *fb_out   = NULL;

static void fb_flush(void) {
    if (fb_len > 0) {
        fwrite(fb, 1, fb_len, fb_out);
        fb_len = 0;
    }
}

static void fb_append(const char *s, size_t n) {
    if (fb_len + n > fb_cap) {
        size_t new_cap = fb_cap ? fb_cap : 8192;
        while (new_cap < fb_len + n) new_cap *= 2;

        char *p = realloc(fb, new_cap);
        if (p == NULL) {
            /* Out of memory: write what we have and the new piece directly. */
            fb_flush();
            fwrite(s, 1, n, fb_out);
            return;
        }
        fb = p;
        fb_cap = new_cap;
    }
    memcpy(fb + fb_len, s, n);
    fb_len += n;
}

#define FB_PUTS(s)  do { const char *s_ = (s); fb_append(s_, strlen(s_)); } while (0)

/* Same output as "%04X": uppercase hex, at least 4 digits. Returns length written. */
static size_t put_hex4(char *dst, unsigned int v) {
    static const char HEX[] = "0123456789ABCDEF";
    char tmp[2 * sizeof(unsigned int)];
    size_t n = 0;

    do {
        tmp[n++] = HEX[v & 0xF];
        v >>= 4;
    } while (v != 0);

    size_t len = n < 4 ? 4 : n;
    for (size_t k = 0; k < len - n; k++) *dst++ = '0';
    while (n > 0) *dst++ = tmp[--n];
    return len;
}

/* Same output as "0x%04X " */
static void fb_cell(unsigned int v) {
    char tmp[3 + 2 * sizeof(unsigned int)];
    tmp[0] = '0';
    tmp[1] = 'x';
    size_t n = put_hex4(tmp + 2, v);
    tmp[2 + n] = ' ';
    fb_append(tmp, n + 3);
}

/* Same output as "<label>0x%04X" */
static void fb_labelled_hex(const char *label, unsigned int v) {
    FB_PUTS(label);
    char tmp[2 + 2 * sizeof(unsigned int)];
    tmp[0] = '0';
    tmp[1] = 'x';
    size_t n = put_hex4(tmp + 2, v);
    fb_append(tmp, n + 2);
}


void display_resources(FILE *out, struct cpu_struct *cpu, struct memory_struct *memory) {

    bool enable_dots = true;
    bool enable_display = true;

    int newline_counter = 0;

    fb_out = out;
    fb_len = 0;

    for (uint16_t i = 0; i < USABLE_MEMORY_CHUCKS; i++) {
        // Code segment
        if (i >= config.start_code && i < config.end_code) {
            FB_PUTS(CODE_COLOUR);
            enable_display = config.show_code;

        // Data segment
        } else if (i >= config.start_data && i < config.end_data) {
            FB_PUTS(DATA_COLOUR);
            enable_display = config.show_data;

        // Stack segment
        } else if (cpu->sp <= i && i < config.base_stack) {
            FB_PUTS(STACK_COLOUR);
            enable_display = config.show_stack;

        // Remaining segment
        } else if (config.start_code > i || i >= config.limit) {
            FB_PUTS(OTHER_COLOUR);
            enable_display = config.show_other;

    
        } else {
            FB_PUTS(RESET);
            enable_display = config.show_unused;

        }

        if (enable_display) {
            newline_counter++;
            if (cpu->pc == i) FB_PUTS(PC_COLOUR);
            else if (cpu->sp == i) FB_PUTS(SP_COLOUR);
            fb_cell(memory->memory[i]);
            if (newline_counter == 19) {
                newline_counter = 0;
                fb_append("\n", 1);
            }
        } else if (enable_dots) {
            newline_counter++;
            FB_PUTS("[ 0x ] ");
            enable_dots = false;
        }

        enable_dots = (i == config.end_code - 1) || (i == config.end_data - 1) || (i == config.base_stack - 1) || (i == config.limit - 1);
    }

    FB_PUTS(RESET"\n");

    FB_PUTS(PC_COLOUR);
    fb_labelled_hex("pc=",  cpu->pc);
    FB_PUTS(", " SP_COLOUR);
    fb_labelled_hex("sp=",  cpu->sp);
    FB_PUTS(", " RESET);
    fb_labelled_hex(" st=", cpu->stat);
    fb_labelled_hex(", R0=", cpu->r[0]);
    fb_labelled_hex(", R1=", cpu->r[1]);
    fb_labelled_hex(", R2=", cpu->r[2]);
    fb_labelled_hex(", R3=", cpu->r[3]);
    FB_PUTS(" \n");

    fb_flush();   /* the whole frame goes out in one write */
}

// Code before AI fix

/*
#include <stdio.h>

#include "vm_monitor.h"
#include "vm_memory.h"
#include "vm_cpu.h"

#include "config.h"
#include "isa.h"


static struct vm_monitor_config config = {
    .start_code = 0,
    .end_code = 0,
    .start_data = 0,
    .end_data = 0,
    .limit = USABLE_MEMORY_CHUCKS,
    .base_stack = USABLE_MEMORY_CHUCKS,
    .show_code = true,
    .show_data = true,
    .show_unused = true,
    .show_stack = true,
    .show_other = false
};

void monitor_set_reference_points(
    uint16_t base_stack,
    uint16_t start_code,
    uint16_t end_code,
    uint16_t start_data,
    uint16_t end_data,
    uint16_t limit)
{
    config.base_stack   = base_stack;
    config.start_code   = start_code;
    config.end_code     = end_code;
    config.start_data   = start_data;
    config.end_data     = end_data;
    config.limit        = limit;
}

void monitor_set_view(
    bool show_code,
    bool show_data,
    bool show_unused,
    bool show_stack,
    bool show_other) 
{
    config.show_code    = show_code;
    config.show_data    = show_data;
    config.show_unused  = show_unused;
    config.show_stack   = show_stack;
    config.show_other   = show_other;
}

void monitor_set_config(struct vm_monitor_config *new_config) {
    config = *new_config;
}

void display_instruction(FILE *out, struct instruction_struct *instr) {
    fprintf(out, " > ");

    if (instr == NULL) {
        fprintf(out, " COULD NOT READ INSTRUCTION");
    } else {
        fprintf(out, "%-*s", 10, opcode_to_string((enum opcode_type) instr->opcode));

        if (instr->opcode == OPCODE_STORE_R_D || 
            instr->opcode == OPCODE_STORE_R_S
        ) {
            fprintf(out, "[ %s ] ", aux_reg_to_string(AUX_REGISTER_MAIN(instr->auxiliary)));
        }

        if (instr->opcode == OPCODE_ADD_R_R ||
            instr->opcode == OPCODE_SUB_R_R ||
            instr->opcode == OPCODE_SET_R_R ||
            instr->opcode == OPCODE_CMP_R_R
        ) {
            fprintf(out, "[ %s ] ", aux_reg_to_string(AUX_REGISTER_SECONDARY(instr->auxiliary)));
        }

        for (int i = 0; i < instr->operand_count; i++)
            fprintf(out, "0x%04X ", instr->operands[i]);
        
        if (instr->opcode == OPCODE_LOAD_D_R || 
            instr->opcode == OPCODE_LOAD_S_R ||
            instr->opcode == OPCODE_ADD_I_R ||
            instr->opcode == OPCODE_SUB_I_R ||
            instr->opcode == OPCODE_SET_I_R ||
            instr->opcode == OPCODE_CMP_I_R ||
            instr->opcode == OPCODE_ADD_R_R ||
            instr->opcode == OPCODE_SUB_R_R ||
            instr->opcode == OPCODE_SET_R_R ||
            instr->opcode == OPCODE_CMP_R_R
        ) {
            fprintf(out, "[ %s ] ", aux_reg_to_string(AUX_REGISTER_MAIN(instr->auxiliary)));
        }
    }
    fprintf(out, " > ");
}


void display_resources(FILE *out, struct cpu_struct *cpu, struct memory_struct *memory) {

    bool enable_dots = true;
    bool enable_display = true;

    int newline_counter = 0;

    for (uint16_t i = 0; i < USABLE_MEMORY_CHUCKS; i++) {
        // Code segment
        if (i >= config.start_code && i < config.end_code) {
            fprintf(out, CODE_COLOUR);
            enable_display = config.show_code;

        // Data segment
        } else if (i >= config.start_data && i < config.end_data) {
            fprintf(out, DATA_COLOUR);
            enable_display = config.show_data;

        // Stack segment
        } else if (cpu->sp <= i && i < config.base_stack) {
            fprintf(out, STACK_COLOUR);
            enable_display = config.show_stack;

        // Remaining segment
        } else if (config.start_code > i || i >= config.limit) {
            fprintf(out, OTHER_COLOUR);
            enable_display = config.show_other;

    
        } else {
            fprintf(out, RESET);
            enable_display = config.show_unused;

        }

        if (enable_display) {
            newline_counter++;
            if (cpu->pc == i) fprintf(out, PC_COLOUR);
            else if (cpu->sp == i) fprintf(out, SP_COLOUR);
            fprintf(out, "0x%04X ", memory->memory[i]);
            if (newline_counter == 19) {
                newline_counter = 0;
                fprintf(out, "\n");
            }
        } else if (enable_dots) {
            newline_counter++;
            fprintf(out, "[ 0x ] ");
            enable_dots = false;
        }

        enable_dots = (i == config.end_code - 1) || (i == config.end_data - 1) || (i == config.base_stack - 1) || (i == config.limit - 1);
    }

    fprintf(out, RESET"\n");
    fprintf(out, PC_COLOUR"pc=0x%04X, " SP_COLOUR"sp=0x%04X, " RESET" st=0x%04X, R0=0x%04X, R1=0x%04X, R2=0x%04X, R3=0x%04X \n", 
        cpu->pc, cpu->sp, cpu->stat, cpu->r[0], cpu->r[1], cpu->r[2], cpu->r[3]);
}
*/