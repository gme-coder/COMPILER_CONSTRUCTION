
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"

/* =====================================================
   1. BASIC PARSER FUNCTIONS
   ===================================================== */

/* Move to the next token. */
static void advance(Parser *parser) {
    parser->current = lexer_next_token(&parser->lexer);
}

/* Check the current token type. */
static int check(Parser *parser, TokenType type) {
    return parser->current.type == type;
}

/* Report syntax errors. */
static void syntax_error(Parser *parser, const char *message) {

    fprintf(stderr,
            "Syntax error at line %d, column %d: %s\n",
            parser->current.line,
            parser->current.column,
            message);

    parser->had_error = 1;
}

/* Initialize the parser. */
void parser_init(Parser *parser, const char *source) {

    lexer_init(&parser->lexer, source);
    parser->had_error = 0;

    advance(parser);
}

/* Check and consume an expected token. */
static int expect(Parser *parser, TokenType type,
                  const char *message) {

    if (!check(parser, type)) {
        syntax_error(parser, message);
        return 0;
    }

    advance(parser);
    return 1;
}

/* =====================================================
   2. AST NODE CREATION
   ===================================================== */

/* Create an integer expression. */
static Expr *create_integer(int value) {

    Expr *expr = malloc(sizeof(Expr));

    if (expr == NULL) return NULL;

    expr->type = EXPR_INTEGER;
    expr->as.integer_value = value;

    return expr;
}

/* Create a decimal expression. */
static Expr *create_decimal(double value) {

    Expr *expr = malloc(sizeof(Expr));

    if (expr == NULL) return NULL;

    expr->type = EXPR_DECIMAL;
    expr->as.decimal_value = value;

    return expr;
}

/* Create an identifier expression. */
static Expr *create_identifier(const char *name) {

    Expr *expr = malloc(sizeof(Expr));

    if (expr == NULL) return NULL;

    expr->as.identifier = malloc(strlen(name) + 1);

    if (expr->as.identifier == NULL) {
        free(expr);
        return NULL;
    }

    strcpy(expr->as.identifier, name);

    expr->type = EXPR_IDENTIFIER;

    return expr;
}

/* Create a binary expression. */
static Expr *create_binary(
    TokenType operator,
    Expr *left,
    Expr *right
) {

    Expr *expr = malloc(sizeof(Expr));

    if (expr == NULL) {
        free_expr(left);
        free_expr(right);
        return NULL;
    }

    expr->type = EXPR_BINARY;

    expr->as.binary.operator = operator;
    expr->as.binary.left = left;
    expr->as.binary.right = right;

    return expr;
}

/* Copy a string into dynamically allocated memory. */
static char *copy_string(const char *text) {

    char *copy = malloc(strlen(text) + 1);

    if (copy == NULL) return NULL;

    strcpy(copy, text);

    return copy;
}

/* Create a statement node. */
static Stmt *create_statement(StmtType type) {

    Stmt *stmt = calloc(1, sizeof(Stmt));

    if (stmt == NULL) return NULL;

    stmt->type = type;

    return stmt;
}

/* =====================================================
   3. EXPRESSION PARSING
   ===================================================== */

/*
   Forward declaration.

   These functions call each other according to
   our grammar rules.
*/
static Expr *parse_factor(Parser *parser);
static Expr *parse_term(Parser *parser);
static Expr *parse_additive(Parser *parser);

/*
   factor:
       integer
     | decimal
     | identifier
     | "(" expression ")"
*/
static Expr *parse_factor(Parser *parser) {

    /* Integer literal. */
    if (check(parser, TOKEN_INTEGER)) {

        int value = atoi(parser->current.lexeme);

        advance(parser);

        return create_integer(value);
    }

    /* Decimal literal. */
    if (check(parser, TOKEN_DECIMAL)) {

        double value = atof(parser->current.lexeme);

        advance(parser);

        return create_decimal(value);
    }

    /* Identifier. */
    if (check(parser, TOKEN_IDENTIFIER)) {

        Expr *expr = create_identifier(parser->current.lexeme);

        advance(parser);

        return expr;
    }

    /* Parenthesized expression. */
    if (check(parser, TOKEN_LEFT_PAREN)) {

        advance(parser);

        Expr *expr = parser_parse_expression(parser);

        if (expr == NULL) return NULL;

        if (!expect(parser, TOKEN_RIGHT_PAREN,
                    "Expected closing parenthesis ')'")) {

            free_expr(expr);
            return NULL;
        }

        return expr;
    }

    syntax_error(parser,
                 "Expected a number, identifier, or '('");

    return NULL;
}

/*
   term:
       factor { ("*" | "/") factor }

   Handles multiplication and division.
*/
static Expr *parse_term(Parser *parser) {

    Expr *left = parse_factor(parser);

    if (left == NULL) return NULL;

    while (check(parser, TOKEN_MULTIPLY) ||
           check(parser, TOKEN_DIVIDE)) {

        TokenType operator = parser->current.type;

        advance(parser);

        Expr *right = parse_factor(parser);

        if (right == NULL) {
            free_expr(left);
            return NULL;
        }

        left = create_binary(operator, left, right);

        if (left == NULL) return NULL;
    }

    return left;
}

/*
   additive_expression:
       term { ("+" | "-") term }

   Handles addition and subtraction.
*/
static Expr *parse_additive(Parser *parser) {

    Expr *left = parse_term(parser);

    if (left == NULL) return NULL;

    while (check(parser, TOKEN_PLUS) ||
           check(parser, TOKEN_MINUS)) {

        TokenType operator = parser->current.type;

        advance(parser);

        Expr *right = parse_term(parser);

        if (right == NULL) {
            free_expr(left);
            return NULL;
        }

        left = create_binary(operator, left, right);

        if (left == NULL) return NULL;
    }

    return left;
}

/*
   expression:
       additive_expression
       [ comparison_operator additive_expression ]

   Handles comparison operators.
*/
Expr *parser_parse_expression(Parser *parser) {

    Expr *left = parse_additive(parser);

    if (left == NULL) return NULL;

    TokenType op = parser->current.type;

    if (op == TOKEN_EQUAL ||
        op == TOKEN_NOT_EQUAL ||
        op == TOKEN_LESS ||
        op == TOKEN_LESS_EQUAL ||
        op == TOKEN_GREATER ||
        op == TOKEN_GREATER_EQUAL) {

        advance(parser);

        Expr *right = parse_additive(parser);

        if (right == NULL) {
            free_expr(left);
            return NULL;
        }

        left = create_binary(op, left, right);
    }

    return left;
}

/* =====================================================
   4. STATEMENT PARSING
   ===================================================== */

/* Forward declaration for recursive statement parsing. */
static Stmt *parse_statement(Parser *parser);
static Stmt *parse_block(Parser *parser);

/*
   declaration:
       type identifier "=" expression ";"

   Example:
       int age = 20;
*/
static Stmt *parse_declaration(Parser *parser) {

    TokenType variable_type = parser->current.type;

    advance(parser);

    if (!check(parser, TOKEN_IDENTIFIER)) {

        syntax_error(parser, "Expected variable name");

        return NULL;
    }

    char *name = copy_string(parser->current.lexeme);

    if (name == NULL) return NULL;

    advance(parser);

    if (!expect(parser, TOKEN_ASSIGN, "Expected '='")) {

        free(name);
        return NULL;
    }

    Expr *initializer = parser_parse_expression(parser);

    if (initializer == NULL) {
        free(name);
        return NULL;
    }

    if (!expect(parser, TOKEN_SEMICOLON, "Expected ';'")) {

        free(name);
        free_expr(initializer);

        return NULL;
    }

    Stmt *stmt = create_statement(STMT_DECLARATION);

    if (stmt == NULL) {

        free(name);
        free_expr(initializer);

        return NULL;
    }

    stmt->as.declaration.var_type = variable_type;
    stmt->as.declaration.name = name;
    stmt->as.declaration.initializer = initializer;

    return stmt;
}

/*
   assignment:
       identifier "=" expression ";"

   Example:
       age = age + 5;
*/
static Stmt *parse_assignment(Parser *parser) {

    char *name = copy_string(parser->current.lexeme);

    if (name == NULL) return NULL;

    advance(parser);

    if (!expect(parser, TOKEN_ASSIGN, "Expected '='")) {

        free(name);
        return NULL;
    }

    Expr *value = parser_parse_expression(parser);

    if (value == NULL) {
        free(name);
        return NULL;
    }

    if (!expect(parser, TOKEN_SEMICOLON, "Expected ';'")) {

        free(name);
        free_expr(value);

        return NULL;
    }

    Stmt *stmt = create_statement(STMT_ASSIGNMENT);

    if (stmt == NULL) {

        free(name);
        free_expr(value);

        return NULL;
    }

    stmt->as.assignment.name = name;
    stmt->as.assignment.value = value;

    return stmt;
}

/*
   read_statement:
       read "(" identifier ")" ";"

   Example:
       read(age);
*/
static Stmt *parse_read(Parser *parser) {

    advance(parser);

    if (!expect(parser, TOKEN_LEFT_PAREN,
                "Expected '(' after read")) {
        return NULL;
    }

    if (!check(parser, TOKEN_IDENTIFIER)) {

        syntax_error(parser, "Expected variable name inside read");

        return NULL;
    }

    char *name = copy_string(parser->current.lexeme);

    if (name == NULL) return NULL;

    advance(parser);

    if (!expect(parser, TOKEN_RIGHT_PAREN,
                "Expected ')' after variable name")) {

        free(name);
        return NULL;
    }

    if (!expect(parser, TOKEN_SEMICOLON, "Expected ';'")) {

        free(name);
        return NULL;
    }

    Stmt *stmt = create_statement(STMT_READ);

    if (stmt == NULL) {

        free(name);
        return NULL;
    }

    stmt->as.read_stmt.name = name;

    return stmt;
}

/*
   write_statement:
       write "(" expression ")" ";"

   Example:
       write(age + 5);
*/
static Stmt *parse_write(Parser *parser) {

    advance(parser);

    if (!expect(parser, TOKEN_LEFT_PAREN,
                "Expected '(' after write")) {
        return NULL;
    }

    Expr *value = parser_parse_expression(parser);

    if (value == NULL) return NULL;

    if (!expect(parser, TOKEN_RIGHT_PAREN,
                "Expected ')' after expression")) {

        free_expr(value);
        return NULL;
    }

    if (!expect(parser, TOKEN_SEMICOLON, "Expected ';'")) {

        free_expr(value);
        return NULL;
    }

    Stmt *stmt = create_statement(STMT_WRITE);

    if (stmt == NULL) {

        free_expr(value);
        return NULL;
    }

    stmt->as.write_stmt.value = value;

    return stmt;
}

/*
   block:
       "{" { statement } "}"
*/
static Stmt *parse_block(Parser *parser) {

    if (!expect(parser, TOKEN_LEFT_BRACE,
                "Expected '{'")) {
        return NULL;
    }

    Stmt *block = create_statement(STMT_BLOCK);

    if (block == NULL) return NULL;

    Stmt *head = NULL;
    Stmt *tail = NULL;

    while (!check(parser, TOKEN_RIGHT_BRACE) &&
           !check(parser, TOKEN_EOF) &&
           !parser->had_error) {

        Stmt *stmt = parse_statement(parser);

        if (stmt == NULL) {

            free_stmt(head);
            free(block);

            return NULL;
        }

        if (head == NULL) {
            head = stmt;
        } else {
            tail->next = stmt;
        }

        tail = stmt;
    }

    if (!expect(parser, TOKEN_RIGHT_BRACE,
                "Expected '}'")) {

        free_stmt(head);
        free(block);

        return NULL;
    }

    block->as.block.statements = head;

    return block;
}

/*
   if_statement:
       if "(" expression ")" statement
       [else statement]
*/
static Stmt *parse_if(Parser *parser) {

    advance(parser);

    if (!expect(parser, TOKEN_LEFT_PAREN,
                "Expected '(' after if")) {
        return NULL;
    }

    Expr *condition = parser_parse_expression(parser);

    if (condition == NULL) return NULL;

    if (!expect(parser, TOKEN_RIGHT_PAREN,
                "Expected ')' after condition")) {

        free_expr(condition);
        return NULL;
    }

    Stmt *then_branch = parse_statement(parser);

    if (then_branch == NULL) {

        free_expr(condition);
        return NULL;
    }

    Stmt *else_branch = NULL;

    if (check(parser, TOKEN_ELSE)) {

        advance(parser);

        else_branch = parse_statement(parser);

        if (else_branch == NULL) {

            free_expr(condition);
            free_stmt(then_branch);

            return NULL;
        }
    }

    Stmt *stmt = create_statement(STMT_IF);

    if (stmt == NULL) {

        free_expr(condition);
        free_stmt(then_branch);
        free_stmt(else_branch);

        return NULL;
    }

    stmt->as.if_stmt.condition = condition;
    stmt->as.if_stmt.then_branch = then_branch;
    stmt->as.if_stmt.else_branch = else_branch;

    return stmt;
}

/*
   while_statement:
       while "(" expression ")" statement
*/
static Stmt *parse_while(Parser *parser) {

    advance(parser);

    if (!expect(parser, TOKEN_LEFT_PAREN,
                "Expected '(' after while")) {
        return NULL;
    }

    Expr *condition = parser_parse_expression(parser);

    if (condition == NULL) return NULL;

    if (!expect(parser, TOKEN_RIGHT_PAREN,
                "Expected ')' after condition")) {

        free_expr(condition);
        return NULL;
    }

    Stmt *body = parse_statement(parser);

    if (body == NULL) {

        free_expr(condition);
        return NULL;
    }

    Stmt *stmt = create_statement(STMT_WHILE);

    if (stmt == NULL) {

        free_expr(condition);
        free_stmt(body);

        return NULL;
    }

    stmt->as.while_stmt.condition = condition;
    stmt->as.while_stmt.body = body;

    return stmt;
}

/* =====================================================
   5. STATEMENT SELECTION
   ===================================================== */

/*
   Decide which statement parser to call
   based on the current token.
*/
static Stmt *parse_statement(Parser *parser) {

    if (check(parser, TOKEN_INT) ||
        check(parser, TOKEN_FLOAT)) {

        return parse_declaration(parser);
    }

    if (check(parser, TOKEN_IDENTIFIER)) {
        return parse_assignment(parser);
    }

    if (check(parser, TOKEN_READ)) {
        return parse_read(parser);
    }

    if (check(parser, TOKEN_WRITE)) {
        return parse_write(parser);
    }

    if (check(parser, TOKEN_IF)) {
        return parse_if(parser);
    }

    if (check(parser, TOKEN_WHILE)) {
        return parse_while(parser);
    }

    if (check(parser, TOKEN_LEFT_BRACE)) {
        return parse_block(parser);
    }

    syntax_error(parser, "Unexpected token at start of statement");

    return NULL;
}

/* =====================================================
   6. COMPLETE PROGRAM PARSING
   ===================================================== */

/*
   program:
       { statement }

   Parse statements until the end of the source file.
*/
Stmt *parser_parse_program(Parser *parser) {

    Stmt *head = NULL;
    Stmt *tail = NULL;

    while (!check(parser, TOKEN_EOF) &&
           !parser->had_error) {

        Stmt *stmt = parse_statement(parser);

        if (stmt == NULL) {
            parser->had_error = 1;
            break;
        }

        if (head == NULL) {
            head = stmt;
        } else {
            tail->next = stmt;
        }

        tail = stmt;
    }

    return head;
}
