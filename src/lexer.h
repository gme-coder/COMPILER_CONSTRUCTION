//this file will define the different tokens that our language supports
#ifndef LEXER_H
#define LEXER_H

#define MAX_LEXEME_LENGTH 128

typedef enum {
    TOKEN_INT,
    TOKEN_FLOAT,
    TOKEN_IF,
    TOKEN_ELSE,
    TOKEN_WHILE,
    TOKEN_READ,
    TOKEN_WRITE,

    TOKEN_IDENTIFIER,
    TOKEN_INTEGER,
    TOKEN_DECIMAL,

    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_MULTIPLY,
    TOKEN_DIVIDE,

    TOKEN_ASSIGN,
    TOKEN_EQUAL,
    TOKEN_NOT_EQUAL,
    TOKEN_LESS,
    TOKEN_LESS_EQUAL,
    TOKEN_GREATER,
    TOKEN_GREATER_EQUAL,

    TOKEN_SEMICOLON,
    TOKEN_COMMA,
    TOKEN_LEFT_PAREN,
    TOKEN_RIGHT_PAREN,
    TOKEN_LEFT_BRACE,
    TOKEN_RIGHT_BRACE,

    TOKEN_EOF,
    TOKEN_ERROR
} TokenType;

typedef struct {
    TokenType type;
    char lexeme[MAX_LEXEME_LENGTH];
    int line;
    int column;
} Token;

typedef struct {
    const char *source;
    int position;
    int line;
    int column;
} Lexer;

void lexer_init(Lexer *lexer, const char *source);

Token lexer_next_token(Lexer *lexer);

const char *token_type_name(TokenType type);

#endif // LEXER_H