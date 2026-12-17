#include "codegen.h"
#include <stdio.h>
#include <string.h>

#include "ir.h"
#include "optimizer.h"

static IRProgram ir;
static int temp_count;
static int label_count;

static void emit(
    IROpcode opcode,
    const char *result,
    const char *arg1,
    const char *arg2,
    TokenType operator
) {
    if (ir.count >= IR_MAX_INSTRUCTIONS) {
        fprintf(stderr, "IR Error: Instruction limit exceeded.\n");
        return;
    }

    IRInstruction *instruction = &ir.instructions[ir.count++];

    instruction->opcode = opcode;
    instruction->operator = operator;

    snprintf(instruction->result, IR_OPERAND_SIZE, "%s",
             result ? result : "");

    snprintf(instruction->arg1, IR_OPERAND_SIZE, "%s",
             arg1 ? arg1 : "");

    snprintf(instruction->arg2, IR_OPERAND_SIZE, "%s",
             arg2 ? arg2 : "");
}

static void new_temp(char *buffer)
{
    snprintf(buffer, IR_OPERAND_SIZE, "__tmp_%d", ++temp_count);
}

static void new_label(char *buffer)
{
    snprintf(buffer, IR_OPERAND_SIZE, "L%d", ++label_count);
}

static void generate_expression(Expr *expr, char result[IR_OPERAND_SIZE])
{
    if (!expr) {
        snprintf(result, IR_OPERAND_SIZE, "0");
        return;
    }

    switch (expr->type) {
        case EXPR_INTEGER:
            snprintf(result, IR_OPERAND_SIZE, "%d",
                     expr->as.integer_value);
            break;

        case EXPR_DECIMAL:
    snprintf(result, IR_OPERAND_SIZE, "%.15g",
             expr->as.decimal_value);

    /* Ensure decimal literals remain distinguishable from integers. */
    if (!strchr(result, '.') &&
        !strchr(result, 'e') &&
        !strchr(result, 'E')) {

        strncat(result, ".0",
                IR_OPERAND_SIZE - strlen(result) - 1);
    }
    break;
    
        case EXPR_IDENTIFIER:
            snprintf(result, IR_OPERAND_SIZE, "%s",
                     expr->as.identifier);
            break;

        case EXPR_BINARY: {
            char left[IR_OPERAND_SIZE];
            char right[IR_OPERAND_SIZE];
            char temp[IR_OPERAND_SIZE];

            generate_expression(expr->as.binary.left, left);
            generate_expression(expr->as.binary.right, right);

            new_temp(temp);

            emit(
                IR_BINARY,
                temp,
                left,
                right,
                expr->as.binary.operator
            );

            snprintf(result, IR_OPERAND_SIZE, "%s", temp);
            break;
        }
    }
}

static void generate_statement(Stmt *stmt)
{
    while (stmt != NULL) {
        switch (stmt->type) {

            case STMT_DECLARATION: {
                const char *type =
                    stmt->as.declaration.var_type == TOKEN_INT
                    ? "int" : "float";

                emit(
                    IR_DECLARE,
                    stmt->as.declaration.name,
                    type,
                    NULL,
                    TOKEN_ERROR
                );

                if (stmt->as.declaration.initializer) {
                    char value[IR_OPERAND_SIZE];

                    generate_expression(
                        stmt->as.declaration.initializer,
                        value
                    );

                    emit(
                        IR_ASSIGN,
                        stmt->as.declaration.name,
                        value,
                        NULL,
                        TOKEN_ERROR
                    );
                }
                break;
            }

            case STMT_ASSIGNMENT: {
                char value[IR_OPERAND_SIZE];

                generate_expression(
                    stmt->as.assignment.value,
                    value
                );

                emit(
                    IR_ASSIGN,
                    stmt->as.assignment.name,
                    value,
                    NULL,
                    TOKEN_ERROR
                );
                break;
            }

            case STMT_READ:
                emit(
                    IR_READ,
                    stmt->as.read_stmt.name,
                    NULL,
                    NULL,
                    TOKEN_ERROR
                );
                break;

            case STMT_WRITE: {
                char value[IR_OPERAND_SIZE];

                generate_expression(
                    stmt->as.write_stmt.value,
                    value
                );

                emit(
                    IR_WRITE,
                    NULL,
                    value,
                    NULL,
                    TOKEN_ERROR
                );
                break;
            }

            case STMT_IF: {
                char condition[IR_OPERAND_SIZE];
                char false_label[IR_OPERAND_SIZE];
                char end_label[IR_OPERAND_SIZE];

                generate_expression(
                    stmt->as.if_stmt.condition,
                    condition
                );

                new_label(false_label);

                emit(IR_IF_FALSE, false_label, condition,
                     NULL, TOKEN_ERROR);

                generate_statement(stmt->as.if_stmt.then_branch);

                if (stmt->as.if_stmt.else_branch) {
                    new_label(end_label);

                    emit(IR_GOTO, end_label, NULL, NULL, TOKEN_ERROR);

                    emit(IR_LABEL, false_label, NULL, NULL, TOKEN_ERROR);

                    generate_statement(stmt->as.if_stmt.else_branch);

                    emit(IR_LABEL, end_label, NULL, NULL, TOKEN_ERROR);
                } else {
                    emit(IR_LABEL, false_label, NULL, NULL, TOKEN_ERROR);
                }
                break;
            }

            case STMT_WHILE: {
                char start_label[IR_OPERAND_SIZE];
                char end_label[IR_OPERAND_SIZE];
                char condition[IR_OPERAND_SIZE];

                new_label(start_label);
                new_label(end_label);

                emit(IR_LABEL, start_label, NULL, NULL, TOKEN_ERROR);

                generate_expression(
                    stmt->as.while_stmt.condition,
                    condition
                );

                emit(IR_IF_FALSE, end_label, condition,
                     NULL, TOKEN_ERROR);

                generate_statement(stmt->as.while_stmt.body);

                emit(IR_GOTO, start_label, NULL, NULL, TOKEN_ERROR);
                emit(IR_LABEL, end_label, NULL, NULL, TOKEN_ERROR);
                break;
            }

            case STMT_BLOCK:
                generate_statement(stmt->as.block.statements);
                break;
        }

        stmt = stmt->next;
    }
}

int ir_generate(Stmt *program, const char *assembly_filename)
{
    memset(&ir, 0, sizeof(ir));

    temp_count = 0;
    label_count = 0;

    generate_statement(program);

    ir_print(&ir, "THREE ADDRESS CODE - BEFORE OPTIMIZATION");

    optimize_ir(&ir);

    ir_print(&ir, "OPTIMIZED THREE ADDRESS CODE");

    if (!generate_assembly(&ir, assembly_filename)) {
        fprintf(stderr, "Assembly generation failed.\n");
        return 0;
    }

    return 1;
}