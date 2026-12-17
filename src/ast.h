
#ifndef AST_H
#define AST_H

#include "lexer.h"

/* ================= EXPRESSION NODES ================= */

typedef enum {
    EXPR_INTEGER,
    EXPR_DECIMAL,
    EXPR_IDENTIFIER,
    EXPR_BINARY
} ExprType;

typedef struct Expr {
    ExprType type;

    union {
        int integer_value;
        double decimal_value;
        char *identifier;

        struct {
            TokenType operator;
            struct Expr *left;
            struct Expr *right;
        } binary;
    } as;

} Expr;

/* ================= STATEMENT NODES ================= */

typedef enum {
    STMT_DECLARATION,
    STMT_ASSIGNMENT,
    STMT_READ,
    STMT_WRITE,
    STMT_IF,
    STMT_WHILE,
    STMT_BLOCK
} StmtType;

typedef struct Stmt {
    StmtType type;

    /* Data belonging to each statement type. */
    union {

        /* int age = 20; */
        struct {
            TokenType var_type;
            char *name;
            Expr *initializer;
        } declaration;

        /* age = age + 5; */
        struct {
            char *name;
            Expr *value;
        } assignment;

        /* read(age); */
        struct {
            char *name;
        } read_stmt;

        /* write(age); */
        struct {
            Expr *value;
        } write_stmt;

        /* if (condition) ... else ... */
        struct {
            Expr *condition;
            struct Stmt *then_branch;
            struct Stmt *else_branch;
        } if_stmt;

        /* while (condition) ... */
        struct {
            Expr *condition;
            struct Stmt *body;
        } while_stmt;

        /* { statements } */
        struct {
            struct Stmt *statements;
        } block;

    } as;

    /* Next statement in a sequence. */
    struct Stmt *next;

} Stmt;

void free_expr(Expr *expr);
void free_stmt(Stmt *stmt);

#endif
