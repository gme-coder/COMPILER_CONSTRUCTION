
#include <stdio.h>
#include <string.h>

#include "semantic.h"


/* =========================================
   SYMBOL TABLE FUNCTIONS
   ========================================= */


/* Initialize an empty symbol table. */
void symbol_table_init(SymbolTable *table) {

    table->count = 0;
    table->current_scope = 0;
}


/*
 * Search for a variable.
 * Searches backwards so that the nearest declaration
 * takes precedence when variables are shadowed.
 *
 * Returns its index, or -1 if not found.
 */
int symbol_table_lookup(SymbolTable *table, const char *name) {

    for (int i = table->count - 1; i >= 0; i--) {

        if (strcmp(table->symbols[i].name, name) == 0) {
            return i;
        }
    }

    return -1;
}


/* Add a variable to the symbol table. */
int symbol_table_add(
    SymbolTable *table,
    const char *name,
    TokenType type
) {

    /* Check for duplicate declarations in the same scope. */
    for (int i = table->count - 1; i >= 0; i--) {

        if (table->symbols[i].scope_depth < table->current_scope) {
            break;
        }

        if (strcmp(table->symbols[i].name, name) == 0) {

            printf("Semantic Error: Variable '%s' already declared.\n",
                   name);

            return 0;
        }
    }

    if (table->count >= MAX_SYMBOLS) {

        printf("Semantic Error: Symbol table is full.\n");

        return 0;
    }

    Symbol *symbol = &table->symbols[table->count];

    snprintf(symbol->name, sizeof(symbol->name), "%s", name);

    symbol->type = type;
    symbol->scope_depth = table->current_scope;

    table->count++;

    return 1;
}


/* =========================================
   SEMANTIC ANALYZER
   ========================================= */


typedef struct {
    SymbolTable table;
    int error_count;
} SemanticContext;


/* Report a semantic error. */
static void report_error(SemanticContext *context, const char *message) {

    printf("Semantic Error: %s\n", message);

    context->error_count++;
}


/* Check whether a type is numeric. */
static int is_numeric_type(TokenType type) {

    return type == TOKEN_INT || type == TOKEN_FLOAT;
}


/*
 * Check whether a value can be assigned to a variable.
 *
 * Integer values can be assigned to float variables.
 * Float values cannot be assigned to integer variables.
 */
static int is_compatible(TokenType destination, TokenType source) {

    if (destination == TOKEN_FLOAT && source == TOKEN_INT) {
        return 1;
    }

    return destination == source;
}


/* =========================================
   EXPRESSION ANALYSIS
   ========================================= */


/*
 * Analyze an expression and return its data type.
 *
 * Returns TOKEN_INT or TOKEN_FLOAT.
 * Returns TOKEN_ERROR when an error occurs.
 */
static TokenType analyze_expression(
    SemanticContext *context,
    Expr *expr
) {

    if (expr == NULL) {
        return TOKEN_ERROR;
    }

    switch (expr->type) {

        case EXPR_INTEGER:

            return TOKEN_INT;


        case EXPR_DECIMAL:

            return TOKEN_FLOAT;


        case EXPR_IDENTIFIER: {

            int index = symbol_table_lookup(
                &context->table,
                expr->as.identifier
            );

            if (index == -1) {

                printf(
                    "Semantic Error: Variable '%s' has not been declared.\n",
                    expr->as.identifier
                );

                context->error_count++;

                return TOKEN_ERROR;
            }

            return context->table.symbols[index].type;
        }


        case EXPR_BINARY: {

            TokenType left_type = analyze_expression(
                context,
                expr->as.binary.left
            );

            TokenType right_type = analyze_expression(
                context,
                expr->as.binary.right
            );

            /* Stop further type checking if an operand is invalid. */
            if (left_type == TOKEN_ERROR ||
                right_type == TOKEN_ERROR) {

                return TOKEN_ERROR;
            }

            /* Both operands must be numeric. */
            if (!is_numeric_type(left_type) ||
                !is_numeric_type(right_type)) {

                report_error(
                    context,
                    "Invalid data types in binary expression."
                );

                return TOKEN_ERROR;
            }

            TokenType op = expr->as.binary.operator;

            /* Comparison operators produce an integer result. */
            if (
                op == TOKEN_EQUAL ||
                op == TOKEN_NOT_EQUAL ||
                op == TOKEN_LESS ||
                op == TOKEN_LESS_EQUAL ||
                op == TOKEN_GREATER ||
                op == TOKEN_GREATER_EQUAL
            ) {

                return TOKEN_INT;
            }

            /* Arithmetic result is float if either operand is float. */
            if (left_type == TOKEN_FLOAT ||
                right_type == TOKEN_FLOAT) {

                return TOKEN_FLOAT;
            }

            return TOKEN_INT;
        }
    }

    return TOKEN_ERROR;
}


/* =========================================
   STATEMENT ANALYSIS
   ========================================= */


/* Analyze a list of statements. */
static void analyze_statements(
    SemanticContext *context,
    Stmt *stmt
);


/* Analyze one statement. */
static void analyze_statement(
    SemanticContext *context,
    Stmt *stmt
) {

    if (stmt == NULL) {
        return;
    }

    switch (stmt->type) {

        /* VARIABLE DECLARATION */
        case STMT_DECLARATION: {

            TokenType declared_type =
                stmt->as.declaration.var_type;

            /* Add the variable to the symbol table. */
            int added = symbol_table_add(
                &context->table,
                stmt->as.declaration.name,
                declared_type
            );

            if (!added) {
          context->error_count++;
               }

            /* Check its initializer, if present. */
            if (stmt->as.declaration.initializer != NULL) {

                TokenType value_type = analyze_expression(
                    context,
                    stmt->as.declaration.initializer
                );

                if (
                    added &&
                    value_type != TOKEN_ERROR &&
                    !is_compatible(declared_type, value_type)
                ) {

                    printf(
                        "Semantic Error: Incompatible initializer for '%s'.\n",
                        stmt->as.declaration.name
                    );

                    context->error_count++;
                }
            }

            break;
        }


        /* VARIABLE ASSIGNMENT */
        case STMT_ASSIGNMENT: {

            int index = symbol_table_lookup(
                &context->table,
                stmt->as.assignment.name
            );

            TokenType value_type = analyze_expression(
                context,
                stmt->as.assignment.value
            );

            if (index == -1) {

                printf(
                    "Semantic Error: Variable '%s' has not been declared.\n",
                    stmt->as.assignment.name
                );

                context->error_count++;

            } else if (
                value_type != TOKEN_ERROR &&
                !is_compatible(
                    context->table.symbols[index].type,
                    value_type
                )
            ) {

                printf(
                    "Semantic Error: Incompatible assignment to '%s'.\n",
                    stmt->as.assignment.name
                );

                context->error_count++;
            }

            break;
        }


        /* READ STATEMENT */
        case STMT_READ: {

            if (
                symbol_table_lookup(
                    &context->table,
                    stmt->as.read_stmt.name
                ) == -1
            ) {

                printf(
                    "Semantic Error: Cannot read undeclared variable '%s'.\n",
                    stmt->as.read_stmt.name
                );

                context->error_count++;
            }

            break;
        }


        /* WRITE STATEMENT */
        case STMT_WRITE: {

            analyze_expression(
                context,
                stmt->as.write_stmt.value
            );

            break;
        }


        /* IF STATEMENT */
        case STMT_IF: {

            TokenType condition_type = analyze_expression(
                context,
                stmt->as.if_stmt.condition
            );

            if (
                condition_type != TOKEN_ERROR &&
                !is_numeric_type(condition_type)
            ) {

                report_error(
                    context,
                    "Invalid IF condition."
                );
            }

            analyze_statement(
                context,
                stmt->as.if_stmt.then_branch
            );

            analyze_statement(
                context,
                stmt->as.if_stmt.else_branch
            );

            break;
        }


        /* WHILE STATEMENT */
        case STMT_WHILE: {

            TokenType condition_type = analyze_expression(
                context,
                stmt->as.while_stmt.condition
            );

            if (
                condition_type != TOKEN_ERROR &&
                !is_numeric_type(condition_type)
            ) {

                report_error(
                    context,
                    "Invalid WHILE condition."
                );
            }

            analyze_statement(
                context,
                stmt->as.while_stmt.body
            );

            break;
        }


        /* BLOCK STATEMENT */
        case STMT_BLOCK: {

            /*
             * Remember how many variables existed before
             * entering this block.
             */
            int previous_count = context->table.count;

            context->table.current_scope++;

            /* Analyze statements inside the block. */
            analyze_statements(
                context,
                stmt->as.block.statements
            );

            /*
             * Remove variables declared inside this block.
             */
            context->table.count = previous_count;

            context->table.current_scope--;

            break;
        }
    }
}


/* Analyze a linked list of statements. */
static void analyze_statements(
    SemanticContext *context,
    Stmt *stmt
) {

    while (stmt != NULL) {

        analyze_statement(context, stmt);

        stmt = stmt->next;
    }
}


/* =========================================
   PUBLIC SEMANTIC ANALYSIS FUNCTION
   ========================================= */


/* Analyze the complete program. */
int semantic_analyze(Stmt *program) {

    SemanticContext context;

    symbol_table_init(&context.table);

    context.error_count = 0;

    printf("\n====================================\n");
    printf("        SEMANTIC ANALYSIS\n");
    printf("====================================\n\n");

    analyze_statements(&context, program);

    if (context.error_count > 0) {

        printf("\nSemantic analysis failed.\n");
        printf("Total semantic errors: %d\n",
               context.error_count);

        return 0;
    }

    printf("Semantic analysis successful!\n");

    return 1;
}
