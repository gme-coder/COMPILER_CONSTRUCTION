#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"
#include "ast.h"

typedef struct {
    Lexer lexer;
    Token current;
    int had_error;
} Parser;

void parser_init(Parser *parser, const char *source);

Expr *parser_parse_expression(Parser *parser);

Stmt *parser_parse_program(Parser *parser);

#endif