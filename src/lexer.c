
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "lexer.h"

void lexer_init(Lexer *lexer, const char *source) {
    lexer->source = source;
    lexer->position = 0;
    lexer->line = 1;
    lexer->column = 1;
}

static char peek(Lexer *lexer) {
    return lexer->source[lexer->position];
}

static char peek_next(Lexer *lexer) {
    if (peek(lexer) == '\0') {
        return '\0';
    }

    return lexer->source[lexer->position + 1];
}

static char advance(Lexer *lexer) {
    char current = peek(lexer);

    if (current == '\0') {
        return '\0';
    }

    lexer->position++;

    if (current == '\n') {
        lexer->line++;
        lexer->column = 1;
    } else {
        lexer->column++;
    }

    return current;
}

static Token make_token(
    TokenType type,
    const char *start,
    int length,
    int line,
    int column
) {
    Token token;

    token.type = type;
    token.line = line;
    token.column = column;

    if (length >= MAX_LEXEME_LENGTH) {
        length = MAX_LEXEME_LENGTH - 1;
    }

    if (length > 0) {
    memcpy(token.lexeme, start, (size_t)length);
}

token.lexeme[length] = '\0';
    return token;
}

static TokenType check_keyword(const char *word) {

    if (strcmp(word, "int") == 0)
        return TOKEN_INT;

    if (strcmp(word, "float") == 0)
        return TOKEN_FLOAT;

    if (strcmp(word, "if") == 0)
        return TOKEN_IF;

    if (strcmp(word, "else") == 0)
        return TOKEN_ELSE;

    if (strcmp(word, "while") == 0)
        return TOKEN_WHILE;

    if (strcmp(word, "read") == 0)
        return TOKEN_READ;

    if (strcmp(word, "write") == 0)
        return TOKEN_WRITE;

    return TOKEN_IDENTIFIER;
}

Token lexer_next_token(Lexer *lexer) {

    // Skip whitespace and comments
    while (1) {

        while (isspace((unsigned char)peek(lexer))) {
            advance(lexer);
        }

        // Skip single-line comments
        if (peek(lexer) == '/' && peek_next(lexer) == '/') {

            while (peek(lexer) != '\n' && peek(lexer) != '\0') {
                advance(lexer);
            }

            continue;
        }

        break;
    }

    int line = lexer->line;
    int column = lexer->column;

    const char *start = lexer->source + lexer->position;

    char c = advance(lexer);

    if (c == '\0') {
        return make_token(TOKEN_EOF, "", 0, line, column);
    }

    // Identifiers and keywords
    if (isalpha((unsigned char)c) || c == '_') {

        while (isalnum((unsigned char)peek(lexer)) ||
               peek(lexer) == '_') {
            advance(lexer);
        }

        int length = (int)(lexer->source + lexer->position - start);

        Token token = make_token(
            TOKEN_IDENTIFIER, start, length, line, column
        );

        token.type = check_keyword(token.lexeme);

        return token;
    }

    // Numbers: integers and decimal numbers
    if (isdigit((unsigned char)c)) {

        while (isdigit((unsigned char)peek(lexer))) {
            advance(lexer);
        }

        TokenType type = TOKEN_INTEGER;

        if (peek(lexer) == '.' &&
            isdigit((unsigned char)peek_next(lexer))) {

            type = TOKEN_DECIMAL;
            advance(lexer);

            while (isdigit((unsigned char)peek(lexer))) {
                advance(lexer);
            }
        }

        int length = (int)(lexer->source + lexer->position - start);

        return make_token(type, start, length, line, column);
    }

    // Operators and punctuation
    switch (c) {

        case '+':
            return make_token(TOKEN_PLUS, start, 1, line, column);

        case '-':
            return make_token(TOKEN_MINUS, start, 1, line, column);

        case '*':
            return make_token(TOKEN_MULTIPLY, start, 1, line, column);

        case '/':
            return make_token(TOKEN_DIVIDE, start, 1, line, column);

        case '=':
            if (peek(lexer) == '=') {
                advance(lexer);
                return make_token(TOKEN_EQUAL, start, 2, line, column);
            }
            return make_token(TOKEN_ASSIGN, start, 1, line, column);

        case '!':
            if (peek(lexer) == '=') {
                advance(lexer);
                return make_token(TOKEN_NOT_EQUAL, start, 2, line, column);
            }
            break;

        case '<':
            if (peek(lexer) == '=') {
                advance(lexer);
                return make_token(TOKEN_LESS_EQUAL, start, 2, line, column);
            }
            return make_token(TOKEN_LESS, start, 1, line, column);

        case '>':
            if (peek(lexer) == '=') {
                advance(lexer);
                return make_token(TOKEN_GREATER_EQUAL, start, 2, line, column);
            }
            return make_token(TOKEN_GREATER, start, 1, line, column);

        case ';':
            return make_token(TOKEN_SEMICOLON, start, 1, line, column);

        case ',':
            return make_token(TOKEN_COMMA, start, 1, line, column);

        case '(':
            return make_token(TOKEN_LEFT_PAREN, start, 1, line, column);

        case ')':
            return make_token(TOKEN_RIGHT_PAREN, start, 1, line, column);

        case '{':
            return make_token(TOKEN_LEFT_BRACE, start, 1, line, column);

        case '}':
            return make_token(TOKEN_RIGHT_BRACE, start, 1, line, column);
    }

    return make_token(TOKEN_ERROR, start, 1, line, column);
}

const char *token_type_name(TokenType type) {

    switch (type) {

        case TOKEN_INT: return "KEYWORD_INT";
        case TOKEN_FLOAT: return "KEYWORD_FLOAT";
        case TOKEN_IF: return "KEYWORD_IF";
        case TOKEN_ELSE: return "KEYWORD_ELSE";
        case TOKEN_WHILE: return "KEYWORD_WHILE";
        case TOKEN_READ: return "KEYWORD_READ";
        case TOKEN_WRITE: return "KEYWORD_WRITE";

        case TOKEN_IDENTIFIER: return "IDENTIFIER";
        case TOKEN_INTEGER: return "INTEGER";
        case TOKEN_DECIMAL: return "DECIMAL";

        case TOKEN_PLUS: return "PLUS";
        case TOKEN_MINUS: return "MINUS";
        case TOKEN_MULTIPLY: return "MULTIPLY";
        case TOKEN_DIVIDE: return "DIVIDE";

        case TOKEN_ASSIGN: return "ASSIGN";
        case TOKEN_EQUAL: return "EQUAL";
        case TOKEN_NOT_EQUAL: return "NOT_EQUAL";
        case TOKEN_LESS: return "LESS";
        case TOKEN_LESS_EQUAL: return "LESS_EQUAL";
        case TOKEN_GREATER: return "GREATER";
        case TOKEN_GREATER_EQUAL: return "GREATER_EQUAL";

        case TOKEN_SEMICOLON: return "SEMICOLON";
        case TOKEN_COMMA: return "COMMA";
        case TOKEN_LEFT_PAREN: return "LEFT_PAREN";
        case TOKEN_RIGHT_PAREN: return "RIGHT_PAREN";
        case TOKEN_LEFT_BRACE: return "LEFT_BRACE";
        case TOKEN_RIGHT_BRACE: return "RIGHT_BRACE";

        case TOKEN_EOF: return "EOF";
        case TOKEN_ERROR: return "LEXICAL_ERROR";
    }

    return "UNKNOWN";
}
