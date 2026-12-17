#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <limits.h>
#include <errno.h>

#include "optimizer.h"

#define MAX_CONSTANTS 256

typedef struct {
    char name[IR_OPERAND_SIZE];
    char value[IR_OPERAND_SIZE];
    int active;
} Constant;

static Constant constants[MAX_CONSTANTS];

/* Find a known constant for a variable or temporary. */
static int find_constant(const char *name)
{
    for (int i = 0; i < MAX_CONSTANTS; i++) {
        if (constants[i].active &&
            strcmp(constants[i].name, name) == 0) {
            return i;
        }
    }

    return -1;
}

/* Remove a variable's known constant value. */
static void invalidate_constant(const char *name)
{
    int index = find_constant(name);

    if (index >= 0) {
        constants[index].active = 0;
    }
}

/* Remember a variable's constant value. */
static void remember_constant(const char *name, const char *value)
{
    int index = find_constant(name);

    if (index < 0) {
        for (int i = 0; i < MAX_CONSTANTS; i++) {
            if (!constants[i].active) {
                index = i;
                break;
            }
        }
    }

    if (index < 0) {
        return;
    }

    snprintf(constants[index].name, IR_OPERAND_SIZE, "%s", name);
    snprintf(constants[index].value, IR_OPERAND_SIZE, "%s", value);
    constants[index].active = 1;
}

/* Resolve a name to its known constant, if one exists. */
static void resolve_operand(char *operand)
{
    int index = find_constant(operand);

    if (index >= 0) {
        snprintf(operand, IR_OPERAND_SIZE, "%s",
                 constants[index].value);
    }
}

/* Check whether a string is a numeric literal. */
static int parse_number(const char *text, double *value)
{
    char *end;
    errno = 0;

    double number = strtod(text, &end);

    if (text == end || *end != '\0' || errno == ERANGE) {
        return 0;
    }

    *value = number;
    return 1;
}

/* Check whether a numeric literal is an integer. */
static int is_integer_literal(const char *text)
{
    if (strchr(text, '.') || strchr(text, 'e') || strchr(text, 'E')) {
        return 0;
    }

    if (text[0] == '\0') {
        return 0;
    }

    char *end;
    errno = 0;
    strtoll(text, &end, 10);

    return end != text && *end == '\0' && errno != ERANGE;
}

/*
 * Calculate a constant binary expression.
 * Returns 1 if folding was successful.
 */
static int fold_expression(
    TokenType operator,
    const char *left,
    const char *right,
    char *result
) {
    double a, b;

    if (!parse_number(left, &a) || !parse_number(right, &b)) {
        return 0;
    }

    /* Comparisons produce 0 (false) or 1 (true). */
    switch (operator) {
        case TOKEN_EQUAL:
            snprintf(result, IR_OPERAND_SIZE, "%d", a == b);
            return 1;

        case TOKEN_NOT_EQUAL:
            snprintf(result, IR_OPERAND_SIZE, "%d", a != b);
            return 1;

        case TOKEN_LESS:
            snprintf(result, IR_OPERAND_SIZE, "%d", a < b);
            return 1;

        case TOKEN_LESS_EQUAL:
            snprintf(result, IR_OPERAND_SIZE, "%d", a <= b);
            return 1;

        case TOKEN_GREATER:
            snprintf(result, IR_OPERAND_SIZE, "%d", a > b);
            return 1;

        case TOKEN_GREATER_EQUAL:
            snprintf(result, IR_OPERAND_SIZE, "%d", a >= b);
            return 1;

        default:
            break;
    }

    /* Avoid changing integer division into floating-point division. */
    if (operator == TOKEN_DIVIDE && b == 0.0) {
        return 0;
    }

    if (is_integer_literal(left) && is_integer_literal(right)) {
        long long x = strtoll(left, NULL, 10);
        long long y = strtoll(right, NULL, 10);
        long double value;

        switch (operator) {
            case TOKEN_PLUS:
                value = (long double)x + y;
                break;

            case TOKEN_MINUS:
                value = (long double)x - y;
                break;

            case TOKEN_MULTIPLY:
                value = (long double)x * y;
                break;

            case TOKEN_DIVIDE:
                value = (long double)(x / y);
                break;

            default:
                return 0;
        }

        if (value < LLONG_MIN || value > LLONG_MAX) {
            return 0;
        }

        snprintf(result, IR_OPERAND_SIZE, "%lld", (long long)value);
        return 1;
    }

    double value;

    switch (operator) {
        case TOKEN_PLUS:
            value = a + b;
            break;

        case TOKEN_MINUS:
            value = a - b;
            break;

        case TOKEN_MULTIPLY:
            value = a * b;
            break;

        case TOKEN_DIVIDE:
            value = a / b;
            break;

        default:
            return 0;
    }

    if (!isfinite(value)) {
        return 0;
    }

    snprintf(result, IR_OPERAND_SIZE, "%.15g", value);

/* Preserve floating-point type even when the result is a whole number. */
if (!strchr(result, '.') &&
    !strchr(result, 'e') &&
    !strchr(result, 'E')) {

    strncat(result, ".0",
            IR_OPERAND_SIZE - strlen(result) - 1);
}

return 1;
}

static const char *operator_name(TokenType operator)
{
    switch (operator) {
        case TOKEN_PLUS:          return "+";
        case TOKEN_MINUS:         return "-";
        case TOKEN_MULTIPLY:      return "*";
        case TOKEN_DIVIDE:        return "/";
        case TOKEN_EQUAL:         return "==";
        case TOKEN_NOT_EQUAL:     return "!=";
        case TOKEN_LESS:          return "<";
        case TOKEN_LESS_EQUAL:    return "<=";
        case TOKEN_GREATER:       return ">";
        case TOKEN_GREATER_EQUAL: return ">=";
        default:                  return "?";
    }
}

/* Clear all known values when control flow changes. */
static void clear_constants(void)
{
    memset(constants, 0, sizeof(constants));
}

/* Optimize the IR instruction sequence. */
void optimize_ir(IRProgram *program)
{
    clear_constants();

    for (int i = 0; i < program->count; i++) {
        IRInstruction *instruction = &program->instructions[i];

        switch (instruction->opcode) {

            case IR_DECLARE:
                invalidate_constant(instruction->result);
                break;

            case IR_ASSIGN:
                resolve_operand(instruction->arg1);

                if (parse_number(instruction->arg1, &(double){0})) {
                    remember_constant(
                        instruction->result,
                        instruction->arg1
                    );
                } else {
                    invalidate_constant(instruction->result);
                }
                break;

            case IR_BINARY: {
                resolve_operand(instruction->arg1);
                resolve_operand(instruction->arg2);

                char folded[IR_OPERAND_SIZE];

                if (fold_expression(
                    instruction->operator,
                    instruction->arg1,
                    instruction->arg2,
                    folded
                )) {
                    instruction->opcode = IR_ASSIGN;

                    snprintf(instruction->arg1, IR_OPERAND_SIZE,
                             "%s", folded);

                    instruction->arg2[0] = '\0';

                    remember_constant(instruction->result, folded);
                } else {
                    invalidate_constant(instruction->result);
                }

                break;
            }

            case IR_WRITE:
                resolve_operand(instruction->arg1);
                break;

            case IR_READ:
                invalidate_constant(instruction->result);
                break;

            case IR_IF_FALSE:
                resolve_operand(instruction->arg1);
                clear_constants();
                break;

            case IR_GOTO:
            case IR_LABEL:
                clear_constants();
                break;
        }
    }
}

/* Print the IR in readable Three Address Code format. */
void ir_print(IRProgram *program, const char *heading)
{
    printf("\n====================================\n");
    printf("       %s\n", heading);
    printf("====================================\n");

    for (int i = 0; i < program->count; i++) {
        IRInstruction *instruction = &program->instructions[i];

        switch (instruction->opcode) {

            case IR_DECLARE:
                printf("DECLARE %s %s\n",
                       instruction->arg1,
                       instruction->result);
                break;

            case IR_ASSIGN:
                printf("%s = %s\n",
                       instruction->result,
                       instruction->arg1);
                break;

            case IR_BINARY:
                printf("%s = %s %s %s\n",
                       instruction->result,
                       instruction->arg1,
                       operator_name(instruction->operator),
                       instruction->arg2);
                break;

            case IR_READ:
                printf("READ %s\n", instruction->result);
                break;

            case IR_WRITE:
                printf("WRITE %s\n", instruction->arg1);
                break;

            case IR_LABEL:
                printf("%s:\n", instruction->result);
                break;

            case IR_GOTO:
                printf("GOTO %s\n", instruction->result);
                break;

            case IR_IF_FALSE:
                printf("IF_FALSE %s GOTO %s\n",
                       instruction->arg1,
                       instruction->result);
                break;
        }
    }

    printf("====================================\n");
}