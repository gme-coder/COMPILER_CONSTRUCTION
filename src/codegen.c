
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>

#include "codegen.h"

#define MAX_SYMBOLS 512

typedef enum {
    TYPE_UNKNOWN,
    TYPE_INT,
    TYPE_FLOAT
} ValueType;

typedef struct {
    char name[IR_OPERAND_SIZE];
    ValueType type;
} Storage;

static Storage storage[MAX_SYMBOLS];
static int storage_count;

/* Check whether text represents a numeric literal. */
static int is_number(const char *text)
{
    if (!text || !*text)
        return 0;

    char *end;
    errno = 0;
    strtod(text, &end);

    return end != text && *end == '\0' && errno != ERANGE;
}

/* Determine whether a numeric literal is floating point. */
static int is_float_literal(const char *text)
{
    return is_number(text) &&
           (strchr(text, '.') || strchr(text, 'e') ||
            strchr(text, 'E'));
}

/* Find a symbol in the storage table. */
static int find_symbol(const char *name)
{
    for (int i = 0; i < storage_count; i++) {
        if (strcmp(storage[i].name, name) == 0)
            return i;
    }

    return -1;
}

/* Add a symbol if it does not already exist. */
static int add_symbol(const char *name)
{
    if (!name || !*name || is_number(name))
        return 1;

    if (find_symbol(name) >= 0)
        return 1;

    if (storage_count >= MAX_SYMBOLS) {
        fprintf(stderr, "Code generation error: Too many symbols.\n");
        return 0;
    }

    snprintf(storage[storage_count].name,
             IR_OPERAND_SIZE, "%s", name);

    storage[storage_count].type = TYPE_UNKNOWN;
    storage_count++;

    return 1;
}

/* Get the type of an operand. */
static ValueType operand_type(const char *operand)
{
    if (is_float_literal(operand))
        return TYPE_FLOAT;

    if (is_number(operand))
        return TYPE_INT;

    int index = find_symbol(operand);

    if (index >= 0)
        return storage[index].type;

    return TYPE_UNKNOWN;
}

/* Set the type of a symbol without overwriting a declared type. */
static void set_inferred_type(const char *name, ValueType type)
{
    int index = find_symbol(name);

    if (index >= 0 && storage[index].type == TYPE_UNKNOWN)
        storage[index].type = type;
}

/* Give internal storage labels a safe prefix. */
static void storage_label(
    const char *name,
    char *buffer,
    size_t size
) {
    if (size == 0) {
        return;
    }

    const char prefix[] = "slot_";
    size_t prefix_length = sizeof(prefix) - 1;

    size_t copied = size - 1;

    if (copied > prefix_length) {
        copied = prefix_length;
    }

    memcpy(buffer, prefix, copied);

    size_t remaining = size - copied - 1;
    size_t name_length = 0;

    while (name_length < remaining && name[name_length] != '\0') {
        name_length++;
    }

    memcpy(buffer + copied, name, name_length);
    buffer[copied + name_length] = '\0';
}

/* Collect all variables and temporaries. */
static int collect_symbols(IRProgram *program)
{
    storage_count = 0;

    /* First pass: collect every referenced symbol. */
    for (int i = 0; i < program->count; i++) {
        IRInstruction *ins = &program->instructions[i];

        switch (ins->opcode) {
            case IR_DECLARE:
                if (!add_symbol(ins->result))
                    return 0;
                break;

            case IR_ASSIGN:
                if (!add_symbol(ins->result) ||
                    !add_symbol(ins->arg1))
                    return 0;
                break;

            case IR_BINARY:
                if (!add_symbol(ins->result) ||
                    !add_symbol(ins->arg1) ||
                    !add_symbol(ins->arg2))
                    return 0;
                break;

            case IR_READ:
                if (!add_symbol(ins->result))
                    return 0;
                break;

            case IR_WRITE:
                if (!add_symbol(ins->arg1))
                    return 0;
                break;

            case IR_IF_FALSE:
                if (!add_symbol(ins->arg1))
                    return 0;
                break;

            case IR_LABEL:
            case IR_GOTO:
                break;
        }
    }

    /* Second pass: recover declared variable types. */
    for (int i = 0; i < program->count; i++) {
        IRInstruction *ins = &program->instructions[i];

        if (ins->opcode == IR_DECLARE) {
            int index = find_symbol(ins->result);

            if (index < 0)
                return 0;

            if (strcmp(ins->arg1, "int") == 0)
                storage[index].type = TYPE_INT;
            else if (strcmp(ins->arg1, "float") == 0)
                storage[index].type = TYPE_FLOAT;
            else {
                fprintf(stderr, "Unknown variable type: %s\n",
                        ins->arg1);
                return 0;
            }
        }
    }

    /*
     * Third pass: infer temporary types from their expressions.
     * Comparisons always produce integer values.
     */
    for (int i = 0; i < program->count; i++) {
        IRInstruction *ins = &program->instructions[i];

        if (ins->opcode == IR_BINARY) {
            ValueType left = operand_type(ins->arg1);
            ValueType right = operand_type(ins->arg2);

            ValueType result;

            switch (ins->operator) {
                case TOKEN_EQUAL:
                case TOKEN_NOT_EQUAL:
                case TOKEN_LESS:
                case TOKEN_LESS_EQUAL:
                case TOKEN_GREATER:
                case TOKEN_GREATER_EQUAL:
                    result = TYPE_INT;
                    break;

                default:
                    result = (left == TYPE_FLOAT ||
                              right == TYPE_FLOAT)
                             ? TYPE_FLOAT : TYPE_INT;
                    break;
            }

            set_inferred_type(ins->result, result);
        }

        if (ins->opcode == IR_ASSIGN) {
            int index = find_symbol(ins->result);

            if (index >= 0 &&
                storage[index].type == TYPE_UNKNOWN) {
                set_inferred_type(ins->result,
                                  operand_type(ins->arg1));
            }
        }
    }

    /* Reject unresolved symbols. */
    for (int i = 0; i < storage_count; i++) {
        if (storage[i].type == TYPE_UNKNOWN) {
            fprintf(stderr,
                    "Code generation error: Cannot determine type of '%s'.\n",
                    storage[i].name);
            return 0;
        }
    }

    return 1;
}

/* Load an integer into RAX. */
static void load_integer(FILE *out, const char *operand)
{
    if (is_number(operand)) {
        fprintf(out, "    mov rax, %s\n", operand);
    } else {
        char label[IR_OPERAND_SIZE + 16];

        storage_label(operand, label, sizeof(label));

        int index = find_symbol(operand);

        if (index >= 0 && storage[index].type == TYPE_FLOAT) {
            fprintf(out, "    movsd xmm0, [rel %s]\n", label);
            fprintf(out, "    cvttsd2si rax, xmm0\n");
        } else {
            fprintf(out, "    mov rax, [rel %s]\n", label);
        }
    }
}

/* Load any numeric operand as a double into XMM0. */
static void load_double(FILE *out, const char *operand, const char *reg)
{
    if (is_number(operand)) {
        if (is_float_literal(operand)) {
            double value = strtod(operand, NULL);
            uint64_t bits;

            memcpy(&bits, &value, sizeof(bits));

            fprintf(out, "    mov rax, 0x%016llx\n",
                    (unsigned long long)bits);
            fprintf(out, "    movq %s, rax\n", reg);
        } else {
            fprintf(out, "    mov rax, %s\n", operand);
            fprintf(out, "    cvtsi2sd %s, rax\n", reg);
        }

        return;
    }

    char label[IR_OPERAND_SIZE + 16];

    storage_label(operand, label, sizeof(label));

    int index = find_symbol(operand);

    if (index >= 0 && storage[index].type == TYPE_FLOAT) {
        fprintf(out, "    movsd %s, [rel %s]\n", reg, label);
    } else {
        fprintf(out, "    mov rax, [rel %s]\n", label);
        fprintf(out, "    cvtsi2sd %s, rax\n", reg);
    }
}

/* Store RAX into an integer destination. */
static void store_integer(FILE *out, const char *destination)
{
    char label[IR_OPERAND_SIZE + 16];

    storage_label(destination, label, sizeof(label));

    fprintf(out, "    mov [rel %s], rax\n", label);
}

/* Store XMM0 into a floating-point destination. */
static void store_double(FILE *out, const char *destination)
{
    char label[IR_OPERAND_SIZE + 16];

    storage_label(destination, label, sizeof(label));

    fprintf(out, "    movsd [rel %s], xmm0\n", label);
}

/* Assign one value to another, including type conversion. */
static void generate_assignment(
    FILE *out,
    const char *destination,
    const char *source
) {
    int index = find_symbol(destination);

    if (index < 0)
        return;

    ValueType target = storage[index].type;
    ValueType source_type = operand_type(source);

    if (target == TYPE_FLOAT) {
        load_double(out, source, "xmm0");
        store_double(out, destination);
    } else if (target == TYPE_INT) {
        if (source_type == TYPE_FLOAT) {
            load_double(out, source, "xmm0");
            fprintf(out, "    cvttsd2si rax, xmm0\n");
        } else {
            load_integer(out, source);
        }

        store_integer(out, destination);
    }
}

/* Generate an integer binary operation. */
static void generate_integer_binary(
    FILE *out,
    IRInstruction *ins
) {
    load_integer(out, ins->arg1);
    fprintf(out, "    push rax\n");

    load_integer(out, ins->arg2);
    fprintf(out, "    mov rbx, rax\n");

    fprintf(out, "    pop rax\n");

    switch (ins->operator) {
        case TOKEN_PLUS:
            fprintf(out, "    add rax, rbx\n");
            break;

        case TOKEN_MINUS:
            fprintf(out, "    sub rax, rbx\n");
            break;

        case TOKEN_MULTIPLY:
            fprintf(out, "    imul rax, rbx\n");
            break;

        case TOKEN_DIVIDE:
            fprintf(out, "    cqo\n");
            fprintf(out, "    idiv rbx\n");
            break;

        case TOKEN_EQUAL:
        case TOKEN_NOT_EQUAL:
        case TOKEN_LESS:
        case TOKEN_LESS_EQUAL:
        case TOKEN_GREATER:
        case TOKEN_GREATER_EQUAL:
            fprintf(out, "    cmp rax, rbx\n");

            switch (ins->operator) {
                case TOKEN_EQUAL:         fprintf(out, "    sete al\n"); break;
                case TOKEN_NOT_EQUAL:     fprintf(out, "    setne al\n"); break;
                case TOKEN_LESS:          fprintf(out, "    setl al\n"); break;
                case TOKEN_LESS_EQUAL:    fprintf(out, "    setle al\n"); break;
                case TOKEN_GREATER:       fprintf(out, "    setg al\n"); break;
                case TOKEN_GREATER_EQUAL: fprintf(out, "    setge al\n"); break;
                default: break;
            }

            fprintf(out, "    movzx rax, al\n");
            break;

        default:
            fprintf(stderr, "Unsupported integer operator.\n");
            return;
    }

    store_integer(out, ins->result);
}

/* Generate a floating-point binary operation. */
static void generate_float_binary(
    FILE *out,
    IRInstruction *ins
) {
    load_double(out, ins->arg1, "xmm0");
    load_double(out, ins->arg2, "xmm1");

    switch (ins->operator) {
        case TOKEN_PLUS:
            fprintf(out, "    addsd xmm0, xmm1\n");
            store_double(out, ins->result);
            return;

        case TOKEN_MINUS:
            fprintf(out, "    subsd xmm0, xmm1\n");
            store_double(out, ins->result);
            return;

        case TOKEN_MULTIPLY:
            fprintf(out, "    mulsd xmm0, xmm1\n");
            store_double(out, ins->result);
            return;

        case TOKEN_DIVIDE:
            fprintf(out, "    divsd xmm0, xmm1\n");
            store_double(out, ins->result);
            return;

        case TOKEN_EQUAL:
        case TOKEN_NOT_EQUAL:
        case TOKEN_LESS:
        case TOKEN_LESS_EQUAL:
        case TOKEN_GREATER:
        case TOKEN_GREATER_EQUAL:
            fprintf(out, "    ucomisd xmm0, xmm1\n");

            switch (ins->operator) {
                case TOKEN_EQUAL:         fprintf(out, "    sete al\n"); break;
                case TOKEN_NOT_EQUAL:     fprintf(out, "    setne al\n"); break;
                case TOKEN_LESS:          fprintf(out, "    setb al\n"); break;
                case TOKEN_LESS_EQUAL:    fprintf(out, "    setbe al\n"); break;
                case TOKEN_GREATER:       fprintf(out, "    seta al\n"); break;
                case TOKEN_GREATER_EQUAL: fprintf(out, "    setae al\n"); break;
                default: break;
            }

            fprintf(out, "    movzx rax, al\n");
            store_integer(out, ins->result);
            return;

        default:
            fprintf(stderr, "Unsupported floating-point operator.\n");
            return;
    }
}

/* Generate arithmetic using the correct operand types. */
static void generate_binary(FILE *out, IRInstruction *ins)
{
    ValueType left = operand_type(ins->arg1);
    ValueType right = operand_type(ins->arg2);

    int comparison =
        ins->operator == TOKEN_EQUAL ||
        ins->operator == TOKEN_NOT_EQUAL ||
        ins->operator == TOKEN_LESS ||
        ins->operator == TOKEN_LESS_EQUAL ||
        ins->operator == TOKEN_GREATER ||
        ins->operator == TOKEN_GREATER_EQUAL;

    if (left == TYPE_FLOAT || right == TYPE_FLOAT) {
        generate_float_binary(out, ins);
    } else {
        generate_integer_binary(out, ins);
    }

    (void)comparison;
}

/* Generate a complete IR instruction. */
static int generate_instruction(FILE *out, IRInstruction *ins)
{
    char label[IR_OPERAND_SIZE + 16];

    switch (ins->opcode) {
        case IR_DECLARE:
            break;

        case IR_ASSIGN:
            generate_assignment(out, ins->result, ins->arg1);
            break;

        case IR_BINARY:
            generate_binary(out, ins);
            break;

        case IR_READ: {
            int index = find_symbol(ins->result);

            if (index < 0)
                return 0;

            storage_label(ins->result, label, sizeof(label));

            if (storage[index].type == TYPE_FLOAT) {
                fprintf(out, "    lea rdi, [rel fmt_float_input]\n");
            } else {
                fprintf(out, "    lea rdi, [rel fmt_int_input]\n");
            }

            fprintf(out, "    lea rsi, [rel %s]\n", label);
            fprintf(out, "    xor eax, eax\n");
            fprintf(out, "    call scanf\n");
            break;
        }

        case IR_WRITE: {
            ValueType type = operand_type(ins->arg1);

            if (type == TYPE_FLOAT) {
                load_double(out, ins->arg1, "xmm0");
                fprintf(out, "    lea rdi, [rel fmt_float_output]\n");
                fprintf(out, "    mov eax, 1\n");
                fprintf(out, "    call printf\n");
            } else {
                fprintf(out, "    lea rdi, [rel fmt_int_output]\n");

                if (is_number(ins->arg1)) {
                    fprintf(out, "    mov rsi, %s\n", ins->arg1);
                } else {
                    storage_label(ins->arg1, label, sizeof(label));
                    fprintf(out, "    mov rsi, [rel %s]\n", label);
                }

                fprintf(out, "    xor eax, eax\n");
                fprintf(out, "    call printf\n");
            }
            break;
        }

        case IR_LABEL:
            fprintf(out, "%s:\n", ins->result);
            break;

        case IR_GOTO:
            fprintf(out, "    jmp %s\n", ins->result);
            break;

        case IR_IF_FALSE:
            if (operand_type(ins->arg1) == TYPE_FLOAT) {
                load_double(out, ins->arg1, "xmm0");
                fprintf(out, "    xorpd xmm1, xmm1\n");
                fprintf(out, "    ucomisd xmm0, xmm1\n");
                fprintf(out, "    je %s\n", ins->result);
            } else {
                load_integer(out, ins->arg1);
                fprintf(out, "    cmp rax, 0\n");
                fprintf(out, "    je %s\n", ins->result);
            }
            break;
    }

    return !ferror(out);
}

/* Generate the complete NASM assembly file. */
int generate_assembly(IRProgram *program, const char *filename)
{
    if (!program || !filename)
        return 0;

    if (!collect_symbols(program))
        return 0;

    FILE *out = fopen(filename, "w");

    if (!out) {
        perror("Could not create assembly file");
        return 0;
    }

    fprintf(out,
        "default rel\n"
        "global main\n"
        "extern printf\n"
        "extern scanf\n\n"

        "section .data\n"
        "fmt_int_output db \"%%ld\", 10, 0\n"
        "fmt_int_input db \"%%ld\", 0\n"
        "fmt_float_output db \"%%g\", 10, 0\n"
        "fmt_float_input db \"%%lf\", 0\n\n"

        "section .bss\n"
    );

    for (int i = 0; i < storage_count; i++) {
        char label[IR_OPERAND_SIZE + 16];

        storage_label(storage[i].name, label, sizeof(label));

        fprintf(out, "%s resq 1\n", label);
    }

    fprintf(out,
        "\nsection .text\n"
        "main:\n"
        "    push rbp\n"
        "    mov rbp, rsp\n"
    );

    for (int i = 0; i < program->count; i++) {
        if (!generate_instruction(out, &program->instructions[i])) {
            fprintf(stderr,
                    "Code generation failed at IR instruction %d.\n",
                    i);
            fclose(out);
            return 0;
        }
    }

    fprintf(out,
        "\n    xor eax, eax\n"
        "    leave\n"
        "    ret\n"
    );

    int success = !ferror(out);

    fclose(out);

    if (!success) {
        fprintf(stderr, "Error writing assembly file.\n");
        return 0;
    }

    printf("\nAssembly generated successfully: %s\n", filename);

    return 1;
}
