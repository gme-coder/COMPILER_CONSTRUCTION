
#include <stdio.h>
#include <stdlib.h>
#include "semantic.h"
#include "parser.h"
#include "ir.h"

/*
 * Print an expression tree recursively.
 *
 * level controls indentation so that child expressions
 * appear underneath their parent expressions.
 */
void print_expr(Expr *expr, int level) {

    if (expr == NULL) {
        return;
    }

    /* Print indentation. */
    for (int i = 0; i < level; i++) {
        printf("  ");
    }

    switch (expr->type) {

        case EXPR_INTEGER:
            printf("Integer: %d\n", expr->as.integer_value);
            break;

        case EXPR_DECIMAL:
            printf("Decimal: %f\n", expr->as.decimal_value);
            break;

        case EXPR_IDENTIFIER:
            printf("Identifier: %s\n", expr->as.identifier);
            break;

        case EXPR_BINARY:

            printf("Operator: %s\n",
                   token_type_name(expr->as.binary.operator));

            /* Print the left and right operands. */
            print_expr(expr->as.binary.left, level + 1);
            print_expr(expr->as.binary.right, level + 1);

            break;
    }
}


/*
 * Print statements recursively.
 *
 * This function handles all statement types:
 * declarations, assignments, read, write,
 * if, while and blocks.
 */
void print_statements(Stmt *stmt, int level) {

    while (stmt != NULL) {

        /* Print indentation. */
        for (int i = 0; i < level; i++) {
            printf("  ");
        }

        switch (stmt->type) {

            /* VARIABLE DECLARATION */
            case STMT_DECLARATION:

                printf("Variable Declaration\n");

                for (int i = 0; i < level + 1; i++) {
                    printf("  ");
                }

                printf("Type: %s\n",
                       token_type_name(stmt->as.declaration.var_type));

                for (int i = 0; i < level + 1; i++) {
                    printf("  ");
                }

                printf("Name: %s\n",
                       stmt->as.declaration.name);

                if (stmt->as.declaration.initializer != NULL) {

                    for (int i = 0; i < level + 1; i++) {
                        printf("  ");
                    }

                    printf("Initializer:\n");

                    print_expr(
                        stmt->as.declaration.initializer,
                        level + 2
                    );
                }

                break;


            /* VARIABLE ASSIGNMENT */
            case STMT_ASSIGNMENT:

                printf("Assignment: %s\n",
                       stmt->as.assignment.name);

                print_expr(
                    stmt->as.assignment.value,
                    level + 1
                );

                break;


            /* READ STATEMENT */
            case STMT_READ:

                printf("Read: %s\n",
                       stmt->as.read_stmt.name);

                break;


            /* WRITE STATEMENT */
            case STMT_WRITE:

                printf("Write:\n");

                print_expr(
                    stmt->as.write_stmt.value,
                    level + 1
                );

                break;


            /* IF STATEMENT */
            case STMT_IF:

                printf("IF Statement\n");

                for (int i = 0; i < level + 1; i++) {
                    printf("  ");
                }

                printf("Condition:\n");

                print_expr(
                    stmt->as.if_stmt.condition,
                    level + 2
                );

                for (int i = 0; i < level + 1; i++) {
                    printf("  ");
                }

                printf("THEN:\n");

                print_statements(
                    stmt->as.if_stmt.then_branch,
                    level + 2
                );

                if (stmt->as.if_stmt.else_branch != NULL) {

                    for (int i = 0; i < level + 1; i++) {
                        printf("  ");
                    }

                    printf("ELSE:\n");

                    print_statements(
                        stmt->as.if_stmt.else_branch,
                        level + 2
                    );
                }

                break;


            /* WHILE STATEMENT */
            case STMT_WHILE:

                printf("WHILE Statement\n");

                for (int i = 0; i < level + 1; i++) {
                    printf("  ");
                }

                printf("Condition:\n");

                print_expr(
                    stmt->as.while_stmt.condition,
                    level + 2
                );

                for (int i = 0; i < level + 1; i++) {
                    printf("  ");
                }

                printf("BODY:\n");

                print_statements(
                    stmt->as.while_stmt.body,
                    level + 2
                );

                break;


            /* BLOCK STATEMENT */
            case STMT_BLOCK:

                printf("BLOCK\n");

                print_statements(
                    stmt->as.block.statements,
                    level + 1
                );

                break;
        }

        /* Move to the next statement. */
        stmt = stmt->next;
    }
}


/*
 * Main function.
 *
 * Reads the source file, initializes the parser,
 * builds the AST, prints it and frees allocated memory.
 */
int main(int argc, char *argv[]) {

    /* Check whether a source file was provided. */
    if (argc != 2) {

        printf("Usage: ./parser_test <source-file>\n");

        return 1;
    }

    /* Open the source file. */
    FILE *file = fopen(argv[1], "r");

    if (file == NULL) {

        perror("Could not open source file");

        return 1;
    }

    /* Find the size of the source file. */
    fseek(file, 0, SEEK_END);

    long size = ftell(file);

    if (size < 0) {

        fclose(file);

        return 1;
    }

    rewind(file);

    /* Allocate memory for the source code. */
    char *source = malloc((size_t)size + 1);

    if (source == NULL) {

        fclose(file);

        return 1;
    }

    /* Read the source code. */
    size_t bytes = fread(source, 1, (size_t)size, file);

    fclose(file);

    if (bytes != (size_t)size) {

        free(source);

        return 1;
    }

    /* Add the string terminator. */
    source[bytes] = '\0';


    /* INITIALIZE THE PARSER */

    Parser parser;

    parser_init(&parser, source);


    /* PARSE THE PROGRAM */

    Stmt *program = parser_parse_program(&parser);


    /* CHECK FOR PARSING ERRORS */

    if (parser.had_error) {

        printf("\nParsing failed!\n");

        free_stmt(program);
        free(source);

        return 1;
    }


    /* DISPLAY THE ABSTRACT SYNTAX TREE */

    printf("\nParsing successful!\n");

    printf("\n====================================\n");
    printf("       ABSTRACT SYNTAX TREE\n");
    printf("====================================\n\n");

    print_statements(program, 0);

    if (!semantic_analyze(program)) {

    free_stmt(program);
    free(source);

    return 1;
  }

if (!ir_generate(program, "output/program.asm")) {
    fprintf(stderr, "Code generation failed.\n");
    free_stmt(program);
    free(source);
    return 1;
}


    /* RELEASE ALLOCATED MEMORY */

    free_stmt(program);

    free(source);

    return 0;
}
