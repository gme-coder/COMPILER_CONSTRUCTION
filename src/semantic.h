
#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "lexer.h"
#include "ast.h"

#define MAX_SYMBOLS 100

typedef struct {
    char name[MAX_LEXEME_LENGTH];
    TokenType type;
    int scope_depth;
} Symbol;

typedef struct {
    Symbol symbols[MAX_SYMBOLS];
    int count;
    int current_scope;
} SymbolTable;

void symbol_table_init(SymbolTable *table);

int symbol_table_lookup(SymbolTable *table, const char *name);

int symbol_table_add(
    SymbolTable *table,
    const char *name,
    TokenType type
);

int semantic_analyze(Stmt *program);

#endif
