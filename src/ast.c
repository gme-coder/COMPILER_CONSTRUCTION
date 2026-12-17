
#include <stdlib.h>
#include "ast.h"

/* Free an expression tree. */
void free_expr(Expr *expr) {

    if (expr == NULL) {
        return;
    }

    if (expr->type == EXPR_IDENTIFIER) {
        free(expr->as.identifier);
    }

    else if (expr->type == EXPR_BINARY) {
        free_expr(expr->as.binary.left);
        free_expr(expr->as.binary.right);
    }

    free(expr);
}

/* Free a linked list of statements and their contents. */
void free_stmt(Stmt *stmt) {

    while (stmt != NULL) {

        Stmt *next = stmt->next;

        switch (stmt->type) {

            case STMT_DECLARATION:
                free(stmt->as.declaration.name);
                free_expr(stmt->as.declaration.initializer);
                break;

            case STMT_ASSIGNMENT:
                free(stmt->as.assignment.name);
                free_expr(stmt->as.assignment.value);
                break;

            case STMT_READ:
                free(stmt->as.read_stmt.name);
                break;

            case STMT_WRITE:
                free_expr(stmt->as.write_stmt.value);
                break;

            case STMT_IF:
                free_expr(stmt->as.if_stmt.condition);
                free_stmt(stmt->as.if_stmt.then_branch);
                free_stmt(stmt->as.if_stmt.else_branch);
                break;

            case STMT_WHILE:
                free_expr(stmt->as.while_stmt.condition);
                free_stmt(stmt->as.while_stmt.body);
                break;

            case STMT_BLOCK:
                free_stmt(stmt->as.block.statements);
                break;
        }

        free(stmt);
        stmt = next;
    }
}
