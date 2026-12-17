#ifndef IR_H
#define IR_H

#include "ast.h"

#define IR_MAX_INSTRUCTIONS 2048
#define IR_OPERAND_SIZE 128

typedef enum {
    IR_DECLARE,
    IR_ASSIGN,
    IR_BINARY,
    IR_READ,
    IR_WRITE,
    IR_LABEL,
    IR_GOTO,
    IR_IF_FALSE
} IROpcode;

typedef struct {
    IROpcode opcode;

    char result[IR_OPERAND_SIZE];
    char arg1[IR_OPERAND_SIZE];
    char arg2[IR_OPERAND_SIZE];

    TokenType operator;
} IRInstruction;

typedef struct {
    IRInstruction instructions[IR_MAX_INSTRUCTIONS];
    int count;
} IRProgram;

int ir_generate(Stmt *program, const char *assembly_filename);

#endif